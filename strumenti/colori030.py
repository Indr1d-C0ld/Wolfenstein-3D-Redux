"""Measure the static ceiling in matching shots, away from moving equipment."""
from pathlib import Path
import numpy as np
from PIL import Image
import zipfile,io,sys
root=Path(__file__).resolve().parents[1]
folder=root/'.re/030'
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
def check(im):
    pixels=im.convert('RGB').getcolors(256)
    assert pixels and all(c in colors for _,c in pixels)
with zipfile.ZipFile(root/'mod/pk3/moduli030.pk3') as z:
    assert len(z.namelist())==53
    for name in z.namelist():check(Image.open(io.BytesIO(z.read(name))))
    for page in [171,172,173]:
        assert len({z.read(f'textures/R{page}00{i:02d}.png') for i in range(16)})==16
print('49 module frames + 4 base textures in palette')
for mode in ('classica','avanzata'):
    log=(folder/(mode+'.log')).read_text()
    assert 'POSE030' in log and 'MISSING016' not in log
    images=[Image.open(p) for p in sorted((folder/mode).glob('*.ppm'))]
    assert len(images)==18
    for im in images:check(im)
    frames=[np.asarray(im)[:60,320:900] for im in images]
    diff=int(np.any(frames[4]!=frames[5],axis=2).sum())
    assert (diff>0)==(mode=='avanzata')
    print(mode, 'ceiling changes at ticks 21/26:',diff)
    images[6].save(root/'analisi'/f'030-{mode}.png')
for name in sys.argv[1:]:
    paths=sorted((folder/name).glob('*.ppm'))
    assert paths
    for path in paths:check(Image.open(path))
    print(name,len(paths),'in palette')
