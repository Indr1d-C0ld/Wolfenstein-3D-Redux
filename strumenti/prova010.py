"""Log combat against an idle player in temporary copies of the game map."""
from pathlib import Path
import os,subprocess,sys,concurrent.futures,zipfile,struct,collections
from PIL import Image
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from turno010 import level,pack,dest
work=root/'.re/010'
work.mkdir(exist_ok=True)
inc=root/'.re/sysroot/usr/include'
src=work/'series.c'
src.write_text(Path('strumenti/ciclo.c').read_text().replace('4200','6500').replace('frames<12','frames<24').replace('frames==12','frames==24'))
subprocess.run(['cc','-shared','-fPIC','-I'+str(inc),'-I'+str(inc/'SDL2'),'-I'+str(inc/'x86_64-linux-gnu'),src,'-ldl','-o',work/'frames.so'],check=True)
def play(case):
    if case in ('cover','guard','heavy','officer','blocked','ally'):
        tag,f=level('it',True,case)
        pkg=work/(case+'.pk3')
        pack(pkg,f)
        cmd=['strumenti/avvia-ecwolf.sh','--nowait','--tedlevel',tag,'--file',pkg]
    else:
        cmd=['strumenti/turno010.sh',*case.split('-')]
    env=dict(os.environ,MEL_BUILD='010',MEL_GRAFICA='avanzata',MEL_TRACE010='1',ECWOLF_PROFILO='qa010-'+case,SDL_VIDEODRIVER='dummy',SDL_AUDIODRIVER='dummy',SDL_RENDER_DRIVER='software',SHOT=str(work/case))
    log=work/(case+'.log')
    for p in work.glob(case+'-??.bmp'):p.unlink()
    with log.open('w') as stream:
        subprocess.run(['timeout','-k','2','22','env','LD_PRELOAD='+str(work/'frames.so'),*cmd,'--res','640','400'],stdout=stream,stderr=subprocess.STDOUT,env=env,check=True)
    s=log.read_text()
    assert 'Officina renderer:' in s and 'missing rotations' not in s
    for i in range(24):
        im=Image.open(work/f'{case}-{i:02}.bmp').convert('RGB')
        assert im.size==(640,400) and im.getcolors(256)
    events=[l.split()[3] for l in s.splitlines() if l.startswith('T010 ')]
    print(case,dict(collections.Counter(events)),flush=True)
    return events
cases=['it-cortile-avanzata','cover','guard','heavy','officer','blocked','ally','en-cortile-classica','it-azione-avanzata','en-azione-classica']
with concurrent.futures.ThreadPoolExecutor(5) as pool:
    results=dict(zip(cases,pool.map(play,cases)))
for case,shots in [('heavy',3),('guard',2),('officer',1)]:
    seq=results[case]
    assert seq[:shots+2]==['aim']+['shot']*shots+['recover'],(case,seq)
    assert 'shift' in seq
assert not results['blocked']
seq=iter(results['cover'])
assert all(any(s==e for s in seq) for e in ('shot','seek-cover','in-cover','aim','shot'))
assert 'support' in results['ally'] and 'flank' in results['ally']
for case in ('it-cortile-avanzata','en-cortile-classica'):
    assert 'alert' in results[case] and 'in-cover' in results[case]
for tag in ('TURN010A','YARD010A'):
    for lang in ('it','en'):
        with zipfile.ZipFile(dest/f'{tag}-{lang}.pk3') as z:
            assert z.testzip() is None and not any(p.startswith('sprites/') for p in z.namelist())
            wad=z.read(f'maps/{tag}.wad')
            actors=struct.unpack_from('<4096H',wad,8238)
            assert [sum(a in range(i,i+4) for a in actors) for i in [700,710,720]]==([11,3,3] if tag=='TURN010A' else [1,1,1])
print('Raffiche, copertura, supporto e composizione verificati.')
