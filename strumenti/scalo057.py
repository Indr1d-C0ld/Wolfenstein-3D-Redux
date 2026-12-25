"""Lo Scalo ferroviario: superfici, treni, arredi e comandante del quinto quartiere, in un pacchetto a se' (data/serie/scalo.pak, distribuibile).

  scalo057.py                          rende cio' che manca e scrive il pacchetto
  scalo057.py superfici uscita.png     foglio delle superfici, affiancate due volte
  scalo057.py foglio uscita.png [vista] [numeri ...]     foglio degli arredi
  scalo057.py pose uscita.png [posa ...]                 foglio del Capostazione
Le superfici partono dai pennelli di serie042.py e dalle piastrelle di cisterne056.py; treni e arredi sono solidi di scalo057.hpp."""
from pathlib import Path
import math,os,subprocess,sys,tempfile
import numpy as np
from PIL import Image,ImageDraw,ImageFont
import serie042 as s
from serie042 import X,Y,campo,nuvola,sporca,lastre,Officina,FERRO,OTTONE,RAME,ROSSO
import cisterne056 as c56
from cisterne056 import maiolica as piastrelle
qui=Path(__file__).resolve().parent
VERDE=np.array((.30,1,.55))

# --- superfici ------------------------------------------------------------------------------------------------------------
def fuliggine(seme=711,crepe=2):
    """Mattoni a corsi alternati: malta incavata, spigolo in luce, e la fuliggine che si e' posata a lingue dall'alto."""
    r=np.random.default_rng(seme);x=X+16*((Y//16)%2);i,j,u,w=(x//32)%4,Y//16,x%32,Y%16
    v=(1+r.normal(0,.10,(8,4)))[j,i];caldo=r.random((8,4))[j,i]
    rgb=v[...,None]*np.where((caldo>.80)[...,None],np.array((92,62,54)),np.where((caldo<.16)[...,None],np.array((146,82,58)),np.array((124,64,48))))
    rgb*=(1+.07*(campo(seme+1,4)>.9)-.08*(campo(seme+2,4)>1.1))[...,None]
    rgb[(w==1)|(u==1)]*=1.22;rgb[(w==15)|(u==31)]*=.66;rgb[w==14]*=.86
    g=(u==0)|(w==0);rgb[g]=np.array((56,48,46))*(1+.16*campo(seme+3,8)[g])[:,None]
    for _ in range(crepe):                                  # uno spigolo saltato
        k,q=int(r.integers(0,4)),int(r.integers(0,8));m=(i==k)&(j==q)&(u+w*1.4<11)&(u>0)&(w>0);rgb[m]=(84,62,54);rgb[(i==k)&(j==q)&(abs(u+w*1.4-11)<1)]*=.55
    lingue=campo(seme+4,16)+.7*campo(seme+5,8);f=np.clip((58+16*lingue-Y)/58,0,1);f=np.round(f*4)/4
    rgb=rgb*(1-.50*f)[...,None]+np.array((8,8,10))*f[...,None];return sporca(rgb,seme+6,.07,3,(.70,.68,.70),.20)
def maiolica(seme=721,rotte=2):
    """Le pareti della stazione: piastrelle color crema a mattoncino, cornice e zoccolo verde bottiglia, un filo d'ocra."""
    crema=np.array((206,192,152));a=piastrelle(16,8,crema,seme,rotte,(104,92,70),True)
    for y0,y1,t in ((0,16,(34,84,60)),(104,128,(30,72,54))):
        m=(Y>=y0)&(Y<y1);v=(a[m]/crema).mean(1);a[m]=np.clip(v,.35,1.5)[:,None]*np.array(t)
    for y0 in (18,99):
        for k,t in enumerate(((250,206,110),(204,146,52),(120,78,28))):a[Y==y0+k]=t
    a[Y==16]*=.45;a[Y==21]*=.62;a[Y==102]*=.55;a[Y==103]*=.55;return sporca(a,seme+30,.06,3,(.86,.78,.62),.18)
def banchina(seme=731):
    a=lastre(64,64,(126,120,110),seme,20,3,.42);u,w=X%64,Y%64
    m=(u>=8)&(u<56)&(w>=8)&(w<56)&((u+w)%8<1);a[m]*=.80;m=(u>=8)&(u<56)&(w>=8)&(w<56)&((u+w)%8==1);a[m]*=1.10           # rigature antiscivolo
    for k,(x,y) in enumerate(((24,86),(98,30))):            # una gomma vecchia, un mozzicone
        d=np.hypot(X-x,(Y-y)*1.2);a[d<3]*=.58
    return sporca(a,seme+4,.10,0,basso=0)
def rotaie():
    """Binario visto dall'alto, lungo x: ballast, quattro traverse per cella, piastre coi chiodi, il fungo lucido dal passaggio."""
    r=np.random.default_rng(741);p=[]
    for j in range(16):
        for i in range(16):p.append((i*8+4*(j%2)+r.uniform(-2.4,2.4),j*8+r.uniform(-2.4,2.4)))
    p=np.array(p);dx=np.abs(X[...,None]-p[:,0]);dy=np.abs(Y[...,None]-p[:,1]);dx=np.minimum(dx,128-dx);dy=np.minimum(dy,128-dy)
    d=np.hypot(dx,dy);o=np.sort(d,2);k=d.argmin(2);b=o[...,1]-o[...,0];q=p[k];sx=(X-q[...,0]+64)%128-64;sy=(Y-q[...,1]+64)%128-64
    v=(74+r.uniform(-20,26,len(p)))[k]-sx*4-sy*5;v=np.where(b<1.5,20,v);a=v[...,None]*np.array((1,.95,.88));a[(r.random(len(p))<.10)[k]]*=np.array((1.15,.80,.58))
    olio=np.exp(-((Y-64)/20)**2)+.3*campo(742,16);a[olio>.75]*=.66;a[olio>1.05]*=.78
    for c in range(4):                                      # le traverse, con la vena per il lungo e la testa scheggiata
        x0=c*32+7;l=14;t=np.random.default_rng(750+c);y0,y1=8+int(t.integers(0,4)),120-int(t.integers(0,4));m=(X>=x0)&(X<x0+l)&(Y>=y0)&(Y<y1)
        ombra=(X>=x0+2)&(X<x0+l+3)&(Y>=y0+2)&(Y<y1+3)&~m;a[ombra]*=.42
        vena=t.normal(0,1,l)[np.clip(X-x0,0,l-1)]*7+5*np.round(np.sin((X-x0)*1.3+2.2*campo(760+c,16)))
        w=(66+t.uniform(-8,8)+vena)[...,None]*np.array((1,.76,.56));w[X==x0]*=1.5;w[X==x0+l-1]*=.5;w[(Y==y0)]*=1.35;w[Y==y1-1]*=.5
        a[m]=w[m];sp=int(t.integers(30,90));m=(abs(X-x0-6-np.round(campo(770+c,8)))<1)&(Y>sp)&(Y<sp+26);a[m]*=.45
    for cy in (36,92):
        for c in range(4):                                  # piastre e chiodi
            x0=c*32+6;m=(X>=x0)&(X<x0+16)&(abs(Y-cy)<=10);a[m]=(70,62,58);a[m&(Y==cy-10)]=(116,104,94);a[m&(Y==cy+10)]=(30,26,26)
            for ox in (3,12):
                for oy in (-7,7):e=(X-x0-ox)**2+(Y-cy-oy)**2;a[e<=4]=(30,26,26);a[e<=2]=(150,132,112)
        a[(Y>=cy+6)&(Y<=cy+9)]*=.45
        for k,t in zip(range(-5,6),((44,40,42),(84,72,66),(96,78,66),(150,154,160),(226,232,236),(246,250,250),(206,212,218),(150,156,164),(92,82,78),(66,54,50),(28,26,28))):a[Y==cy+k]=t
    return a
def galleria():
    """La bocca della galleria: conci di pietra attorno al buio, i primi corsi della volta, le rotaie che ci entrano."""
    a=fuliggine(781,1);cx=63.5;cy=60
    d=np.where(Y<cy,np.hypot(X-cx,(Y-cy)*1.0),abs(X-cx));t=np.arctan2(cy-Y,X-cx)
    fuori=d<61;v=112-(X-cx)*.25-Y*.12+10*(nuvola(782)>.6)-12*(nuvola(783)>.8);a[fuori]=(v[...,None]*np.array((1,.96,.88)))[fuori]
    giunto=np.where(Y<cy,abs(((t/math.pi*11)%1)-.5)>.44,(Y%16)<2);a[fuori&giunto&(d>51)]*=.42;a[(d>=59)&(d<61)]*=.55;a[(d>=51.5)&(d<53)]=np.array((170,162,146))
    chiave=(abs(X-cx)<=9)&(Y<=12);a[chiave]=(v[...,None]*np.array((1.2,1.14,1.02)))[chiave];a[chiave&((abs(X-cx)>8)|(Y==12))]*=.5
    buio=d<51.5;prof=np.clip(d/51.5,0,1);n=np.where(Y<cy,((t/math.pi*17)%1<.10)|((d%7)<1),((Y%7)<1));a[buio]=6
    vano=buio&(prof>.70);l=(prof-.70)/.30*46;a[vano]=((l*np.where(n,.45,1)*np.where(X<cx,.72,1.12))[...,None]*np.array((1,.84,.72)))[vano]+4
    m=buio&(abs(Y-127)<14)&(abs(abs(X-cx)-(27.5-(127-Y)*.9))<1.6);a[m]=np.clip(210-(127-Y)*13,20,255)[m][:,None]*np.array((.92,.96,1))
    return a
def orologio(t):
    """Il grande orologio di stazione a pendolo: mancano cinque minuti a mezzanotte."""
    o=Officina(maiolica(791,0),.92,71);cx,cy=63.5,50
    o.scatola(48,84,79,124,20,(1,.7,.5));o.scatola(46,82,77,122,104,(1,.62,.36));o.scatola(50,86,73,118,16,(.7,.8,1))
    g=.42*math.sin(t);ox,oy=61.5+24*math.sin(g),84+24*math.cos(g)
    p=(X-61.5)*math.sin(g)+(Y-84)*math.cos(g);q=(X-61.5)*math.cos(g)-(Y-84)*math.sin(g);v=(X>=50)&(X<=73)&(Y>=86)&(Y<=118);o.riempi(v&(abs(q)<1)&(p<24),170,OTTONE);d=np.hypot(X-ox,Y-oy);o.riempi(v&(d<5.4),200-(X-ox+Y-oy)*11,OTTONE)
    d=np.hypot(X-cx,Y-cy);o.riempi(np.hypot(X-cx-3,Y-cy-4)<45,20);o.anello(cx,cy,43,8,OTTONE);m=d<35.5;o.a[m]=np.array((236,230,206))*(1-.10*(d[m]>32)-.08*((X-cx+Y-cy)[m]>26))[:,None]
    a=np.arctan2(X-cx,cy-Y)
    for k in range(60):
        b=(a-k*math.tau/60+math.pi)%math.tau-math.pi;gr=k%5==0;m=(abs(b*d)<(1.7 if gr else .6))&(d<33)&(d>(26 if gr else 30))&(abs(b)<1);o.a[m]=(28,26,30)
    for lungo,gira,w in ((18,(11+55/60)/12,2.2),(28,55/60,1.5)):
        b=gira*math.tau;p=(X-cx)*math.sin(b)+(cy-Y)*math.cos(b);q=(X-cx)*math.cos(b)-(cy-Y)*math.sin(b);o.a[(p>-6)&(p<lungo)&(abs(q)<w*(1.15-.4*p/lungo))]=(20,20,24)
    o.riempi(d<=4,150-(X-cx+Y-cy)*14,OTTONE);m=(d<35)&(abs(X-cx+Y-cy+30)<3);o.a[m]=o.a[m]*.6+np.array((255,255,255))*.4;return o.a
LETTERE=ImageFont.load_default_imagefont()
def scrivi(testo):
    im=Image.new('L',(len(testo)*6,11));ImageDraw.Draw(im).text((0,0),testo,255,font=LETTERE);return np.array(im)>0
PARTENZE=(('LIPSIA','21.40',1),('DRESDA','22.05',3),('PRAGA','22.30',2),('BREMA','23.10',4),('ZURIGO','23.55',1))
def tabellone(j):
    """Il tabellone delle partenze: palette nere che girano, una riga alla volta; con j=8 non c'e' corrente e restano ferme al buio."""
    o=Officina(maiolica(801,0),.90,72);o.scatola(5,17,126,119,16);o.scatola(2,14,123,116,86,(.60,.72,.66));o.scatola(2,14,123,15,170,(.7,.9,.8));o.scatola(6,30,119,112,18)
    o.riempi((X>=6)&(X<=119)&(Y>=17)&(Y<=28),46,(.5,.9,.7));m=scrivi('PARTENZE');y0,x0=17,40;z=np.zeros((128,128),bool);z[y0:y0+11,x0:x0+m.shape[1]]=m;o.a[z]=(250,214,110) if j<8 else (120,104,64)
    for r,(citta,ora,bin_) in enumerate(PARTENZE):
        y=32+r*16;gira=(j==(r*2)%8)|(j==(r*2+1)%8) if j<8 else False;testo=f'{citta:<8}{ora}'
        if gira:testo=''.join('NSEORATLI358'[(ord(c)*3+i*5+j*7+r)%12] if c not in ' .' else c for i,c in enumerate(testo))
        for k,c in enumerate(testo):
            x=9+k*7+(4 if k>7 else 0);p=(X>=x)&(X<x+6)&(Y>=y)&(Y<y+13);o.a[p]=(34,35,40);o.a[p&(Y==y)]=(66,68,76);t=scrivi(c);z=np.zeros((128,128),bool);z[y+1:y+12,x:x+6]=t[:,:6]
            o.a[z]=(236,232,214) if j<8 else (112,110,104);o.a[p&(Y==y+7)]*=.74
            if gira and (k+j)%2:o.a[p&(Y>y+6)]*=.55
        acceso=j<8 and (r!=0 or j%4<2);d=np.hypot(X-113,Y-y-6);o.riempi(d<=3.6,20);o.riempi(d<=2.6,(240 if acceso else 60)-(X-113+Y-y-6)*8,(1,.72,.20) if r else (.35,1,.5))
    for x in (4,121):
        for y in (22,110):o.bullone(x,y)
    return o.a
def segnale(rosso):
    """Il banco di manovra: lo schema del binario, due lampade e la leva d'ottone."""
    o=Officina(maiolica(811,1),.88,73);o.tubo(20,5,FERRO,(24,106));o.tubo(108,5,FERRO,(24,106));o.cassetta(22,106,14,116)
    o.scatola(30,24,97,48,20);o.scatola(31,25,96,47,40,(.5,.9,.72));o.scatola(34,38,93,40,190,(1,.94,.72))       # il quadro sinottico
    for x in (40,52,64,76,88):o.scatola(x-1,35,x,43,120,(1,.94,.72))
    fx=46 if rosso else 78;o.scatola(fx-7,30,fx+7,36,214,(1,.36,.22) if rosso else (.4,1,.6));o.scatola(fx-4,27,fx-1,30,214,(1,.36,.22) if rosso else (.4,1,.6))
    for x,t,si in ((42,(1,.20,.12),rosso),(86,(.25,1,.55),not rosso)):
        d=np.hypot(X-x,Y-62);o.riempi(d<=10,24);o.anello(x,62,10,3,OTTONE);o.riempi(d<=7,(236-(X-x+Y-62)*5) if si else 62-(X-x+Y-62)*3,t)
        if si:o.riempi(np.hypot(X-x+2,Y-60)<=2,255)
    o.scatola(58,56,69,106,16);o.scatola(60,58,67,104,34);y=94 if rosso else 66                                 # la feritoia e la leva
    for k in range(5):o.scatola(52,62+k*9,56,63+k*9,170,OTTONE)
    o.riempi((abs(X-63.5)<=3)&(Y>=min(y,82))&(Y<=max(y,82)),150-(X-63.5)*22,FERRO);o.riempi((abs(X-63.5)<=15)&(abs(Y-y)<=5),70+170*np.maximum(0,1-abs((Y-y)/5+.35)),ROSSO);o.riempi((abs(abs(X-63.5)-15)<=1)&(abs(Y-y)<=5),180,OTTONE)
    return o.a
def superfici():
    r=rotaie();v={'fuliggine':fuliggine(),'maiolica':maiolica(),'banchina':banchina(),'rotaie_x':r,'rotaie_y':r.transpose(1,0,2),'galleria':galleria(),'segnale.0':segnale(False),'segnale.1':segnale(True)}
    for k in (1,2):v[f'fuliggine.v{k}']=fuliggine(711+100*k,2+k);v[f'maiolica.v{k}']=maiolica(721+100*k,2+2*k)
    v.update({f'orologio.{j}':orologio(math.tau*j/8) for j in range(8)});v.update({f'tabellone.{j}':tabellone(j) for j in range(9)});return v
BRILLA=('segnale','orologio','tabellone')
# --- il Capostazione --------------------------------------------------------------------------------------------------------
import soldati049 as so
from guardia043 import rampa as R
import capi050
M=so.M
TINTE=dict(capi050.COMUNI,
 PANNO=R((8,10,22),(18,24,46),(32,42,74),(52,66,104),(80,96,136),(120,136,170),(172,184,206)),CALZONI=R((8,9,14),(20,22,30),(36,38,50),(56,58,72),(82,84,100),(116,118,134),(160,162,174)),
 COPRICAPO=R((44,4,8),(94,10,14),(146,22,22),(192,42,34),(224,82,62),(246,150,120)),FASCIA=R((10,10,14),(24,24,30),(42,42,50),(66,66,76),(98,98,108),(140,140,150)),
 ORO=R((46,28,8),(110,74,18),(170,122,34),(218,170,60),(246,214,112),(255,246,190)),OTTONE=R((46,28,8),(110,74,18),(170,122,34),(218,170,60),(246,214,112),(255,246,190)),
 CAPELLI=R((70,68,68),(120,118,116),(168,166,162),(208,206,200),(236,234,228),(252,252,248)),CUOIO=R((24,12,8),(54,28,16),(88,48,26),(124,72,40),(160,100,60),(200,142,96)),
 VERDE=R((44,40,36),(96,90,80),(146,138,122),(188,180,162),(220,214,196),(246,242,230)),LUCE=R((206,110,30),(246,166,56),(255,214,104),(255,240,168),(255,252,220),(255,255,255)),
 ELMO=R((44,4,8),(94,10,14),(146,22,22),(192,42,34),(224,82,62),(246,150,120)),STIVALE=R((8,8,10),(20,20,24),(36,36,42),(58,58,66),(92,92,102),(150,150,160)))
def tavolozza():
    r=so.tavolozze(1)
    for n,v in TINTE.items():r[M[n]]=v
    return r
def compila():
    e=qui.parent/'engine/build/capostazione057';f=[qui/n for n in ('capostazione057.cpp','capostazione057.hpp','capi050.hpp','soldati049.cpp','solidi.hpp')]
    if not e.exists() or e.stat().st_mtime<max(q.stat().st_mtime for q in f):subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,f[0],'-pthread'],check=True)
    return e
