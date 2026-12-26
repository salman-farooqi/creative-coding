#!/bin/bash
# Render the whole film. Usage: ./render.sh [height] [quality] [fps]
#   ./render.sh              1080p, full quality, 30 fps (hours on a laptop)
#   ./render.sh 270 0.1 10   quick draft
# Finished seconds are kept in build/, so you can stop and rerun it.
set -euo pipefail
cd "$(dirname "$0")"
H=${1:-1080}; Q=${2:-1.0}; FPS=${3:-30}; SECONDS_LONG=62; W=$((H*16/9))
command -v ffmpeg >/dev/null || { echo "ffmpeg is required"; exit 1; }
mkdir -p build; B=build/${H}p-q$Q-${FPS}fps; mkdir -p "$B"
# Python with numpy, scipy and pillow: yours if it has them, otherwise a private one in build/venv.
need='import numpy,scipy,PIL'; PY=${PYTHON:-python3}
if ! "$PY" -c "$need" 2>/dev/null; then
  PY=build/venv/bin/python
  if ! "$PY" -c "$need" 2>/dev/null; then
    rm -rf build/venv
    if command -v uv >/dev/null; then uv venv -q build/venv && uv pip install -q -p build/venv numpy scipy pillow
    else python3 -m venv build/venv >/dev/null && "$PY" -m pip install -q numpy scipy pillow
    fi || { rm -rf build/venv; echo "could not set up Python. On Debian/Ubuntu: sudo apt install python3-venv"; exit 1; }
  fi
fi
echo "compiling"; ${CXX:-c++} -O3 -march=native -ffast-math -std=c++17 -pthread src/film.cpp -o build/film
"$PY" src/text.py build/text.bin
[ -f build/score.wav ] || { echo "synthesising the score"; "$PY" src/score.py build/score.wav; }
: > "$B/list.txt"
for ((s=0;s<SECONDS_LONG;s++)); do
  n=$(printf %02d $s); echo "file '$n.mp4'" >> "$B/list.txt"; [ -f "$B/$n.mp4" ] && continue
  (cd build && ./film "$FPS" "$H" "$Q" $((s*FPS)) 1 "$FPS" 2>/dev/null) | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s ${W}x$H -r "$FPS" -i - \
    -vf scale=out_color_matrix=bt709:out_range=tv -c:v libx264 -preset slow -crf 19 -pix_fmt yuv420p -colorspace bt709 -color_primaries bt709 -color_trc bt709 "$B/tmp.mp4"
  mv "$B/tmp.mp4" "$B/$n.mp4"; echo "second $((s+1)) of $SECONDS_LONG"
done
ffmpeg -v error -y -f concat -safe 0 -i "$B/list.txt" -i build/score.wav -map 0:v -map 1:a -c:v copy -af volume=-1.3dB -c:a aac -b:a 320k -movflags +faststart "$B/film.mp4"
echo "done: $PWD/$B/film.mp4"
