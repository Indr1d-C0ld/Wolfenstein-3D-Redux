"""Colora i comandanti di capi050.cpp con le stesse regole dei soldati e li mette in data/serie/capi.pak (distribuibile).

  python3 strumenti/capi050.py foglio uscita.png tipo posa [posa ...]      foglio di prova (VISTE=0,2,4 per poche viste)
  python3 strumenti/capi050.py                                            tutto, circa un minuto a PC libero
"""
from pathlib import Path
import os,subprocess,sys,tempfile
import soldati049 as so
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent;M=so.M
FIGURE=('castellano','spogliato','primario','fonditore')
LAMA=R((8,11,18),(24,31,46),(44,57,80),(70,87,114),(104,124,150),(150,168,186),(216,226,230))
COMUNI=dict(RUGGINE=R((38,18,10),(76,38,20),(116,62,32),(150,90,50),(184,124,78)),GEMMAV=R((6,34,14),(18,82,26),(44,138,36),(92,196,52),(168,238,96),(230,255,190)),OTTONE=R((48,30,8),(104,72,20),(160,118,38),(208,168,72),(248,222,140)),
 ACQUA=R((30,44,56),(70,96,112),(122,156,168),(182,212,216),(238,250,248)))
RAMPE=dict(
 castellano=dict(ELMO=LAMA,PANNO=R((20,20,26),(44,44,54),(70,70,82),(98,98,108),(128,126,132),(160,158,160),(196,194,190)),CALZONI=R((14,15,20),(32,34,42),(52,55,66),(76,80,92),(104,108,120),(138,142,150),(180,184,188)),CAPELLI=R((40,38,38),(82,80,78),(126,124,120),(170,168,162),(216,214,206))),
 primario=dict(PANNO=R((58,64,70),(104,112,114),(148,156,154),(188,194,188),(218,222,212),(238,240,230),(252,252,246)),CALZONI=R((18,18,24),(38,38,46),(58,58,68),(80,80,90),(106,106,116),(138,138,146),(176,176,180)),CAPELLI=R((66,62,60),(112,108,104),(160,156,150),(204,200,192),(242,240,232)),
   VERDE=R((8,22,18),(20,48,38),(36,78,60),(58,112,84),(90,148,112),(140,190,150)),TELA=R((70,76,88),(120,128,138),(168,176,182),(210,216,216),(244,246,240)),SANGUE=R((40,4,6),(82,10,12),(122,20,18),(156,44,34),(188,92,72))),
 fonditore=dict(PANNO=R((40,36,34),(78,72,66),(118,110,100),(156,148,134),(190,182,166),(216,210,194),(240,236,224)),CALZONI=R((14,18,26),(30,38,52),(48,60,78),(70,84,104),(96,112,130),(130,146,160),(172,186,194)),CUOIO=R((24,12,8),(54,28,16),(88,48,26),(124,72,40),(160,100,60),(200,142,96)),
   CAPELLI=R((46,16,8),(92,34,14),(140,58,22),(186,90,36),(226,136,66)),PELLE=R((50,22,16),(100,50,36),(150,84,60),(192,122,90),(222,162,124),(244,202,168)),STIVALE=R((14,9,8),(32,21,17),(54,37,30),(82,59,48),(116,88,74),(156,128,112),(206,184,168))))
RAMPE['spogliato']=RAMPE['castellano']
def tavolozze(t):
    r=so.tavolozze(1)
    for n,v in {**COMUNI,**RAMPE[FIGURE[t]]}.items():r[M[n]]=v
    return r
def compila():
    e=qui.parent/'engine/build/capi050';e.parent.mkdir(parents=True,exist_ok=True);s=[qui/n for n in ('capi050.cpp','capi050.hpp','soldati049.cpp','solidi.hpp')]
    if not e.exists() or e.stat().st_mtime<max(q.stat().st_mtime for q in s):subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-o',e,s[0],'-pthread'],check=True)
    return e
def pose():return [l.split() for l in subprocess.run([compila(),'elenco'],check=True,capture_output=True,text=True).stdout.splitlines()]
def rendi(uscita,tipo,quali=(),fili=so.FILI):subprocess.run([compila(),uscita,str(fili),str(tipo),*quali],check=True)
def crudo(t):return qui.parent/f'engine/build/capi050-{FIGURE[t]}.raw'
def metti(pacco):
    e=compila();nomi=[p[0] for p in pose()]
    for t,n in enumerate(FIGURE):
        if not crudo(t).exists() or crudo(t).stat().st_mtime<e.stat().st_mtime:rendi(crudo(t),t)
        r=tavolozze(t)
        for k,v,x,y,q in so.leggi(crudo(t)):pacco.metti(f'n.{n}.{nomi[k]}.{v}',so.colora(q,r),x,y)
if __name__=='__main__':
    if sys.argv[1:2]==['foglio']:
        from PIL import Image,ImageDraw
        with tempfile.TemporaryDirectory() as d:rendi(Path(d)/'o.raw',sys.argv[3],sys.argv[4:]);l=list(so.leggi(Path(d)/'o.raw'))
        nomi=[n[0] for n in pose()];r=tavolozze(int(sys.argv[3]));C=len({q[1] for q in l});W,H=int(os.environ.get('LARGO',230)),300;Z=int(os.environ.get('ZOOM',1))
        s=Image.new('RGB',(C*W,-(-len(l)//C)*H),(70,80,95))
        for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(so.colora(q,r));s.paste(im,(i%C*W+W//2-x,i//C*H+H-14-y),im)
        s=s.resize((s.width*Z,s.height*Z),0);t=ImageDraw.Draw(s)
        for i,q in enumerate(l):t.text((i%C*W*Z+4,i//C*H*Z+2),f'{nomi[q[0]]} {q[1]}',fill='white')
        s.save(sys.argv[2]);print(s.size)
    else:
        import serie042
        p=serie042.Pacco();metti(p);p.scrivi(serie042.root/'data/serie/capi.pak')
