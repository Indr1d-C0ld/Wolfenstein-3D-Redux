"""Ricava una palette a 256 voci dai colori che una serie mostra davvero sotto le luci di un quartiere.

I colori delle immagini, pesati per quanto spazio occupano, si illuminano con le tinte e i livelli del quartiere; un
raggruppamento in OKLab sceglie poi le voci. Cosi' le ombre calde del forno e quelle fredde della luna hanno sfumature proprie.
Uso: python3 strumenti/palette042.py [serie.pak[,altra.pak]] [uscita.pal] [mappa.map[,altra.map]]      la seconda serie copre le voci della prima, come nel gioco
Con una o piu' mappe contano solo le superfici che quella mappa usa: ogni quartiere ha i suoi 256 colori.
"""
from pathlib import Path
import struct,sys
import numpy as np
from scipy.spatial import cKDTree
root=Path(__file__).resolve().parents[1]
M1=np.array([[.4122214708,.5363325363,.0514459929],[.2119034982,.6806995451,.1073969566],[.0883024619,.2817188376,.6299787005]])
M2=np.array([[.2104542553,.7936177850,-.0040720468],[1.9779984951,-2.4285922050,.4505937099],[.0259040371,.7827717662,-.8086757660]])
def lab(c):
    v=np.asarray(c,float)/255;v=np.where(v<=.04045,v/12.92,((v+.055)/1.055)**2.4)
    return np.cbrt(v@M1.T)@M2.T
def rgb(q):
    v=(np.asarray(q)@np.linalg.inv(M2).T)**3@np.linalg.inv(M1).T
    return np.clip(np.where(v<=.0031308,v*12.92,1.055*np.clip(v,0,None)**(1/2.4)-.055),0,1)*255
def serie(f):
    b=open(f,'rb').read();n=struct.unpack('<I',b[4:8])[0];o=8
    for _ in range(n):
        nome=b[o:o+24].rstrip(b'\0').decode();w,h,_,_,viva,nc=struct.unpack('<HHhhHH',b[o+24:o+36]);o+=36
        pal=np.frombuffer(b[o:o+nc*3],'uint8').reshape(-1,3);o+=nc*3;px=np.frombuffer(b[o:o+w*h],'uint8');o+=w*h
        yield nome,viva,pal,np.bincount(px,minlength=256)[:nc],w==h==128
# quanto conta ogni famiglia di immagini sullo schermo
PESI=[('mattone',9),('cemento',4),('pavimento',9),('soffitto',5),('selciato',6),('lamiera',4),('rivetti',4),('pav_lamiera',4),('grata',2),('trave',2),('cassa',4),('gradino',2),('pilastro',2),('striscia',2),
      ('tubi',2),('ventola',.4),('forno',.8),('neon',.4),('quadro',1),('leva',1),('saracinesca',2),('uscita',1),('colata',.35),('cielo',3),('guardia',.13),('ss.',.07),('ufficiale.',.07),('n.',.012),('mutante.',.07),('cane.',.05),('oggetto.',.036),('pietra',6),('pietra_alta',2),('muschio',2),('marmo',4),('marmo_crepa',1),('marmo_scarico',1),('carta',0.6),('blu',4),('blu_alta',2),('cella_blu',1),('cella_ossa',1),('legno',5),('acciaio',4),('divieto',1),('porta_acciaio',1),('mattone_rosso',4),('mattone_misto',1),('roccia',1),('tessera',2),('intonaco',1),('grigio',4),('porta',1.5),('porta_oro',.8),('porta_arg',.8),('porta_mag',.8),('stipite',.5),('binario',1),('arma',.045),('vampa',.5),('scoppio',.12),('fiamma',.12),
      ('lampada',1),('barile',2),('piastrella',8),('calcare',8),('vasca',5),('fondo',5),('condotta',2),('manometri',1),('pompa',.6),('oblo',.6),('acqua.',.25),('n.palombaro',.02),('fuliggine',9),('maiolica',8),('banchina',8),('rotaie',4),('galleria',1.5),('orologio',.12),('tabellone',.14),('segnale',.6),('n.capostaz',.02),('munizioni',1),('medicina',1),('vapore',.05)]
