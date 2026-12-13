#!/bin/zsh
set -euo pipefail
cd "${0:A:h}"
mkdir -p work
clang++ -std=c++17 -O3 -Wall -Wextra -Wno-deprecated-anon-enum-enum-conversion \
    -framework CoreFoundation -framework CoreGraphics -framework ImageIO \
    core.cpp film.cpp -o work/film
if [[ "${1:-}" == "--frame" ]]; then
    work/film --frame "$2" "${3:-frame_${2}.png}"
    exit
fi
ff="${FFMPEG:-${commands[ffmpeg]:-}}"
if [[ ! -x "$ff" ]]; then
    cached=("$HOME"/.cache/uv/archive-v0/*/imageio_ffmpeg/binaries/ffmpeg-macos-aarch64*(N))
    if (( ${#cached} )); then ff=$cached[1]; fi
fi
if [[ ! -x "$ff" ]]; then
    print -u2 "FFmpeg の実行ファイルを環境変数 FFMPEG に指定してください。"
    exit 1
fi
input=(-hide_banner -v warning -stats -n -f rawvideo -framerate 24 -pixel_format rgb24 -video_size 1672x941 -i pipe:0 -an)
if [[ "${1:-}" == "--rgb" ]]; then
    # Preserve all source pixels, including the odd final row, in a lossless RGB master.
    work/film --rgb | "$ff" "${input[@]}" -c:v libx264rgb -preset fast -crf 0 -pix_fmt rgb24 -movflags +faststart "${2:-master_rgb.mp4}"
else
    # The sole size adjustment is a copy of the last row below the frame, before 4:2:0 conversion.
    work/film --rgb | "$ff" "${input[@]}" \
        -vf 'pad=1672:942:0:0,fillborders=bottom=1:mode=smear,scale=iw:ih:flags=spline+accurate_rnd+full_chroma_int+full_chroma_inp:out_color_matrix=bt709:out_range=tv,format=yuv420p,setsar=1,setparams=range=limited:color_primaries=bt709:color_trc=bt709:colorspace=bt709' \
        -colorspace bt709 -color_primaries bt709 -color_trc bt709 -color_range tv \
        -c:v libx264 -profile:v high -preset slow -crf 10 -tune animation -movflags +faststart "${1:-rerender.mp4}"
fi
