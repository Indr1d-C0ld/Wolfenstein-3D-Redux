#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/{deb,sysroot}
cd .re
rev=8fbaf4e47c2e0314840bed557287bd505c80d7ce
if [[ ! -d ecwolf/.git || ! -e sysroot/usr/include/SDL2/SDL.h ]]; then
  bash ../strumenti/compila-ecwolf.sh
fi
if [[ ! -d ecwolf006 ]]; then
  git clone --local ecwolf ecwolf006
  git -C ecwolf006 checkout --detach "$rev"
fi
[[ $(git -C ecwolf006 rev-parse HEAD) == "$rev" ]] || { echo "Revisione ECWolf differente"; exit 1; }
patch=$PWD/../mod/renderer/006.patch
if ! git -C ecwolf006 apply --reverse --check "$patch" 2>/dev/null; then
  git -C ecwolf006 apply --check "$patch"
  git -C ecwolf006 apply "$patch"
fi
for file in forge_light.h forge_light.inc; do
  cmp -s "../mod/renderer/$file" "ecwolf006/src/$file" || cp "../mod/renderer/$file" "ecwolf006/src/$file"
done
a=x86_64-linux-gnu
inc=$PWD/sysroot/usr/include
lib=$PWD/sysroot/usr/lib/$a
cmake -S ecwolf006 -B build006 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/local" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
 -DCMAKE_C_FLAGS="-I$inc/$a -I$inc" -DCMAKE_CXX_FLAGS="-I$inc/$a -I$inc" \
 -DSDL2_INCLUDE_DIRS="$inc/SDL2" -DSDL2_LIBRARIES=/lib/$a/libSDL2-2.0.so.0 \
 -DSDL2_mixer_INCLUDE_DIRS="$inc/SDL2" -DSDL2_mixer_LIBRARIES=/lib/$a/libSDL2_mixer-2.0.so.0 \
 -DSDL2_net_INCLUDE_DIRS="$inc/SDL2" -DSDL2_net_LIBRARIES="$lib/libSDL2_net-2.0.so.0"
cmake --build build006 -j 10
cmake --build build006 -j 10 # Ninja rilegge gitinfo.h generato nel primo passaggio
