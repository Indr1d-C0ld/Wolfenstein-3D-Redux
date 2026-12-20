#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it};seed=${2:-42};play=${3:-azione};gfx=${4:-avanzata};battle=${5:-avanzata};input=${6:-wasd}
[[ $lang =~ ^(it|en)$ && $seed =~ ^[0-9]{1,10}$ && $play =~ ^(visita|azione)$ && $gfx =~ ^(avanzata|classica)$ && $battle =~ ^(avanzata|classica)$ && $input =~ ^(wasd|classico)$ ]] || exit 2
if (( $#>=6 ));then shift 6;else set --;fi
tagpkg=$(python3 mod/propagazione034.py "$seed" "$play" "$lang")
tag=${tagpkg%% *};pkg=${tagpkg#* }
if [[ ${MEL_TEST010:-} == prova034 && ${MEL_CACHE034:-} == 1 ]];then
    tag=$(unzip -p "$pkg" bank0323.bin | head -c 8)
fi
export ECWOLF_PROFILO=${ECWOLF_PROFILO:-propagazione034-$seed-$play-$input-$battle} MEL_034=1 SEED028=$seed MEL_LANG027=$lang MEL_BUILD=010 MEL_GRAFICA=$gfx
export MEL_ALBUM034="$PWD/.re/traguardi034"
if [[ -n ${MEL_TEST010:-} || $ECWOLF_PROFILO == qa* ]];then export MEL_ALBUM034="$PWD/.re/034/album-$ECWOLF_PROFILO";fi
mkdir -p "$MEL_ALBUM034"
unset MEL_ADV021 MEL_TEAM022
if [[ $battle == avanzata ]];then export MEL_ADV021=1 MEL_TEAM022=1;fi
unset MEL_WASD
if [[ $input == wasd ]];then
  folder=.re/run/$ECWOLF_PROFILO/config/ecwolf
  mkdir -p "$folder"
  if [[ ! -e $folder/ecwolf.cfg ]];then cp -n strumenti/wasd025.cfg "$folder/ecwolf.cfg";fi
fi
args=(--nowait --tedlevel "$tag")
for base in ambiente023 pixel022 materiali024 allerta026 icone028 moduli030 fabbric031 quadri032 nebbia033 clima034 medaglie034;do args+=(--file "$PWD/mod/pk3/$base.pk3");done
args+=(--file "$pkg")
if [[ $lang == it ]];then args+=(--file "$PWD/mod/pk3/italiano.pk3");fi
exec strumenti/avvia-ecwolf.sh "${args[@]}" "$@"
