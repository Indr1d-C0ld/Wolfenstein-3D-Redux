"""Le sezioni non di serie delle armi, lo strato dei segni e gli aspetti dei materiali. Scrive data/serie/fogge.pak.
  fogge061.py                    rende cio' che manca o che e' cambiato e scrive il pacchetto
  fogge061.py foglio uscita.png arma [quadro]      foglio di prova: l'arma con ognuna delle tredici sezioni, e i segni
Modelli in fogge061.hpp, motore in arma043.cpp e arsenale054.cpp; montaggio e colori sono quelli di arsenale054.py e arma043.py.
Nel pacchetto: sz.<arma>.<sezione>.<quadro> sopra arma.<arma>.<quadro>; sg.<arma>.<quadro> con numeri al posto dei colori (vedi `segno`);
volata.<arma>.<10+sezione>; veste.<materiale>.<numero> con gli undici gradini di ogni aspetto."""
from concurrent.futures import ProcessPoolExecutor,ThreadPoolExecutor
from pathlib import Path
import os,subprocess,sys,tempfile
import numpy as np
import arma043 as a,arsenale054 as b
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent;cartella=qui.parent/'engine/build/fogge061'
FOGGE=13;SORGENTI=[qui/n for n in ('fogge061.hpp','arsenale054.cpp','arsenale054.hpp','arma043.cpp')]
def compila(d):
    e=Path(d)/'fogge';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-DFOGGE','-o',e,qui/'arsenale054.cpp','-pthread'],check=True);return e
def rendi(armi=None,insieme=4,fili=3):
    """Un file per arma e sezione, piu' uno per i segni. Pochi lavori alla volta e a bassa precedenza: il computer e' condiviso."""
    cartella.mkdir(parents=True,exist_ok=True);recente=max(s.stat().st_mtime for s in SORGENTI)
    v=[(n,p) for n in armi or b.ARMI for p in (-1,*range(FOGGE)) if not (f:=cartella/f'{n}-{p}.raw').exists() or f.stat().st_mtime<recente]
    if not v:return
    with tempfile.TemporaryDirectory(dir=cartella) as d:
        e=compila(d)
        def uno(k):
            n,p=k;f=Path(d)/f'{n}-{p}.raw';subprocess.run(['nice','-n','15',e,f,str(fili),str(b.ARMI[n][0]),str(p+10 if p>=0 else -1)],check=True);f.replace(cartella/f.name);print(n,p,flush=True)
        with ThreadPoolExecutor(insieme) as x:list(x.map(uno,v))
def base(n,vecchie=None):
    t=b.ARMI[n][0];l=b.alto(a.leggi((vecchie or a.rendi((n,)))[n] if t<6 else b.cartella/f'{n}-0.raw'));return np.stack([a.pulita(q) for q in l]) if t<6 else l
def sopra(q,c,s):
    """Cio' che la sezione cambia, e basta: il resto e' trasparente."""
    i=a.colora(b.monta(q,s));m=np.any(i!=c,2);i[~m]=0;return i
