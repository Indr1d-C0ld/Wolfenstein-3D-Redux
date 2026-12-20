from pathlib import Path
import sys,os,subprocess,concurrent.futures
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from armi020 import *
inc=root/'.re/sysroot/usr/include'
capture=work/'ciclo.c'
capture.write_text((root/'strumenti/ciclo.c').read_text().replace('4200','2000').replace('83;','120;').replace('frames<12','frames<54').replace('frames==12','frames==54'))
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),capture,'-ldl','-o',work/'ciclo.so'],check=True)
def test(k):
    prefix='test'+str(k)
    env=dict(os.environ,MEL_TRACE020='1',ECWOLF_PROFILO='qa020-'+prefix,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/prefix))
    if k<4:env.update(MEL_TEST010='prova020',ARM_TEST=str(k))
    for f in work.glob(prefix+'-??.bmp'):f.unlink()
    log=work/(prefix+'.log')
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','42','env','LD_PRELOAD='+str(work/'ciclo.so'),'stdbuf','-oL','strumenti/armi020.sh','en' if k%2 else 'it','0' if k!=5 else 'campagna','classica' if k%2 else 'avanzata',*(['--tedlevel','MAP01'] if k==5 else []),'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'MISSING020' not in s and 'MISSING016' not in s and 'Invalid frame' not in s
    assert len(list(work.glob(prefix+'-??.bmp')))==54
    seen={r.split()[-1] for r in s.splitlines() if r.startswith('ARM020 ')}
    if k>=4:assert name(1,'A',0) in seen;return
    ammo={int(r.split()[1]):int(r.split()[2]) for r in s.splitlines() if r.startswith('CLIP020 ')}
    expect={name(k,f,j) for f in 'ABCDE' for j in range(1 if f=='A' else 6)}
    if k:expect.update(name(k,'R',j) for j in range(18))
    print(k,ammo,'missing',sorted(expect-seen),flush=True)
    assert ammo[70]==ammo[148] and (k==0 or ammo[245]<ammo[203]<ammo[148])
    assert not expect-seen
with concurrent.futures.ThreadPoolExecutor(2) as pool:list(pool.map(test,range(6)))
