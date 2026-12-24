"""Gli oggetti degli incarichi: modelli di incarichi053.hpp, colori e contorni di oggetti044.py.
  incarichi053.py                       rende tutto (se il modello e' cambiato) e scrive data/serie/incarichi.pak
  incarichi053.py rifai 300 311 ...     rifa' solo quei numeri
  incarichi053.py foglio uscita.png [vista] [numeri ...]   foglio di prova, senza toccare il pacchetto"""
from pathlib import Path
import os,struct,subprocess,sys,tempfile
import numpy as np
import reperti051                                                                  # i colori dei tessuti: 39 panno, 40 kaki, 42 cuoio nero, 46 tela
import oggetti044 as o
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent
NOMI=dict(enumerate('radio radio_b radio_muta forziere forziere_aperto munizionamento munizionamento_innescato munizionamento_innescato_b prigioniero prigioniero_b prigioniero_libero generatore generatore_b generatore_fermo coltura coltura_b coltura_c coltura_rotta carica dispaccio combinazione'.split(),300))
# il formato ammette 24 byte per nome, e otto se ne vanno in «oggetto.»: qui i nomi corti, che Scena ritrova da quelli delle mappe
FIGURE=dict(enumerate('radio radio_b radio_muta forziere forziere_ap deposito deposito_i deposito_ib prigioniero prigioniero_b prig_libero generatore generatore_b generatore_f coltura coltura_b coltura_c coltura_r carica dispaccio combinazione'.split(),300))
o.RAMPE[27]=R((12,8,6),(34,22,16),(58,38,26),(84,58,40),(116,84,60),(164,130,98))            # CAPELLI: castano scuro, o nella palette di gioco si confondono con la pelle
o.RAMPE[41]=R((14,18,18),(38,46,46),(66,78,76),(98,112,106),(136,150,140),(196,206,192))      # ELMO: smalto grigio verde
o.RAMPE[43]=R((22,30,20),(60,72,48),(110,120,84),(158,162,120),(204,204,164),(242,242,214))   # COPRICAPO: carne pallida, sotto una luce verde
o.RAMPE[47]=R((90,4,6),(168,14,12),(232,38,26),(255,96,60),(255,170,120),(255,240,214))       # VAMPA: spia rossa accesa
RAW=qui.parent/'engine/build/incarichi053.raw'
SORGENTI=[qui/n for n in ('incarichi053.hpp','incarichi053.cpp')]
def banco(d):
    e=Path(d)/'banco';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/'incarichi053.cpp','-pthread'],check=True);return e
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
        q=o.colora(q);ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();pacco.metti(f'oggetto.{FIGURE[k]}.{v}',q[b:ys.max()+1,a:xs.max()+1],x-a,y-b,False)
def foglio(uscita,quadri,W=7,k=1):
    from PIL import Image,ImageDraw
    l=list(quadri);s=Image.new('RGB',(W*200,-(-len(l)//W)*290),(70,80,95));d=ImageDraw.Draw(s)
    for i,(n,v,x,y,q) in enumerate(l):
        im=Image.fromarray(o.colora(q)).crop((x-99,y-272,x+99,y+16));s.paste(im,(i%W*200,i//W*290),im);d.text((i%W*200+3,i//W*290+2),f'{n} {NOMI[n]} {v}',fill='white')
    s.save(uscita)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['foglio']:foglio(a[1],rendi([int(q) for q in a[3:]],vista=int(a[2]) if len(a)>2 else 0))
    else:
        if a[:1]==['rifai']:rendi([int(q) for q in a[1:]])
        from serie042 import Pacco
        p=Pacco();metti(p);p.scrivi(qui.parent/'data/serie/incarichi.pak')
