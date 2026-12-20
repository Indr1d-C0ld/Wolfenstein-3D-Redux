"""Verify the bank and collect in-engine evidence in separate profiles."""
from pathlib import Path
import concurrent.futures,io,os,struct,subprocess,sys,zipfile
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from remaster013 import bank,work,dest,angles,codes,poses,extra,level,pack
palette=set(zip(*[iter(v*255//63 for v in Path('.re/run/lab/gamepal.dac').read_bytes())]*3))
with zipfile.ZipFile(bank) as z:
    assert len(z.namelist())==1632
    for code,subset in [(c,poses) for c in codes]+[(c,poses[:8]) for c in extra]:
        for pose in subset:
            seen=set()
            for angle in angles:
                data=z.read(f'sprites/{code}{pose}{angle}.png')
                im=Image.open(io.BytesIO(data))
                assert im.mode=='RGBA' and im.size==(256,256)
                assert all(c[3] in (0,255) and (not c[3] or c[:3] in palette) for _,c in im.getcolors(65536))
                l,t,r,b=im.getbbox()
                assert l>0 and t>0 and r<256,(code,pose,angle,im.getbbox())
                seen.add(im.tobytes())
            assert len(seen)==16,(code,pose)
        print(code,len(subset),'x 16 PNG in palette',flush=True)
for old in ['YARD010A','TURN010A']:
    for lang in ['it','en']:
        new=old.replace('010','013')
        with zipfile.ZipFile(dest/f'{old}-{lang}.pk3') as src,zipfile.ZipFile(dest/f'{new}-{lang}.pk3') as dst:
            assert src.read('maps/'+old+'.wad').replace(old.encode(),new.encode())==dst.read('maps/'+new+'.wad')
            assert src.read('xlat/forge.txt')==dst.read('xlat/forge.txt')
print('Geometria, oggetti e posizioni della 010 invariati',flush=True)
inc=root/'.re/sysroot/usr/include'
for name in ['cattura','ciclo']:
    source=work/(name+'.c')
    source.write_text(Path('strumenti/'+name+'.c').read_text().replace('4200','6700').replace('4600','6700'))
    subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),source,'-ldl','-o',work/(name+'.so')],check=True)
boxes=[(152,118,219,224),(283,118,353,224),(414,118,483,224)]
def test(case):
    fixed=isinstance(case,int)
    name=f'rot{case:02}' if fixed else case
    scenario=name in ('guard','officer','heavy')
    if fixed or scenario:
        tag,files=level('it','mostra',view=case) if fixed else level('it','cortile',case)
        pkg=work/(name+'.pk3')
        pack(pkg,files)
        cmd=['strumenti/avvia-ecwolf.sh','--nowait','--tedlevel',tag,'--file',bank,'--file',pkg]
    else:cmd=['strumenti/remaster013.sh',*name.split('-')]
    for file in work.glob(name+'-??.bmp'):file.unlink()
    (work/(name+'.bmp')).unlink(missing_ok=True)
    env=dict(os.environ,MEL_BUILD='010',MEL_GRAFICA='avanzata',MEL_TRACE010='1',ECWOLF_PROFILO='qa013-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/(name+'.bmp' if fixed else name)))
    log=work/(name+'.log')
    lib=work/('cattura.so' if fixed else 'ciclo.so')
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','2','25','env','LD_PRELOAD='+str(lib),*cmd,'--res','640','400'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    text=log.read_text()
    assert 'Officina renderer:' in text and 'missing rotations' not in text and 'Invalid frame' not in text
    frames=[]
    for i in range(1 if fixed else 12):
        im=Image.open(work/(name+'.bmp' if fixed else f'{name}-{i:02}.bmp')).convert('RGB')
        colors=im.getcolors(256)
        assert colors and im.size==(640,400)
        if fixed or 'mostra' in name:assert all(c in palette for _,c in colors),name
        frames.append(im)
    if fixed:return frames[0]
    events=[line.split() for line in text.splitlines() if line.startswith('T010 ')]
    if scenario:
        start=int(events[0][1])
        seq=[(e[3],int(e[1])-start) for e in events if e[3] in ('shot','recover')]
        shots={'guard':2,'officer':1,'heavy':3}[name]
        aim=24 if shots==1 else 36
        assert seq[:shots+1]==[('shot',aim+j*16) for j in range(shots)]+[('recover',aim+shots*16)],seq
        print(name,seq[:shots+1],flush=True)
    elif 'mostra' in name:
        assert all(len({im.crop(rect).tobytes() for im in frames})>=3 for rect in boxes)
    elif 'cortile' in name:
        assert ' alert ' in text and ' in-cover ' in text
    print(name,'12 fotogrammi',flush=True)
with concurrent.futures.ThreadPoolExecutor(5) as pool:
    views=list(pool.map(test,range(16)))
    counts=[len({im.crop(rect).tobytes() for im in views}) for rect in boxes]
    print('Viste distinte in ECWolf',counts,flush=True)
    assert counts==[16,16,16]
    list(pool.map(test,['guard','officer','heavy']+[f'{lang}-{mode}-{style}' for lang,style in [('it','avanzata'),('en','classica')] for mode in ('mostra','cortile','azione')]))
