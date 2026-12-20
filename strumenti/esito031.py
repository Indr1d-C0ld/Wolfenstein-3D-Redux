"""Palette, audio channels, environmental transitions and campaign assertions."""
from pathlib import Path
import re,zipfile,io,wave
from PIL import Image
root=Path(__file__).resolve().parents[1]
folder=root/'.re/031'
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
def check(im):
    pixels=im.convert('RGBA').getcolors(257)
    assert pixels and all(a==0 or (a==255 and (r,g,b) in colors) for _,(r,g,b,a) in pixels)
with zipfile.ZipFile(root/'mod/pk3/fabbric031.pk3') as z:
    images=[k for k in z.namelist() if k.endswith('.png')]
    assert len(images)==147
    for name in images:
        im=Image.open(io.BytesIO(z.read(name)))
        assert im.size==(256,256)
        check(im)
    print('VGA materials and effects',len(images))
    log=(folder/'stati.log').read_text()
    for i,kind in enumerate(['steam','arc','drop','rotor']):
        with wave.open(io.BytesIO(z.read(f'sounds/ENV31{i}.wav'))) as w:
            ms=int(1000*w.getnframes()/w.getframerate())
            assert w.getnchannels()==1 and w.getsampwidth()==2
        match=re.search(r'MIX31 channel=(\d+) ms=(\d+) bytes=\d+\nSOUND31 works/'+kind,log)
        assert match and abs(int(match[2])-ms)<=2,kind
        print(kind,ms,'ms, channel',match[1])
    for key in ['RESTORE ARC31','RESTORE COLD31','RESTORE LEAK31','RESTORE DRY31','RESTORE VENT31','RESTORE RED31','RESTORE IND303','POSE031']:
        assert key in log,key
    states=re.findall('LIGHT31 t=([0-9]+) emergency=([0-9]+) restored=(.) alarm=(.)',log)
    assert {s[2:] for s in states}=={('0','0'),('1','0'),('1','1')}
    assert {s[1] for s in states if s[2:]==('1','0')}=={'80'}
for name in ['classica','avanzata','stati','visitafinal','assaltofinal']:
    files=sorted((folder/name).glob('*.ppm'))
    assert files
    first=(folder/name/"1-00001.ppm")
    if first.exists():files=[p for p in files if p.stat().st_mtime_ns>=first.stat().st_mtime_ns]
    for f in files:check(Image.open(f))
    print(name,len(files),'in palette')
for mode in ['finalskipvisita421med','finalraidazione423med']:
    log=(folder/(mode+'.log')).read_text()
    assert 'MISSING016' not in log and 'Unable to play sound' not in log
    assert not re.search(r'SOUND31 works/drop .*pump=1|SOUND31 works/arc .*power=1 .*alarm=0',log)
    assert log.count('RUN27 exit')==3 and ('WIN031 relics='+('0' if 'visita' in mode else '7')) in log
    print(mode,log.splitlines()[-2:])
