#!/bin/bash
set -euo pipefail
g=$(cd "$(dirname "$0")/.." && pwd)
r=$g/.re/run/${ECWOLF_PROFILO:-utente}
if [[ ${MEL_WASD:-0} == 1 ]];then
  r="$r-wasd025"
  mkdir -p "$r/config/ecwolf"
  if [[ ! -e $r/config/ecwolf/ecwolf.cfg ]];then cp -n "$g/strumenti/wasd025.cfg" "$r/config/ecwolf/ecwolf.cfg";fi
fi
export HOME=$r/home XDG_CONFIG_HOME=$r/config XDG_DATA_HOME=$r/data XDG_CACHE_HOME=$r/cache
export LD_LIBRARY_PATH="$g/.re/sysroot/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH:-/lib}"
mkdir -p "$HOME" "$XDG_CONFIG_HOME" "$XDG_DATA_HOME" "$XDG_CACHE_HOME" "$r/gioco"
cd "$r/gioco"
for f in "$g"/pre_assets/Wolf3D/WOLF3D/WOLF3D/*.WL6; do
  [[ -f "$f" ]] || exit 1
  if [[ ! -e ${f##*/} ]]; then cp "$f" .; fi
  cmp "$f" "${f##*/}"
done
build=build
if [[ ${MEL_BUILD:-} == 006 ]]; then build=build006; fi
if [[ ${MEL_BUILD:-} == 009 ]]; then build=build009; fi
if [[ ${MEL_BUILD:-} == 010 ]]; then build=build010; fi
binary=ecwolf
if [[ $build == build010 && ${MEL_RESTAURO:-} == 016 ]]; then binary=restauro016; fi
if [[ $build == build010 && ${MEL_RESTAURO:-} == 018 ]]; then binary=ritratti018; fi
if [[ $build == build010 && ${MEL_RESTAURO:-} == 019 ]]; then binary=gesti019; fi
if [[ $build == build010 && ${MEL_RESTAURO:-} == 020 ]]; then binary=armi020; fi
if [[ $binary == armi020 && ${MEL_ADV021:-} == 1 ]]; then binary=armi021; fi
if [[ $binary == armi021 && ${MEL_TEAM022:-} == 1 ]]; then binary=tattica022; fi
if [[ $build == build010 && ${MEL_AMBIENTE023:-} == 1 ]];then binary=ambiente023;fi
if [[ $build == build010 && ${MEL_STANZE024:-} == 1 ]];then binary=stanze024;fi
if [[ $build == build010 && ${MEL_025:-} == 1 ]];then binary=quartieri025;fi
if [[ $build == build010 && ${MEL_026:-} == 1 ]];then binary=allerta026;fi
if [[ $build == build010 && ${MEL_027:-} == 1 ]];then binary=spedizione027;fi
if [[ ${MEL_TEST010:-} == prova027 ]];then binary=prova027;fi
if [[ $build == build010 && ${MEL_028:-} == 1 ]];then binary=zaino028;fi
if [[ ${MEL_TEST010:-} == prova028 ]];then binary=prova028;fi
if [[ $build == build010 && ${MEL_029:-} == 1 ]];then binary=incursioni029;fi
if [[ ${MEL_TEST010:-} == prova029 ]];then binary=prova029;fi
if [[ $build == build010 && ${MEL_030:-} == 1 ]];then binary=impianto030;fi
if [[ ${MEL_TEST010:-} == prova030 ]];then binary=prova030;fi
if [[ $build == build010 && ${MEL_031:-} == 1 ]];then binary=abbandono031;fi
if [[ ${MEL_TEST010:-} == prova031 ]];then binary=prova031;fi
if [[ $build == build010 && ${MEL_032:-} == 1 ]];then binary=sabotaggio032;fi
if [[ ${MEL_TEST010:-} == prova032 ]];then binary=prova032;fi
if [[ $build == build010 && ${MEL_033:-} == 1 ]];then binary=blackout033;fi
if [[ ${MEL_TEST010:-} == prova033 ]];then binary=prova033;fi
if [[ $build == build010 && ${MEL_034:-} == 1 ]];then binary=propagazione034;fi
if [[ ${MEL_TEST010:-} == prova034 ]];then binary=prova034;fi
if [[ $build == build010 && ${MEL_035:-} == 1 ]];then binary=rottami035;fi
if [[ ${MEL_TEST010:-} == prova035 ]];then binary=prova035;fi
if [[ $build == build010 && ${MEL_036:-} == 1 ]];then binary=varchi036;fi
if [[ ${MEL_TEST010:-} == prova036 ]];then binary=prova036;fi
if [[ $build == build010 && ${MEL_037:-} == 1 ]];then binary=ombre037;fi
if [[ ${MEL_TEST010:-} == prova037 ]];then binary=prova037;fi
if [[ $build == build010 && ${MEL_038:-} == 1 ]];then binary=tracce038;fi
if [[ ${MEL_TEST010:-} == prova038 ]];then binary=prova038;fi
if [[ $build == build010 && ${MEL_039:-} == 1 ]];then binary=gesti039;fi
if [[ ${MEL_TEST010:-} == prova039 ]];then binary=prova039;fi
if [[ $build == build010 && ${MEL_040:-} == 1 ]];then binary=presa040;fi
if [[ $build == build010 && ${MEL_041:-} == 1 ]];then binary=contatto041;fi
if [[ ${MEL_TEST010:-} == prova040 ]];then binary=prova040;fi
if [[ ${MEL_TEST010:-} == prova041 ]];then binary=prova041;fi
if [[ ${MEL_TEST010:-} == prova026 ]];then binary=prova026;fi
if [[ ${MEL_TEST010:-} == prova025 ]];then binary=prova025;fi
if [[ ${MEL_TEST010:-} == prova024 ]];then binary=prova024;fi
if [[ ${MEL_TEST010:-} == prova023 ]];then binary=prova023;fi
if [[ ${MEL_TEST010:-} == prova022 && ${MEL_END022:-} =~ ^[0-9]+$ ]];then binary=prova022;fi
if [[ ${MEL_TEST010:-} == prova021 && ${ARM_TEST:-} =~ ^[0-3]$ ]]; then binary=prova021; fi
if [[ $build == build010 && ${MEL_TEST010:-} == prova020 && ${ARM_TEST:-} =~ ^[0-3]$ ]]; then binary=prova020; fi
if [[ $build == build010 && ${MEL_TEST010:-} == riparo ]]; then binary=riparo010; fi
if [[ $build == build010 && ${MEL_TEST010:-} == pilota012 ]]; then binary=pilota012; fi
if [[ $build == build010 && ${MEL_TEST010:-} == prova014 ]]; then binary=prova014; fi
if [[ $build == build010 && ${MEL_TEST010:-} == prova015 ]]; then binary=prova015; fi
if [[ $build == build010 && ${MEL_TEST010:-} == vittoria014 ]]; then binary=vittoria014; fi
if [[ $build == build010 && ${MEL_TEST010:-} == vittoria015 ]]; then binary=vittoria015; fi
if [[ $build == build006 && -n ${MEL_ROUTE:-} ]]; then binary=test006; fi
exec "$g/.re/$build/$binary" --data wl6 "$@"
