#!/usr/bin/env bash
# Prepara i pacchetti da distribuire, da un'esportazione pulita di git: ciò che sta solo sul disco non può entrarci.
#   strumenti/pacchetti/prepara.sh deb|linux|windows [revisione]      la revisione, se manca, è HEAD
# Scrive in engine/build/pacchetti. Per Windows servono LLVM_MINGW e SDL3_MINGW: vedi mingw.cmake.
set -euo pipefail
che="${1:-}"; rev="${2:-HEAD}"
[[ "$che" == deb || "$che" == linux || "$che" == windows ]] || { sed -n 2,4p "$0"; exit 2; }
radice="$(cd "$(dirname "$0")/../.." && pwd)"
uscita="$radice/engine/build/pacchetti"; mkdir -p "$uscita"
lavoro="$(mktemp -d "$uscita/lavoro.XXXXXX")"
trap 'rm -rf -- "$lavoro"' EXIT
umask 022
git -C "$radice" archive --format=tar "$rev" LICENSE README.md engine data strumenti/pacchetti | tar -x -C "$lavoro"
[[ ! -e "$lavoro/data/locale" ]] || { echo "nell'esportazione ci sono risorse locali: mi fermo"; exit 1; }
data="$(git -C "$radice" log -1 --format=%ct "$rev")"; export SOURCE_DATE_EPOCH="$data"
v="$(sed -n 's/^project(.*VERSION \([0-9.]*\)).*/\1/p' "$lavoro/engine/CMakeLists.txt")"
p="$lavoro/strumenti/pacchetti"
sysroot="$radice/tools/deps/sysroot/usr"                    # SDL3 di Debian estratta qui, se non è installata
opzioni=(-S "$lavoro/engine" -B "$lavoro/costruito" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_SKIP_RPATH=ON "-DCMAKE_CXX_FLAGS=-ffile-prefix-map=$lavoro=.")

if [[ "$che" == deb ]]; then
  [[ ! -d "$sysroot" ]] || opzioni+=("-DCMAKE_PREFIX_PATH=$sysroot" "-DCMAKE_EXE_LINKER_FLAGS=-Wl,-rpath-link,$sysroot/lib/x86_64-linux-gnu")
  cmake "${opzioni[@]}" >/dev/null
  cmake --build "$lavoro/costruito" --target officina -- -j "${FILI:-8}"
  d="$lavoro/pacchetto"
  install -D -s -m 755 "$lavoro/costruito/officina" "$d/usr/games/officina"
  mkdir -p "$d/usr/share/officina" "$d/DEBIAN"; cp -r "$lavoro/data" "$d/usr/share/officina/data"
  install -D -m 644 "$p/officina.desktop" "$d/usr/share/applications/officina.desktop"
  for n in 16 24 32 48 64 128 256; do install -D -m 644 "$p/icone/officina-$n.png" "$d/usr/share/icons/hicolor/${n}x$n/apps/officina.png"; done
  doc="$d/usr/share/doc/officina"; mkdir -p "$doc"
  cat > "$doc/copyright" <<FINE
Format: https://www.debian.org/doc/packaging-manuals/copyright-format/1.0/
Upstream-Name: Officina
Source: https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux

Files: *
Copyright: 2026 Indr1d-C0ld
License: GPL-3.0-only
 On Debian systems the full text of the GNU General Public License
 version 3 is in /usr/share/common-licenses/GPL-3.
FINE
  printf 'officina (%s) unstable; urgency=low\n\n  * https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux/releases/tag/v%s\n\n -- Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>  %s\n' "$v" "$v" "$(date -u -R -d "@$data")" | gzip -9n > "$doc/changelog.gz"
  # le librerie: quelle installate le trova dpkg-shlibdeps, SDL3 può non esserlo
  mkdir -p "$lavoro/debian"; printf 'Source: officina\n\nPackage: officina\nArchitecture: amd64\n' > "$lavoro/debian/control"
  dipende="$(cd "$lavoro" && LD_LIBRARY_PATH="$sysroot/lib/x86_64-linux-gnu" dpkg-shlibdeps -O --ignore-missing-info "$d/usr/games/officina" 2>/dev/null | sed -n 's/^shlibs:Depends=//p')"
  [[ "$dipende" == *libc6* ]] || { echo "non trovo da quali librerie dipende: $dipende"; exit 1; }
  [[ "$dipende" == *libsdl3* ]] || dipende="$dipende, libsdl3-0 (>= 3.2.0)"
  cat > "$d/DEBIAN/control" <<FINE
