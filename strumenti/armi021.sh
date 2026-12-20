#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
lang=${1:-it}; room=${2:-campagna}; gfx=${3:-avanzata}; battle=${4:-avanzata}
[[ $battle =~ ^(avanzata|classica)$ ]] || exit 2
if (( $#>=4 ));then shift 4;else set --;fi
export ECWOLF_PROFILO=${ECWOLF_PROFILO:-armi021-$battle}
unset MEL_ADV021
if [[ $battle == avanzata ]];then export MEL_ADV021=1;fi
exec strumenti/armi020.sh "$lang" "$room" "$gfx" "$@"
