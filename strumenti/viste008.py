"""Verifica il selettore direzionale su copie usa e getta con posa A."""
from pathlib import Path
import struct,os,zipfile,subprocess,concurrent.futures,re
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
work=root/'.re/008'
inc=root/'.re/sysroot/usr/include'
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),'strumenti/cattura.c','-ldl','-o',work/'screen.so'],check=True)
def capture(rot):
    pkg=work/f'view{rot}.pk3'
    with zipfile.ZipFile('mod/pk3/PUMP008A-it.pk3') as src,zipfile.ZipFile(pkg,'w') as dst:
        for name in src.namelist():
            if name=='animdefs.txt':continue
            data=src.read(name)
            if name.endswith('.wad'):
                data=bytearray(data)
                for x,y,base in [(54,11,600),(53,12,610)]:
                    struct.pack_into('<H',data,8238+2*(x+64*y),base+(2-rot)%8)
            if name.startswith('xlat/'):
                data=data.replace(b'Unit, 4,',b'Unit, 8,')
            if name=='decorate.txt':
                data=re.sub(rb'(PMPX|DRLX) ABCDEFGH.*? Loop',rb'\1 A -1\n Stop',data,flags=re.S)
            dst.writestr(name,data)
    path=pkg.with_suffix('.bmp')
    path.unlink(missing_ok=True)
    env=dict(os.environ,ECWOLF_PROFILO=f'qa008-dir{rot}',MEL_BUILD='006',MEL_GRAFICA='avanzata',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(path))
    with pkg.with_suffix('.log').open('w') as log:
        subprocess.run(['timeout','-k','2','25','env','LD_PRELOAD='+str(work/'screen.so'),'strumenti/avvia-ecwolf.sh','--nowait','--tedlevel','PUMP008A','--file',pkg,'--res','640','400'],env=env,stdout=log,stderr=subprocess.STDOUT,check=True)
    return Image.open(path).convert('RGB')
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    views=list(pool.map(capture,range(8)))
for rect in [(239,75,386,228),(397,100,508,228)]:
    assert len({v.crop(rect).tobytes() for v in views})==8
print('Otto viste distinte a posa fissa per entrambi i soggetti')
