"""Il complesso visto di notte, per la mappa della spedizione: colora i plastici di notte050.cpp, aggiunge luna, nuvole e
insegne dei piani, sceglie i 256 colori della schermata. Scrive data/serie/notte.pak e data/palette/notte.pal (distribuibili).

  python3 strumenti/notte050.py            pochi secondi
  python3 strumenti/notte050.py foglio uscita.png
Le voci 235-252 della palette sono il cielo e le due dopo le stelle: il gioco le ridipinge secondo l'ora.
"""
from pathlib import Path
import subprocess,sys
import numpy as np
from scipy.spatial import cKDTree
import palette042 as pa
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent;build=qui.parent/'engine/build'
L,A,T,N=320,400,40,7;CIELO=235
NOMI=('castello','bunker','officine','cisterne','scalo');INSEGNE=('guarnigione','arsenale','corsia','caveau','buio','comando','bottega')
RAMPE=[None,R((12,14,28),(30,34,56),(56,62,88),(88,96,122),(128,138,162),(176,184,204)),R((10,12,24),(26,30,48),(48,54,76),(76,84,106),(112,120,142),(156,164,184)),R((12,10,16),(32,26,30),(56,46,44),(86,70,60),(118,98,82),(150,130,108)),
 R((14,18,28),(38,44,58),(68,76,90),(104,114,126),(146,156,166),(190,200,206)),R((18,10,18),(48,22,30),(86,38,40),(126,58,54),(164,88,78),(204,132,114)),R((10,12,26),(28,32,56),(50,56,88),(78,86,122),(112,122,158),(158,168,200)),
 R((8,12,20),(26,34,46),(48,60,76),(80,96,114),(126,144,160),(202,218,226)),R((14,10,12),(38,26,24),(68,46,36),(102,72,52),(138,104,74),(180,144,106)),R((34,42,78),(64,76,118),(100,114,156),(142,158,194),(186,200,226),(232,240,250)),
 R((110,54,18),(176,98,28),(230,150,48),(255,200,88),(255,230,150),(255,248,214)),R((110,22,8),(186,54,12),(240,104,24),(255,164,48),(255,214,102),(255,246,190)),R((8,40,30),(16,88,58),(34,140,84),(82,206,122),(150,244,170),(222,255,214)),
 R((6,12,18),(14,28,32),(24,46,46),(40,70,64),(62,96,82),(90,126,104)),R((4,4,10),(12,12,20),(24,24,34),(42,42,54),(70,70,82),(126,128,138)),R((32,14,10),(78,38,20),(128,70,34),(176,108,52),(214,156,88),(246,214,152)),
 R((14,10,12),(38,26,24),(68,46,36),(102,72,52),(138,104,74),(180,144,106)),R((56,60,66),(102,108,112),(146,152,152),(188,192,186),(222,224,214),(250,250,242)),R((14,20,20),(36,46,44),(62,76,68),(92,108,94),(126,142,122),(172,186,162)),
 R((8,10,22),(20,26,46),(40,50,76),(70,86,112),(120,142,162),(226,240,246)),R((48,26,8),(104,66,18),(162,112,34),(212,164,62),(244,212,110),(255,248,200)),R((4,16,24),(10,40,52),(20,74,88),(40,116,126),(88,168,170),(190,236,226))]
def compila():
    e=build/'notte050';build.mkdir(parents=True,exist_ok=True);s=[qui/n for n in ('notte050.cpp','solidi.hpp')]
    if not e.exists() or e.stat().st_mtime<max(q.stat().st_mtime for q in s):subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,s[0],'-pthread'],check=True)
    return e
def colora(d):
    """Dieci toni per materiale, a gradini netti: pixel art, non sfumature."""
    o=np.zeros(d.shape[:2]+(4,),'uint8')
    for m in range(1,len(RAMPE)):
        r=np.asarray(RAMPE[m],float)
        for c in (0,64):
            k=d[...,0]==m+c
            if not k.any():continue
            v=np.round(d[...,1][k]/255*11)/11*(len(r)-1);i=np.minimum(v.astype(int),len(r)-2);f=(v-i)[:,None];q=r[i]*(1-f)+r[i+1]*f
            if c:q=q*(1.42,1.06,.62)+(16,6,0)
            o[k]=np.c_[np.clip(q,0,255),np.full(k.sum(),255)]
    return o
