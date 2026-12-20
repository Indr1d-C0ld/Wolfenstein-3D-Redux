from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from gesti019 import *
legal=set(map(tuple,palette))
def resources():
    with zipfile.ZipFile(old) as a,zipfile.ZipFile(bank) as z:
        added=set()
        for n in clips:
            orig=get(a,n)
            _,p,_,count=table[n]
            poses=set()
            for j in range(count):
                path='textures/'+slot(p,0,j)+'.png'
                if j:added.add(path)
                im=Image.open(io.BytesIO(z.read(path)))
                assert im.size==(256,256) and im.mode=='RGBA'
                assert all(c[3] in (0,255) and (not c[3] or c[:3] in legal) for _,c in im.getcolors(65536))
                assert np.array_equal(np.asarray(im)[:,:,3],orig[:,:,3]),(n,j)
                poses.add(im.tobytes())
            print(n,count,len(poses),'distinte')
            assert len(poses)>=count-1
        assert set(z.namelist())==set(a.namelist())|added and len(set(z.namelist()))==len(z.namelist())
        assert all(a.read(s)==z.read(s) for s in a.namelist())
        print(len(a.namelist()),'invariati',len(added),'nuovi',len(z.namelist()),'totali')
def traces():
    for ids in ((1,2),(6,7,8,9,10)):
        seen=set()
        for idx in ids:
            log=(work/f'prova{idx}.log').read_text()
            assert 'MISSING016' not in log
            for line in log.splitlines():
                if line.startswith('RESTORE '):
                    _,n,code=line.split()
                    if n in clips:seen.add((n,int(code[-2:])))
        expected={(n,j) for n,(k,act) in clips.items() if ids[0]==1 or act!='urto' for j in range(table[n][3])}
        print(ids,len(seen&expected),'di',len(expected),'assenti',sorted(expected-seen))
        assert all(any(name==n and j>0 for name,j in seen) for n,_ in expected)
if __name__=='__main__':
    resources()
    traces()
