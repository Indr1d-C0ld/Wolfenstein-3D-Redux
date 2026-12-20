from pathlib import Path
import sys,os,concurrent.futures
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from quartieri025 import *
os.chdir(ROOT)
work=ROOT/'.re/025'
def play(case):
    seed,lang,gfx,bonus=case
    _,m,a,d,s=generate(seed,True,lang)
    steps=route(m,a,d,s,bonus)
    f=work/f'{seed}.txt'
    f.write_text(''.join(f'{q%64} {q//64} {act}\n' for q,act in steps))
    env=dict(os.environ,MEL_TRACE024='1',MEL_TEST010='prova025',MEL_ROUTE=str(f),ECWOLF_PROFILO=f'qa025-{seed}',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    log=work/f'{seed}.log'
    with log.open('w') as stream:
        res=subprocess.run(['timeout','-k','3','210','stdbuf','-oL','strumenti/quartieri025.sh',lang,str(seed),'visita',gfx,gfx,'wasd','--res','640','400'],stdout=stream,stderr=subprocess.STDOUT,env=env)
    text=log.read_text()
    print(seed,len(steps),text.splitlines()[-1],flush=True)
    assert res.returncode==0 and 'STANZE_OK score='+str(1000 if bonus else 0) in text and all('USE024 '+n+'24 1' in text for n in ('Kiln','Supply','Pump'))
with concurrent.futures.ThreadPoolExecutor(2) as pool:list(pool.map(play,[(42,'it','avanzata',False),(43,'en','classica',True)]))
