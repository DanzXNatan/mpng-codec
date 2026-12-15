# MPNG Codec 0.3 MAXIMUM

**Lossless PNG optimizer and PNG-in-MKV video experiment.**

MPNG 0.3 is a C++17 command-line tool that decodes PNG images, re-encodes them using libpng with high-effort DEFLATE settings, and verifies that the decoded 8-bit RGB/RGBA pixel buffer is identical.

> **Naming and compatibility:** MPNG is this project's name, not a new standardized video codec. The video test stores ordinary PNG video frames in Matroska (MKV). It does not add inter-frame compression.

## Features

- C++17 implementation using libpng.
- PNG re-encoding with DEFLATE level 9 and PNG filter selection.
- Pixel-exact verification after encoding.
- Batch processing of PNG files in one directory.
- Skips output when it is not smaller unless `--force` is used.
- FFmpeg script to create a PNG-in-MKV test file.
- Termux and Linux build scripts.
- GitHub Actions build check.

## Requirements

### Termux (Android)

```bash
pkg update -y
pkg install -y clang make pkg-config libpng zlib ffmpeg git
```

### Ubuntu/Debian

```bash
sudo apt update
sudo apt install -y clang pkg-config libpng-dev zlib1g-dev ffmpeg git
```

## Build on Termux

```bash
git clone https://github.com/YOUR_USERNAME/mpng-codec.git
cd mpng-codec
chmod +x build.sh scripts/test_video.sh
./build.sh
```

The executable will be created as `./mpngopt`.

## Usage

Optimize one PNG (default output: `image.mpng.png`):

```bash
./mpngopt image.png
```

Choose output filename:

```bash
./mpngopt image.png optimized.png
```

Force output even if larger:

```bash
./mpngopt image.png optimized.png --force
```

Batch optimize a folder (non-recursive):

```bash
mkdir -p optimized
./mpngopt --dir original optimized
```

Show version:

```bash
./mpngopt --version
```

## FFmpeg video experiment

```bash
./scripts/test_video.sh input.mp4 20 240
```

Arguments are input video, target FPS (default 20), and target height (default 240). Output is `input_mpng03.mkv`.

The script:
1. Scales video to the requested height while preserving aspect ratio.
2. Converts it to the requested frame rate.
3. Extracts PNG frames.
4. Re-encodes and verifies each PNG frame.
5. Muxes PNG video with copied source audio into MKV.
6. Runs a basic FFmpeg decode test.

**Important:** This video workflow is not lossless relative to the original video because scaling and frame-rate conversion alter the video. PNG encoding itself is lossless relative to the frames supplied to it. Audio is stream-copied, but `-shortest` can truncate the result to the shorter stream.

## What “lossless” means here

The optimizer checks exact equality of the decoded, normalized 8-bit RGB/RGBA pixel buffers before and after re-encoding. It does not preserve all original PNG representation details:

- Metadata and ancillary chunks are discarded.
- Original palette, grayscale representation, 16-bit depth, and interlacing are not retained.
- Images are normalized to 8-bit RGB or RGBA.
- Therefore, the guarantee is pixel-exact for the normalized 8-bit decoded image, not byte-for-byte file identity and not preservation of high-bit-depth source samples.

## Compression expectations

MPNG cannot guarantee a smaller file. The original PNG may already be optimally compressed, or may use a better encoder. The tool skips non-smaller results by default. Compression level 9 uses more CPU and may be slower without reducing every file.

This is a PNG image optimizer, not an inter-frame video compressor. Repeated or similar frames are not compressed together.

## Project layout

```text
mpng-codec/
├── .github/
│   ├── ISSUE_TEMPLATE/
│   │   └── bug_report.md
│   └── workflows/
│       └── build.yml
├── scripts/
│   └── test_video.sh
├── src/
│   └── mpngopt.cpp
├── LICENSE
├── CHANGELOG.md
├── CONTRIBUTING.md
├── build.sh
├── build-linux.sh
└── README.md
```

## Roadmap

- [x] PNG decode/re-encode pipeline
- [x] Pixel verification
- [x] Batch mode
- [x] Termux build script
- [x] FFmpeg video test workflow
- [ ] Benchmark suite against multiple PNG encoders
- [ ] Recursive directory processing
- [ ] Optional metadata-preservation mode
- [ ] Automated release artifacts

## License

MIT. See [LICENSE](LICENSE).
