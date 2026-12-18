#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=build/site
mkdir -p "$out"
cp web/index.html web/style.css web/lily.svg web/rose.svg web/player.js web/worker.js "$out/"

em++ -std=c++17 -O3 web/engine.cpp bouquet.cpp --no-entry \
  -sMODULARIZE=1 -sEXPORT_NAME=createFrozinha -sENVIRONMENT=worker \
  -sINITIAL_MEMORY=67108864 -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0 \
  -sSINGLE_FILE=1 -o "$out/engine.js"

c++ -std=c++17 -O3 web/engine.cpp bouquet.cpp -o build/web-frames
build/web-frames | ffmpeg -v error -y -f rawvideo -pixel_format bgra \
  -video_size 1320x1664 -framerate 15 -i pipe:0 \
  -frames:v 1 -vf scale=660:832 -c:v libwebp -quality 90 "$out/inicio.webp" \
  -vf fps=12,scale=330:416:flags=lanczos -c:v libwebp_anim -quality 66 -loop 0 "$out/animacao.webp"
build/web-frames --roses | ffmpeg -v error -y -f rawvideo -pixel_format bgra \
  -video_size 1320x1664 -framerate 15 -i pipe:0 \
  -vf fps=12,scale=330:416:flags=lanczos -c:v libwebp_anim -quality 66 -loop 0 "$out/rosas.webp"
du -h "$out"/*
