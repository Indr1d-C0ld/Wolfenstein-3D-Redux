#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export MEL_TRACE016=1 MEL_TRACE024=1 MEL_TEST010=prova024 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
for mode in avanzata classica;do
  lang=it
  if [[ $mode == classica ]];then lang=en;fi
  log=.re/024/pilot-$mode.log
  ECWOLF_PROFILO=qa024p-$mode timeout -k 2 105 stdbuf -oL strumenti/stanze024.sh "$lang" stanze "$mode" "$mode" --res 640 400 >"$log" 2>&1
  grep -x "STANZE_OK score=1000" "$log"
done