def pose():return [l.split()[0] for l in subprocess.run([compila(),'elenco'],check=True,capture_output=True,text=True).stdout.splitlines()]
def crudo():
    e=compila();raw=qui.parent/'engine/build/capostazione057.raw'
    if not raw.exists() or raw.stat().st_mtime<e.stat().st_mtime:subprocess.run([e,raw,str(so.FILI),'0'],check=True)
    return raw
def capostazione(pacco):
    n,r=pose(),tavolozza()
    for k,v,x,y,q in so.leggi(crudo()):pacco.metti(f'n.capostaz.{n[k]}.{v}',so.colora(q,r),x,y)
def ritratto(fuori):
    """Kehr a mezzo busto, per la mappa della notte."""
    f,r=pose().index('fermo'),tavolozza()
    for k,v,x,y,q in so.leggi(crudo()):
        if k==f and v==1:fuori['ritratto.capostazione']=np.pad(so.colora(q,r)[:112],((0,0),(60,60),(0,0)))[:,x+60-52:x+60+52]
def prova_pose(uscita,quali):
    with tempfile.TemporaryDirectory() as d:subprocess.run([compila(),Path(d)/'o.raw',str(so.FILI),'0',*quali],check=True);l=list(so.leggi(Path(d)/'o.raw'))
    r=tavolozza();C=len({q[1] for q in l});W,H=200,262;per=-(-len(l)//C//2);f=Image.new('RGB',(C*W*2,per*H),(70,80,95))
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(so.colora(q,r));g=i//C;f.paste(im,(i%C*W+W//2-x+(g//per)*C*W,g%per*H+H-14-y),im)
    f.save(uscita)
# --- treni e arredi -----------------------------------------------------------------------------------------------------------
import oggetti044 as o
NOMI=dict(enumerate('panca valigie carrello respingente gru_idrica lampione semaforo semaforo_b semaforo_c campana locomotiva locomotiva_b vagone pianale lanterna'.split(),520))
TINTE_ARREDI={41:R((4,16,14),(10,38,32),(20,66,54),(38,98,80),(84,144,118),(186,220,196)),            # ELMO: smalto verde cupo
 43:R((34,8,6),(78,18,14),(120,32,22),(158,52,34),(196,88,60),(236,160,122)),                         # COPRICAPO: vernice rossa
 46:R((30,32,24),(62,66,48),(96,100,74),(130,134,102),(166,168,134),(208,208,178)),                   # TELA: telone
 47:R((90,4,6),(168,14,12),(232,38,26),(255,96,60),(255,170,120),(255,240,214)),                      # VAMPA: fanali di coda
 42:R((6,6,9),(16,17,22),(32,34,41),(54,57,66),(90,94,106),(158,164,176))}                             # STIVALE: ghisa e fumo, un poco piu' chiaro
LUCI={527:R((150,8,8),(190,14,12),(220,26,20),(240,36,28),(252,66,46),(255,140,110)),528:R((4,100,44),(10,140,62),(24,176,80),(38,196,94),(70,226,120),(170,255,196))}
RAW=qui.parent/'engine/build/scalo057.raw'
def colora(k,q):
    era=list(o.RAMPE)
    while len(o.RAMPE)<=47:o.RAMPE.append(None)
    for i,v in TINTE_ARREDI.items():o.RAMPE[i]=v
    if k in LUCI:o.RAMPE[22]=LUCI[k]
    r=o.colora(q);o.RAMPE[:]=era;return r
def rendi(uscita,numeri=(),vista=None):
    amb=dict(os.environ)
    if vista is not None:amb['UNA_VISTA']=str(vista)
    with tempfile.TemporaryDirectory() as d:
        e=Path(d)/'b';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/'scalo057.cpp','-pthread'],check=True)
        subprocess.run([e,uscita,str(max(2,(os.cpu_count() or 4)//2)),*map(str,numeri)],check=True,env=amb)
def arredi(pacco):
    if not RAW.exists() or RAW.stat().st_mtime<max((qui/n).stat().st_mtime for n in ('scalo057.hpp','scalo057.cpp')):rendi(RAW)
    for k,v,x,y,q in o.leggi(RAW):
        q=colora(k,q);ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();pacco.metti(f'oggetto.{NOMI[k]}.{v}',q[b:ys.max()+1,a:xs.max()+1],x-a,y-b,k in(525,527,528,530,531,534))
def foglio(uscita,vista=1,numeri=()):
    with tempfile.TemporaryDirectory() as d:rendi(Path(d)/'o.raw',numeri,vista);l=list(o.leggi(Path(d)/'o.raw'))
    W=5;f=Image.new('RGB',(W*290,-(-len(l)//W)*290),(70,80,95))
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(colora(k,q)).crop((x-144,y-270,x+144,y+18));f.paste(im,(i%W*290,i//W*290),im)
    f.save(uscita)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['superfici']:
        v=superfici();n=[k for k in v if k.split('.')[-1] not in '24567'];f=Image.new('RGB',(6*266,-(-len(n)//6)*266),(20,60,66))
        for i,k in enumerate(n):
            im=Image.fromarray(np.clip(v[k],0,255).astype('uint8'))
            for x in (0,128):
                for y in (0,128):f.paste(im,(i%6*266+x,i//6*266+y))
        f.save(a[1])
    elif a[:1]==['pose']:prova_pose(a[1],a[2:])
    elif a[:1]==['foglio']:foglio(a[1],int(a[2]) if len(a)>2 else 1,[int(q) for q in a[3:]])
    else:
        p=s.Pacco()
        for n,im in superfici().items():p.metti(n,im,brilla=n.startswith(BRILLA))
        arredi(p);capostazione(p);p.scrivi(s.root/'data/serie/scalo.pak')
