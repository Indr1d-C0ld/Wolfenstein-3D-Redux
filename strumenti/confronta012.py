"""Rebuild three translation units for a separate, paired ECWolf input test."""
from pathlib import Path
import os,json,sys,subprocess,shlex,concurrent.futures
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from converti import geometry,pos
work=root/'.re/012'
work.mkdir(exist_ok=True)
build=root/'.re/build010'
def compile_test():
    commands=subprocess.check_output(['ninja','-t','commands','ecwolf'],cwd=build,text=True).splitlines()
    link=shlex.split(next(c for c in commands if ' -o ecwolf ' in c).split(' && ')[1])
    for unit in ('wl_play','wl_main','r_sprites'):
        src=root/f'.re/ecwolf010/src/{unit}.cpp'
        code=src.read_text()
        if unit=='r_sprites':
            key='const double dyScale = (height/256.0)*FIXED2FLOAT(actor->scaleY);'
            code='#include <set>\n#include <string>\n'+code.replace(key, r'''static std::set<std::string> seen;
    const char *unit=actor->GetClass()->GetName().GetChars();
    if(!strncmp(unit, "Turno",5) && seen.insert(tex->Name.GetChars()).second)
        printf("DRAW %s %s\n",unit,tex->Name.GetChars());
    '''+key,1)
        elif unit=='wl_main':
            code=code.replace('rngseed = I_MakeRNGSeed();','rngseed = atoi(getenv("MEL_SEED"));')
        else:
            code='#include "gamemap.h"\n#include "thingdef/thingdef.h"\n#include "wl_state.h"\n'+code.replace('CheckSpawnPlayer();','CheckSpawnPlayer();\n#include "'+str(root/'strumenti/pilota012.inc')+'"')
            code=code.replace('AActor::FinishSpawningActors();','''AActor::FinishSpawningActors();
if(playstate==ex_completed && players[0].mo->health>0){
    AInventory *ammo=players[0].mo->FindInventory(ClassDef::FindClass("Clip"));
    printf("EXIT_OK tic=%u hp=%d ammo=%d kills=%d/%d score=%d\\n",unsigned(gamestate.TimeCount),int(players[0].mo->health),ammo?int(ammo->amount):0,gamestate.killcount,gamestate.killtotal,int(players[0].score));exit(0);
}''')
        copy=work/src.name;copy.write_text(code)
        c=shlex.split(next(c for c in commands if c.endswith(' -c '+str(src))))
        obj=c[c.index('-o')+1]
        new=str(work/(unit+'.o'))
        subprocess.run(c[:c.index('-MD')]+['-I'+str(src.parent),'-c',str(copy),'-o',new],cwd=build,check=True)
        link[link.index(obj)]=new
    link[link.index('-o')+1]='pilota012'
    subprocess.run(link,cwd=build,check=True)

def route(kind):
    path=root/'005-generatore/esempi/43/mappa.json'
    m=json.loads(path.read_text())
    proof=json.loads(subprocess.check_output(['node','005-generatore/valida.mjs',path]))
    steps=proof['path']
    if kind=='premio':
        via=proof['excursion'];i=steps.index(m['key'])
        steps[i+1:i+1]=via[1:]+via[-2::-1]
    a,_,_=geometry(m,False)
    with (work/(kind+'.txt')).open('w') as f:
        for pt in steps[1:]:
            t=a[pos(pt)]
            print(pt['x'],pt['y'],t if t in (54,90,91,92,93,94,95) else 0,file=f)
def play(case):
    version,seed,style,kind=case
    name=f'{version}-{seed}-{style}'+('-premio' if kind=='premio' else '')
    env=dict(os.environ,MEL_BUILD='010',MEL_TEST010='pilota012',MEL_SEED=str(seed),MEL_TRACE010='1',MEL_ROUTE=str(work/(kind+'.txt')),ECWOLF_PROFILO='qa012-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    log=work/(name+'.log')
    with log.open('w') as f:
        q=subprocess.run(['timeout','-k','3','150','stdbuf','-oL','strumenti/'+{'010':'turno010.sh','011':'uniformi011.sh','012':'originali012.sh','013':'remaster013.sh'}[version],'it','azione',style,'--res','640','400'],stdout=f,stderr=subprocess.STDOUT,env=env)
    s=log.read_text()
    print(name,q.returncode,s.splitlines()[-1],flush=True)
    return q.returncode==0 and 'EXIT_OK' in s
if __name__=='__main__':
    compile_test();route('diretta');route('premio')
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        results=list(pool.map(play,[(v,seed,g,k) for seed,g,k in [(43,'avanzata','diretta'),(73,'avanzata','diretta'),(43,'classica','diretta'),(43,'avanzata','premio')] for v in ('010','011','012')]))
    sys.exit(0 if all(results) else 1)
