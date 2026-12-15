#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
for cmd in clang++ pkg-config; do
  command -v "$cmd" >/dev/null || { echo "Missing dependency: $cmd"; exit 1; }
done
pkg-config --exists libpng || { echo "Install libpng development headers first."; exit 1; }
mkdir -p build
clang++ -std=c++17 -O2 -Wall -Wextra -Wpedantic src/mpngopt.cpp -o build/mpngopt \
  $(pkg-config --cflags --libs libpng)
install -m 755 build/mpngopt ./mpngopt
echo "Build complete: ./mpngopt"