# --- gli aspetti dei materiali: undici gradini l'uno ---------------------------------------------------------------------------------------------
S=a.RAMPE
VESTI={
 'metallo':[S[1],R((6,9,20),(16,26,52),(30,48,88),(52,78,126),(92,124,172),(152,182,218),(230,242,252)),R((14,17,14),(36,42,36),(62,71,60),(92,103,88),(126,138,118),(166,176,152),(214,220,196)),R((16,17,20),(42,44,48),(74,77,80),(106,110,110),(140,143,140),(178,180,174),(222,222,212)),
            R((26,20,12),(62,50,30),(102,84,52),(138,116,74),(170,146,98),(202,180,132),(236,220,178)),R((18,11,9),(44,28,23),(76,49,40),(108,73,58),(142,101,80),(182,142,114),(228,200,168)),R((30,32,38),(74,78,86),(120,126,134),(164,170,174),(204,208,208),(236,238,234),(255,255,250)),R((5,5,8),(14,14,18),(26,26,32),(42,42,50),(68,68,78),(116,116,128),(200,202,212))],
 'canna':[S[6],R((4,6,14),(10,16,34),(20,32,62),(38,58,98),(74,100,146),(140,168,206)),R((10,12,10),(24,29,25),(44,51,43),(70,79,67),(104,113,97),(160,168,146)),R((11,12,14),(28,30,33),(51,54,57),(80,83,84),(114,117,115),(170,172,166)),
          R((18,14,9),(44,35,21),(76,62,38),(110,92,58),(146,125,83),(198,178,132)),R((13,8,7),(31,20,17),(55,36,30),(84,57,46),(118,84,66),(174,138,112)),R((22,24,29),(54,58,65),(92,98,106),(136,142,148),(180,184,186),(238,240,236)),R((4,4,6),(10,10,13),(19,19,24),(32,32,39),(56,56,66),(122,122,136))],
 'legno':[S[8],R((16,8,7),(38,20,15),(64,35,24),(94,53,35),(130,80,53),(186,132,92)),R((32,22,12),(76,54,30),(122,90,50),(164,126,74),(200,162,102),(236,208,154)),R((28,13,9),(66,32,21),(104,54,36),(142,80,54),(180,114,80),(222,170,128)),
          R((9,6,8),(22,16,18),(38,29,31),(58,46,47),(86,71,70),(138,122,116)),R((22,19,16),(54,48,41),(88,79,68),(120,110,95),(152,141,123),(196,186,166)),R((24,9,7),(56,22,16),(92,40,28),(130,62,44),(168,96,68),(220,156,116)),R((16,20,10),(38,46,24),(62,74,38),(88,101,54),(118,130,76),(164,174,116))],
 'guance':[S[2],R((8,8,9),(20,20,22),(36,35,38),(56,54,57),(84,81,82),(140,136,134)),R((24,9,7),(56,22,16),(92,40,28),(130,62,44),(168,96,68),(220,156,116)),R((14,17,9),(34,40,21),(57,66,34),(82,92,49),(112,121,70),(160,168,110)),R((64,54,40),(114,100,76),(160,144,114),(200,184,152),(228,216,188),(250,244,226))],
 'ottone':[S[5],R((44,22,14),(90,50,32),(138,84,58),(180,122,88),(214,164,126),(246,212,180)),R((40,42,48),(90,94,100),(140,146,150),(186,190,192),(220,224,222),(248,250,246))],
 # due colori per ogni mimetica: il fondo e le chiazze. L'ultima e' ruggine
 'fondo':[S[1],R((20,24,12),(46,53,27),(74,83,43),(102,112,61),(132,140,84),(170,175,117)),R((38,30,18),(80,65,40),(122,102,64),(160,137,90),(192,169,118),(224,205,158)),R((40,44,48),(88,94,98),(132,138,140),(172,177,176),(204,207,203),(234,235,229)),R((14,18,24),(34,42,52),(57,68,80),(82,95,108),(112,125,136),(154,165,172)),R((22,14,10),(50,32,22),(80,52,34),(108,74,50),(138,100,70),(178,140,104))],
 'chiazza':[S[1],R((22,13,8),(50,32,19),(80,53,31),(110,77,46),(140,104,66),(178,142,98)),R((28,14,9),(64,34,21),(102,57,34),(138,82,50),(170,112,72),(206,154,108)),R((26,30,34),(56,62,68),(86,93,99),(114,121,126),(142,148,151),(178,183,184)),R((22,24,24),(52,56,56),(84,89,87),(116,121,117),(148,152,146),(188,191,182)),R((40,19,11),(84,42,23),(126,70,38),(164,100,58),(194,136,88),(224,178,130))],
 'fascia':[S[1],R((60,8,8),(120,20,16),(172,36,26),(206,62,42),(230,110,80),(250,190,160)),R((70,60,44),(126,114,90),(174,162,134),(210,200,174),(234,228,208),(252,250,240)),R((8,16,44),(18,36,84),(34,62,126),(58,94,164),(104,142,200),(178,204,236))]}
