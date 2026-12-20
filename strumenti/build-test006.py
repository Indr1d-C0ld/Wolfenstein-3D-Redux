from pathlib import Path
import subprocess,shutil
r=Path(__file__).resolve().parents[1]
src=r/'.re/ecwolf006/src/wl_play.cpp'
build=r/'.re/build006'
old=src.read_bytes()
def compile_test():
    subprocess.run(['cmake','--build',build,'-j','4'],check=True)
try:
    code='#include "gamemap.h"\n'+old.decode().replace('CheckSpawnPlayer();','CheckSpawnPlayer();\n#include "'+str(r/'strumenti/autopilota006.inc')+'"')
    mark='AActor::FinishSpawningActors();'
    code=code.replace(mark,mark+'''
                if(playstate==ex_completed) {
                    printf("EXIT_OK tic=%u score=%d\\n",unsigned(gamestate.TimeCount),int(players[0].score));
                    exit(0);
                }''')
    src.write_bytes(code.encode())
    compile_test()
    shutil.copy2(build/'ecwolf',build/'test006')
finally:
    src.write_bytes(old)
    compile_test()
