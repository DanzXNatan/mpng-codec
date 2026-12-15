#include <png.h>
#include <zlib.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

namespace fs = std::filesystem;

struct ImageBuffer {
    png_bytep data = nullptr;
    png_bytep* rows = nullptr;
    png_uint_32 width = 0, height = 0;
    int channels = 0;
    size_t bytes = 0;
};

static void free_image(ImageBuffer& im) {
    std::free(im.rows);
    std::free(im.data);
    im.rows = nullptr;
    im.data = nullptr;
}

static bool read_png(const char* path, ImageBuffer& im, std::string& err) {
    FILE* fp = std::fopen(path, "rb");
    if (!fp) { err = "cannot open input"; return false; }

    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png) { std::fclose(fp); err = "png_create_read_struct failed"; return false; }
    png_infop info = png_create_info_struct(png);
    if (!info) { png_destroy_read_struct(&png, nullptr, nullptr); std::fclose(fp); err = "png_create_info_struct failed"; return false; }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_read_struct(&png, &info, nullptr);
        std::fclose(fp);
        free_image(im);
        err = "libpng failed while decoding";
        return false;
    }

    png_init_io(png, fp);
    png_read_info(png, info);
    im.width = png_get_image_width(png, info);
    im.height = png_get_image_height(png, info);
    int color = png_get_color_type(png, info);
    int depth = png_get_bit_depth(png, info);
    bool alpha = (color & PNG_COLOR_MASK_ALPHA) != 0 ||
                 png_get_valid(png, info, PNG_INFO_tRNS);
    im.channels = alpha ? 4 : 3;

    if (depth == 16) png_set_strip_16(png);
    if (color == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if (color == PNG_COLOR_TYPE_GRAY && depth < 8) png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);
    if (color == PNG_COLOR_TYPE_GRAY || color == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png);
    if (!alpha) png_set_strip_alpha(png);

    png_set_interlace_handling(png);
    png_read_update_info(png, info);

    png_size_t rowbytes = png_get_rowbytes(png, info);
    im.bytes = static_cast<size_t>(rowbytes) * im.height;
    im.data = static_cast<png_bytep>(std::malloc(im.bytes));
    im.rows = static_cast<png_bytep*>(std::malloc(sizeof(png_bytep) * im.height));
    if (!im.data || !im.rows) png_error(png, "out of memory");
    for (png_uint_32 y = 0; y < im.height; ++y)
        im.rows[y] = im.data + static_cast<size_t>(y) * rowbytes;

    png_read_image(png, im.rows);
    png_read_end(png, nullptr);
    png_destroy_read_struct(&png, &info, nullptr);
    std::fclose(fp);

    const size_t expected = static_cast<size_t>(im.width) * im.channels;
    if (rowbytes != expected) {
        free_image(im);
        err = "unexpected decoded row size";
        return false;
    }
    return true;
}

static bool write_png(const char* path, const ImageBuffer& im, std::string& err) {
    FILE* fp = std::fopen(path, "wb");
    if (!fp) { err = "cannot open output"; return false; }

    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    if (!png) { std::fclose(fp); err = "png_create_write_struct failed"; return false; }
    png_infop info = png_create_info_struct(png);
    if (!info) { png_destroy_write_struct(&png, nullptr); std::fclose(fp); err = "png_create_info_struct failed"; return false; }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        std::fclose(fp);
        err = "libpng failed while encoding";
        return false;
    }

    png_init_io(png, fp);
    png_set_compression_level(png, 9);
    png_set_compression_mem_level(png, 9);
    png_set_compression_strategy(png, Z_FILTERED);
    png_set_filter(png, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);

    int color = im.channels == 4 ? PNG_COLOR_TYPE_RGBA : PNG_COLOR_TYPE_RGB;
    png_set_IHDR(png, info, im.width, im.height, 8, color,
                 PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);
    png_write_image(png, im.rows);
    png_write_end(png, info);
    png_destroy_write_struct(&png, &info);
    std::fclose(fp);
    return true;
}