# luci del quartiere: tinta e quota del tempo in cui domina
LUCI=[((1,1,1),.12),((1,.94,.84),.16),((1,.87,.68),.16),((1,.79,.53),.12),((1,.70,.40),.12),((1,.60,.30),.08),((1,.49,.22),.04),((.90,.95,1),.05),((.78,.88,1),.05),((.66,.80,1),.05),((.60,.98,1),.03),((1,.42,.36),.02)]
LIVELLI=[(1.12,.08),(.95,.13),(.80,.16),(.66,.17),(.52,.16),(.39,.13),(.27,.10),(.16,.07)]
# colori dell'interfaccia che devono esserci esatti
FISSI=[(0,0,0),(250,248,238),(196,190,176),(120,114,104),(56,52,50),(24,22,24),(232,44,30),(255,196,60),(96,224,128),(120,214,232),(92,156,255)]
def ricava(pak,fuori,mappa=None,voci=255):
    c,p=[],[];voce={}
    usate={'ringhiera','stipite'}|{q for m in str(mappa).split(',') for r in Path(m).read_text().splitlines() if r.startswith('cella') for t in r.split() if '=' in t for q in t.split('=')[1].split(',')} if mappa else None
    for f in str(pak).split(','):voce.update((q[0],q) for q in serie(f))
    for nome,viva,pal,n,muro in voce.values():
        if muro and usate and nome.split('.')[0] not in usate:continue
        k=max((q for q in PESI if nome.startswith(q[0])),key=lambda q:len(q[0]),default=('',.5))[1]
        n=n/max(1,n.sum())*k;acceso=viva*(pal.max(1)>=176)
        for t,pt in LUCI:
            for l,pl in LIVELLI:
                c.append(pal*np.array(t)*l**.92);p.append(n*pt*pl*(1-.95*acceso))
        if viva:c.append(pal.astype(float));p.append(n*acceso*.6)
    c=np.clip(np.vstack(c),0,255);p=np.concatenate(p);c,p=c[p>0],p[p>0];q=lab(c);q[:,1:]*=1.27
    # si raccolgono i colori quasi uguali prima di raggruppare
    ch=np.round(q/.008).astype(int);u,inv=np.unique(ch,axis=0,return_inverse=True);inv=inv.ravel()
    w=np.bincount(inv,p);x=np.stack([np.bincount(inv,p*q[:,k]) for k in range(3)],1)/w[:,None]
    w=w**.55                                          # i colori rari ma vistosi non devono sparire
    fissi=lab(np.array(FISSI,float));fissi[:,1:]*=1.27
    r=np.random.default_rng(42);cent=list(fissi);d=cKDTree(np.array(cent)).query(x)[0]**2
    while len(cent)<voci:
        i=r.choice(len(x),p=d*w/(d*w).sum());cent.append(x[i]);d=np.minimum(d,((x-x[i])**2).sum(1))
    cent=np.array(cent)
    for _ in range(40):
        k=cKDTree(cent).query(x)[1];s=np.bincount(k,w,voci);m=s>0
        for j in range(3):cent[m,j]=(np.bincount(k,w*x[:,j],voci)[m]/s[m])
        cent[:len(fissi)]=fissi
    e=cKDTree(cent).query(x)[0];cent[:,1:]/=1.27
    out=np.round(rgb(cent)).astype(int);out[:len(FISSI)]=FISSI;out=np.vstack([out,[[255,0,255]]]).astype('uint8')
    Path(fuori).parent.mkdir(parents=True,exist_ok=True);Path(fuori).write_bytes(out.tobytes())
    print(Path(fuori).name,len(x),'colori ->',voci,'voci, scarto medio OKLab',round(float((e*w).sum()/w.sum()),4))
if __name__=='__main__':ricava(sys.argv[1] if len(sys.argv)>1 else root/'data/serie/originale.pak',sys.argv[2] if len(sys.argv)>2 else root/'data/palette/fonderia.pal',sys.argv[3] if len(sys.argv)>3 else None)
