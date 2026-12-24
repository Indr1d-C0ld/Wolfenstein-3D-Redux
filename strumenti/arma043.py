"""Colora i quadri di arma043.cpp: una tavolozza a gradini per materiale, contorni scuri dove cambia il pezzo."""
from pathlib import Path
import os,struct,subprocess,tempfile
import numpy as np
from guardia043 import rampa
qui=Path(__file__).resolve().parent
# materiali: acciaio, bachelite, pelle, manica, ottone, canna, polsino, legno, turchese, feldgrau, lama
RAMPE=[None,rampa((10,12,16),(28,32,40),(52,59,70),(82,91,102),(122,132,140),(172,180,182),(236,238,230)),rampa((16,8,8),(40,20,16),(72,36,24),(110,58,34),(156,90,52),(214,150,98)),
       rampa((58,26,18),(112,58,40),(164,96,68),(204,138,100),(232,176,136),(250,214,182)),rampa((12,16,22),(28,36,46),(48,60,72),(74,88,100),(106,120,130),(146,158,162)),
       rampa((74,40,10),(140,90,26),(206,150,54),(244,208,112),(255,246,206)),rampa((6,7,10),(18,20,26),(36,40,48),(62,68,78),(104,112,120),(176,184,186)),rampa((14,14,18),(34,34,40),(58,56,60),(88,84,84),(124,118,112)),
       rampa((28,14,8),(64,33,17),(102,57,28),(144,86,43),(188,124,67),(232,182,118)),rampa((6,20,26),(10,50,58),(16,88,96),(34,132,138),(92,184,184),(222,248,240)),
       rampa((14,18,16),(34,42,36),(58,70,58),(86,100,80),(122,136,110),(182,192,160)),rampa((16,20,26),(44,52,62),(80,92,104),(124,138,148),(178,190,196),(246,250,246))]
def leggi(f):
    b=Path(f).read_bytes();assert b[:4]==b'OFA1';l,a,n=struct.unpack_from('<3i',b,4);return np.frombuffer(b,'uint8',l*a*n*2,16).reshape(n,a,l,2)
def bocca(f):return struct.unpack('<2i',Path(f).read_bytes()[-8:])
def saldo(d):
    """Una maschera senza i fili larghi un punto: sono raggi radenti contati per sbaglio, non fanno parte dell'arma."""
    giu=lambda m,y,x:np.roll(m,(y,x),(0,1));q=d&giu(d,-1,0)&giu(d,0,-1)&giu(d,-1,-1);q|=giu(q,1,0);q|=giu(q,0,1);w=q.copy()
    for y in (-1,0,1):
        for x in (-1,0,1):w|=giu(q,y,x)
    return d&w
def pulita(q):
    m=q[...,0]>0;v=q.copy();v[m&~saldo(m)]=0;return v
def colora(q):
    m,t=q[...,0].astype(int),q[...,1]/255.;v=t.copy()
    giu=lambda a,dy,dx:np.roll(a,(dy,dx),(0,1))
    for dy,dx,k in ((0,1,.62),(1,0,.62),(0,-1,.62),(-1,0,.80)):
        o=giu(m,dy,dx);bordo=(m!=o)&(m>0)
        # il contorno sta dentro il pezzo piu' chiaro, e verso il vuoto e' piu' marcato
        v[bordo]=np.minimum(v[bordo],t[bordo]*np.where(o[bordo]==0,.45,k))
    out=np.zeros(m.shape+(4,),'uint8')
    for k in range(1,len(RAMPE)):
        s=m==k;g=np.clip(v[s],0,1);out[s,:3]=RAMPE[k][np.round(g*10).astype(int)];out[s,3]=255
    return out
ARMI={'mitra':['ferma','colpo0','colpo1']+[f'carica{i}' for i in range(24)],
      'pistola':['ferma','colpo0','colpo1']+[f'carica{i}' for i in range(18)],
      'fucile':['ferma','colpo0','colpo1']+[f'ciclo{i}' for i in range(12)]+[f'carica{i}' for i in range(22)],
      'rotante':['ferma','gira1','gira2','gira3']+[f'carica{i}' for i in range(24)],
      'coltello':[f'taglio{i}' for i in range(12)],
      'granata':[f'lancia{i}' for i in range(12)]}
def rendi(quali=None,fili=max(2,(os.cpu_count() or 4)//6)):
    """Un file di quadri per arma, in parallelo. Si rifanno (un minuto o due) solo quando cambia il modello."""
    cartella=qui.parent/'engine/build';sorgente=qui/'arma043.cpp';cartella.mkdir(parents=True,exist_ok=True)
    fatti={n:cartella/f'arma043-{n}.raw' for n in ARMI};rifare=[n for n in quali or ARMI if not fatti[n].exists() or fatti[n].stat().st_mtime<sorgente.stat().st_mtime]
    if rifare:
        with tempfile.TemporaryDirectory() as d:
            e=Path(d)/'arma043';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-o',e,sorgente,'-pthread'],check=True)
            v=[(n,subprocess.Popen([e,Path(d)/f'{n}.raw',str(fili),'-1',str(list(ARMI).index(n))])) for n in rifare]
            for n,q in v:assert q.wait()==0,n;fatti[n].write_bytes((Path(d)/f'{n}.raw').read_bytes())
    return fatti
def metti(pacco):
    """arma.<modello>.<quadro>, ritagliati: il punto di appoggio e' il centro in basso dello schermo 960 x 540."""
    from PIL import Image
    for n,f in rendi().items():
        l=leggi(f);ox,oy=(60,230) if l.shape[2]==900 else (0,80);assert len(l)==len(ARMI[n]),(n,len(l))
        for k,q in zip(ARMI[n],l):
            q=colora(pulita(q) if ox else q);ys,xs=np.where(q[...,3]>0)
            if not len(xs):pacco.metti(f'arma.{n}.{k}',Image.new('RGBA',(1,1)),0,0);continue      # la mano e' ancora fuori dallo schermo
            x,y=xs.min(),ys.min();pacco.metti(f'arma.{n}.{k}',q[y:ys.max()+1,x:xs.max()+1],480-(ox+x),540-(oy+y))
        x,y=bocca(f);pacco.metti('volata.'+n,Image.new('RGBA',(1,1),(0,0,0,255)),x-480,540-y)
if __name__=='__main__':
    from PIL import Image
    import sys
    q=leggi(sys.argv[1]);W=min(4,len(q));H=(len(q)+W-1)//W;s=Image.new('RGB',(700*W,340*H),(92,84,78))
    for i,f in enumerate(q):im=Image.fromarray(colora(f)[-340:,140:840]);s.paste(im,(i%W*700,i//W*340),im)
    if q.shape[2]==960:                                                                 # coltello e granata: schermi interi a meta'
        s=Image.new('RGB',(480*W,270*H),(92,84,78))
        for i,f in enumerate(q):
            v=Image.new('RGBA',(960,540));v.paste(Image.fromarray(colora(f)),(0,80));v=v.resize((478,269),0);s.paste(v,(i%W*480,i//W*270),v)
    if len(q)==1:s=s.resize((2100,1020),0)
    s.save(sys.argv[2])
