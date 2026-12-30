"""La vita dei soldati: gesti, sedie, la branda occupata, le tavole senza sedie, il cane accucciato (data/serie/vita.pak, distribuibile).

  python3 strumenti/vita065.py foglio uscita.png tipo posa [posa ...]      foglio di prova (VISTE=0,2,4 per poche viste, ZOOM=2)
  python3 strumenti/vita065.py arredi uscita.png                           le tavole e il cane
  python3 strumenti/vita065.py                                            tutto: rende cio' che manca e scrive il pacchetto
"""
from pathlib import Path
import os,subprocess,sys,tempfile
import numpy as np
import soldati049 as so
import oggetti044 as og
qui=Path(__file__).resolve().parent;TIPI=so.TIPI[:3];ARREDI={700:'tavola0',701:'tavola1',702:'tavola2',710:'cane_cuccia0',711:'cane_cuccia1'}
def compila(nome,parti):
    e=qui.parent/f'engine/build/{nome}';e.parent.mkdir(parents=True,exist_ok=True)
    if not e.exists() or e.stat().st_mtime<max((qui/q).stat().st_mtime for q in parti):subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-o',e,qui/parti[0],'-pthread'],check=True)
    return e
def gesti():return compila('vita065',('vita065.cpp','vita065.hpp','soldati049.cpp','solidi.hpp'))
def arredi():return compila('vita065_arredi',('vita065_arredi.cpp','oggetti044.cpp','solidi.hpp'))
def pose():return [l.split() for l in subprocess.run([gesti(),'elenco'],check=True,capture_output=True,text=True).stdout.splitlines()]
def crudo(n):return qui.parent/f'engine/build/vita065-{n}.raw'
def rendi(e,uscita,*altro,fili=so.FILI):subprocess.run([e,uscita,str(fili),*map(str,altro)],check=True)
def stretto(q,x,y):
    ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();return q[b:ys.max()+1,a:xs.max()+1],x-a,y-b
def metti(pacco):
    e,a=gesti(),arredi();nomi=[p[0] for p in pose()]
    for t,tipo in enumerate(TIPI):
        if not crudo(tipo).exists() or crudo(tipo).stat().st_mtime<e.stat().st_mtime:rendi(e,crudo(tipo),t)
        r=so.tavolozze(t)
        for k,v,x,y,q in so.leggi(crudo(tipo)):pacco.metti(f'n.{tipo}.{nomi[k]}.{v}',so.colora(q,r),x,y)
    if not crudo('arredi').exists() or crudo('arredi').stat().st_mtime<a.stat().st_mtime:rendi(a,crudo('arredi'))
    for k,v,x,y,q in og.leggi(crudo('arredi')):q,x,y=stretto(og.colora(q),x,y);pacco.metti(f'oggetto.{ARREDI[k]}.{v}',q,x,y)
def foglio(l,uscita,nomi,W,H):
    from PIL import Image,ImageDraw
    C=len({q[1] for q in l});Z=int(os.environ.get('ZOOM',1));s=Image.new('RGB',(C*W,-(-len(l)//C)*H),(70,80,95))
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(q);s.paste(im,(i%C*W+W//2-x,i//C*H+H-14-y),im)
    s=s.resize((s.width*Z,s.height*Z),0);t=ImageDraw.Draw(s)
    for i,q in enumerate(l):t.text((i%C*W*Z+4,i//C*H*Z+2),f'{nomi[q[0]]} {q[1]}',fill='white')
    s.save(uscita);print(s.size)
if __name__=='__main__':
    if sys.argv[1:2]==['foglio']:
        t=int(sys.argv[3]);r=so.tavolozze(t)
        with tempfile.TemporaryDirectory() as d:rendi(gesti(),Path(d)/'o.raw',t,*sys.argv[4:]);l=[(k,v,x,y,so.colora(q,r)) for k,v,x,y,q in so.leggi(Path(d)/'o.raw')]
        foglio(l,sys.argv[2],[p[0] for p in pose()],int(os.environ.get('LARGO',160)),int(os.environ.get('ALTO',240)))
    elif sys.argv[1:2]==['arredi']:
        with tempfile.TemporaryDirectory() as d:rendi(arredi(),Path(d)/'o.raw');l=[(k,v,*(lambda s:(s[1],s[2],s[0]))(stretto(og.colora(q),x,y))) for k,v,x,y,q in og.leggi(Path(d)/'o.raw') if v%4==0]
        foglio(l,sys.argv[2],ARREDI,240,170)
    else:
        import serie042
        p=serie042.Pacco();metti(p);p.scrivi(serie042.root/'data/serie/vita.pak')
