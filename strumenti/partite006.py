from pathlib import Path
import json,os,subprocess,sys,concurrent.futures
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from converti import geometry,pos
base=root/'.re/006'
base.mkdir(exist_ok=True)
def play(case):
    seed,style,buy=case
    name=f'{seed}-{style}-'+('premio' if buy else 'diretta')
    path=root/f'005-generatore/esempi/{seed}/mappa.json'
    m=json.loads(path.read_text())
    proof=json.loads(subprocess.check_output(['node',root/'005-generatore/valida.mjs',path]))
    steps=proof['path']
    if buy:
        via=proof['excursion'];i=steps.index(m['key'])
        steps[i+1:i+1]=via[1:]+via[-2::-1]
    a,b,_=geometry(m,True)
    route=base/(name+'.txt')
    with route.open('w') as f:
        for pt in steps[1:]:
            t=a[pos(pt)]
            print(pt['x'],pt['y'],t if t in (54,90,91,92,93,94,95) else 0,file=f)
    env=dict(os.environ,MEL_ROUTE=str(route),ECWOLF_PROFILO='auto'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    log=base/(name+'.log')
    with log.open('w') as f:
        q=subprocess.run(['timeout','-k','3','160','stdbuf','-oL',root/'strumenti/officina.sh','it',str(seed),'visita',style,'--res','640','400'],stdout=f,stderr=subprocess.STDOUT,env=env)
    res=log.read_text()
    print(name,len(steps)-1,res.splitlines()[-1],flush=True)
    return q.returncode==0 and ('EXIT_OK' in res) and ('score=1000' if buy else 'score=0') in res
cases=[(42,'classica',False),(42,'avanzata',False),(43,'avanzata',True),(43,'classica',True)]
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results=list(pool.map(play,cases))
sys.exit(0 if all(results) else 1)
