#!/bin/bash
# Non-interactive check of the actual menu branches. Isolated SDL driver and profiles.
set -eu
cd "$(dirname "$0")/.."
zenity(){
 case "$*" in
 *'Lingua / Language'*) echo "$LANG026";;
 *'allerta026'*) echo allerta026;;
 *'--entry'*) echo 42;;
 *'wasd'*) echo wasd;;
 *'azione'*) echo azione;;
 *'Pattuglie e allarmi'*|*'Patrols and alarms'*) echo "$RULES026";;
 *'avanzata'*) echo avanzata;;
 *) return 1;;
 esac
}
export -f zenity
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software MEL_TRACE026=1 MEL_TRACE016=1
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/ciclo.c -ldl -o .re/026/ciclo.so
for lang in it en;do
  export LANG026=$lang RULES026=avanzata ECWOLF_PROFILO=qa026menu-$lang SHOT=$PWD/.re/026/$lang
  if [[ $lang == en ]];then export RULES026=classica;fi
  log=.re/026/menu-$lang.log
  LD_PRELOAD=$PWD/.re/026/ciclo.so timeout -k 2 50 stdbuf -oL strumenti/gioca.sh >"$log" 2>&1
  grep -E 'Officina 42|Foundry 42' "$log"
  grep 'allerta026.pk3' "$log"
  if grep -Ei 'MISSING016|invalid frame|unknown sound' "$log";then exit 2;fi
  if [[ $lang == it ]];then grep -q '^W26 .* patrol ' "$log";elif grep -q '^W26 ' "$log";then exit 3;fi
done
