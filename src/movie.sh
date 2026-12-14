#!/usr/bin/env bash
set -euo pipefail
g++ -std=c++17 -O3 -ffast-math -fopenmp -march=native frame.cpp -o frame
export OMP_NUM_THREADS=6
if [ "${1:-wide}" != "water" ]; then
  shot=()
  video="Hanaikada-v012.mp4"
else
  export FIXED=1
  shot=(.22 .52 5.42 -.09 1.24 1.67)
  video="Hanaikada-Water-v012.mp4"
fi
./frame 1080 0 719 "${shot[@]}" | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s:v 1080x1080 -r 60 -i - -vf 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p' -c:v libx264 -threads 4 -preset fast -crf 15 -color_primaries bt709 -color_trc bt709 -colorspace bt709 -movflags +faststart "$video"
