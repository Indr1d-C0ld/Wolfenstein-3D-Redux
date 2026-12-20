"""Verify the optional wing separately from the input-driven ECWolf test."""
from pathlib import Path
import os,sys,struct,json,subprocess
root=Path(__file__).resolve().parents[1]
os.chdir(root)
sys.path.insert(0,str(root/'mod'))
from quartieri025 import design,route
from incursioni029 import wing
js="""import {generate} from './005-generatore/genera.mjs'
for(let s=0;s<1000;s++)console.log(JSON.stringify(generate(s)))"""
p=subprocess.Popen(['node','--input-type=module','-e',js],stdout=subprocess.PIPE,text=True)
count=0
for line in p.stdout:
    m=json.loads(line)
    seed=m['seed']
    a,b,doors,rooms,stations=design(m,False)
    direct=route(m,a,doors,stations,False)
    side=route(m,a,doors,stations,True)
    for i in range(3):
        data=dict(peace=False,rooms=json.loads(json.dumps(rooms)))
        wad=bytearray(46)+struct.pack('<8192H',*a,*b)
        x,y,c=wing(wad,bytearray(4104),data,i)
        t,u=struct.unpack_from('<4096H',wad,46),struct.unpack_from('<4096H',wad,46+8192)
        assert all(t[j]==v or (v in (33,42) and t[j] in (48,17,35)) for j,v in enumerate(a))
        target=x+y*64
        assert u[target]==550 and target in dict(side) and target not in dict(direct)
        assert u.count(820+i)==1 and u.index(820+i) not in dict(direct)
        assert all(t[q]==a[q] for q,_ in direct+side)
        assert all(u[q]==b[q] for q,_ in direct)
    count+=1
assert p.wait()==0 and count==1000
print('OK',count,'seeds, 3000 rooms, both routes')
