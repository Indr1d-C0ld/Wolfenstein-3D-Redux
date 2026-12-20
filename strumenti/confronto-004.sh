#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
python3 mod/confronto004.py
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/cattura.c -ldl -o .re/cattura.so
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software ECWOLF_PROFILO=lab004
for tag in LAB004A LAB004B;do
 SHOT="$PWD/.re/$tag.bmp" timeout -k 2 17 env LD_PRELOAD="$PWD/.re/cattura.so" strumenti/avvia-ecwolf.sh --nowait --tedlevel "$tag" --file "$PWD/mod/pk3/lab004.pk3" --file "$PWD/mod/pk3/italiano.pk3" --res 640 400 >.re/$tag.log 2>&1
 grep "$tag - Laboratorio" .re/$tag.log
done