Package: officina
Version: $v
Architecture: amd64
Maintainer: Indr1d-C0ld <102763446+Indr1d-C0ld@users.noreply.github.com>
Installed-Size: $(du -sk --apparent-size "$d/usr" | cut -f1)
Depends: $dipende
Section: games
Priority: optional
Homepage: https://github.com/Indr1d-C0ld/Wolfenstein-3D-Redux
Description: procedural first-person shooter in 256 colours
 One night, nine floors, three commanders. A single-player shooter in tribute
 to Wolfenstein 3D and to VGA games for DOS, with its own engine at 960x540 in
 256 colours, hand-modelled pixel art, levels grown from a seed, stealth, loot,
 160 achievements and a map editor. The original game is not needed.
 .
 The in-game text is Italian. Needs an x86-64-v2 processor (2009 or later).
FINE
  (cd "$d" && find usr -type f -print0 | sort -z | xargs -0 md5sum) > "$d/DEBIAN/md5sums"
  f="$uscita/officina_${v}_amd64.deb"
  dpkg-deb --root-owner-group -Zxz --build "$d" "$f"
elif [[ "$che" == linux ]]; then                            # si estrae e si avvia: con sé ha SDL3 e le librerie che altrove possono mancare
  sistema=/usr/lib/x86_64-linux-gnu; lib="$sistema"; doc=/usr/share/doc
  [[ ! -d "$sysroot" ]] || { lib="$sysroot/lib/x86_64-linux-gnu"; doc="$sysroot/share/doc"; opzioni+=("-DCMAKE_PREFIX_PATH=$sysroot"); }
  cmake "${opzioni[@]}" "-DCMAKE_EXE_LINKER_FLAGS=-static-libstdc++ -static-libgcc -Wl,--disable-new-dtags -Wl,-rpath,'\$ORIGIN/lib' -Wl,-rpath-link,$lib" >/dev/null
  cmake --build "$lavoro/costruito" --target officina -- -j "${FILI:-8}"
  nome="Officina-$v-linux-x86_64"; d="$lavoro/$nome"; mkdir -p "$d/lib" "$d/LICENZE"
  install -s -m 755 "$lavoro/costruito/officina" "$d/officina"; cp -r "$lavoro/data" "$d/data"
  install -m 644 "$lib/libSDL3.so.0" "$d/lib/"; install -m 644 "$doc/libsdl3-0/copyright" "$d/LICENZE/SDL3.txt"
  for x in libsndio.so.7:libsndio7.0 libbsd.so.0:libbsd0 libmd.so.0:libmd0 libdecor-0.so.0:libdecor-0-0 libXss.so.1:libxss1; do
    install -m 644 "$sistema/${x%%:*}" "$d/lib/"; install -m 644 "/usr/share/doc/${x##*:}/copyright" "$d/LICENZE/${x##*:}.txt"
  done
  install -m 644 "$lavoro/LICENSE" "$d/LICENZE/Officina-GPL-3.0.txt"; install -m 644 "$p/icone/officina-256.png" "$d/officina.png"
  sed "s/@V@/$v/g" "$p/LEGGIMI-linux.txt" > "$d/LEGGIMI.txt"
  altre="$(for x in "$d/officina" "$d"/lib/*; do objdump -p "$x" | awk '/NEEDED/{print $2}'; done | sort -u | while read -r x; do [[ -e "$d/lib/$x" ]] || echo "$x"; done |
    grep -vE '^ld-linux-x86-64\.so\.2$|^lib(c|m|asound|pulse|pipewire-0\.3|drm|gbm|xkbcommon|X11|Xext|Xcursor|Xi|Xfixes|Xrandr|wayland-(client|cursor|egl))\.so\.[0-9]+$' || true)"
  [[ -z "$altre" ]] || { echo "librerie che altrove possono mancare: $altre"; exit 1; }      # il resto c'è su ogni desktop
  readelf -d "$d/officina" | grep -qF '[$ORIGIN/lib]' || { echo "il programma non cerca le librerie in lib/"; exit 1; }
  f="$uscita/$nome.tar.gz"
  tar -C "$lavoro" --sort=name --owner=0 --group=0 --numeric-owner --mtime="@$data" -cf - "$nome" | gzip -9n > "$f"
