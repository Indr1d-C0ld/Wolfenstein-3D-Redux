from pathlib import Path
import sys,os,subprocess,concurrent.futures
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from chiostro016 import *
from ritratti018 import work,bank,old
inc=root/'.re/sysroot/usr/include'
capture=work/'ciclo.c'
capture.write_text((root/'strumenti/ciclo.c').read_text().replace('4200','6400').replace('83;','114;'))
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),capture,'-ldl','-o',work/'ciclo.so'],check=True)
def test(j):
    name=f'prova{j}'
    env=dict(os.environ,MEL_TRACE016='1',ECWOLF_PROFILO='qa018-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/name))
    mode=str(j)
    args=[]
    if j>=5:
        mode='campagna'
        if j==5:args=['--tedlevel','MAP01']
        else:
            tag,g=room(0,live=[111,119,129,137,219,214][j-6])
            path=work/(name+'.pk3');pack(path,g)
            args=['--tedlevel',tag,'--file',path]
    for p in work.glob(name+'-??.bmp'):p.unlink()
    log=work/(name+'.log')
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','38','env','LD_PRELOAD='+str(work/'ciclo.so'),'stdbuf','-oL','strumenti/ritratti018.sh','en' if j%2 else 'it',mode,'classica' if j%2 else 'avanzata',*args,'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    text=log.read_text()
    assert 'MISSING016' not in text and 'Invalid frame' not in text
    shots=sorted(work.glob(name+'-??.bmp'))
    assert len(shots)==12
    seen=[s.split()[1] for s in text.splitlines() if s.startswith('RESTORE ')]
    if j<5:
        for k in groups[j]:assert any(a.startswith(cast[k]) for a in seen),(j,k,seen)
    assert seen
    if j>=6:assert any(a.startswith(["GARD","OFFI","SSWV","DOGY","MTNT","HANS"][j-6]) for a in seen)
    print(name,len(seen),len(set(p.read_bytes() for p in shots)),'fotogrammi distinti',flush=True)
with concurrent.futures.ThreadPoolExecutor(4) as pool:list(pool.map(test,range(12)))
