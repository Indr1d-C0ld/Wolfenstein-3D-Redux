#!/usr/bin/env bash
# Costruisce il nuovo motore di Officina. Usa SDL3 in tools/deps/sysroot se c'è, altrimenti quella di sistema.
set -euo pipefail
radice="$(cd "$(dirname "$0")/.." && pwd)"
sysroot="$radice/tools/deps/sysroot/usr"
opzioni=()
if [[ -d "$sysroot" ]]; then
  lib="$sysroot/lib/x86_64-linux-gnu"
  opzioni+=("-DCMAKE_PREFIX_PATH=$sysroot" "-DCMAKE_BUILD_RPATH=$lib" "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--disable-new-dtags")
fi
cmake -S "$radice/engine" -B "$radice/engine/build" -G Ninja "${opzioni[@]}" >/dev/null
cmake --build "$radice/engine/build"