else
  : "${LLVM_MINGW:?vedi mingw.cmake}" "${SDL3_MINGW:?vedi mingw.cmake}"
  cmake "${opzioni[@]}" "-DCMAKE_TOOLCHAIN_FILE=$p/mingw.cmake" >/dev/null
  cmake --build "$lavoro/costruito" --target officina -- -j "${FILI:-8}"
  nome="Officina-$v-windows-x64"; d="$lavoro/$nome"; mkdir -p "$d/LICENZE"
  "$LLVM_MINGW/bin/x86_64-w64-mingw32-strip" -o "$d/officina.exe" "$lavoro/costruito/officina.exe"
  cp "$SDL3_MINGW/bin/SDL3.dll" "$d/"; cp -r "$lavoro/data" "$d/data"
  cp "$lavoro/LICENSE" "$d/LICENZE/Officina-GPL-3.0.txt"
  cp "$SDL3_MINGW/../LICENSE.txt" "$d/LICENZE/SDL3.txt"
  cp "$LLVM_MINGW/LICENSE.TXT" "$d/LICENZE/LLVM-libcxx-libunwind.txt"
  cp "$LLVM_MINGW/x86_64-w64-mingw32/share/mingw32/COPYING.MinGW-w64-runtime.txt" "$d/LICENZE/mingw-w64-runtime.txt"
  { printf '\xef\xbb\xbf'; sed "s/@V@/$v/g; s/\$/\r/" "$p/LEGGIMI.txt"; } > "$d/LEGGIMI.txt"
  for x in "$d/officina.exe" "$d/SDL3.dll"; do              # fuori dal pacchetto, solo ciò che Windows ha già
    altre="$("$LLVM_MINGW/bin/llvm-objdump" -p "$x" | sed -n 's/.*DLL Name: //p' | grep -viE '^(api-ms-win-crt-.*|kernel32|user32|gdi32|shell32|ole32|oleaut32|advapi32|imm32|winmm|version|setupapi|msvcrt|SDL3)\.dll$' || true)"
    [[ -z "$altre" ]] || { echo "$(basename "$x") chiede altre librerie: $altre"; exit 1; }
  done
  f="$uscita/$nome.zip"
  python3 -I - "$lavoro" "$nome" "$f" "$data" <<'FINE'
import pathlib, sys, time, zipfile
base, nome, uscita, quando = pathlib.Path(sys.argv[1]), sys.argv[2], sys.argv[3], time.gmtime(int(sys.argv[4]))[:6]
with zipfile.ZipFile(uscita, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for f in sorted(p for p in (base / nome).rglob('*') if p.is_file()):
        i = zipfile.ZipInfo(f.relative_to(base).as_posix(), quando); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, f.read_bytes(), compresslevel=9)
FINE
fi
case "$che" in deb) eseguibile="$d/usr/games/officina" ;; linux) eseguibile="$d/officina" ;; *) eseguibile="$d/officina.exe" ;; esac
if grep -qaF -e "$radice" -e "$HOME" "$eseguibile"; then echo "attenzione: nell'eseguibile c'è un percorso di questo computer"; exit 1; fi
(cd "$uscita" && sha256sum "$(basename "$f")" | tee "$(basename "$f").sha256"); ls -la "$f"
