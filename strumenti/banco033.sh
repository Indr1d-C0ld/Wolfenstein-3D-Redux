#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${1:-visita}
if [[ $mode == azione ]];then export MEL_ENEMY033=1;fi
name=$mode
if [[ ${MEL_MIST033:-} == 1 ]];then name=mist;fi
if [[ ${MEL_BLOCK033:-} == 1 ]];then name=block;fi
mkdir -p .re/033/"$name"
MEL_TRACE032=1 MEL_TRACE033=1 MEL_TRACE016=1 MEL_PROBE033=1 MEL_TRACE026=1 MEL_FRAMES029="$PWD/.re/033/$name" AUTO27=2 MEL_TEST010=prova033 ECWOLF_PROFILO=qa033probe"$name" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software timeout -k 2 65 stdbuf -oL strumenti/blackout033.sh it 42 "$mode" avanzata avanzata wasd --res 960 600 >.re/033/"$name".log 2>&1
if [[ $name == mist ]];then grep MIST033_OK .re/033/mist.log;elif [[ $name == block ]];then grep BLOCK033_OK .re/033/block.log;elif [[ $name == azione ]];then grep REPAIR033_OK .re/033/azione.log;else grep TRAP033_OK .re/033/"$name".log;fi
