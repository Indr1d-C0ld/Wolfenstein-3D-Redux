"""Check 029 routes and access to each stage with every set of open gates."""
from pathlib import Path
import os,sys,struct,json,subprocess
from collections import Counter
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from quartieri025 import design,route,pos
from incursioni029 import wing
from impianto030 import fit,D,sector
def reach(a,b,s,mask):
    ok={108,109,110,111}
    for i in range(3):
        if mask&(1<<i):ok.update((90+2*i,91+2*i))
    queue=[s];seen={s}
    for p in queue:
        for d in D:
            q=p+d
            if q not in seen and a[q] in ok and b[q] not in (800,801,802,803,804,69,39,58,24,33,31,34,35,30,45,46,36,25):
                seen.add(q);queue.append(q)
    return seen

def check(m):
    seed=m['seed']
    a,b,doors,rooms,stations=design(m,False)
    data=dict(seed=seed,peace=False,rooms=rooms,stations=stations,doors=doors)
    wad=bytearray(46)+struct.pack('<8192H',*a,*b)
    lights=bytearray(4104)
    wing(wad,lights,data,seed%3)
    plane=struct.unpack_from('<8192H',wad,46)
    a,b=list(plane[:4096]),list(plane[4096:])
    old=a[:];actors=b[:]
    paths=fit(a,b,lights,data)
    assert paths,seed
    for p in paths:
        assert sector(p[0])!=sector(p[-1]) and a[p[0]]==a[p[-1]]
        assert all(q-r in D for q,r in zip(p,p[1:]))
        assert all(1<=old[q]<=52 and a[q]==a[p[0]] and b[q] in (0,37) for q in p[1:-1])
    added={p for p,t in enumerate(a) if 108<=t<=111 and old[p]!=t}
    for p in doors.values():
        assert a[p]==old[p] and all((old[p+s] in range(108,112))==(a[p+s] in range(108,112)) for s in D)
    for mask in range(8):
        before=reach(old,actors,pos(m['spawn']),mask)
        after=reach(a,b,pos(m['spawn']),mask)
        assert before==after-added,(seed,mask)
        if mask==7:assert added<=after,seed
    return len(paths)
js="""import {generate} from './005-generatore/genera.mjs'
for(let s=0;s<1000;s++)console.log(JSON.stringify(generate(s)))"""
p=subprocess.Popen(['node','--input-type=module','-e',js],stdout=subprocess.PIPE,text=True)
counts=Counter(check(json.loads(line)) for line in p.stdout)
assert p.wait()==0 and sum(counts.values())==1000
print('1000 layouts, 8000 gate combinations',counts)
