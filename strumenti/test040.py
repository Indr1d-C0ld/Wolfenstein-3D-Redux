from pathlib import Path
from PIL import Image
import zipfile,io,sys,re
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from presa040 import counts,folder,pal,plates,frames,np
work=root/'.re/040'
colors=set(map(tuple,pal))
with zipfile.ZipFile(folder/'presa040.pk3') as z,zipfile.ZipFile(folder/'pixel022.pk3') as old:
    assert not z.testzip() and len(z.namelist())==180
    guns={}
    for key,a in plates():
        im=Image.open(io.BytesIO(z.read(key))).convert('RGBA')
        assert im.size==(256,256)
        assert np.array_equal(np.array(im),np.dstack((pal[a%256],(a!=0).astype('uint8')*255)))
        if 'R' not in key:
            assert im.getchannel('A').tobytes()==Image.open(io.BytesIO(old.read(key))).convert('RGBA').getchannel('A').tobytes()
        if 'D04' in key and 'W200' in key:knife=a
        guns[key[10:-4]]=a.tobytes()
    for k in (1,2,3):
        states=[guns[f'20{k}R{j:02}'] for j in range(24)]
        assert states[0]==states[-1]==guns[f'20{k}A00']
        assert len(set(states))>=19
    print('WEAPON040_OK',len(guns))
    for key,data in frames(knife):
        assert z.read(key)==data
        assert len(data)==counts[int(key[7])-1]*51200
    print('HAND040_OK',sum(counts))
log=(work/'azione.log').read_text()
assert 'HANDS040_OK' in log and 'RELOAD040_OK' in log and 'MISSING' not in log
assert log.count('LAND39 ')==2 and log.count('POSE39 4\n')==2
assert 'RESTORE L399' in log
for i,n in enumerate(counts,1):
    seen=[int(f) for t,k,f in re.findall(r'^HAND39 (\d+) (\d+) (\d+)',log,re.M) if int(k)==i]
    assert len(set(seen))>=3 and max(seen)<n
levels={int(t):(int(l),int(r),int(f)) for t,l,r,f in re.findall(r'^LIGHT40 (\d+) (-?\d+) (-?\d+) (\d+)',log,re.M)}
assert min(l for t,(l,r,f) in levels.items() if 435<t<460)>0
assert max(l for t,(l,r,f) in levels.items() if 470<t<501)<0
assert max(f for l,r,f in levels.values())>0
assert 'B21 shot w=1 mag=7' in log and 'B21 end w=1 mag=8' in log
print('LIGHT040_OK')
