#!/bin/bash
# Smoke test of the actual desktop launch chain, with scripted menu responses.
set -eu
cd "$(dirname "$0")/.."
zenity(){
 case "$*" in
 *'Lingua / Language'*) echo it;;
 *'spedizione027'*) echo spedizione027;;
 *'--entry'*) echo 42;;
 *'wasd'*) echo wasd;;
 *'azione'*) echo visita;;
 *'avanzata'*) echo classica;;
 *) return 1;;
 esac
}
export -f zenity
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software MEL_TRACE027=1 ECWOLF_PROFILO=qa027classic SHOT=$PWD/.re/027/desktop
LD_PRELOAD=$PWD/.re/027/panel.so timeout -k 2 55 stdbuf -oL strumenti/gioca.sh >.re/027/desktop.log 2>&1
grep 'RUN27 equip' .re/027/desktop.log
grep 'Officina renderer: classica' .re/027/desktop.log
