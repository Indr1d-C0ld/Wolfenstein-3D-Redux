"""Colora i quadri di oggetti044.cpp: undici toni per materiale, contorni scuri dove cambia il pezzo."""
from pathlib import Path
import os,struct,subprocess,sys,tempfile
import numpy as np
from guardia043 import rampa
qui=Path(__file__).resolve().parent
NOMI={3:'fusto',4:'tavola',5:'piantana',6:'lampadario',7:'appeso',8:'ciotola',9:'colonna',10:'alberello',11:'scheletro',12:'lavabo',13:'spighe',14:'giara',15:'tavolo',16:'lume',17:'pentole',18:'armatura',19:'gabbia',20:'gabbia_ossa',
      21:'ossa',22:'chiave_oro',23:'chiave_arg',24:'branda',25:'vaso',26:'pasto',27:'cura',28:'caricatore',29:'mitra',30:'rotante',31:'croce',32:'calice',33:'scrigno',34:'corona',35:'vita',36:'resti',37:'botte',38:'pozzo',39:'pozzo_secco',
      41:'stendardo',43:'macerie',47:'stufa',48:'lance',49:'rampicanti',
      50:'pistola',51:'fucile',52:'cassa',53:'cassa_aperta',54:'cartucce',55:'modulo',56:'siero',57:'mappa',58:'medaglia',
      60:'cane_fermo',61:'cane_passo0',62:'cane_passo1',63:'cane_passo2',64:'cane_passo3',65:'cane_passo4',66:'cane_passo5',67:'cane_mira',68:'cane_fuoco0',69:'cane_fuoco1',70:'cane_dolore',71:'cane_cade0',72:'cane_cade1',73:'cane_cade2',74:'granata',75:'granata_volo'}
R=rampa
LEGNO=R((26,13,8),(62,33,17),(100,57,29),(140,85,44),(182,120,66),(224,172,110));SCURO=R((18,10,8),(42,24,15),(70,42,26),(100,64,40),(134,92,58),(178,134,90))
# nello stesso ordine dei materiali di oggetti044.cpp
RAMPE=[None,R((8,9,12),(24,27,33),(46,50,58),(74,80,88),(112,120,126),(172,180,180)),R((14,17,22),(42,48,58),(78,87,98),(120,131,141),(170,181,187),(240,244,240)),
 R((6,22,28),(12,54,62),(20,92,100),(40,136,142),(96,186,186),(214,244,236)),R((52,26,6),(112,64,12),(172,112,24),(220,164,48),(246,212,104),(255,250,204)),R((36,14,8),(88,38,18),(142,68,30),(190,104,50),(228,152,86),(255,218,164)),
 R((6,20,10),(14,50,22),(26,84,36),(46,120,52),(92,164,82),(196,226,158)),R((30,4,6),(80,10,12),(132,20,20),(178,36,30),(214,78,58),(248,176,140)),R((6,10,34),(16,28,78),(30,52,124),(54,86,168),(104,142,208),(214,232,250)),
 R((38,38,44),(84,84,90),(130,130,132),(172,172,168),(208,208,200),(244,244,234)),R((22,22,26),(56,56,60),(92,92,92),(130,129,124),(168,166,156),(212,210,196)),
 LEGNO,LEGNO,LEGNO,SCURO,SCURO,R((40,16,10),(92,42,24),(146,72,40),(186,104,62),(216,144,96),(244,198,154)),R((6,18,8),(16,46,16),(34,80,24),(62,116,36),(108,156,56),(178,206,104)),R((40,22,10),(92,56,26),(140,92,46),(182,130,72),(214,172,108),(244,218,164)),
 R((42,34,28),(94,80,64),(146,130,104),(188,174,144),(218,208,180),(246,240,220)),R((26,2,4),(66,6,8),(108,12,12),(148,22,18),(190,48,36),(244,150,120)),R((8,18,34),(18,44,68),(34,76,104),(62,114,140),(120,170,186),(222,242,244)),
 R((150,84,20),(206,132,36),(242,182,70),(255,218,124),(255,240,182),(255,254,234)),R((48,8,4),(116,22,6),(184,52,10),(232,104,22),(252,172,58),(255,236,150)),R((20,24,26),(44,52,54),(70,80,80),(98,108,104),(130,138,130),(176,182,168)),
 R((62,62,70),(112,114,122),(160,162,166),(200,202,200),(228,230,224),(252,252,244)),R((58,26,18),(112,58,40),(164,96,68),(204,138,100),(232,176,136),(250,214,182)),R((34,16,8),(78,42,18),(122,72,30),(164,106,48),(202,146,76),(238,196,124)),
 R((6,12,52),(14,34,108),(30,68,172),(64,118,220),(134,180,246),(236,246,255)),R((44,2,8),(104,6,16),(168,16,26),(216,48,48),(246,120,104),(255,232,218)),R((2,34,16),(8,78,36),(20,128,56),(60,176,86),(136,220,140),(236,255,226)),
 R((58,32,10),(112,68,20),(162,108,38),(202,150,62),(232,194,110),(252,238,190)),R((44,18,8),(98,46,18),(150,80,34),(194,118,58),(222,158,92),(246,206,148)),R((28,12,8),(66,30,16),(104,50,24),(142,74,36),(178,106,58),(210,150,98)),
 R((14,9,8),(36,23,18),(60,40,30),(88,60,44),(120,86,64),(168,130,100)),R((4,4,6),(8,8,12),(14,14,18),(22,22,28),(34,34,40),(52,52,58)),
 R((40,22,11),(86,53,27),(132,87,47),(174,123,71),(208,161,104),(242,214,164)),R((7,7,9),(18,18,20),(32,31,32),(50,47,46),(78,72,66),(126,116,102)),R((14,18,16),(34,42,36),(58,70,58),(86,100,80),(122,136,110),(182,192,160))]
