import os,subprocess,sys,concurrent.futures,collections
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from tattica022 import *
def test(case):
    tag,g=arena(kind=case)
    path=work/(case+'.pk3');pack(path,g)
    env=dict(os.environ,MEL_BUILD='010',MEL_TEST010='prova022',MEL_ADV021='1',MEL_TRACE022='1',MEL_END022='1350' if case!='wall' else '300',ECWOLF_PROFILO='qa022-'+case,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    if case=='guard':env['MEL_QASAVE22']='1'
    log=work/(case+'.log')
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','95','stdbuf','-oL',root/'strumenti/avvia-ecwolf.sh','--nowait','--tedlevel',tag,'--file',dest/'gesti019.pk3','--file',dest/'pixel022.pk3','--file',path,'--res','640','400'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'END022' in s
    if case=='guard':assert 'SAVE022 ok' in s
    print(case,collections.Counter(r.split()[4] for r in s.splitlines() if r.startswith('T22 ')),flush=True)
cases=sys.argv[1:] or ['yard','guard','heavy','officer','mutant','cover','ally','wall']
with concurrent.futures.ThreadPoolExecutor(5) as pool:list(pool.map(test,cases))
