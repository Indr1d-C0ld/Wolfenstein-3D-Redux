from pathlib import Path
import sys,os,subprocess,concurrent.futures
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
work=root/'.re/023'
inc=root/'.re/sysroot/usr/include'
capture=work/'ciclo.c'
capture.write_text((root/'strumenti/ciclo.c').read_text().replace('4200','3700').replace('83;','150;'))
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),capture,'-ldl','-o',work/'ciclo.so'],check=True)
def test(k):
    prefix='real'+str(k)
    env=dict(os.environ,MEL_TRACE016='1',MEL_TRACE022='1',MEL_TRACE020='1',ECWOLF_PROFILO='qa023-'+prefix,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/prefix))
    for f in work.glob(prefix+'-??.bmp'):f.unlink()
    log=work/(prefix+'.log')
    scene=['refettorio','refettorio','yard','campagna','0','mission'][k]
    battle='classica' if k==1 else 'avanzata'
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','42','env','LD_PRELOAD='+str(work/'ciclo.so'),'stdbuf','-oL','strumenti/ambiente023.sh','en' if k%2 else 'it',scene,'classica' if k==1 else 'avanzata',battle,*(['--tedlevel','MAP01'] if k==3 else []),'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'MISSING020' not in s and 'MISSING016' not in s and 'Invalid frame' not in s
    assert len(list(work.glob(prefix+'-??.bmp')))==12
    assert 'pixel022.pk3' in s and 'ARM020' in s
    if k==2:assert 'T22 ' in s
    if k==1:assert 'T22 ' not in s
    print(scene,battle,s.count('T22 '),flush=True)
with concurrent.futures.ThreadPoolExecutor(3) as pool:list(pool.map(test,range(6)))
Image.open(work/'real0-08.bmp').save(root/'analisi/023-refettorio.png')
