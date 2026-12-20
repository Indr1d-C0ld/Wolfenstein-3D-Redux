"""Confronto in motore a posa fissa e verifica di fine livello."""
import os,subprocess,concurrent.futures,zipfile,io,itertools
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
work=root/'.re/008'
inc=root/'.re/sysroot/usr/include'
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),'strumenti/ciclo.c','-ldl','-o',work/'frames.so'],check=True)
colors=set(zip(*[iter(v*255//63 for v in Path('.re/run/lab/gamepal.dac').read_bytes())]*3))
for tag,n in [('PUMP008A',128),('PUMP008B',64)]:
    with zipfile.ZipFile('mod/pk3/'+tag+'-it.pk3') as z:
        assert z.testzip() is None
        for code,poses in [('PMPX','ABCDEFGH'),('DRLX','ABCDEFGHIJKLMNOP')]:
            for pose in poses:
                views=set()
                for angle in range(1,9):
                    im=Image.open(io.BytesIO(z.read(f'sprites/{code}{pose}{angle}.png')))
                    assert im.size==(n,n) and im.mode=='RGBA'
                    assert all(rgb[:3] in colors for _,rgb in im.getcolors(65536) if rgb[3])
                    views.add(im.tobytes())
                assert len(views)==8
def test(case):
    style,n,route=case
    name=style+str(n)+('-exit' if route else '')
    lang='it' if n==128 else 'en'
    env=dict(os.environ,ECWOLF_PROFILO='qa008-'+name,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software')
    args=['timeout','-k','2','125' if route else '18']
    if route:
        env['MEL_ROUTE']=str(root/'.re/006/42-classica-diretta.txt')
    else:
        env['SHOT']=str(work/name)
        for file in work.glob(name+'-??.bmp'):file.unlink()
        args+=['env','LD_PRELOAD='+str(work/'frames.so')]
    log=work/(name+'.log')
    with log.open('w') as f:
        subprocess.run(args+['strumenti/pompe008.sh',lang,style,str(n),'--res','640','400'],stdout=f,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'Officina renderer: '+style in s and 'missing rotations' not in s and 'Invalid frame' not in s
    if route:
        assert 'EXIT_OK' in s and 'score=0' in s
        return name+' '+s.splitlines()[-1]
    phases=[set(),set(),set()]
    for i in range(12):
        im=Image.open(work/f'{name}-{i:02}.bmp').convert('RGB')
        assert im.size==(640,400) and all(rgb in colors for _,rgb in im.getcolors(300000))
        for st,rect in zip(phases,[(255,90,378,222),(388,120,489,204),(500,125,578,184)]):
            st.add(im.crop(rect).tobytes())
    assert min(map(len,phases)) >= 4
    return f'{name} 12 fotogrammi VGA, fasi distinte nelle tre regioni {list(map(len,phases))}'
cases=list(itertools.product(['avanzata','classica'],[128,64],[False]))+[(s,128,True) for s in ('avanzata','classica')]
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    for res in pool.map(test,cases):print(res,flush=True)
