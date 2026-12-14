#!/usr/bin/env bash
set -euo pipefail
g++ -std=c++17 -O3 -ffast-math -fopenmp -march=native frame.cpp -o frame
export OMP_NUM_THREADS=6
./frame 1080 0 719 | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s:v 1080x1080 -r 60 -i - -vf 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p' -c:v libx264 -threads 4 -preset fast -crf 15 -color_primaries bt709 -color_trc bt709 -colorspace bt709 -movflags +faststart Hanaikada-v010.mp4
