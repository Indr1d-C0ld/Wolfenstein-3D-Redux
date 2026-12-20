"""Cross-check engine traces, one-time awards, ammunition and VGA samples."""
from pathlib import Path
from PIL import Image
import re,sys
root=Path(__file__).resolve().parents[1]
folder=root/'.re/029'
label=sys.argv[1] if len(sys.argv)>1 else 'final'
for name in ['raidvisita421med','raidazione423med','skipvisita422med']:
    expected=0 if name.startswith('skip') else 3
    path=folder/(label+name+'.log')
    data=path.read_text()
    won=re.findall(r'RAID29 won floor=(\d) relics=(\d)',data)
    assert won==[('1','1'),('2','3'),('3','7')][:expected],path
    assert data.count('RAID29 treasure')==expected
    assert data.count('RUN27 exit')==3 and 'WIN029 relics='+str(7 if expected else 0) in data
    assert 'BLOCK' not in data and 'RUN27 death' not in data
    if 'azione' in name:
        assert data.count('RAID29 phase2')==1
        assert data.count('RAID29 guard')==3
    if name.startswith('raidvisita'):
        for index,floor in enumerate(data.split("RAID29 start")[1:],1):
            before,after=floor.split('RAID29 treasure')
            assert int(re.search('score=([0-9]+)',after)[1])==1000*index
            ammo=int(re.findall('ammo=([0-9]+)',before)[-1])
            near=[int(x) for x in re.findall('ammo=([0-9]+)',after)[:3]]
            print('Ammo',ammo,near)
            assert all(x==ammo for x in near)
    print(name, data.strip().splitlines()[-2:])
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
used=set()
for n in (1,2,3):
    frames=sorted((folder/label).glob(f'{n}-*.ppm'))
    assert frames
    for f in frames:
        used.update(c for _,c in Image.open(f).getcolors(256))
    print('floor',n,'frames',len(frames))
assert used<=colors
print('VGA',len(used),'distinct, 0 outside DAC')
