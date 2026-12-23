"""Colora gli uomini di soldati049.cpp: una tavolozza per tipo, undici toni per materiale, contorni scuri dove cambia il pezzo.

  python3 strumenti/soldati049.py foglio uscita.png tipo posa [posa ...]      foglio di prova (VISTE=0,2,4 per poche viste)
"""
from pathlib import Path
import os,struct,subprocess,sys,tempfile
import numpy as np
import oggetti044 as og
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent
TIPI=('guardia','ss','ufficiale','mutante')
MAT='NIENTE FERRO ACCIAIO TURCHESE ORO RAME VERDE ROSSO BLU MARMO PIETRA LEGNOX LEGNOY LEGNOZ SCUROX SCUROY COTTO FOGLIA PAGLIA OSSO SANGUE ACQUA LUCE BRACE STOFFA CERAMICA PELLE CAPELLI GEMMAB GEMMAR GEMMAV OTTONE CARNE RUGGINE CUOIO NERO FULVO MANTO FELDGRAU PANNO CALZONI ELMO STIVALE COPRICAPO FASCIA ARMA TELA VAMPA SUOLA'.split()
M={n:i for i,n in enumerate(MAT)}
NERO_STIVALE=R((5,5,8),(14,14,19),(27,27,34),(46,47,56),(76,78,90),(124,128,140),(188,192,200))
COMUNI=dict(ACCIAIO=R((40,42,46),(92,96,100),(150,154,156),(204,208,206),(246,248,242)),ARMA=R((8,9,12),(26,29,35),(50,55,63),(82,89,98),(124,132,139),(178,186,188),(236,238,230)),
 PELLE=R((58,26,18),(112,58,40),(164,96,68),(204,138,100),(232,176,136),(250,214,182)),CUOIO=R((8,8,10),(22,20,22),(40,36,36),(66,58,54),(104,92,84),(160,146,132)),STIVALE=NERO_STIVALE,NERO=R((4,4,6),(12,12,16),(26,26,32),(52,54,62),(110,114,124),(190,194,200)),
 SANGUE=R((44,2,4),(94,6,8),(142,12,12),(188,26,20),(226,62,44)),CAPELLI=R((70,44,14),(126,86,28),(178,132,52),(218,178,86),(246,220,142)),ORO=R((58,32,8),(120,76,18),(182,128,36),(226,180,72),(252,226,140),(255,250,214)),
 VAMPA=R((112,22,8),(168,42,12),(216,78,16),(244,128,28),(255,184,62),(255,226,128),(255,248,206),(255,255,246)))
RAMPE={
 'guardia':dict(PANNO=R((26,17,12),(58,38,24),(94,64,38),(128,90,54),(160,117,72),(190,146,94),(220,182,130)),ELMO=R((16,19,20),(38,43,43),(64,71,68),(94,102,95),(128,136,124),(168,175,160),(222,226,212)),STIVALE=R((6,7,12),(15,17,27),(27,31,46),(44,51,72),(72,82,108),(120,134,160),(188,200,218)),CAPELLI=R((34,16,8),(78,42,18),(122,72,30),(164,106,48),(202,146,76),(238,196,124))),
 'ss':dict(PANNO=R((9,12,26),(20,27,54),(33,45,86),(50,66,118),(74,94,148),(108,130,176),(154,172,204)),COPRICAPO=R((5,6,12),(14,17,28),(26,31,48),(42,50,72),(66,78,102),(108,122,144)),FASCIA=R((4,5,9),(10,12,20),(18,21,33),(30,35,50),(50,58,76),(84,94,112))),
 'ufficiale':dict(PANNO=R((34,36,40),(74,77,80),(116,118,116),(154,155,148),(190,189,178),(220,218,206),(246,244,234)),COPRICAPO=R((8,10,20),(20,25,42),(36,45,70),(58,70,98),(90,104,130),(142,154,172)),FASCIA=R((30,4,6),(80,10,12),(132,20,20),(178,36,30),(214,78,58),(248,176,140))),
 'mutante':dict(PANNO=R((10,16,8),(24,38,16),(42,62,26),(64,88,38),(92,118,56),(128,150,84),(172,188,124)),CALZONI=R((9,10,11),(23,25,26),(40,43,43),(60,64,62),(86,90,86),(120,124,116),(160,162,150)),CAPELLI=R((4,4,6),(12,12,15),(22,22,26),(36,36,42),(58,58,66),(96,96,104)),
   PELLE=R((26,28,30),(58,62,60),(92,98,92),(128,134,124),(164,168,154),(200,202,186),(232,232,216)),SANGUE=R((26,4,32),(60,10,70),(100,22,112),(144,48,152),(196,104,196)),STIVALE=R((8,8,9),(20,20,21),(36,36,36),(56,56,54),(84,82,78),(122,118,110)))}
def tavolozze(tipo):
    r=list(og.RAMPE)+[None]*(len(MAT)-len(og.RAMPE))
    for n,v in {**COMUNI,**RAMPE[TIPI[tipo]]}.items():r[M[n]]=v
    if r[M['CALZONI']] is None:r[M['CALZONI']]=r[M['PANNO']]
    return r