def luna(n=46):
    y,x=np.mgrid[:n,:n]-(n-1)/2;r=np.hypot(x,y);R0=n/2-1;z=np.sqrt(np.clip(R0**2-r**2,0,None))/R0;v=.62+.30*z-.10*x/R0
    g=np.random.default_rng(5)
    for cx,cy,q,p in [(-7,-6,8,.17),(5,-9,5,.12),(8,4,7,.15),(-4,9,5,.11),(-13,3,4,.10),(1,0,3,.10),(12,-4,3,.09),(3,14,3,.09)]+[(*g.uniform(-15,15,2),g.uniform(1,2),.10) for _ in range(9)]:
        d=np.hypot(x-cx,y-cy);v-=p*(d<q);v+=p*.9*((d>=q)&(d<q+1)&(x-cx+y-cy>0))
    v=np.round(np.clip(v,0,1)*8)/8;c=np.array([54,62,92])*(1-v[...,None])+np.array([252,250,232])*v[...,None]
    return np.dstack([np.clip(c,0,255),np.where(r<=R0,255,0)]).astype('uint8')
def tutto():
    e=compila();o={}
    pr=[subprocess.Popen([e,build/f'notte050-{k}.raw','5',str(k)]) for k in range(6)]
    assert not any(p.wait() for p in pr)
    for k,n in enumerate(NOMI):o['notte.'+n]=colora(np.fromfile(build/f'notte050-{k}.raw','uint8').reshape(A,L,2))
    q=colora(np.fromfile(build/'notte050-5.raw','uint8').reshape(T*N,T,2))
    for k,n in enumerate(INSEGNE):o['insegna.'+n]=q[k*T:k*T+T]
    o['notte.luna']=luna();return o
def ritratti():
    """I comandanti a mezzo busto, dai loro stessi modelli."""
    import capi050 as ca,soldati049 as so
    nomi=[p[0] for p in ca.pose()];f=nomi.index('fermo');o={}
    for t,n in enumerate(ca.FIGURE):
        if n=='spogliato':continue
        if not ca.crudo(t).exists():ca.rendi(ca.crudo(t),t)
        r=ca.tavolozze(t)
        for k,v,x,y,q in so.leggi(ca.crudo(t)):
            if k==f and v==1:
                im=so.colora(q,r);im=im[:112];c=x;im=np.pad(im,((0,0),(60,60),(0,0)))[:,c+60-52:c+60+52];o['ritratto.'+n]=im
    import cisterne056 as ci
    import scalo057 as sc
    ci.ritratto(o);sc.ritratto(o);return o
def palette(o,voci=CIELO):
    c,p=[],[]
    for n,im in o.items():
        q=im[im[...,3]>0][:,:3];u,k=np.unique(q,axis=0,return_counts=True);c.append(u.astype(float));p.append(k**.6*(1.6 if n.startswith(('insegna','ritratto')) else 1.))
    c=np.vstack(c);w=np.concatenate(p);x=pa.lab(c);x[:,1:]*=1.27;fissi=pa.lab(np.array(pa.FISSI,float));fissi[:,1:]*=1.27
    r=np.random.default_rng(50);cent=list(fissi);d=cKDTree(np.array(cent)).query(x)[0]**2
    while len(cent)<voci:i=r.choice(len(x),p=d*w/(d*w).sum());cent.append(x[i]);d=np.minimum(d,((x-x[i])**2).sum(1))
    cent=np.array(cent)
    for _ in range(40):
        k=cKDTree(cent).query(x)[1];s=np.bincount(k,w,voci);m=s>0
        for j in range(3):cent[m,j]=np.bincount(k,w*x[:,j],voci)[m]/s[m]
        cent[:len(fissi)]=fissi
    e=cKDTree(cent).query(x)[0];cent[:,1:]/=1.27;out=np.round(pa.rgb(cent)).astype(int);out[:len(pa.FISSI)]=pa.FISSI
    print(len(x),'colori ->',voci,'voci, scarto medio OKLab',round(float((e*w).sum()/w.sum()),4))
    return np.vstack([out,np.tile([[255,0,255]],(256-voci,1))]).astype('uint8')
if __name__=='__main__':
    o={**tutto(),**ritratti()};p=palette(o)
    if sys.argv[1:2]==['foglio']:
        from PIL import Image
        s=Image.new('RGB',(1600,560),(10,14,34));x=0
        for k,n in enumerate(NOMI):im=Image.fromarray(o['notte.'+n]);s.paste(im,(k*320,0),im)
        for n,im in o.items():
            if n.startswith('notte.') and n!='notte.luna':continue
            im=Image.fromarray(im);s.paste(im,(x,410),im);x+=im.width+6
        s=s.resize((3200,1120),0);s.save(sys.argv[2])
    else:
        import serie042
        q=serie042.Pacco()
        for n,im in o.items():q.metti(n,im,0,0)
        q.scrivi(serie042.root/'data/serie/notte.pak');(serie042.root/'data/palette/notte.pal').write_bytes(p.tobytes())
