#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/{deb,sysroot}
cd .re
rev=8fbaf4e47c2e0314840bed557287bd505c80d7ce
if [[ ! -d ecwolf ]]; then
  git clone --no-checkout https://github.com/ECWolfEngine/ECWolf ecwolf
  git -C ecwolf checkout --detach "$rev"
fi
[[ $(git -C ecwolf rev-parse HEAD) == "$rev" ]] || { echo "Revisione ECWolf differente"; exit 1; }
while read -r hash path; do
  pkg="deb/$(basename "$path" | cut -d_ -f1).deb"
  [[ -f $pkg ]] || curl -fsSL "https://deb.debian.org/debian/$path" -o "$pkg"
  echo "$hash  $pkg" | sha256sum -c
  dpkg-deb -x "$pkg" sysroot
done < ../strumenti/dipendenze.sha256
a=x86_64-linux-gnu
inc=$PWD/sysroot/usr/include
lib=$PWD/sysroot/usr/lib/$a
cmake -S ecwolf -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PWD/local" -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
 -DCMAKE_C_FLAGS="-I$inc/$a -I$inc" -DCMAKE_CXX_FLAGS="-I$inc/$a -I$inc" \
 -DSDL2_INCLUDE_DIRS="$inc/SDL2" -DSDL2_LIBRARIES=/lib/$a/libSDL2-2.0.so.0 \
 -DSDL2_mixer_INCLUDE_DIRS="$inc/SDL2" -DSDL2_mixer_LIBRARIES=/lib/$a/libSDL2_mixer-2.0.so.0 \
 -DSDL2_net_INCLUDE_DIRS="$inc/SDL2" -DSDL2_net_LIBRARIES="$lib/libSDL2_net-2.0.so.0"
cmake --build build -j 10
cmake --build build -j 10 # Ninja rilegge gitinfo.h generato nel primo passaggio
