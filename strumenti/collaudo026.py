from pathlib import Path
import os,subprocess,concurrent.futures,sys
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from quartieri025 import generate,route
folder=root/'.re/026'
def play(name):
    seed=43 if '43' in name else 42
    env=dict(os.environ,MEL_TRACE026='1',MEL_TRACE022='1',MEL_TEST010='prova026',ECWOLF_PROFILO='qa026-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    peace=name=='peace'
    if name=='save':env.update(MEL_QA026='1',MEL_SAVE026='1')
    elif name.startswith('probe'):env['MEL_QA026']='1'
    else:
        _,m,a,d,s=generate(seed,peace,'it')
        path=folder/(name+'.txt')
        path.write_text(''.join(f'{q%64} {q//64} {act}\n' for q,act in route(m,a,d,s,seed==43)))
        env['MEL_ROUTE']=str(path)
        if not peace:env['MEL_GATE026']=str(d['gold'])
        if name.startswith('mobile'):env['MEL_MOBILE026']='1'

    log=folder/(name+'.log')
    with log.open('w') as stream:
        result=subprocess.run(['timeout','-k','3','200','stdbuf','-oL','strumenti/allerta026.sh','it',str(seed),'visita' if peace else 'azione','avanzata','avanzata','wasd','--res','480','300'],stdout=stream,stderr=subprocess.STDOUT,env=env)
    text=log.read_text()
    print(name,result.returncode,text.splitlines()[-1],flush=True)
    if name=='stress42' and result.returncode==8:
        assert 'DEFEAT step=' in text and 'pressure=0' in text
        return
    assert result.returncode==0
    if name=='save':assert 'SAVE026_OK' in text
    elif peace:assert 'W26 ' not in text and 'STANZE_OK' in text
    elif name.startswith('probe'):assert all(k in text for k in ['PROBE_OK',' patrol ','pressure=0','pressure=2'])
    else:assert all(k in text for k in [' boiler ',' pump ','STANZE_OK','linked=0','linked=1',' reinforce ',' respond '])
with concurrent.futures.ThreadPoolExecutor(3) as pool:list(pool.map(play,sys.argv[1:] or ['route43','mobile42','probe42','peace','save','stress42']))
