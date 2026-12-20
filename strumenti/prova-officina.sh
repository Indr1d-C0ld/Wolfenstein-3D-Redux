#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/ciclo.c -ldl -o .re/ciclo.so
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
for run in 'it 42 visita' 'en 43 azione'; do
  read -r lang seed mode <<< "$run"
  dir=$PWD/.re/film-$seed
  mkdir -p "$dir"
  rm -f "$dir"/frame-??.bmp
  export ECWOLF_PROFILO=prova-$seed
  SHOT="$dir/frame" timeout -k 2 17 env LD_PRELOAD="$PWD/.re/ciclo.so" strumenti/officina.sh "$lang" "$seed" "$mode" --res 640 400 >"$dir/log" 2>&1 || { tail -18 "$dir/log"; exit 1; }
  tail -4 "$dir/log"
done
python3 strumenti/verifica-officina.py
