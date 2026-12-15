#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 1 ]]; then
  echo "Usage: $0 input_video [fps=20] [height=240]"
  exit 1
fi

INPUT="$1"
FPS="${2:-20}"
HEIGHT="${3:-240}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OPT="$ROOT/mpngopt"

command -v ffmpeg >/dev/null || { echo "Install FFmpeg first."; exit 1; }
[[ -x "$OPT" ]] || { echo "Build MPNG first: ./build.sh"; exit 1; }
[[ -f "$INPUT" ]] || { echo "Input video not found: $INPUT"; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
mkdir -p "$WORK/frames" "$WORK/optimized"

echo "[1/4] Extracting frames..."
ffmpeg -hide_banner -y -i "$INPUT" -vf "scale=-2:${HEIGHT}:flags=lanczos,fps=${FPS}" \
  -an -pix_fmt rgb24 "$WORK/frames/frame_%08d.png"

echo "[2/4] Optimizing PNG frames..."
"$OPT" --dir "$WORK/frames" "$WORK/optimized" --force

echo "[3/4] Muxing PNG video + copied audio..."
OUT="${INPUT%.*}_mpng03.mkv"
ffmpeg -hide_banner -y -framerate "$FPS" -i "$WORK/optimized/frame_%08d.png" \
  -i "$INPUT" -map 0:v:0 -map 1:a:0? -c:v copy -c:a copy -shortest "$OUT"

echo "[4/4] Decode test..."
ffmpeg -v error -i "$OUT" -frames:v 1 -f null -
echo "Done: $OUT"
echo "Note: this test resizes and changes frame rate; it is not source-video lossless."
