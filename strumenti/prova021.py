from pathlib import Path
import sys,os,subprocess,concurrent.futures
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
work=root/'.re/021'
inc=root/'.re/sysroot/usr/include'
capture=work/'ciclo.c'
capture.write_text((root/'strumenti/ciclo.c').read_text().replace('4200','2000').replace('83;','120;').replace('frames<12','frames<(getenv("MEL_QASAVE")?84:54)').replace('frames==12','frames==(getenv("MEL_QASAVE")?84:54)'))
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),capture,'-ldl','-o',work/'ciclo.so'],check=True)
def test(k):
    prefix='test'+str(k)
    env=dict(os.environ,MEL_TRACE021="1",MEL_TRACE020='1',ECWOLF_PROFILO='qa021-'+prefix,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/prefix))
    if k<4 or k==6:env.update(MEL_TEST010='prova021',ARM_TEST=str(k if k!=6 else 2))
    if k==2:env.update(MEL_QASAVE='1')
    for f in work.glob(prefix+'-??.bmp'):f.unlink()
    log=work/(prefix+'.log')
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','42','env','LD_PRELOAD='+str(work/'ciclo.so'),'stdbuf','-oL','strumenti/armi021.sh','en' if k%2 else 'it','0' if k!=5 else 'campagna','classica' if k%2 else 'avanzata','classica' if k in (4,6) else 'avanzata',*(['--tedlevel','MAP01'] if k==5 else []),'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'MISSING020' not in s and 'MISSING016' not in s and 'Invalid frame' not in s
    assert len(list(work.glob(prefix+'-??.bmp')))==(84 if k==2 else 54)

    ammo=[int(r.split()[2]) for r in s.splitlines() if r.startswith('CHECK021')]
    print(k,ammo,s.count('B21 shot'),s.count('LIGHT021'),s.count('CASE021'),flush=True)
    if k==2:assert 'SAVE021 ok' in s
    if k in (1,2,3):
        assert len(ammo)==4 and ammo[0]==ammo[1]==ammo[2]>ammo[3]
        for tag in ['B21 shot','B21 start','B21 end','LIGHT021','CASE021','moving=1']:assert tag in s,(k,tag)
    elif k==6:
        assert len(ammo)==4 and ammo[0]>ammo[1] and 'B21 shot' not in s
    elif k==0:assert len(set(ammo))==1 and 'B21 shot' not in s
with concurrent.futures.ThreadPoolExecutor(4) as pool:list(pool.map(test,[1,2,3,6,0,4,5]))
