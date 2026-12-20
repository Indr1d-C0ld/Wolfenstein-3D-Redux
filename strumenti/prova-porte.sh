#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
inc=$PWD/.re/sysroot/usr/include
cc -shared -fPIC -I"$inc" -I"$inc/SDL2" -I"$inc/x86_64-linux-gnu" strumenti/percorso.c -ldl -o .re/tunnel.so
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
python3 mod/converti.py 42
for n in 0 1 2;do
  python3 strumenti/percorso.py "$n"
  rm -f ".re/prova$n"-??.bmp
  ECWOLF_PROFILO=tunnel$n SHOT=$PWD/.re/prova$n timeout -k 2 21 env LD_PRELOAD="$PWD/.re/tunnel.so" strumenti/avvia-ecwolf.sh --nowait --tedlevel F38E9BF4 --file "$PWD/.re/test-tunnel$n.pk3" --file "$PWD/mod/pk3/italiano.pk3" --res 640 400 >.re/tunnel$n.log 2>&1 &
  jobs_pid[$n]=$!
done
for pid in "${jobs_pid[@]}"; do wait "$pid"; done
