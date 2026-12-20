#!/bin/bash
set -euo pipefail
base=$(cd "$(dirname "$0")/.." && pwd)
lingua=${1:-it}
seme=${2:-42}
modalita=${3:-visita}
opzioni=()
case $modalita in
    visita) ;;
    azione) opzioni+=(--combat);;
    *) echo "Usa visita o azione" >&2; exit 2;;
esac
pkg=$(python3 "$base/mod/converti.py" "$seme" --lang "$lingua" "${opzioni[@]}")
map=${pkg##*/}; map=${map%%-*}
args=(--nowait --tedlevel "$map" --file "$pkg")
if [[ $lingua == it ]]; then args+=(--file "$base/mod/pk3/italiano.pk3"); fi
if (( $# >= 3 )); then shift 3; else set --; fi
export MEL_GRAFICA=avanzata MEL_BUILD=006
case ${1:-} in
  classica|avanzata|distanza|luce) MEL_GRAFICA=$1; shift;;
  ''|--*) ;;
  *) echo "Grafica attesa: classica o avanzata" >&2; exit 2;;
esac
args+=("$@")
exec "$base/strumenti/avvia-ecwolf.sh" "${args[@]}"
