"""Il Mulino: arredi di casa e i sei abitanti (data/serie/rifugio.pak, distribuibile).

  rifugio062.py                                  rende cio' che manca e scrive il pacchetto
  rifugio062.py foglio uscita.png [vista] [numeri ...]   foglio di prova"""
from pathlib import Path
import os,subprocess,sys,tempfile
import numpy as np
from PIL import Image
import reperti051                                                                  # i colori dei tessuti
import oggetti044 as o
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent
NOMI=dict(enumerate('bersaglio banco_arm scaffale carte progetti macina mensola ada bruno elsa tito nora livio'.split(),560))
CASTANO=R((12,8,6),(34,22,16),(58,38,26),(84,58,40),(116,84,60),(164,130,98))
def t(a,b,c):                                                                      # una tinta di panno da tre punti: ombra, corpo, luce
    a,b,c=(np.array(v,float) for v in (a,b,c));return R(*(tuple(int(q) for q in v) for v in (a*.35,a,(a+b)/2,b,(b+c)/2,c)))
COMUNI={24:t((74,14,18),(142,34,32),(206,84,66)),27:CASTANO,41:R((14,18,18),(38,46,46),(66,78,76),(98,112,106),(136,150,140),(196,206,192)),43:t((40,34,28),(92,80,62),(160,146,116)),46:t((96,86,70),(178,166,140),(238,230,206))}
# 39 giubba o camicia, 40 calzoni o gonna, 37 maglia, 34 cuoio, 43 cappello, 27 capelli, 24 sciarpa
TINTE={
 567:{39:t((52,66,84),(110,136,160),(190,208,218)),40:t((64,30,26),(128,62,48),(186,112,84)),27:R((30,14,8),(70,34,16),(116,60,28),(158,90,44),(198,128,70),(234,184,120))},
 568:{39:t((92,84,66),(176,164,132),(232,224,196)),40:t((34,40,52),(74,86,104),(130,144,160)),43:t((44,40,38),(96,88,82),(156,148,138)),27:R((26,24,24),(62,58,56),(98,92,88),(136,130,122),(176,170,160),(222,216,204))},
 569:{39:t((38,60,44),(84,122,88),(152,182,140)),40:t((54,46,36),(108,94,72),(168,152,120)),27:R((14,8,8),(32,20,18),(52,34,30),(78,54,46),(112,84,72),(160,130,112))},
 570:{37:t((86,60,20),(172,128,50),(226,190,108)),40:t((40,40,44),(84,84,92),(140,140,148)),27:R((40,28,12),(92,68,30),(142,110,54),(184,150,84),(216,188,124),(244,226,178))},
 571:{39:t((26,52,50),(58,102,94),(118,160,144)),40:t((52,44,34),(100,86,66),(156,140,110)),27:R((22,10,6),(60,24,12),(108,44,20),(152,70,32),(194,106,56),(230,160,100)),24:t((108,72,20),(196,142,46),(240,204,116))},
 572:{39:t((44,30,44),(92,66,90),(150,120,146)),40:t((30,30,34),(66,66,74),(116,116,126)),43:t((30,24,30),(70,56,66),(124,104,116)),24:t((60,40,58),(116,86,110),(176,148,166))}}
RAW=qui.parent/'engine/build/rifugio062.raw';SORGENTI=[qui/n for n in ('rifugio062.hpp','rifugio062.cpp')]
def colora(k,q):
    era=list(o.RAMPE)
    while len(o.RAMPE)<=47:o.RAMPE.append(None)
    for i,v in {**COMUNI,**TINTE.get(k,{})}.items():o.RAMPE[i]=v
    r=o.colora(q);o.RAMPE[:]=era;return r
def rendi(uscita,numeri=(),vista=None):
    amb=dict(os.environ)
    if vista is not None:amb['UNA_VISTA']=str(vista)
    with tempfile.TemporaryDirectory() as d:
        e=Path(d)/'b';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/'rifugio062.cpp','-pthread'],check=True)
        subprocess.run([e,uscita,str(max(2,(os.cpu_count() or 4)//2)),*map(str,numeri)],check=True,env=amb)
def foglio(uscita,vista=1,numeri=()):
    with tempfile.TemporaryDirectory() as d:rendi(Path(d)/'o.raw',numeri,vista);l=list(o.leggi(Path(d)/'o.raw'))
    W=5;f=Image.new('RGB',(W*290,-(-len(l)//W)*290),(70,80,95))
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(colora(k,q)).crop((x-144,y-270,x+144,y+18));f.paste(im,(i%W*290,i//W*290),im)
    f.save(uscita)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['foglio']:foglio(a[1],int(a[2]) if len(a)>2 else 1,[int(q) for q in a[3:]])
    else:
        import serie042 as s
        if not RAW.exists() or RAW.stat().st_mtime<max(q.stat().st_mtime for q in SORGENTI):rendi(RAW)
        p=s.Pacco()
        import pareti062
        for n,im in pareti062.superfici().items():p.metti(n,im)
        for k,v,x,y,q in o.leggi(RAW):
            q=colora(k,q);ys,xs=np.where(q[...,3]>0);b,c=xs.min(),ys.min();p.metti(f'oggetto.{NOMI[k]}.{v}',q[c:ys.max()+1,b:xs.max()+1],x-b,y-c,k in (561,563))
        p.scrivi(s.root/'data/serie/rifugio.pak')
