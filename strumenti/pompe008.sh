#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; style=${2:-avanzata}; size=${3:-128}
[[ $lang =~ ^(it|en)$ && $style =~ ^(classica|avanzata)$ && $size =~ ^(64|128)$ ]] || exit 2
tag=PUMP008A
if [[ $size == 64 ]]; then tag=PUMP008B; fi
args=(--nowait --tedlevel "$tag" --file "$PWD/mod/pk3/$tag-$lang.pk3")
if [[ $lang == it ]]; then args+=(--file "$PWD/mod/pk3/italiano.pk3"); fi
if (( $# >= 3 )); then shift 3; else set --; fi
export MEL_BUILD=006 MEL_GRAFICA=$style ECWOLF_PROFILO=${ECWOLF_PROFILO:-pompe008}
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
