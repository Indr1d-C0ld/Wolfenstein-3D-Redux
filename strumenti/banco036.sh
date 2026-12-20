#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
name=${1:-visita}
if [[ $name == azione ]];then export MEL_ENEMY036=1 MEL_TRACE026=1;fi
mkdir -p ".re/036/$name"
export MEL_TRACE036=1 MEL_TRACE016=1 MEL_PROBE036=1 MEL_FRAMES029="$PWD/.re/036/$name" AUTO27=2 MEL_TEST010=prova036 ECWOLF_PROFILO=qa036probe$name SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
timeout -k 2 80 stdbuf -oL strumenti/varchi036.sh it 42 "$name" avanzata avanzata wasd --res 960 600 >.re/036/$name.log 2>&1
grep -E "(BREACH|NOISE)036_OK" .re/036/$name.log
if [[ $name == azione ]];then
    grep noise36 .re/036/azione.log
    grep 'respond .*26,45' .re/036/azione.log
else
    grep TRAVERSE036_OK .re/036/visita.log
    grep DANGER036_OK .re/036/visita.log
fi
