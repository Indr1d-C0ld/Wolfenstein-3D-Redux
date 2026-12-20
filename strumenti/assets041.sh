#!/usr/bin/env bash
# Build the Officina 041 overlay from local game data. Run from a clean checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
base=pre_assets/Wolf3D/WOLF3D/WOLF3D
for file in AUDIOHED AUDIOT GAMEMAPS MAPHEAD VGADICT VGAGRAPH VGAHEAD VSWAP;do
  [[ -s "$base/$file.WL6" ]] || { echo "Missing $base/$file.WL6" >&2; exit 1; }
done
mkdir -p mod/pk3 .re/run/lab analisi .re/{008..041}
python3 - <<'PY'
from pathlib import Path
import hashlib
src=Path('.re/ecwolf010/wadsrc/static/wolfpal.lmp')
if not src.exists():raise SystemExit('Run strumenti/compila-010.sh first')
raw=bytes(v>>2 for v in src.read_bytes())
if hashlib.sha256(raw).hexdigest()!='9c6d75cf32e883cc936374b718b0d628e9cf449cecaa32c1415f2877aefe1670':raise SystemExit('Unexpected palette')
Path('.re/run/lab/gamepal.dac').write_bytes(raw)
PY
export OPENBLAS_NUM_THREADS=1 OMP_NUM_THREADS=1
for stage in crea restauro016 incisione017 ritratti018 gesti019 pixel022 ambiente023 stanze024 sirena026 icone028 moduli030 effetti031 quadri032 nebbia033 clima034 medaglie034 materiali035 materiali036 mani039 presa040 contatto041;do
  echo "Building $stage"
  python3 "mod/$stage.py"
done
