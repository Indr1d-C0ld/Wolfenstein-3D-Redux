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
    return len(data['banks'])
js="""import {generate} from './005-generatore/genera.mjs'
for(let s=0;s<1000;s++)console.log(JSON.stringify(generate(s)))"""
p=subprocess.Popen(['node','--input-type=module','-e',js],stdout=subprocess.PIPE,text=True)
counts=[check(json.loads(line)) for line in p.stdout]
assert p.wait()==0 and len(counts)==1000
print('OK 1000 maps, geometry, actors, stations, deterministic, banks',min(counts),max(counts))
import io,zipfile
from PIL import Image
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
with zipfile.ZipFile('mod/pk3/quadri032.pk3') as z:
    assert len(z.namelist())==107
    for name in z.namelist():
        im=Image.open(io.BytesIO(z.read(name))).convert('RGBA')
        assert im.size==((256,256) if name.startswith('textures/R') else (64,64))
        pixels=im.getcolors(257)
        assert pixels and all(a==0 or (a==255 and (r,g,b) in colors) for _,(r,g,b,a) in pixels),name
    for i in (182,185,188,191,192,193):
        print(i,len({z.read(f'textures/R{i}00{j:02d}.png') for j in range(16)}),'unique frames')
print('OK 107 PNG in DAC')
