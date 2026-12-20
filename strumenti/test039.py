from pathlib import Path
from PIL import Image
import zipfile,io,sys,re
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from mani039 import counts,render,folder,pal,panels
work=root/'.re/039'
with zipfile.ZipFile(folder/'mani039.pk3') as z:
    assert not z.testzip()
    total=0
    for i,n in enumerate(counts,1):
        bank=z.read(f'hand039{i}.bin')
        assert len(bank)==n*320*160
        frames=[bank[t*51200:(t+1)*51200] for t in range(n)]
        assert len(set(frames))>=n-3
        assert all(render(i,t).tobytes()==frame for t,frame in enumerate(frames))
        total+=n
    print('HANDS039_PACK',total,'frames, deterministic')
    colors=set(map(tuple,pal))
    sprites=[]
    for i in range(10):
        im=Image.open(io.BytesIO(z.read(f'textures/R{740+i}0000.png'))).convert('RGBA')
        assert im.size==(256,256) and im.tobytes()==panels(i).tobytes()
        assert all(a==0 or (a==255 and (r,g,b) in colors) for _,(r,g,b,a) in im.getcolors(257))
        sprites.append(im.tobytes())
    assert len(set(sprites))==10
    print('LOCKER039_OK 10 distinct frames')
log=(work/'azione.log').read_text()
assert 'HANDS039_OK' in log and 'MISSING' not in log
assert log.count('LAND39 ')==2 and log.count('POSE39 4\n')==2
assert 'RESTORE L399' in log
for i,n in enumerate(counts,1):
    seen=[int(f) for t,k,f in re.findall(r'^HAND39 (\d+) (\d+) (\d+)',log,re.M) if int(k)==i]
    assert len(set(seen))>=3 and max(seen)<n
    print('Gesture',i,'sampled',len(set(seen)),'of',n)
print('EVENTS039_OK')
