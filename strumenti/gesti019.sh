#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; mode=${2:-campagna}; style=${3:-avanzata}
[[ $lang =~ ^(it|en)$ && $style =~ ^(classica|avanzata)$ && $mode =~ ^(campagna|[0-4])$ ]] || exit 2
args=(--nowait --file "$PWD/mod/pk3/gesti019.pk3")
if [[ $mode != campagna ]];then
 tag=R16LAB0${mode}
 if [[ $mode == 1 || $mode == 2 ]]; then
  args+=(--tedlevel "$tag" --file "$PWD/mod/pk3/gesti019-$mode-$lang.pk3")
 else
 args+=(--tedlevel "$tag" --file "$PWD/mod/pk3/$tag-$lang.pk3")
 fi
fi
if [[ $lang == it ]];then args+=(--file "$PWD/mod/pk3/italiano.pk3");fi
if (( $# >= 3 ));then shift 3;else set --;fi
export MEL_BUILD=010 MEL_RESTAURO=019 MEL_GRAFICA=$style ECWOLF_PROFILO=${ECWOLF_PROFILO:-gesti019}
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
