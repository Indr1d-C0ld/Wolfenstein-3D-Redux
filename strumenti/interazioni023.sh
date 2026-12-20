#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export MEL_TEST010=prova023 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
for mode in avanzata classica;do
  lang=it
  if [[ $mode == classica ]];then lang=en;fi
  log=.re/023/pilot-$mode.log
  ECWOLF_PROFILO=qa023p-$mode timeout -k 2 38 stdbuf -oL strumenti/ambiente023.sh "$lang" refettorio "$mode" "$mode" --res 640 400 >"$log" 2>&1
  grep -x "REF_OK score=1000" "$log"
done
