#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; room=${2:-refettorio}; gfx=${3:-avanzata}; battle=${4:-avanzata}
[[ $lang =~ ^(it|en)$ && $room =~ ^(campagna|refettorio|yard|mission|[0-4])$ && $gfx =~ ^(avanzata|classica)$ && $battle =~ ^(avanzata|classica)$ ]] || exit 2
if (( $#>=4 ));then shift 4;else set --;fi
export ECWOLF_PROFILO=${ECWOLF_PROFILO:-ambiente023-$battle} MEL_AMBIENTE023=1 MEL_BUILD=010 MEL_RESTAURO=020 MEL_GRAFICA=$gfx
unset MEL_ADV021 MEL_TEAM022
if [[ $battle == avanzata ]];then export MEL_ADV021=1 MEL_TEAM022=1;fi
args=(--nowait --file "$PWD/mod/pk3/ambiente023.pk3" --file "$PWD/mod/pk3/pixel022.pk3")
case "$room" in
  campagna) ;;
  refettorio) args+=(--tedlevel VGA023AA --file "$PWD/mod/pk3/refettorio023-$lang.pk3");;
  yard|mission)
    tag=YARD010A
    if [[ $room == mission ]];then tag=TURN010A;fi
    args+=(--tedlevel "$tag" --file "$PWD/mod/pk3/022-$room-$lang.pk3");;
  *)
    tag=R16LAB0$room
    pkg="$tag-$lang"
    if [[ $room == 0 ]];then pkg="armi020-$lang";elif [[ $room == 1 || $room == 2 ]];then pkg="gesti019-$room-$lang";fi
    args+=(--tedlevel "$tag" --file "$PWD/mod/pk3/$pkg.pk3");;
esac
if [[ $lang == it ]];then args+=(--file "$PWD/mod/pk3/italiano.pk3");fi
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
