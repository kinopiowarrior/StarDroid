#!/usr/bin/env bash
# Short generated tones. Exercise an imported Ogg stream using a .wav lookup.
set -euo pipefail
mkdir "$1/ogg"
for rate in 8000 11025 12000 16000 22050 24000 32000 44100 48000 88200 96000;do
    for channels in 1 2;do
        ffmpeg -nostdin -loglevel error -f lavfi -i "sine=frequency=400:sample_rate=$rate:duration=0.91" \
            -ac "$channels" -c:a libvorbis -q:a 3 -f ogg "$1/ogg/$rate-$channels.wav"
    done
done
"${CXX:-g++}" -std=c++17 -O1 -pthread tests/native_converted_audio140.cpp -o "$1/converted"
"$1/converted" "$1/ogg" | LC_ALL=C sort > "$1/log/ogg"
tail -1 "$1/log/ogg"
