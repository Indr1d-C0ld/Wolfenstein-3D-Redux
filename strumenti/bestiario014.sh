#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; mode=${2:-0}; style=${3:-avanzata}
[[ $lang =~ ^(it|en)$ && $style =~ ^(classica|avanzata)$ && $mode =~ ^(campagna|[0-4])$ ]] || exit 2
args=(--nowait --file "$PWD/mod/pk3/bestiario014.pk3")
if [[ $mode == campagna ]]; then
  args+=(--file "$PWD/mod/pk3/remaster013.pk3" --file "$PWD/mod/pk3/campagna014.pk3")
else
  tag=B14M00${mode}X
  args+=(--tedlevel "$tag" --file "$PWD/mod/pk3/$tag-$lang.pk3")
fi
if [[ $lang == it ]]; then args+=(--file "$PWD/mod/pk3/italiano.pk3"); fi
if (( $# >= 3 )); then shift 3; else set --; fi
export MEL_BUILD=010 MEL_GRAFICA=$style ECWOLF_PROFILO=${ECWOLF_PROFILO:-bestiario014}
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
