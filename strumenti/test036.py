"""Verify overlay invariants independently of enemy movement."""
from pathlib import Path
import os,sys,struct,json,subprocess
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from quartieri025 import design
from incursioni029 import wing
from impianto030 import fit
from abbandono031 import dress
from sabotaggio032 import install
from blackout033 import spills
from propagazione034 import mats,cache34
from rottami035 import furnish
from varchi036 import install36,D
def check(m):
    seed=m['seed']
    a,b,doors,rooms,stations=design(m,seed%2==0)
    data=dict(seed=seed,floor=seed%3+1,peace=seed%2==0,rooms=rooms,stations=stations,doors=doors)
    wad=bytearray(46)+struct.pack('<8192H',*a,*b)
    lights=bytearray(4104)
    wing(wad,lights,data,seed%3)
    plane=struct.unpack_from('<8192H',wad,46)
    a,b=list(plane[:4096]),list(plane[4096:])
    fit(a,b,lights,data)
    wall=tuple(a);actors=b[:]
    src=dress(a,b,lights,data)
    assert tuple(a)==wall and len(src)==4096 and set(src)==set(range(5)),seed
    assert 4 in lights[8:] and data['motors'],seed
    assert all(actors[p]==v or (actors[p]==0 and 830<=v<=832 and 108<=a[p]<=111 and src[p]==v-829) for p,v in enumerate(b)),seed
    assert all(b[p]==actors[p] for pair in stations.values() for p in pair)
    dup=actors[:];assert src==dress(a,dup,lights,data) and dup==b
    old=a[:];actors=b[:];raw=install(a,b,data)
    assert all(x==y or ((1<=x<=52 or 55<=x<=58) and 59<=y<=61) for x,y in zip(old,a))
    assert all(x==y or (not x and y==840) for x,y in zip(actors,b))
    for bank in data['banks']:
        assert b[bank['plate']]==840 and a[bank['plate']] in (108,109)
        for i,k in enumerate(('panel','lever','valve')):
            q=bank[k]
            assert a[q]==59+i and a[q-bank['direction']] in (108,109) and not b[q-bank['direction']]
    assert raw==install(old,actors,data) and old==a and actors==b
    spills(a,b,data['banks'])
    mats(a,b,data["banks"]);assert b.count(842)==2*len(data["banks"])
    assert b.count(841)==2*len(data['banks'])
    before=b[:]
    cache34(a,b,data)
    if data['floor']==3:
        q=data['raid']['cache'];assert b[q]==51 and not before[q] and 108<=a[q]<=111
    else:assert b==before
    old=b[:];wall=a[:]
    slots={p for r in rooms for p,_ in r['props']}
    furnish(a,b,data)
    changed={p for p in range(4096) if b[p]!=old[p]}
    assert wall==a and changed<=slots and not changed.intersection(q for pair in stations.values() for q in pair)
    assert {b[p] for p in changed}=={850,851,852,853}
    before=a[:];objs=b[:]
    raw=install36(a,b,data)
    routes=data['breaches']
    assert objs==b and raw==install36(before[:],b,data)
    new={q for path in routes for q in path[1:-1]}
    assert all(a[p]==before[p] for p in set(range(4096))-new)
    for path in routes:
        assert a[path[1]]==62 and a[path[-2]]==63
        assert all(abs(q-r) in (1,64) for q,r in zip(path,path[1:]))
        assert all(not b[q] and before[q]<59 for q in path[1:-1])
        assert all(q+d in path or a[q+d]<59 for q in path[1:-1] for d in D)
        start,end=path[0],path[-1]
        q=[start];depth={start:0}
        for z in q:
            for d in D:
                v=z+d
                if v not in depth and 108<=before[v]<=111 and v not in slots:
                    depth[v]=depth[z]+1;q.append(v)
        assert depth[end]>=len(path)+1,(seed,path,depth[end])
    return len(routes)
js="""import {generate} from './005-generatore/genera.mjs'
for(let s=0;s<1000;s++)console.log(JSON.stringify(generate(s)))"""
p=subprocess.Popen(['node','--input-type=module','-e',js],stdout=subprocess.PIPE,text=True)
counts=[check(json.loads(line)) for line in p.stdout]
assert p.wait()==0 and len(counts)==1000
print('OK 1000 maps, geometry, actors, stations, shortcuts',min(counts),max(counts))
