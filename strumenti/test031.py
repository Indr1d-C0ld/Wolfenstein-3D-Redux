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
    return len(data['faults'])
js="""import {generate} from './005-generatore/genera.mjs'
for(let s=0;s<1000;s++)console.log(JSON.stringify(generate(s)))"""
p=subprocess.Popen(['node','--input-type=module','-e',js],stdout=subprocess.PIPE,text=True)
counts=[check(json.loads(line)) for line in p.stdout]
assert p.wait()==0 and len(counts)==1000
print('OK 1000 maps, geometry, actors, stations, deterministic, effects',min(counts),max(counts))