CARNE=(M['PELLE'],M['CAPELLI']);STOFFE=(M['PANNO'],M['CALZONI'])
def colora(q,rampe):
    m,t=q[...,0].astype(int),q[...,1]/255.;m=np.pad(m,1);t=np.pad(t,1);v=t.copy()
    luci=np.isin(m,(M['VAMPA'],M['SANGUE']));piccoli=np.isin(m,[M[n] for n in ('OSSO','BLU','ROSSO','ORO','ACCIAIO')])
    for dy,dx,k in ((0,1,.70),(1,0,.70),(0,-1,.60),(-1,0,.60)):                     # il vicino a sinistra, sopra, a destra, sotto: luce da sinistra in alto
        o=np.roll(m,(dy,dx),(0,1));fuori=(o==0)&(m>0)&~luci;v[fuori]=np.minimum(v[fuori],t[fuori]*(.72 if k==.70 else .46))
        altro=(m!=o)&(m>0)&(o>0)&~luci&~piccoli&~np.isin(o,[M[n] for n in ('OSSO','BLU','NERO','SANGUE','VAMPA')])&~(np.isin(m,STOFFE)&np.isin(o,STOFFE))
        v[altro]=np.minimum(v[altro],t[altro]*np.where(np.isin(m[altro],CARNE),.80,k))
    m,v=m[1:-1,1:-1],v[1:-1,1:-1];out=np.zeros(m.shape+(4,),'uint8')
    for k in np.unique(m[m>0]):s=m==k;out[s,:3]=rampe[k][np.round(np.clip(v[s],0,1)*10).astype(int)];out[s,3]=255
    return out
def leggi(f):
    b=Path(f).read_bytes();assert b[:4]==b'OFO1';n,=struct.unpack_from('<i',b,4);p=8
    for _ in range(n):k,v,l,a,x,y=struct.unpack_from('<6i',b,p);p+=24;yield k,v,x,y,np.frombuffer(b,'uint8',l*a*2,p).reshape(a,l,2);p+=l*a*2
FILI=max(2,(os.cpu_count() or 4)*2//3)
def compila():
    e=qui.parent/'engine/build/soldati049';e.parent.mkdir(parents=True,exist_ok=True);s=[qui/'soldati049.cpp',qui/'solidi.hpp']
    if not e.exists() or e.stat().st_mtime<max(q.stat().st_mtime for q in s):subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-o',e,s[0],'-pthread'],check=True)
    return e
def pose():return [l.split() for l in subprocess.run([compila(),'elenco'],check=True,capture_output=True,text=True).stdout.splitlines()]
def rendi(uscita,tipo,quali=(),fili=FILI):subprocess.run([compila(),uscita,str(fili),str(tipo),*quali],check=True)
def crudo(t):return qui.parent/f'engine/build/soldati049-{TIPI[t]}.raw'
def prepara(quali=range(4)):
    """Rende i tipi che mancano o sono piu' vecchi del modello, tutti insieme: circa un minuto."""
    from concurrent.futures import ThreadPoolExecutor
    e=compila();da_fare=[t for t in quali if not crudo(t).exists() or crudo(t).stat().st_mtime<e.stat().st_mtime]
    if da_fare:
        with ThreadPoolExecutor(len(da_fare)) as g:list(g.map(lambda t:rendi(crudo(t),t,(),max(2,FILI//len(da_fare))),da_fare))
def metti(pacco):
    """n.<tipo>.<posa>.<vista>, con le viste contate in sedicesimi di giro: i gesti brevi hanno solo quelle pari."""
    prepara();nomi=[p[0] for p in pose()]
    for t,tipo in enumerate(TIPI):
        r=tavolozze(t)
        for k,v,x,y,q in leggi(crudo(t)):pacco.metti(f'n.{tipo}.{nomi[k]}.{v}',colora(q,r),x,y)
if __name__=='__main__' and sys.argv[1:2]==['foglio']:
    from PIL import Image,ImageDraw
    with tempfile.TemporaryDirectory() as d:rendi(Path(d)/'o.raw',sys.argv[3],sys.argv[4:]);l=list(leggi(Path(d)/'o.raw'))
    nomi=[n[0] for n in pose()];r=tavolozze(int(sys.argv[3]));C=len({q[1] for q in l});W,H=int(os.environ.get('LARGO',150)),270;Z=int(os.environ.get('ZOOM',1))
    s=Image.new('RGB',(C*W,-(-len(l)//C)*H),(70,80,95))
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(colora(q,r));s.paste(im,(i%C*W+W//2-x,i//C*H+H-10-y),im)
    s=s.resize((s.width*Z,s.height*Z),0);t=ImageDraw.Draw(s)
    for i,q in enumerate(l):t.text((i%C*W*Z+4,i//C*H*Z+2),f'{nomi[q[0]]} {q[1]}',fill='white')
    s.save(sys.argv[2]);print(s.size)
