from pathlib import Path
import sys,zipfile,re
from PIL import Image
import numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from contatto041 import render,folder
from mani039 import pal
work=root/'.re/041'
rows=[]
with zipfile.ZipFile(folder/'contatto041.pk3') as z:
    assert not z.testzip() and len(z.namelist())==7
    for i in range(7):
        a=np.frombuffer(z.read(f'grip041{chr(97+i)}.bin'),np.uint8).reshape(24,160,320)
        assert all(np.array_equal(render(9+i,j),a[j]) for j in range(24))
        assert not a[0].any() and not a[-1].any() and a[14].any()
        assert len(set(x.tobytes() for x in a))>=18
        rows.append(np.hstack([a[j,35:,48:272] for j in (7,11,14)]))
out=np.vstack(rows)
im=pal[out];im[out==0]=[53,60,65]
Image.fromarray(im).save(root/'analisi/041-prese.png')
print('ART041_OK 168')
log=(work/'azione.log').read_text()
assert 'MISSING' not in log and log.count('OPEN35 tile=')==1
for key in ('DOOR','SUPPLY','VALVE','LEVER','SWITCH','LIFT','HANDS','INTERRUPT','BLOCKED','RELOAD'):
    assert key+'041_OK' in log,key
pending=None
done=[]
cancel=[]
for line in log.splitlines():
    if line.startswith('BEGIN41 '):
        assert not pending
        pending=list(map(int,line.split()[1:]))
    elif line.startswith('CANCEL41 '):
        assert pending and pending[2]==int(line.split()[2])
        cancel.append(pending[1]);pending=None
    elif line.startswith('CONTACT41 '):
        t,k,p=map(int,line.split()[1:])
        assert pending and pending[1:3]==[k,p] and t-pending[0]==pending[3]
        done.append((k,pending[3]));pending=None
assert cancel==[11,15] and not pending,cancel
assert done==[(10,33),(11,26),(12,7),(13,13),(14,30),(14,40),(15,15),(9,10)],done
print('CONTACTS041_OK',done)
