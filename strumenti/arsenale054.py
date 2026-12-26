"""L'arsenale: quattro armi nuove in mano, i pezzi montati su tutte e otto, gli oggetti a terra, le vampe e il fuoco. Scrive data/serie/arsenale.pak.
  arsenale054.py                 rende cio' che manca o che e' cambiato e scrive il pacchetto
  arsenale054.py rifai mani|terra   rifa' tutto quel gruppo
Le mani e i colori delle armi sono di arma043; i modelli a terra stanno in terra054.hpp, il banco e' quello di oggetti044.cpp."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os,struct,subprocess,sys,tempfile
import numpy as np
import arma043 as a
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent;cartella=qui.parent/'engine/build/arsenale054'
a.RAMPE+=[R((40,6,6),(92,14,12),(150,26,18),(196,48,30),(228,92,62),(252,176,140)),R((40,32,22),(86,72,50),(134,116,84),(176,158,120),(208,194,160),(238,230,206)),R((70,62,50),(122,112,92),(170,160,136),(208,200,176),(232,226,206),(252,250,238))]   # ROSSO, CORDA, AVORIO
# arma -> (tipo nei modelli, quadri, pezzi che le si adattano: gli stessi di adatto() in armi.cpp)
def q(*v):return [n if isinstance(n,str) else f'{n[0]}{i}' for n in v for i in ([0] if isinstance(n,str) else range(n[1]))]
ARMI={'mitra':(0,a.ARMI['mitra'],(1,2,3,4,5,6)),'pistola':(1,a.ARMI['pistola'],(1,3,4,5,6)),'fucile':(2,a.ARMI['fucile'],(1,2,3,5,6)),'rotante':(3,a.ARMI['rotante'],(1,2,5,6)),
      'doppietta':(6,q('ferma','colpo0','colpo1',('carica',24)),(2,3,5,6)),'balestra':(7,q('ferma','colpo0','colpo1','vuota',('carica',24)),(1,2,3,6)),
      'segnale':(8,q('ferma','colpo0','colpo1','vuota',('carica',20)),(1,3,6)),'fiamme':(9,q('ferma','colpo0','colpo1',('carica',24)),(1,5,6))}
SORGENTI=[qui/n for n in ('arsenale054.cpp','arsenale054.hpp','arma043.cpp')]
def compila(nome,dove):
    e=Path(dove)/nome;subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/f'{nome}.cpp','-pthread'],check=True);return e
def rendi(rifare=False,fili=max(4,(os.cpu_count() or 4)//2)):
    """Un file per arma e pezzo. Quattro lavori alla volta, due fili ciascuno in piu': sul computer c'e' anche altro."""
    cartella.mkdir(parents=True,exist_ok=True);recente=max(s.stat().st_mtime for s in SORGENTI)
    lavori=[(n,p) for n,(t,_,pezzi) in ARMI.items() for p in ((0,)+pezzi if t>5 else pezzi)]
    lavori=[(n,p) for n,p in lavori if rifare or not (f:=cartella/f'{n}-{p}.raw').exists() or f.stat().st_mtime<recente]
    if not lavori:return
    with tempfile.TemporaryDirectory(dir=cartella) as d:
        e=compila('arsenale054',d)
        def uno(k):
            n,p=k;f=Path(d)/f'{n}-{p}.raw';subprocess.run(['nice',e,f,str(max(2,fili//4)),str(ARMI[n][0]),str(p)],check=True);f.replace(cartella/f.name);print(n,p,flush=True)
        with ThreadPoolExecutor(4) as x:list(x.map(uno,lavori))
def punti(f):return struct.unpack('<4i',Path(f).read_bytes()[-16:])
def alto(l,righe=420):                                              # i quadri di arma043 cominciano alla riga 230 dello schermo e finiscono sotto; questi vanno da 120 a 540
    if l.shape[1]==righe:return l
    v=np.zeros((len(l),righe)+l.shape[2:],'uint8');v[:,110:]=l[:,:righe-110];return v
LENTE=len(a.RAMPE);a.RAMPE.append(R((4,10,20),(10,28,52),(22,58,92),(52,108,144),(120,180,204),(232,250,252)))          # il vetro dei mirini: non segue la finitura
def monta(b,s):
    """Il pezzo sopra l'arma. Un pezzo aggiunge e basta: dove dice vuoto (il raggio radente ha finito i passi) vale l'arma. Via i fili fuori dalla sagoma, chiusi quelli in cui l'arma traspare dentro il pezzo."""
    d=(s[...,0]!=255)&~((s[...,0]==0)&(b[...,0]>0));f=~d&~a.saldo(~d);v=np.where(d[...,None],s,b)
    for y,x in ((0,1),(1,0),(0,-1),(-1,0)):
        k=f&np.roll(d,(y,x),(0,1));v[k]=np.roll(v,(y,x),(0,1))[k];f=f&~k
    pieno=v[...,0]>0;v[pieno&~a.saldo(pieno)&(b[...,0]==0)]=0;c=d&(v[...,0]>0)&~a.saldo(d&(v[...,0]>0));v[c]=b[c];return v
def vetro(s):
    """La lente: scura in basso, un riflesso ad arco in alto a sinistra, due fili in croce."""
    m=s[...,0]==9
    if m.sum()<12:return s
    y,x=np.where(m);r=max(2.,(x.max()-x.min()+1)/2);u=(x-(x.max()+x.min())/2)/r;v=(y-(y.max()+y.min())/2)/r;e=np.hypot(u,v);t=.40-.20*v-.10*u
    t=np.where((e>.58)&(e<.80)&(u+v<-.55),.95,t);t=np.where((e<.30)&(u-v>.05)&(e>.12),t+.10,t);t=np.where(e>.90,.10,t)
    if r>9:t=np.where(((abs(u)<.7/r)|(abs(v)<.7/r))&(e<.90),.06,t)
    s=s.copy();s[y,x,0]=LENTE;s[y,x,1]=np.clip(t,0,1)*255;return s
def mani(pacco):
    from PIL import Image
    rendi();vecchie=a.rendi(('mitra','pistola','fucile','rotante'));uno=Image.new('RGBA',(1,1),(0,0,0,255));OX,OY=60,120
    for n,(tipo,quadri,pezzi) in ARMI.items():
        base=alto(a.leggi(vecchie[n] if tipo<6 else cartella/f'{n}-0.raw'));base=np.stack([a.pulita(b) for b in base]) if tipo<6 else base;assert len(base)==len(quadri),(n,len(base));tinte=[a.colora(b) for b in base]
        def appoggia(nome,im):
            ys,xs=np.where(im[...,3]>0)
            if not len(xs):return
            x,y=xs.min(),ys.min();pacco.metti(nome,im[y:ys.max()+1,x:xs.max()+1],480-(OX+x),540-(OY+y))
        if tipo>5:
            for k,c in zip(quadri,tinte):appoggia(f'arma.{n}.{k}',c)
            x,y,mx,my=punti(cartella/f'{n}-0.raw');pacco.metti('volata.'+n,uno,x-480,540-y)
            if tipo==9:pacco.metti('ago.'+n,uno,mx-480,540-my)
        for p in pezzi:
            f=cartella/f'{n}-{p}.raw'
            for k,b,c,s in zip(quadri,base,tinte,alto(a.leggi(f))):
                s=vetro(s) if p==3 else s;insieme=a.colora(monta(b,s));cambia=np.any(insieme!=c,2);insieme[~cambia]=0;appoggia(f'pz.{n}.{p}.{k}',insieme)
            if p in (4,5):x,y,_,_=punti(f);pacco.metti(f'volata.{n}.{p}',uno,x-480,540-y)
if __name__=='__main__':
    v=sys.argv[1:]
    if v[:1]==['rifai'] and 'mani' in v:rendi(True)
    if v[:1]==['mani']:rendi();sys.exit()
    import terra054,fuoco054
    from serie042 import Pacco
    p=Pacco();mani(p);terra054.metti(p,'terra' in v);fuoco054.metti(p);p.scrivi(qui.parent/'data/serie/arsenale.pak')
