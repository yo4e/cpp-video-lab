#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")"
CXX=${CXX:-clang++}
FFMPEG=${FFMPEG:-ffmpeg}
out=${OUTPUT:-output/risei-hooks-cpp.mp4}
first=0 last=191 samples=5 width=1280
case "${1:-}" in
  '') ;;
  --preview) first=96; last=119; samples=2; width=640; out=${OUTPUT:-output/preview.mp4};;
  --smoke) first=0; last=2; samples=1; width=320; out=${OUTPUT:-output/smoke.mp4};;
  *) printf 'Usage: %s [--preview|--smoke]\n' "$0" >&2; exit 2;;
esac
[[ ! -e "$out" && ! -L "$out" ]] || { printf 'Output already exists: %s\n' "$out" >&2; exit 1; }
command -v "$FFMPEG" >/dev/null || { echo 'FFmpeg not found. Set FFMPEG or add it to PATH.' >&2; exit 1; }
mkdir -p build "$(dirname -- "$out")"
"$CXX" -std=c++17 -O3 -ffast-math -Wall -Wextra -pthread src/render.cpp -o build/risei
height=$((width * 9 / 16))
build/risei "$first" "$last" "$samples" "$width" | "$FFMPEG" -hide_banner -loglevel error -nostdin -n \
  -filter_threads 1 -threads 1 -f rawvideo -pixel_format rgb24 -video_size "${width}x${height}" -framerate 24 -i pipe:0 -an \
  -map_metadata -1 -map_chapters -1 -vf 'scale=out_color_matrix=bt709:flags=accurate_rnd+full_chroma_int,format=yuv420p,setsar=1,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709' \
  -colorspace bt709 -color_trc bt709 -color_primaries bt709 -c:v libx264 -threads:v 1 -crf 12 -preset medium \
  -video_track_timescale 12288 -movflags +faststart "$out"
printf 'Wrote %s\n' "$out"
