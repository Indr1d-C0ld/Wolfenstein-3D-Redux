"""QA in isolated profiles. No original WL6 resources leave the local machine."""
from pathlib import Path
import os,json,subprocess,concurrent.futures,zipfile,io,struct,re,sys
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from fonderia009 import angles,models,work,dest
inc=root/'.re/sysroot/usr/include'
for name in ['cattura','ciclo']:
    source=work/(name+'.c')
    source.write_text(Path('strumenti/'+name+'.c').read_text().replace('4200','6500').replace('4600','6500'))
    subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),source,'-ldl','-o',work/(name+'.so')],check=True)
palette=set(zip(*[iter(v*255//63 for v in Path('.re/run/lab/gamepal.dac').read_bytes())]*3))
bank=dest/'officina009.pk3'
def run(name,cmd,multi=False,damage=False):
    for p in work.glob(name+'*.bmp'):
        if p.stem==name or p.stem.startswith(name+'-'):p.unlink()
    shot=work/(name if multi else name+'.bmp')
    env=dict(os.environ,ECWOLF_PROFILO='qa009-'+name,MEL_BUILD='009',MEL_GRAFICA='avanzata',SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(shot))
    lib=work/('ciclo.so' if multi else 'cattura.so')
    log=work/(name+'.log')
    with log.open('w') as f:
        subprocess.run(['timeout','-k','2','25','env','LD_PRELOAD='+str(lib),*cmd,'--res','640','400'],stdout=f,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'missing rotations' not in s and 'Invalid frame' not in s and 'Officina renderer:' in s,name
    frames=[]
    for i in range(12 if multi else 1):
        im=Image.open(work/f'{name}-{i:02}.bmp' if multi else shot).convert('RGB')
        colors=im.getcolors(256)
        assert im.size==(640,400) and colors is not None,name
        if not damage:assert all(rgb in palette for _,rgb in colors),name
        frames.append(im)
    return frames

def rotation(i):
    # Three fixed poses. The 009 loader rounds WDC headings to the nearest degree.
    name=f'rot{i:02}'
    pkg=work/(name+'.pk3')
    with zipfile.ZipFile(dest/'EXHIB009-it.pk3') as src,zipfile.ZipFile(pkg,'w') as dst:
        for path in src.namelist():
            if path=='animdefs.txt':continue
            data=src.read(path)
            if path.endswith('.wad'):
                data=bytearray(data)
                for x,y,code in [(54,12,600),(53,11,620),(55,11,640)]:
                    struct.pack_into('<H',data,8238+2*(64*y+x),code+i)
            if path.startswith('xlat/'):
                data=data.replace(b'630, ScoutStand',b'640, ScoutStand').replace(b', 4, 0, 0}',b', 16, 0, 0}')
            if path=='decorate.txt':
                data=re.sub(rb'(P9MP|F9ND|V9DT) (?:Q |ABCDEFGH ).*?  Loop',rb'\1 A -1\n  Stop',data,flags=re.S)
                assert data.count(b'A -1\n  Stop')==3
            dst.writestr(path,data)
    return run(name,['strumenti/avvia-ecwolf.sh','--nowait','--tedlevel','EXHIB009','--file',bank,'--file',pkg])[0]

def scenario(case):
    lang,mode,style=case
    name='-'.join(case)
    frames=run(name,['strumenti/fonderia009.sh',*case],True)
    if mode=='visita':
        counts=[len({im.crop(rect).tobytes() for im in frames}) for rect in boxes]
        assert min(counts)>=3,counts
        print(name,counts,flush=True)
    else:print(name,'avvio',flush=True)

boxes=[(275,114,362,202),(457,101,556,239),(87,101,177,240)]
if __name__=='__main__':
    with zipfile.ZipFile(bank) as z:
        assert len(z.namelist())==832
        for code,count in models:
            for j in range(count):
                frames=set()
                for suffix in angles:
                    im=Image.open(io.BytesIO(z.read(f'sprites/{code}{chr(65+j)}{suffix}.png')))
                    assert im.size==(256,256) and im.mode=='RGBA'
                    assert all(c[3] in (0,255) and (not c[3] or c[:3] in palette) for _,c in im.getcolors(65536))
                    frames.add(im.tobytes())
                assert len(frames)==16
    print('832 PNG verificati',flush=True)
    with concurrent.futures.ThreadPoolExecutor(5) as pool:
        views=list(pool.map(rotation,range(16)))
        counts=[len({im.crop(rect).tobytes() for im in views}) for rect in boxes]
        print('Viste distinte',counts,flush=True)
        assert counts==[16,16,16]
        list(pool.map(scenario,[(l,m,g) for l,g in [('it','avanzata'),('en','classica')] for m in ['visita','azione']]))
