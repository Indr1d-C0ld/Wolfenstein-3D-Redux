#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/cattura.c -ldl -o .re/cattura.so
export ECWOLF_PROFILO=labtest SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
for lang in en it; do
 for map in base MEL01 MEL02 MEL03; do
  f=$PWD/.re/$lang-$map
  rm -f "$f.bmp"
  SHOT="$f.bmp" timeout -k 2 14 env LD_PRELOAD="$PWD/.re/cattura.so" strumenti/gioca.sh "$lang" "$map" --res 640 400 >"$f.log" 2>&1 || { tail -15 "$f.log"; exit 1; }
  tail -4 "$f.log"
 done
done
python3 strumenti/verifica-mod.py
