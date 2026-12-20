#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; mode=${2:-mostra}; style=${3:-avanzata}
[[ $lang =~ ^(it|en)$ && $style =~ ^(classica|avanzata)$ && $mode =~ ^(mostra|cortile|azione)$ ]] || { echo "Uso: $0 [it|en mostra|cortile|azione avanzata|classica]"; exit 2; }
tag=SHOW013A
if [[ $mode == cortile ]]; then tag=YARD013A; fi
if [[ $mode == azione ]]; then tag=TURN013A; fi
args=(--nowait --tedlevel "$tag" --file "$PWD/mod/pk3/remaster013.pk3" --file "$PWD/mod/pk3/$tag-$lang.pk3")
if [[ $lang == it ]]; then args+=(--file "$PWD/mod/pk3/italiano.pk3"); fi
if (( $# >= 3 )); then shift 3; else set --; fi
export MEL_BUILD=010 MEL_GRAFICA=$style ECWOLF_PROFILO=${ECWOLF_PROFILO:-remaster013}
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
