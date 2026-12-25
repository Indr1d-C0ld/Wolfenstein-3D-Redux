"""Le tre mod che vengono con il gioco: una d'immagini, una di palette, una di regole. Scrive in data/mod.
Uso: python3 strumenti/mod059.py        parte dalle sole serie distribuite con il gioco"""
from pathlib import Path
import struct
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parents[1];mod=root/'data/mod'

def serie(f):
    b=f.read_bytes();n=struct.unpack('<I',b[4:8])[0];o=8;v={}
    for _ in range(n):
        nome=b[o:o+24].rstrip(b'\0').decode();w,h,ax,ay,_,nc=struct.unpack('<HHhhHH',b[o+24:o+36]);o+=36
        pal=np.frombuffer(b[o:o+nc*3],'uint8').reshape(-1,3);o+=nc*3;v[nome]=np.vstack([pal,np.zeros((256-nc,3),'uint8')])[np.frombuffer(b[o:o+w*h],'uint8').reshape(w,h).T];o+=w*h
    return v
def scheda(nome,testo):
    d=mod/nome;d.mkdir(parents=True,exist_ok=True);(d/'mod.txt').write_text(testo,encoding='utf-8');return d

# --- Edera: i muri di mattoni lasciati a se stessi
SFONDO=(22,34,16);GAMBO=[(58,44,26),(92,70,40)]
FOGLIA=[(26,48,18),(42,74,26),(64,104,36),(96,136,50),(140,168,72)]
# sagome di foglia a cinque punte, viste di fronte: 0 vuoto, 1..5 dal buio alla luce
SAGOME=["..3..\n.343.\n24543\n.232.\n..1..","3...3\n.4.4.\n34543\n.232.\n..1..",".34..\n24543\n.3432\n.121.\n..1..","..3.\n.453\n2432\n.21."]
def edera(im,seme,folto):
    r=np.random.default_rng(seme);q=im.copy();h,w=q.shape[:2]
    def metti(x,y,c):
        if 0<=y<h:q[y,x%w]=c                                 # in orizzontale si ripete senza cucitura
    foglie=[]
    for _ in range(folto):                                  # i tralci salgono da terra e si fanno radi
        x=float(r.integers(0,w));y=h-1;a=0.0;lungo=int(r.integers(34,112))
        for k in range(lungo):
            a=np.clip(a+r.normal(0,.22),-.8,.8);x+=a;y-=1
            metti(int(x)+1,y+1,SFONDO);metti(int(x),y,GAMBO[k%5==0])
            fitto=.95-.6*k/lungo
            if k%3==0 and r.random()<fitto:foglie.append((int(x)+int(r.integers(-5,6)),y+int(r.integers(-3,4)),1-.45*k/lungo))
            if k%7==0 and r.random()<.35*fitto:             # un ciuffo di lato
                for _ in range(5):foglie.append((int(x)+int(r.integers(-9,10)),y+int(r.integers(-6,7)),.8))
    foglie.sort(key=lambda f:-f[1])                          # chi sta più in basso sta sotto
    for x,y,_ in foglie:
        s=SAGOME[int(r.integers(len(SAGOME)))].split('\n');
        if r.random()<.5:s=[l[::-1] for l in s]
        scuro=int(r.integers(0,2))
        for j,l in enumerate(s):
            for i,c in enumerate(l):
                if c!='.':metti(x+i+1,y+j+2,SFONDO)
        for j,l in enumerate(s):
            for i,c in enumerate(l):
                if c!='.':metti(x+i,y+j,FOGLIA[max(0,int(c)-1-scuro)])
    return q
d=scheda('edera','''nome Edera
autore Officina
versione 1.0
gioco 0.59.0
descrizione I muri di mattoni sono stati lasciati a se stessi: l'edera sale da terra e copre i corsi più bassi. È l'esempio di una mod d'immagini: sei PNG col nome di quelle che coprono.
''')/'immagini';d.mkdir(exist_ok=True)
o=serie(root/'data/serie/originale.pak')
for k,(nome,folto) in enumerate([('mattone',6),('mattone.v1',9),('mattone.v2',4),('mattone_scuro',5),('mattone_scuro.v1',8),('mattone_scuro.v2',3)]):Image.fromarray(edera(o[nome],590+k,folto)).save(d/(nome+'.png'),optimize=True)

# --- Cinegiornale: grigi neutri. Se un tratto della scala avesse una tinta, attirerebbe i colori vicini e la pelle verrebbe a macchie
d=scheda('cinegiornale','''nome Cinegiornale
autore Officina
versione 1.0
gioco 0.59.0
descrizione Tutto il complesso in bianco e nero, come in un notiziario del 1943. È l'esempio di una mod di palette: un file per quartiere, che GIMP apre e modifica.
''')/'palette';d.mkdir(exist_ok=True)
g=np.repeat(np.arange(256)[:,None],3,1)
righe='\n'.join('%3d %3d %3d\tgrigio %d'%(*c,k) for k,c in enumerate(g))
for q in ('castello','bunker','officine','cisterne','scalo','fonderia','quartieri'):(d/(q+'.gpl')).write_text(f'GIMP Palette\nName: Cinegiornale, {q}\nColumns: 16\n#\n{righe}\n')

# --- Colpo secco: poche pallottole, e ognuna conta, da tutte e due le parti
scheda('colpo-secco','''nome Colpo secco
autore Officina
versione 1.0
gioco 0.59.0
descrizione Le armi fanno più male, le tue e le loro: chi si espone cade. I comandanti restano duri come sempre. È l'esempio di una mod di regole: un file di testo, da aprire e cambiare.
''')
(mod/'colpo-secco/regole.txt').write_text('''; Colpo secco. Ciò che non è scritto qui resta com'è nel gioco.
; Il danno è per colpo, la cadenza in settantesimi di secondo fra un colpo e l'altro.

arma pistola
  danno 40
  testa 130
arma mitra
  danno 26
  testa 90
  apre 0.065       ; la raffica lunga si apre di più
arma fucile
  danno 130
arma rotante
  danno 24
  testa 70
arma doppietta
  danno 16

nemico guardia
  danno 12
nemico ss
  danno 8
nemico ufficiale
  danno 13
nemico mutante
  danno 8
nemico cane
  danno 12
''',encoding='utf-8')
