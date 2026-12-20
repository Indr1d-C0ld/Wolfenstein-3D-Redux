#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; mode=${2:-visita}; style=${3:-avanzata}
[[ $lang =~ ^(it|en)$ && $style =~ ^(classica|avanzata)$ && $mode =~ ^(visita|azione)$ ]] || { echo "Uso: $0 [it|en visita|azione avanzata|classica]"; exit 2; }
tag=EXHIB009
if [[ $mode == azione ]]; then tag=FORGE009; fi
args=(--nowait --tedlevel "$tag" --file "$PWD/mod/pk3/officina009.pk3" --file "$PWD/mod/pk3/$tag-$lang.pk3")
if [[ $lang == it ]]; then args+=(--file "$PWD/mod/pk3/italiano.pk3"); fi
if (( $# >= 3 )); then shift 3; else set --; fi
export MEL_BUILD=009 MEL_GRAFICA=$style ECWOLF_PROFILO=${ECWOLF_PROFILO:-fonderia009}
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