METALLI={1,2,3,4,5,31}
def leggi(f):
    b=Path(f).read_bytes();assert b[:4]==b'OFO1';n,=struct.unpack_from('<i',b,4);p=8
    for _ in range(n):
        k,v,l,a,x,y=struct.unpack_from('<6i',b,p);p+=24;yield k,v,x,y,np.frombuffer(b,'uint8',l*a*2,p).reshape(a,l,2);p+=l*a*2
def colora(q):
    m,t=q[...,0].astype(int),q[...,1]/255.;v=t.copy()
    for dy,dx,k in ((0,1,.66),(1,0,.66),(0,-1,.66),(-1,0,.82)):
        o=np.roll(m,(dy,dx),(0,1));bordo=(m!=o)&(m>0)&(m!=22)
        v[bordo]=np.minimum(v[bordo],t[bordo]*np.where(o[bordo]==0,.50,np.where(np.isin(m[bordo],(28,29,30)),.8,np.where(np.isin(m[bordo],(36,37))&np.isin(o[bordo],(36,37)),.95,k))))
    out=np.zeros(m.shape+(4,),'uint8')
    for k in np.unique(m[m>0]):s=m==k;out[s,:3]=RAMPE[k][np.round(np.clip(v[s],0,1)*10).astype(int)];out[s,3]=255
    return out
def rendi(numeri=(),fili=max(2,(os.cpu_count() or 4)//2)):
    """Rende i modelli e tiene i quadri in engine/build. Con dei numeri rifa' solo quelli e lascia gli altri com'erano."""
    fatto=qui.parent/'engine/build/oggetti044.raw';fatto.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as d:
        e=Path(d)/'oggetti044';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-o',e,qui/'oggetti044.cpp','-pthread'],check=True)
        subprocess.run([e,Path(d)/'o.raw',str(fili),*map(str,numeri)],check=True);nuovi=list(leggi(Path(d)/'o.raw'))
    if numeri:nuovi=sorted([q for q in leggi(fatto) if q[0] not in numeri]+nuovi,key=lambda q:q[:2])
    with open(fatto,'wb') as f:
        f.write(b'OFO1'+struct.pack('<i',len(nuovi)))
        for k,v,x,y,q in nuovi:f.write(struct.pack('<6i',k,v,q.shape[1],q.shape[0],x,y)+q.tobytes())
def quadri():
    """Tutte le viste. Si rifanno (circa un minuto) solo quando cambia il modello."""
    fatto=qui.parent/'engine/build/oggetti044.raw'
    if not fatto.exists() or fatto.stat().st_mtime<(qui/'oggetti044.cpp').stat().st_mtime:rendi()
    for k,v,x,y,q in leggi(fatto):yield k,v,x,y,colora(q)
def metti(pacco):
    """oggetto.<nome> per i solidi di rotazione, oggetto.<nome>.<vista> per gli altri."""
    tutti=list(quadri());piu={k for k,v,*_ in tutti if v}
    for k,v,x,y,q in tutti:
        ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();pacco.metti(f'oggetto.{NOMI[k]}'+(f'.{v}' if k in piu else ''),q[b:ys.max()+1,a:xs.max()+1],x-a,y-b,k in (5,6,16,47))
if __name__=='__main__' and sys.argv[1:2]==['rifai']:rendi([int(q) for q in sys.argv[2:]])      # oggetti044.py rifai 50 51 ...
elif __name__=='__main__':                                                           # foglio di prova: oggetti044.py quadri.raw uscita.png [colonne]
    from PIL import Image,ImageDraw
    l=list(leggi(sys.argv[1]));W=int(sys.argv[3]) if len(sys.argv)>3 else 7;s=Image.new('RGB',(W*268,-(-len(l)//W)*300),(70,80,95));d=ImageDraw.Draw(s)
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(colora(q)).crop((10,0,278,300));s.paste(im,(i%W*268,i//W*300),im);d.text((i%W*268+4,i//W*300+2),f'{k} {NOMI[k]} {v}',fill='white')
    s.save(sys.argv[2]);print(s.size)
