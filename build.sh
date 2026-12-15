#!/data/data/com.termux/files/usr/bin/bash
set -euo pipefail
cd "$(dirname "$0")"

if ! command -v pkg >/dev/null 2>&1; then
  echo "This build script expects Termux. On Ubuntu/Debian, install clang, pkg-config, libpng-dev and zlib1g-dev."
  exit 1
fi

pkg update -y
pkg install -y clang make pkg-config libpng zlib

CXX="${CXX:-clang++}"
mkdir -p build
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wpedantic \
  src/mpngopt.cpp -o build/mpngopt \
  $(pkg-config --cflags --libs libpng)

install -m 755 build/mpngopt ./mpngopt
echo "Build complete: ./mpngopt"
./mpngopt --version
