#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mode=${1:-visita}
if [[ $mode == azione ]];then export MEL_ENEMY032=1;fi
name=$mode
if [[ ${MEL_BLOCK032:-} == 1 ]];then name=block;fi
mkdir -p .re/032/"$name"
MEL_TRACE032=1 MEL_TRACE016=1 MEL_PROBE032=1 MEL_TRACE026=1 MEL_FRAMES029="$PWD/.re/032/$name" AUTO27=2 MEL_TEST010=prova032 ECWOLF_PROFILO=qa032probe"$name" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software timeout -k 2 65 stdbuf -oL strumenti/sabotaggio032.sh it 42 "$mode" avanzata avanzata wasd --res 960 600 >.re/032/"$name".log 2>&1
if [[ $name == block ]];then grep BLOCK032_OK .re/032/block.log;else grep TRAP032_OK .re/032/"$name".log;fi
