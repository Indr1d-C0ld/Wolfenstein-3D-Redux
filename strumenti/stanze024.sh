#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; room=${2:-stanze}; gfx=${3:-avanzata}; battle=${4:-avanzata}
[[ $lang =~ ^(it|en)$ && $room == stanze && $gfx =~ ^(avanzata|classica)$ && $battle =~ ^(avanzata|classica)$ ]] || exit 2
if (( $#>=4 ));then shift 4;else set --;fi
export ECWOLF_PROFILO=${ECWOLF_PROFILO:-stanze024-$battle} MEL_STANZE024=1 MEL_BUILD=010 MEL_GRAFICA=$gfx
unset MEL_ADV021 MEL_TEAM022
if [[ $battle == avanzata ]];then export MEL_ADV021=1 MEL_TEAM022=1;fi
args=(--nowait --tedlevel VGA024AA)
for pkg in ambiente023 pixel022 materiali024 stanze024-$lang;do args+=(--file "$PWD/mod/pk3/$pkg.pk3");done
if [[ $lang == it ]];then args+=(--file "$PWD/mod/pk3/italiano.pk3");fi
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