def vesti():return {f'veste.{n}.{k}':np.concatenate([np.asarray(r).round().astype('uint8'),np.full((11,1),255,'uint8')],1)[None] for n,v in VESTI.items() for k,r in enumerate(v)}
def segni(l,q):
    """I segni di un quadro come immagine: il numero sta nel rosso, il pacchetto tiene un colore per numero."""
    s=l[...,0].copy();s[q[...,0]==0]=255;v=np.zeros(s.shape+(4,),'uint8');v[...,0]=s;v[...,3]=np.where(s==255,0,255);return v
def pezzi(n):
    """Tutto cio' che riguarda un'arma: nome, immagine ritagliata, punto d'appoggio."""
    from PIL import Image
    v=[];uno=Image.new('RGBA',(1,1),(0,0,0,255));OX,OY=60,120;t,quadri,_=b.ARMI[n]
    def appoggia(nome,im):
        ys,xs=np.where(im[...,3]>0)
        if len(xs):x,y=xs.min(),ys.min();v.append((nome,im[y:ys.max()+1,x:xs.max()+1],480-(OX+x),540-(OY+y)))
    l=base(n);c=[a.colora(q) for q in l]
    for k,q,s in zip(quadri,l,b.alto(a.leggi(cartella/f'{n}--1.raw'))):appoggia(f'sg.{n}.{k}',segni(s,q))
    for z in range(FOGGE):
        f=cartella/f'{n}-{z}.raw'
        for k,q,d,s in zip(quadri,l,c,b.alto(a.leggi(f))):appoggia(f'sz.{n}.{z}.{k}',sopra(q,d,s))
        if z<3:x,y,_,_=b.punti(f);v.append((f'volata.{n}.{10+z}',uno,x-480,540-y))
    return v
def tutto():
    from serie042 import Pacco
    rendi();a.rendi(('mitra','pistola','fucile','rotante'));p=Pacco()
    with ProcessPoolExecutor(5) as x:                                                # un processo per arma; l'ordine resta quello delle armi
        for v in x.map(pezzi,b.ARMI):
            for q in v:p.metti(*q)
    for n,v in vesti().items():p.metti(n,v,0,0,False)
    p.scrivi(qui.parent/'data/serie/fogge.pak')
def foglio(uscita,n,quadro=0,taglio=None):
    from PIL import Image,ImageDraw
    q=base(n)[quadro];c=a.colora(q)
    with tempfile.TemporaryDirectory(dir=cartella) as d:
        e=compila(d);g=[]
        def uno(z):f=Path(d)/f'{z}.raw';subprocess.run(['nice',e,f,'3',str(b.ARMI[n][0]),str(z+10 if z>=0 else -1),str(quadro)],check=True);return b.alto(a.leggi(f))[0]
        with ThreadPoolExecutor(4) as x:l=list(x.map(uno,range(-1,FOGGE)))
    ys,xs=np.where(c[...,3]>0);x0,x1,y0,y1=taglio or (max(0,xs.min()-30),min(900,xs.max()+30),max(0,ys.min()-40),420);im=[('serie',c)]
    for z,s in enumerate(l[1:]):v=c.copy();o=sopra(q,c,s);k=o[...,3]>0;v[k]=o[k];im.append((str(z),v))
    s=segni(l[0],q);v=np.zeros_like(c);w=s[...,0];t=s[...,3]>0;v[...,3]=t*255;v[...,0]=np.where(w>=240,255,(w>>4&7)*30);v[...,1]=np.where(w>=240,240,(w&15)*13);v[...,2]=np.where(w>=240,60,(w>>7)*200);im.append(('segni',v))
    W,H=x1-x0,y1-y0;col=max(1,min(5,2000//W));f=Image.new('RGB',(W*col,(H+12)*-(-len(im)//col)),(92,84,78));d=ImageDraw.Draw(f)
    for i,(t,v) in enumerate(im):p=Image.fromarray(v[y0:y1,x0:x1]);f.paste(p,(i%col*W,i//col*(H+12)+12),p);d.text((i%col*W+4,i//col*(H+12)),t,fill='white')
    f.save(uscita);print(f.size)
if __name__=='__main__':
    v=sys.argv[1:]
    if v[:1]==['foglio']:cartella.mkdir(parents=True,exist_ok=True);foglio(v[1],v[2],int(v[3]) if len(v)>3 else 0)
    elif v[:1]==['rendi']:rendi(v[1:] or None)
    else:tutto()
