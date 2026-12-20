"""Confronti a posa fissa. Congela solo le texture animate delle copie di test."""
from pathlib import Path
import struct,os,subprocess,concurrent.futures,zipfile
from PIL import Image,ImageChops
root=Path(__file__).resolve().parents[1]
os.chdir(root)
dest=root/'.re/006'
dest.mkdir(exist_ok=True)
inc=root/'.re/sysroot/usr/include'
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),'strumenti/cattura.c','-ldl','-o',dest/'screen.so'],check=True)
pkg=Path(subprocess.check_output(['python3','mod/converti.py','42'],text=True).strip())
tag=pkg.stem.split('-')[0]
for view in ['inizio','casse']:
    with zipfile.ZipFile(pkg) as src,zipfile.ZipFile(dest/(view+'.pk3'),'w') as dst:
        for name in src.namelist():
            if name=='animdefs.txt':continue
            data=bytearray(src.read(name))
            if view=='casse' and name.endswith('.wad'):
                offset=46+8192
                actors=list(struct.unpack_from('<4096H',data,offset))
                actors[actors.index(21)]=0
                spot=64*22+53
                assert not actors[spot] and struct.unpack_from('<H',data,46+spot*2)[0] in range(108,112)
                actors[spot]=19
                struct.pack_into('<4096H',data,offset,*actors)
            dst.writestr(name,data)
def capture(job):
    view,mode=job
    path=dest/(view+'-'+mode)
    env=dict(os.environ,ECWOLF_PROFILO=path.name,MEL_BUILD='006',MEL_GRAFICA=mode,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(path.with_suffix('.bmp')))
    args=['timeout','-k','2','22','env','LD_PRELOAD='+str(dest/'screen.so'),'strumenti/avvia-ecwolf.sh','--nowait','--tedlevel',tag,'--file',dest/(view+'.pk3'),'--file',root/'mod/pk3/italiano.pk3','--res','640','400']
    with path.with_suffix('.log').open('w') as log:subprocess.run(args,env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    assert 'Officina renderer: '+mode in path.with_suffix('.log').read_text()
modes=['classica','distanza','luce','avanzata']
views=['inizio','casse']
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    list(pool.map(capture,[(view,mode) for view in views for mode in modes]))
palette=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in palette)]*3))
def diff(a,b,box):
    return sum(n for n,v in ImageChops.difference(a,b).crop(box).getcolors(300000) if v!=(0,0,0))
for view in views:
    imgs=[]
    for mode in modes:
        im=Image.open(dest/f'{view}-{mode}.bmp').convert('RGB')
        assert im.size==(640,400) and all(c in colors for _,c in im.getcolors(300000))
        imgs.append(im)
    for i,j in [(0,1),(1,2),(2,3),(0,3)]:
        a,b=imgs[i],imgs[j]
        hud=diff(a,b,(0,320,262,400))+diff(a,b,(332,320,640,400))
        scene=diff(a,b,(0,0,640,320))
        print(view,modes[i],modes[j],scene,'pixel diversi, HUD senza volto',hud,flush=True)
        assert not hud and (scene>0 or (i==2 and view=='inizio'))
print('8 catture 640x400 in palette')
