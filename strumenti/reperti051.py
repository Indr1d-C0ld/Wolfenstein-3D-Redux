"""I trenta reperti e i sedici capi di equipaggiamento: modelli di reperti051.hpp, colori e contorni di oggetti044.py.
  reperti051.py                       rende tutto (se il modello e' cambiato) e scrive data/serie/reperti.pak
  reperti051.py rifai 104 119 ...     rifa' solo quei numeri
  reperti051.py foglio uscita.png [vista] [numeri ...]   foglio di prova, senza toccare il pacchetto"""
from pathlib import Path
import os,struct,subprocess,sys,tempfile
import numpy as np
import oggetti044 as o
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent
REPERTI='clessidra sveglia orologio metronomo astrolabio armonica campanella tromba carillon violino calamaio sigillo lente globo cifrario anello spilla ventaglio pettine diadema lucerna anfora statuetta maschera scarabeo valvola bilancina microscopio prisma meteorite'.split()
CAPI='giubba_tela giubba_imbot giubba_scura giubba_cuoio stivali_chiod stivali_felt stivali_sella stivali_corda cintura_cuoio cintura_gen cintura_med cintura_band amuleto_mon amuleto_dente amuleto_ferro amuleto_buss'.split()
NOMI={**{100+i:'r_'+n for i,n in enumerate(REPERTI)},**{130+i:n for i,n in enumerate(CAPI)}}
# i tessuti che il banco degli oggetti non aveva: panno scuro, kaki imbottito, tela greggia (PANNO, CALZONI, TELA)
o.RAMPE+= [None]*(50-len(o.RAMPE))
o.RAMPE[39]=R((8,10,16),(20,24,34),(36,42,56),(56,64,80),(84,94,110),(138,148,160));o.RAMPE[40]=R((28,20,10),(62,46,24),(98,76,42),(134,108,62),(170,142,90),(216,194,142));o.RAMPE[46]=R((26,28,18),(58,60,38),(92,94,62),(126,126,88),(164,162,120),(214,210,172))
o.RAMPE[42]=R((5,5,7),(16,16,20),(34,34,40),(62,62,72),(104,106,118),(190,194,204))      # STIVALE: cuoio nero, bachelite
RAW=qui.parent/'engine/build/reperti051.raw'
SORGENTI=[qui/n for n in ('reperti051.hpp','reperti051.cpp')]
def banco(d):
    e=Path(d)/'banco';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-o',e,qui/'reperti051.cpp','-pthread'],check=True);return e
def rendi(numeri=(),fili=max(2,(os.cpu_count() or 4)//2),vista=None):
    with tempfile.TemporaryDirectory() as d:
        amb=dict(os.environ)
        if vista is not None:amb['UNA_VISTA']=str(vista)
        subprocess.run([banco(d),Path(d)/'o.raw',str(fili),*map(str,numeri)],check=True,env=amb);nuovi=list(o.leggi(Path(d)/'o.raw'))
    if vista is not None:return nuovi
    if numeri:nuovi=sorted([q for q in o.leggi(RAW) if q[0] not in numeri]+nuovi,key=lambda q:q[:2])
    with open(RAW,'wb') as f:
        f.write(b'OFO1'+struct.pack('<i',len(nuovi)))
        for k,v,x,y,q in nuovi:f.write(struct.pack('<6i',k,v,q.shape[1],q.shape[0],x,y)+q.tobytes())
def metti(pacco):
    if not RAW.exists() or RAW.stat().st_mtime<max(s.stat().st_mtime for s in SORGENTI):rendi()
    for k,v,x,y,q in o.leggi(RAW):
        q=o.colora(q);ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();pacco.metti(f'oggetto.{NOMI[k]}.{v}',q[b:ys.max()+1,a:xs.max()+1],x-a,y-b,False)
def foglio(uscita,quadri,W=8,k=2):
    from PIL import Image,ImageDraw
    l=list(quadri);s=Image.new('RGB',(W*170,-(-len(l)//W)*170),(70,80,95));d=ImageDraw.Draw(s)
    for i,(n,v,x,y,q) in enumerate(l):
        im=Image.fromarray(o.colora(q)).crop((x-84,y-150,x+84,y+16));s.paste(im,(i%W*170,i//W*170),im);d.text((i%W*170+3,i//W*170+2),f'{n} {NOMI[n]}',fill='white')
    s.save(uscita)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['foglio']:foglio(a[1],rendi([int(q) for q in a[3:]],vista=int(a[2]) if len(a)>2 else 0))
    else:
        if a[:1]==['rifai']:rendi([int(q) for q in a[1:]])
        from serie042 import Pacco
        p=Pacco();metti(p);p.scrivi(qui.parent/'data/serie/reperti.pak')
