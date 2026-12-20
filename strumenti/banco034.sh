#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${1:-visita}
if [[ $mode == azione ]];then export MEL_ENEMY033=1;fi
name=$mode
if [[ ${MEL_CACHE034:-} == 1 ]];then export MEL_QASAVE28=1;name=cache;fi
if [[ ${MEL_WET034:-} == 1 ]];then name=wet;fi
if [[ ${MEL_MIST033:-} == 1 ]];then name=mist;fi
if [[ ${MEL_BLOCK033:-} == 1 ]];then name=block;fi
mkdir -p .re/034/"$name"
MEL_TRACE032=1 MEL_TRACE034=1 MEL_TRACE016=1 MEL_PROBE034=1 MEL_TRACE026=1 MEL_FRAMES029="$PWD/.re/034/$name" AUTO27=2 MEL_TEST010=prova034 ECWOLF_PROFILO=qa034probe"$name" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software timeout -k 2 65 stdbuf -oL strumenti/propagazione034.sh it 42 "$mode" avanzata avanzata wasd --res 960 600 >.re/034/"$name".log 2>&1
if [[ $name == cache ]];then grep CACHE034_OK .re/034/cache.log;elif [[ $name == wet ]];then grep WET034_OK .re/034/wet.log;elif [[ $name == mist ]];then grep MIST033_OK .re/034/mist.log;elif [[ $name == block ]];then grep BLOCK033_OK .re/034/block.log;elif [[ $name == azione ]];then grep REPAIR033_OK .re/034/azione.log;else grep FIRE034_OK .re/034/"$name".log;fi
