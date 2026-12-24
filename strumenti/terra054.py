"""Le armi e le munizioni dell'arsenale a terra, a sedici angoli: modelli di terra054.hpp, colori di oggetti044.py.
  terra054.py foglio uscita.png [vista] [numeri ...]   foglio di prova"""
from pathlib import Path
import os,struct,subprocess,sys,tempfile
import numpy as np
import oggetti044 as o
qui=Path(__file__).resolve().parent;RAW=qui.parent/'engine/build/terra054.raw'
NOMI=dict(enumerate('doppietta balestra segnalatore lanciafiamme pallettoni dardi razzi tanica dardo'.split(),400))
def rendi(numeri=(),fili=max(2,(os.cpu_count() or 4)//2),vista=None):
    with tempfile.TemporaryDirectory() as d:
        e=Path(d)/'terra';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/'terra054.cpp','-pthread'],check=True)
        amb=dict(os.environ,**({'UNA_VISTA':str(vista)} if vista is not None else {}));subprocess.run([e,Path(d)/'o.raw',str(fili),*map(str,numeri)],check=True,env=amb)
        if vista is None:RAW.write_bytes((Path(d)/'o.raw').read_bytes())
        return list(o.leggi(RAW if vista is None else Path(d)/'o.raw'))
def metti(pacco,rifare=False):
    if rifare or not RAW.exists() or RAW.stat().st_mtime<max((qui/n).stat().st_mtime for n in ('terra054.hpp','terra054.cpp')):rendi()
    for k,v,x,y,q in o.leggi(RAW):
        q=o.colora(q);ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();pacco.metti(f'oggetto.{NOMI[k]}.{v}',q[b:ys.max()+1,a:xs.max()+1],x-a,y-b,False)
if __name__=='__main__':
    from PIL import Image,ImageDraw
    a=sys.argv[2:];l=rendi([int(n) for n in a[2:]],vista=int(a[1]) if len(a)>1 else 0);W=5;s=Image.new('RGB',(W*210,-(-len(l)//W)*110),(70,80,95));d=ImageDraw.Draw(s)
    for i,(n,v,x,y,q) in enumerate(l):im=Image.fromarray(o.colora(q)).crop((x-105,y-96,x+105,y+14));s.paste(im,(i%W*210,i//W*110),im);d.text((i%W*210+3,i//W*110+2),NOMI[n],fill='white')
    s.resize((W*420,-(-len(l)//W)*220),0).save(a[0])
