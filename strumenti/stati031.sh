#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/mixer031.c -ldl -o .re/031/mixer.so
mkdir -p .re/031/stati
LD_PRELOAD=$PWD/.re/031/mixer.so MEL_SWITCH031=1 MEL_SHOW031=1 MEL_FREEZE030=1 MEL_TRACE031=1 MEL_TRACE016=1 MEL_FRAMES029="$PWD/.re/031/stati" AUTO27=2 MEL_TEST010=prova031 ECWOLF_PROFILO=qa031stati SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software timeout -k 2 65 stdbuf -oL strumenti/abbandono031.sh it 42 visita avanzata avanzata wasd --res 960 600 >.re/031/stati.log 2>&1
grep 'POSE031' .re/031/stati.log
