# Contributing

1. Fork the repository.
2. Create a branch for your change.
3. Keep changes focused and document user-visible behavior.
4. Build with `./build-linux.sh` or `./build.sh` on Termux.
5. Test with PNG files that include RGB, RGBA, palette, grayscale, and transparency cases.
6. Open a pull request with build output and test details.

Do not claim source-video losslessness for workflows that resize or change frame rate. Report device, Android/Termux version, compiler version, and libpng version for build issues.
