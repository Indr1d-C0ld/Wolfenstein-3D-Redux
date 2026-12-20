"""Test-only binary. Feed a strafe command after round one, without teleportation."""
import os,subprocess,shlex,sys,struct
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from turno010 import level,pack
build=root/'.re/build010'
work=root/'.re/010'
work.mkdir(exist_ok=True)
src=root/'.re/ecwolf010/src/wl_play.cpp'
control="""
{
    static int start=-1;
    int tick=gamestate.TimeCount;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        if(it->temp1==-1 && start<0) start=tick;
    }
    if(start>=0){
        AActor *p=players[0].mo;
        if(tick-start>=38 && p->x<33*TILEGLOBAL+TILEGLOBAL/3)
            control[0].controlstrafe=90;
        if(tick-start==76){
            printf("END010 tile=%d,%d hp=%d\\n",int(p->tilex),int(p->tiley),p->health);
            exit(0);
        }
    }
    if(tick>400)exit(6);
}
"""
source=work/'riparo.cpp'
pilot=root/'strumenti/autopilota006.inc'
cmds='#include "'+str(pilot)+'"'
actions='''if(getenv("MEL_ROUTE")){
''' + cmds + '''
    control[0].buttonstate[bt_attack]=(gamestate.TimeCount%14)<5;
}else''' + control
code='#include "gamemap.h"\n'+src.read_text().replace('CheckSpawnPlayer();','CheckSpawnPlayer();'+actions)
code=code.replace('AActor::FinishSpawningActors();','''AActor::FinishSpawningActors();
if(playstate==ex_completed && players[0].mo->health>0){
    printf("EXIT_OK tic=%u hp=%d score=%d\\n",unsigned(gamestate.TimeCount),int(players[0].mo->health),int(players[0].score));
    exit(0);
}''')
source.write_text(code)
commands=subprocess.check_output(['ninja','-t','commands','ecwolf'],cwd=build,text=True).splitlines()
compile_cmd=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
obj=compile_cmd[compile_cmd.index('-o')+1]
compile_cmd=compile_cmd[:compile_cmd.index('-MD')]+['-I'+str(src.parent),'-c',str(source),'-o',str(work/'riparo.o')]
subprocess.run(compile_cmd,cwd=build,check=True)
link=shlex.split(next(c for c in commands if ' -o ecwolf ' in c).split(' && ')[1])
link[link.index(obj)]=str(work/'riparo.o')
link[link.index('-o')+1]='riparo010'
subprocess.run(link,cwd=build,check=True)
tag,f=level('it',True,'heavy')
key='maps/'+tag+'.wad'
for hidden in [False,True]:
    wad=bytearray(f[key])
    if hidden:struct.pack_into('<H',wad,46+2*(33+34*64),53)
    f[key]=wad
    pkg=work/'strafe.pk3'
    pack(pkg,f)
    env=dict(os.environ,MEL_BUILD='010',MEL_TEST010='riparo',MEL_TRACE010='1',MEL_GRAFICA='avanzata',ECWOLF_PROFILO='qa010-riparo',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    s=subprocess.check_output(['timeout','-k','2','22',root/'strumenti/avvia-ecwolf.sh','--nowait','--tedlevel',tag,'--file',pkg],env=env,text=True)
    (work/('riparo.log' if hidden else 'aperto.log')).write_text(s)
    print(s[s.index('T010 '):],flush=True)
    assert 'END010 tile=33,35' in s
    assert s.count(' shot ')==(1 if hidden else 3)
    assert s.count(' blocked ')==(2 if hidden else 0)

route=work/'percorso.txt'
route.write_text(''.join(f'32 {y} {54 if y==23 else 0}\n' for y in range(34,22,-1)))
env.update(MEL_ROUTE=str(route),ECWOLF_PROFILO='qa010-uscita')
with (work/'uscita.log').open('w') as stream:
    subprocess.run(['timeout','-k','2','25',root/'strumenti/turno010.sh','it','cortile','avanzata'],env=env,stdout=stream,stderr=subprocess.STDOUT,check=True)
log=(work/'uscita.log').read_text()
assert 'EXIT_OK' in log
print(log.splitlines()[-1])
