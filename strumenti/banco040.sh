#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/040/azione
if compgen -G ".re/040/azione/1-*.ppm" >/dev/null;then
  prev=$(mktemp -d .re/040/precedente.XXXXXX)
  mv .re/040/azione/1-*.ppm "$prev/"
fi
export MEL_TRACE039=1 MEL_TRACE021=1 MEL_TRACE020=1 MEL_TRACE040=1 MEL_TRACE026=1 MEL_TRACE016=1 MEL_PROBE040=1 MEL_FRAMES029="$PWD/.re/040/azione" AUTO27=2 MEL_TEST010=prova040 ECWOLF_PROFILO=qa040probe SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
log=.re/040/azione.log
timeout -k 2 80 stdbuf -oL strumenti/presa040.sh it 42 azione avanzata avanzata wasd --res 960 600 >"$log" 2>&1
for event in HANDS BLOCKED INTERRUPT;do grep "${event}040_OK" "$log";done
for i in {1..8};do grep -qE "^HAND39 [0-9]+ $i " "$log";done
[[ $(grep -c ^LAND39 "$log") == 2 ]]
grep RELOAD040_OK "$log"
if grep -E "MISSING039|MISSING020" "$log";then exit 1;fi
