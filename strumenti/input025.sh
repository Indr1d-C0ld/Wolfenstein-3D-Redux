#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
export ECWOLF_PROFILO=qa025-input MEL_TEST010=prova025 MEL_QA_INPUT=1 SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
timeout -k 3 55 stdbuf -oL strumenti/quartieri025.sh it 42 visita avanzata avanzata wasd --res 640 400 >.re/025/input.log 2>&1
grep INPUT_OK .re/025/input.log
