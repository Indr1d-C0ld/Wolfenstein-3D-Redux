#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/{deb,sysroot}
cd .re
rev=8fbaf4e47c2e0314840bed557287bd505c80d7ce
if [[ ! -d ecwolf/.git || ! -e sysroot/usr/include/SDL2/SDL.h ]]; then
  bash ../strumenti/compila-ecwolf.sh
fi
if [[ ! -d ecwolf010 ]]; then
  git clone --local ecwolf ecwolf010
  git -C ecwolf010 checkout --detach "$rev"
fi
[[ $(git -C ecwolf010 rev-parse HEAD) == "$rev" ]] || { echo "Revisione ECWolf differente"; exit 1; }
for n in 006 009 010; do
patch=$PWD/../mod/renderer/$n.patch
if ! git -C ecwolf010 apply --reverse --check "$patch" 2>/dev/null; then
  git -C ecwolf010 apply --check "$patch"
  git -C ecwolf010 apply "$patch"
fi
done
for file in forge_light.h forge_light.inc squadra010.inc; do
  cmp -s "../mod/renderer/$file" "ecwolf010/src/$file" || cp "../mod/renderer/$file" "ecwolf010/src/$file"
done
a=x86_64-linux-gnu
inc=$PWD/sysroot/usr/include
lib=$PWD/sysroot/usr/lib/$a
cmake -S ecwolf010 -B build010 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/local" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
 -DCMAKE_C_FLAGS="-I$inc/$a -I$inc" -DCMAKE_CXX_FLAGS="-I$inc/$a -I$inc" \
 -DSDL2_INCLUDE_DIRS="$inc/SDL2" -DSDL2_LIBRARIES=/lib/$a/libSDL2-2.0.so.0 \
 -DSDL2_mixer_INCLUDE_DIRS="$inc/SDL2" -DSDL2_mixer_LIBRARIES=/lib/$a/libSDL2_mixer-2.0.so.0 \
 -DSDL2_net_INCLUDE_DIRS="$inc/SDL2" -DSDL2_net_LIBRARIES="$lib/libSDL2_net-2.0.so.0"
cmake --build build010 -j 10
cmake --build build010 -j 10 # Ninja rilegge gitinfo.h generato nel primo passaggio
