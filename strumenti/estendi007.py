"""Riutilizza il pilota 006 in profili separati."""
from pathlib import Path
import subprocess,concurrent.futures,sys,os,json
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from converti import geometry,pos
base=root/'.re/007'
base.mkdir(exist_ok=True)
for seed in (0,3,6):
    folder=base/str(seed)
    subprocess.run(['node',root/'005-generatore/genera.mjs','--seed',str(seed),'--out',folder],check=True)
    path=folder/'mappa.json'
    m=json.loads(path.read_text())
    steps=json.loads(subprocess.check_output(['node',root/'005-generatore/valida.mjs',path]))['path']
    a,_,_=geometry(m,True)
    with (folder/'diretta.txt').open('w') as f:
        for pt in steps[1:]:
            t=a[pos(pt)]
            print(pt['x'],pt['y'],t if t in (54,90,91,92,93,94,95) else 0,file=f)
def play(case):
    seed,style=case
    folder=base/str(seed)
    env=dict(os.environ,MEL_ROUTE=str(folder/'diretta.txt'),ECWOLF_PROFILO=f'qa007-{seed}-{style}',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    log=folder/(style+'.log')
    with log.open('w') as f:
        q=subprocess.run(['timeout','-k','3','160','stdbuf','-oL',root/'strumenti/officina.sh','it',folder/'mappa.json','visita',style,'--res','640','400'],stdout=f,stderr=subprocess.STDOUT,env=env)
    res=log.read_text()
    print(seed,style,res.splitlines()[-1],flush=True)
    return q.returncode==0 and 'EXIT_OK' in res and 'score=0' in res and 'BLOCCO' not in res
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results=list(pool.map(play,[(s,g) for s in (0,3,6) for g in ('classica','avanzata')]))
sys.exit(0 if all(results) else 1)
