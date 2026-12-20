from pathlib import Path
import sys,os,subprocess,concurrent.futures
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
work=root/'.re/024'
inc=root/'.re/sysroot/usr/include'
capture=work/'pose.c'
c=(root/'strumenti/ciclo.c').read_text()
c=c.replace('static unsigned frames;','static char previous[32];').replace('static Uint32 when=4200;','char *pose=getenv("POSE024");').replace('frames<12 && SDL_GetTicks()>=when','pose && strcmp(pose,previous)').replace('"%s-%02u.bmp",getenv("SHOT"),frames++','"%s-%s.bmp",getenv("SHOT"),pose')
capture.write_text(c[:c.index('        when=')]+'        snprintf(previous,sizeof previous,"%s",pose);\n    }\n    present(r);\n}\n')
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),capture,'-ldl','-o',work/'pose.so'],check=True)
def test(mode):
    prefix=work/mode
    env=dict(os.environ,MEL_TRACE016='1',MEL_TEST010='prova024',MEL_TRACE024='1',ECWOLF_PROFILO='pose024-'+mode,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(prefix))
    log=work/(mode+'.log')
    for f in work.glob(mode+'-*.bmp'):f.unlink()
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','3','105','env','LD_PRELOAD='+str(work/'pose.so'),'stdbuf','-oL','strumenti/stanze024.sh','it' if mode=='avanzata' else 'en','stanze',mode,mode,'--res','960','600'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'MISSING016' not in s and 'Invalid frame' not in s and 'STANZE_OK score=1000' in s
    for name in 'COLD HOT DRY FULL AMMO BARE STEAM BENCH IVY'.split():assert 'RESTORE '+name+'24 ' in s,name
    for name in 'dry cold hot water ammo bare'.split():
        im=Image.open(work/(mode+'-'+name+'.bmp'))
        if mode=='avanzata':im.save(root/('analisi/024-'+name+'.png'))
    print(mode,'OK')
with concurrent.futures.ThreadPoolExecutor(2) as pool:list(pool.map(test,['avanzata','classica']))
