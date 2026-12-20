from prova015 import *
commands=subprocess.check_output(['ninja','-t','commands','ecwolf'],cwd=build,text=True).splitlines()
link=shlex.split(next(c for c in commands if ' -o ecwolf ' in c).split(' && ')[1])
src=root/'.re/ecwolf010/src/wl_play.cpp'
copy=work/src.name
code='#include "gamemap.h"\n#include "thingdef/thingdef.h"\n#include "wl_state.h"\n'+src.read_text().replace('CheckSpawnPlayer();','CheckSpawnPlayer();\n#include "'+str(root/'strumenti/vittoria015.inc')+'"')
copy.write_text(code.replace('AActor::FinishSpawningActors();','AActor::FinishSpawningActors();\n if(playstate==ex_victorious){puts("VITTORIA_OK");exit(0);}'))
c=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
obj=c[c.index('-o')+1]
new=str(work/'wl_play.o')
subprocess.run(c[:c.index('-MD')]+['-I'+str(src.parent),'-c',str(copy),'-o',new],cwd=build,check=True)
link[link.index(obj)]=new
link[link.index('-o')+1]='vittoria015'
subprocess.run(link,cwd=build,check=True)
def run(i):
    name=f'MAP{i}9'
    env=dict(os.environ,MEL_TEST010='vittoria015',ECWOLF_PROFILO='qa015-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    log=work/(name+'.log')
    with log.open('w') as stream:
        r=subprocess.run(['timeout','-k','3','50','stdbuf','-oL','strumenti/bestiario015.sh','it','campagna','avanzata','--tedlevel',name,'--res','640','400'],stdout=stream,stderr=subprocess.STDOUT,env=env)
    events=[s for s in log.read_text().splitlines() if s.startswith(('QA_DEATH','VITTORIA_OK'))]
    print(name,r.returncode,events,flush=True)
    return r.returncode==0 and len(events)==(3 if i==2 else 2) and events[-1]=='VITTORIA_OK'
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    assert all(list(pool.map(run,[int(x) for x in sys.argv[1:]] or [1,2,3,5])))
