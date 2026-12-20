from pathlib import Path
import sys,json
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from ambiente023 import *
out=work/'tavola'
out.mkdir(exist_ok=True)
legal=set(map(tuple,palette))
rows=[]
def path(p,j):return 'textures/'+slot(p,0,j)+'.png'
with zipfile.ZipFile(previous) as old,zipfile.ZipFile(bank) as z:
    keep={i for i in old.namelist() if int(i[10:13])>=200}
    assert all(z.read(i)==old.read(i) for i in keep)
    for n,(k,p,v,count) in table.items():
        if k==2:continue
        ref=repeat(np.array(wall(p) if not k else source(n)))
        Image.fromarray(ref).save(out/f'{p}-w.png')
        for j in range(oldtable[n][3]):
            (out/f'{p}-b{j}.png').write_bytes(old.read(path(p,j)))
        unique=set()
        for j in range(count):
            buf=z.read(path(p,j))
            unique.add(buf)
            im=Image.open(io.BytesIO(buf)).convert('RGBA')
            assert im.size==(256,256)
            assert all(c[3] in (0,255) and (not c[3] or c[:3] in legal) for _,c in im.getcolors(65536)),n
            if not j:
                a=np.array(im)
                assert np.array_equal(a[:,:,3],ref[:,:,3]),n
                assert (a==ref).all(2).reshape(64,4,64,4).any(axis=(1,3)).all(),n
                assert np.array_equal(animate(n,p,a,16),a)
            (out/f'{p}-{j}.png').write_bytes(buf)
        assert count==1 or len(unique)>1,n
        rows.append([n,p,oldtable[n][3],count,len(unique)])
    total=sum(r[3] for r in rows)
    assert total+len(keep)==len(z.namelist())
    print(len(keep),total,len(rows),sum(r[3]>1 for r in rows),[r for r in rows if r[3]!=r[4]])
(out/'dati.js').write_text('const items='+json.dumps(rows)+';')