static bool optimize_one(const fs::path& input, const fs::path& output, bool force) {
    ImageBuffer source;
    std::string err;
    if (!read_png(input.c_str(), source, err)) {
        std::cerr << "[ERROR] " << input << ": " << err << "\n";
        return false;
    }

    fs::path temp = output;
    temp += ".mpng-tmp";
    if (!write_png(temp.c_str(), source, err)) {
        std::cerr << "[ERROR] " << input << ": " << err << "\n";
        free_image(source);
        std::error_code ec; fs::remove(temp, ec);
        return false;
    }

    ImageBuffer check;
    if (!read_png(temp.c_str(), check, err)) {
        std::cerr << "[ERROR] verification: " << err << "\n";
        free_image(source);
        std::error_code ec; fs::remove(temp, ec);
        return false;
    }

    bool exact = source.width == check.width && source.height == check.height &&
                 source.channels == check.channels && source.bytes == check.bytes &&
                 std::memcmp(source.data, check.data, source.bytes) == 0;
    free_image(source);
    free_image(check);

    if (!exact) {
        std::cerr << "[FAIL] Pixel verification failed: " << input << "\n";
        std::error_code ec; fs::remove(temp, ec);
        return false;
    }

    std::error_code ec;
    auto in_size = fs::file_size(input, ec);
    if (ec) in_size = 0;
    auto out_size = fs::file_size(temp, ec);
    if (ec) out_size = 0;

    if (!force && in_size && out_size >= in_size) {
        fs::remove(temp, ec);
        std::cout << "[SKIP] " << input << " (optimized file is not smaller)\n";
        return true;
    }

    fs::rename(temp, output, ec);
    if (ec) {
        fs::remove(output, ec);
        ec.clear();
        fs::rename(temp, output, ec);
    }
    if (ec) {
        std::cerr << "[ERROR] cannot finalize output: " << ec.message() << "\n";
        fs::remove(temp, ec);
        return false;
    }

    double change = in_size ? (100.0 * (static_cast<double>(out_size) - in_size) / in_size) : 0.0;
    std::cout << "[OK] " << input << " -> " << output
              << " | " << in_size << " -> " << out_size
              << " bytes | change " << change << "% | pixel-exact\n";
    return true;
}

static void usage(const char* exe) {
    std::cout <<
      "MPNG Codec 0.3 MAXIMUM - lossless PNG optimizer\n\n"
      "Usage:\n"
      "  " << exe << " input.png [output.png] [--force]\n"
      "  " << exe << " --dir INPUT_DIR OUTPUT_DIR [--force]\n"
      "  " << exe << " --version\n\n"
      "Options:\n"
      "  --force   Keep output even when it is not smaller\n"
      "  --dir     Process .png files in one directory (non-recursive)\n\n"
      "Note: pixel data is normalized to 8-bit RGB/RGBA. Ancillary metadata,\n"
      "original bit depth, palette and interlacing are not preserved.\n";
}

int main(int argc, char** argv) {
    if (argc < 2) { usage(argv[0]); return 1; }
    std::string first = argv[1];
    if (first == "--version") { std::cout << "MPNG Codec 0.3.0 MAXIMUM\n"; return 0; }
    if (first == "--help" || first == "-h") { usage(argv[0]); return 0; }

    bool force = false;
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--force") force = true;

    if (first == "--dir") {
        if (argc < 4) { usage(argv[0]); return 1; }
        fs::path in_dir = argv[2], out_dir = argv[3];
        std::error_code ec;
        if (!fs::is_directory(in_dir)) { std::cerr << "Input directory not found\n"; return 2; }
        fs::create_directories(out_dir, ec);
        if (ec) { std::cerr << ec.message() << "\n"; return 2; }
        int failed = 0, processed = 0;
        for (const auto& entry : fs::directory_iterator(in_dir)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".png") continue;
            ++processed;
            fs::path out = out_dir / entry.path().filename();
            if (!optimize_one(entry.path(), out, force)) ++failed;
        }
        std::cout << "Batch complete: " << processed << " file(s), " << failed << " failure(s)\n";
        return failed ? 3 : 0;
    }

    fs::path input = argv[1];
    fs::path output;
    if (argc >= 3 && std::string(argv[2]) != "--force") output = argv[2];
    else { output = input.parent_path() / (input.stem().string() + ".mpng.png"); }
    return optimize_one(input, output, force) ? 0 : 3;
}
