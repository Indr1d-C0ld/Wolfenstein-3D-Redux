#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/frame.c -ldl -o .re/frame.so
export ECWOLF_PROFILO=test SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
timeout -k 2 15 env LD_PRELOAD="$PWD/.re/frame.so" strumenti/avvia-ecwolf.sh --nowait --tedlevel MAP01 --res 640 400 2>&1 | tee .re/test.log
grep -q 'MAP01 - Wolf1 Map1' .re/test.log
grep -q '^Frame ' .re/test.log
