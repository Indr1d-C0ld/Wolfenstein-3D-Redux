"""Le Cisterne: superfici, arredi e comandante del quarto quartiere, in un pacchetto a se' (data/serie/cisterne.pak, distribuibile).

  cisterne056.py                          rende cio' che manca e scrive il pacchetto
  cisterne056.py superfici uscita.png     foglio delle superfici, affiancate due volte
  cisterne056.py foglio uscita.png [vista] [numeri ...]     foglio degli arredi
Le superfici partono dalle murature gia' in uso e dai pennelli di serie042.py; gli arredi sono solidi di cisterne056.hpp."""
from pathlib import Path
import math,sys
import numpy as np
from PIL import Image
import serie042 as s
from serie042 import X,Y,campo,nuvola,sporca,lastre,Officina,FERRO,OTTONE,RAME,ROSSO,BORDO,gradini
qui=Path(__file__).resolve().parent
VERDERAME=np.array((.42,.92,.78))

def maiolica(l,a,tono,seme,rotte=5,fughe=(58,66,62),sfalsa=False):
    """Piastrelle smaltate: ognuna col suo tono, lo spigolo chiaro in alto a sinistra e il riflesso corto; qualcuna scheggiata o caduta."""
    r=np.random.default_rng(seme);x=X+(l//2)*((Y//a)%2) if sfalsa else X
    i,j,u,w=(x//l)%(128//l),Y//a,x%l,Y%a;n=128//l;m=128//a
    v=(1+r.normal(0,.045,(m,n)))[j,i]*(1-.10*(w/a)-.05*(u/l))
    rgb=v[...,None]*np.array(tono,float)
    rgb[(u==1)|(w==1)]*=1.16;rgb[(u==l-1)|(w==a-1)]*=.74
    rgb[(w>=3)&(w<=4)&(u>=3)&(u<l*.45)]*=1.12
    for _ in range(rotte):
        q,k=int(r.integers(0,m)),int(r.integers(0,n));d=(i==k)&(j==q);c=int(r.integers(0,3))
        if c==0:                                            # caduta: resta il letto di malta con le righe della cazzuola
            rgb[d]=np.where(((u+w*0)%4<1)[d][:,None],np.array((92,84,72)),np.array((116,106,92)));rgb[d&(w<=2)]*=.55;rgb[d&(u<=1)]*=.6
        elif c==1:                                          # spaccata di traverso
            t=abs((u-l*.3)-(w-a*.2)*(l/a)*.7)<1;rgb[d&t]*=.42;rgb[d&((u-l*.3)-(w-a*.2)*(l/a)*.7>1)&((u-l*.3)-(w-a*.2)*(l/a)*.7<2.2)]*=1.14
        else:                                               # un angolo saltato
            t=(u+w)<min(l,a)*.62;rgb[d&t]=(124,112,96);rgb[d&((u+w)==int(min(l,a)*.62))]*=.5
    g=(u==0)|(w==0);rgb[g]=np.array(fughe)*(1+.12*campo(seme+3,8)[g])[:,None];return rgb
def calcare_giu(rgb,seme,quante=7,su=0,tinta=(1.18,1.16,1.06)):
    """Colature di calcare: strisce chiare che partono da una fuga, larghe in cima e sfrangiate in fondo."""
    r=np.random.default_rng(seme)
    for _ in range(quante):
        x=int(r.integers(4,120));y0=int(r.integers(su,su+40));l=int(r.integers(18,62));w=int(r.integers(2,6))
        for k in range(l):
            y=y0+k;q=max(1,round(w*(1-k/l)))
            if y<128:rgb[y,np.arange(x,x+q)%128]=rgb[y,np.arange(x,x+q)%128]*np.array(tinta)+np.array((10,12,8));rgb[y,(x+q)%128]*=.80
    return rgb
def alghe(rgb,seme,riga=70,forza=1.):
    """Dove arriva l'acqua: una riga di calcare, sotto il verde a ciuffi che si infittisce."""
    n=campo(seme,8)+.6*campo(seme+1,4);f=np.clip((Y-riga+6*campo(seme+2,16))/40,0,1)*forza
    m=n+2.6*f>1.55;rgb[m]=rgb[m]*np.array((.46,.62,.44))+np.array((6,16,8));m=n+2.6*f>2.5;rgb[m]=rgb[m]*np.array((.58,.80,.52))+np.array((4,14,4))
    k=abs(Y-riga-np.round(1.5*campo(seme+4,16)))<=1;rgb[k]=rgb[k]*.55+np.array((92,96,80));k=abs(Y-riga-3-np.round(1.5*campo(seme+4,16)))<=1;rgb[k]*=.62;return rgb
def piastrella(seme=561,rotte=2):
    a=maiolica(16,16,(172,186,174),seme,rotte)
    for y0,t in ((0,(58,112,108)),(112,(46,92,92))):        # due fasce di smalto verde acqua, zoccolo e cornice
        m=(Y>=y0)&(Y<y0+16)&(X%16>0)&(Y%16>0);v=(a[m]/np.array((172,186,174))).mean(1);a[m]=v[:,None]*np.array(t)
    a=calcare_giu(a,seme+20,5,14);return sporca(a,seme+30,.07,3,(.90,.84,.66),.22)
def calcare(seme=571,crepe=3):
    a=lastre(64,32,(116,116,100),seme,20,crepe,.42);a=calcare_giu(a,seme+20,9,0,(1.14,1.14,1.04));n=nuvola(seme+5);m=n>1.0;a[m]=a[m]*np.array((.70,.84,.64))
    return sporca(a,seme+30,.10,3,(.8,.86,.7),.12)
def vasca():
    a=maiolica(32,16,(96,134,134),581,4,(34,48,48),True);return alghe(sporca(a,583,.08,3,(.86,.92,.78),0),585,44)
def fondo():
    a=maiolica(32,32,(74,106,102),591,3,(26,40,40));n=nuvola(592)
    for k,t in ((.55,(.70,.86,.66)),(1.2,(.62,.82,.54))):a[n>k]=a[n>k]*np.array(t)+np.array((2,8,2))
    r=np.random.default_rng(593)                            # sassolini e una moneta
    for _ in range(26):
        x,y,q=int(r.integers(4,124)),int(r.integers(4,124)),r.uniform(1.2,2.6);d=np.hypot(X-x,(Y-y)*1.3);a[np.hypot(X-x-1,(Y-y-1)*1.3)<q]*=.6;a[d<q]=np.array((138,134,116))*r.uniform(.6,1.1);a[(d<q)&(X-x+Y-y<-1)]*=1.25
    return a
def condotta():
    o=Officina(calcare(601),.80,60)
    cy=62;r=30;u=(Y-cy)/r;o.riempi((u>.5)&(u<1.32),18)
    def corpo(z,m,l0=1.):o.riempi((abs(z)<=1)&m,(40+96*np.sqrt(np.maximum(0,1-z*z))-52*z+46*(abs(z+.46)<.07))*l0,VERDERAME)
    corpo(u,X>=0)
    for c in (20,84):                                       # flange coi bulloni
        for k in (-5,5):corpo((Y-cy)/(r+7),abs(X-c-k)<=3);o.riempi((X==c+k+3)&(abs(Y-cy)<=r+7),26);o.riempi((X==c+k-3)&(abs(Y-cy)<=r+6),150-(Y-cy)*1.5,VERDERAME)
        for y in (cy-r-1,cy-14,cy+8,cy+r-2):o.bullone(c-5,y);o.bullone(c+5,y)
    o.anello(52,cy,13,5,OTTONE);o.bullone(52,cy)            # lo sportello d'ispezione
    for k in range(6):o.bullone(round(52+19*math.cos(k*math.tau/6)),round(cy+19*math.sin(k*math.tau/6)))
    n=nuvola(604);m=(n>.95)&(abs(u)<1);o.a[m]=o.a[m]*.5+np.array((120,62,24))*.5
    for x in (20,89):                                       # perde dalle flange
        m=(abs(X-x-np.round(campo(606,16)))<=2)&(Y>cy+r+6);o.a[m]=o.a[m]*.62+np.array((62,84,60))*.4
    return o.a
def oblo(t):
    """Una finestra tonda sull'acqua della vasca accanto: luce verde, bolle che salgono, un'ombra di pesce."""
    o=Officina(vasca_muro,.86,61);o.pozzo(64,60,44);d=np.hypot(X-64,Y-60);v=d<34
    n=np.sin(X*.10+2.0*np.sin(Y*.07+t)+campo(611,16))+np.sin(Y*.08-X*.05+t+campo(612,16));p=np.clip(.62-(Y-60)/110+.13*n,0,1)
    c=np.array([(12,44,52),(20,72,76),(32,104,100),(56,144,130),(104,190,166),(176,232,206)],float)[np.clip((p*6).astype(int),0,5)];o.a[v]=c[v]
    for k,(bx,by,q) in enumerate(((44,20,2.2),(82,52,1.6),(70,84,2.6),(54,64,1.4),(90,30,1.8))):
        y=94-((by+68*t/math.tau)%68);x=bx+2*math.sin(t*2+k);e=np.hypot(X-x,Y-y);m=v&(e<=q+.6);o.a[m]=(70,150,138);o.a[v&(e<=q-.6)]=(24,84,86);o.a[v&(np.hypot(X-x+.8,Y-y+.8)<1)]=(214,246,226)
    fx=64+math.cos(t)*70;w=1 if math.sin(t)<0 else -1;fy=70+3*math.sin(t*2);b=((X-fx)/9)**2+((Y-fy)/3.4)**2<1;coda=((X-fx)*w<-7)&((X-fx)*w>-14)&(abs(Y-fy)<(-(X-fx)*w-7)*.55+.8);o.a[v&(b|coda)]=(10,34,40)
    m=v&(abs((X-64)+(Y-60)+26)<5)&(d<31);o.a[m]=o.a[m]*.7+np.array((150,200,186))*.3
    o.anello(64,60,36,4,OTTONE);return o.a
def manometri():
    o=Officina(piastrella(621,2),.82,62)
    for y in (22,104):o.scatola(0,y-4,127,y+4,20);u=(Y-y)/5;o.riempi(abs(u)<=1,50+90*np.sqrt(np.maximum(0,1-u*u))-40*u,RAME)
    for x,r,ago in ((32,20,-.9),(80,26,.5)):
        o.scatola(x-3,22,x+3,104,58,RAME);o.scatola(x-2,22,x-1,104,150,RAME);o.anello(x,60,r+5,6,OTTONE);d=np.hypot(X-x,Y-60);o.riempi(d<=r,218-(Y-60)*.8,(1,.97,.86));a=np.arctan2(X-x,60-Y)
        o.riempi((d<r-2)&(d>r-7)&(abs((a*4/math.pi*2)%1-.5)>.40)&(abs(a)<2.4),34);o.riempi((d<r-2)&(d>r-5)&(a>1.4)&(a<2.4),190,ROSSO)
        ux,uy=math.sin(ago),-math.cos(ago);p=(X-x)*ux+(Y-60)*uy;q=(X-x)*-uy+(Y-60)*ux;o.riempi((abs(q)<1.2)&(p>-5)&(p<r-6),30);o.riempi(d<=3,60,OTTONE);m=(d<r-1)&(X-x+Y-60<-r*.7)&(X-x+Y-60>-r*.95);o.a[m]=255
    for x in (56,110):o.anello(x,104,9,4,ROSSO);o.scatola(x-1,97,x+1,111,150,ROSSO);o.scatola(x-7,103,x+7,105,130,ROSSO);o.bullone(x,104)
    return o.a
def pompa(ferme):
    """Il comando delle pompe: un volantino grande, il livello nel vetro, due spie."""
    o=Officina(piastrella(631,1),.80,63);o.tubo(14,8,RAME,(20,106));o.cassetta(28,116,10,118)
    cx,cy=60,72;o.anello(cx,cy,27,7,ROSSO);g=.35 if ferme else 0
    for k in range(5):
        a=g+k*math.tau/5;p=(X-cx)*math.cos(a)+(Y-cy)*math.sin(a);q=(Y-cy)*math.cos(a)-(X-cx)*math.sin(a);o.riempi((p>=0)&(p<22)&(abs(q)<2.6),150-q*32,ROSSO)
    o.anello(cx,cy,8,7,OTTONE);o.bullone(cx,cy)
    o.scatola(92,34,107,108,30);h=52 if ferme else 88        # il vetro del livello
    o.riempi((X>=95)&(X<=104)&(Y>=37)&(Y<=105),30+24*(X<98),(.7,.95,1));o.riempi((X>=95)&(X<=104)&(Y>=h)&(Y<=105),128+66*(X<98)-40*(X>102),(.30,.86,.92));o.riempi((X>=95)&(X<=104)&(abs(Y-h)<=1),240,(.7,1,1))
    for y in range(42,104,10):o.riempi((X>=88)&(X<=91)&(Y==y),200)
    for x,t,si in ((44,(.25,1,.62),not ferme),(76,(1,.20,.10),ferme)):
        d=(X-x)**2+(Y-26)**2;o.riempi(d<=50,34);o.riempi(d<=26,240 if si else 70,t);
        if si:o.riempi((X-x+1)**2+(Y-25)**2<=4,255)
    return o.a
def acqua(j,n):
    """Il pelo dell'acqua: riccioli chiari a pixel netti con ombra sotto; il resto e' vuoto e lascia vedere il fondo."""
    t=math.tau*j/n;a=np.zeros((128,128,4),'uint8');f1,f2,f3=campo(651,32)*1.5,campo(652,32)*1.5,campo(653,16)
    dx,dy=5*np.sin(f2+t),5*np.cos(f1-t)
    r=np.random.default_rng(65);p=np.array([(i*25.6+12.8*(k%2)+r.uniform(-7,7),k*25.6+r.uniform(-7,7)) for k in range(5) for i in range(5)]);q=r.uniform(0,math.tau,len(p))
    px=p[:,0]+3*np.cos(q+t);py=p[:,1]+3*np.sin(q+t)
    ex=np.abs(X[...,None]+dx[...,None]-px)%128;ey=np.abs(Y[...,None]+dy[...,None]-py)%128;ex=np.minimum(ex,128-ex);ey=np.minimum(ey,128-ey)
    d=np.sort(np.hypot(ex,ey),2);b=d[...,1]-d[...,0]+.8*f3+2.2*np.clip(1.0-np.sin(f1*2.2+t)-np.sin(f2*2.1-t)-.5*campo(654,16),0,9)        # le creste stanno dove due onde si incontrano, e si assottigliano
    for soglia,c in ((2.6,(74,136,138)),(1.5,(122,186,180)),(.5,(206,240,228))):a[b<soglia]=(*c,255)
    a[(np.roll(b,-2,0)<1.0)&(b>=2.6)]=(18,54,62,255);return Image.fromarray(a)
vasca_muro=vasca()
def superfici():
    v=dict(piastrella=piastrella(),calcare=calcare(),vasca=vasca_muro,fondo=fondo(),condotta=condotta(),manometri=manometri())
    for k in (1,2):v[f'piastrella.v{k}']=piastrella(561+100*k,3+k);v[f'calcare.v{k}']=calcare(571+100*k,2+k)
    v.update({'pompa.0':pompa(False),'pompa.1':pompa(True)});v.update({f'oblo.{j}':oblo(math.tau*j/8) for j in range(8)});v.update({f'acqua.{j}':acqua(j,16) for j in range(16)});return v
BRILLA=('pompa','oblo')
# --- il Palombaro -----------------------------------------------------------------------------------------------------
import os,subprocess,tempfile
import soldati049 as so
from guardia043 import rampa as R
import capi050
M=so.M
TINTE=dict(capi050.COMUNI,
 PANNO=R((30,26,18),(62,54,36),(98,86,58),(134,118,82),(168,150,108),(200,182,138),(230,216,176)),CALZONI=R((28,24,18),(56,50,36),(88,78,56),(120,106,78),(152,136,102),(184,166,128),(216,200,162)),
 ELMO=R((34,12,8),(82,34,18),(134,62,30),(180,94,46),(214,138,74),(240,188,122),(255,232,188)),VERDE=R((10,34,30),(24,72,62),(48,112,96),(84,150,128),(136,190,164),(200,230,208)),
 ORO=R((46,28,8),(100,66,18),(152,108,34),(198,152,58),(232,196,100),(252,238,176)),CUOIO=R((8,8,10),(24,22,24),(44,40,40),(66,60,58),(94,86,80),(136,126,116)),
 FELDGRAU=R((8,26,30),(18,54,60),(34,86,92),(58,120,122),(100,160,156),(178,216,206)),NERO=R((4,12,14),(12,38,40),(26,76,72),(60,132,112),(136,204,168),(232,255,230)),
 FERRO=R((14,15,18),(38,41,46),(66,70,76),(96,100,106),(130,134,138),(178,182,182)),STIVALE=R((14,9,8),(32,21,17),(54,37,30),(82,59,48),(116,88,74),(156,128,112)),LUCE=R((60,150,220),(120,204,250),(180,236,255),(220,250,255),(244,255,255),(255,255,255)),OSSO=R((120,140,140),(160,178,176),(194,208,204),(216,226,222),(236,242,238),(252,255,252)))
def tavolozza():
    r=so.tavolozze(1)
    for n,v in TINTE.items():r[M[n]]=v
    return r
def compila():
    e=qui.parent/'engine/build/palombaro056';f=[qui/n for n in ('palombaro056.cpp','palombaro056.hpp','capi050.hpp','soldati049.cpp','solidi.hpp')]
    if not e.exists() or e.stat().st_mtime<max(q.stat().st_mtime for q in f):subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,f[0],'-pthread'],check=True)
    return e
def pose():return [l.split()[0] for l in subprocess.run([compila(),'elenco'],check=True,capture_output=True,text=True).stdout.splitlines()]
def palombaro(pacco):
    e=compila();raw=qui.parent/'engine/build/palombaro056.raw'
    if not raw.exists() or raw.stat().st_mtime<e.stat().st_mtime:subprocess.run([e,raw,str(so.FILI),'0'],check=True)
    n,r=pose(),tavolozza()
    for k,v,x,y,q in so.leggi(raw):pacco.metti(f'n.palombaro.{n[k]}.{v}',so.colora(q,r),x,y)
def ritratto(fuori):
    """Il commodoro a mezzo busto, per la mappa della notte."""
    e=compila();raw=qui.parent/'engine/build/palombaro056.raw'
    if not raw.exists() or raw.stat().st_mtime<e.stat().st_mtime:subprocess.run([e,raw,str(so.FILI),'0'],check=True)
    f,r=pose().index('fermo'),tavolozza()
    for k,v,x,y,q in so.leggi(raw):
        if k==f and v==1:im=np.pad(so.colora(q,r)[:112],((0,0),(60,60),(0,0)))[:,x+60-52:x+60+52];fuori['ritratto.palombaro']=im
def prova_pose(uscita,quali):
    with tempfile.TemporaryDirectory() as d:subprocess.run([compila(),Path(d)/'o.raw',str(so.FILI),'0',*quali],check=True);l=list(so.leggi(Path(d)/'o.raw'))
    n,r=pose(),tavolozza();C=len({q[1] for q in l});W,H=230,250;f=Image.new('RGB',(C*W*2,-(-len(l)//C//2)*H),(70,80,95))
    per=-(-len(l)//C//2)
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(so.colora(q,r));g=i//C;f.paste(im,(i%C*W+W//2-x+(g//per)*C*W,g%per*H+H-14-y),im)
    f.save(uscita)
# --- arredi --------------------------------------------------------------------------------------------------------------
import oggetti044 as o
NOMI=dict(enumerate('idrovora idrovora_b valvola bombole scafandro barca cima boa boa_b cavo cavo_b remi'.split(),500))
o.RAMPE[24]=R((30,26,18),(68,58,40),(106,92,64),(142,126,90),(176,160,120),(222,206,168))      # STOFFA: tela cerata
o.RAMPE[3]=R((4,20,22),(12,46,48),(24,78,76),(44,114,106),(92,164,148),(192,232,212))          # TURCHESE: smalto verde acqua, piu' cupo
while len(o.RAMPE)<=47:o.RAMPE.append(None)
o.RAMPE[47]=R((90,4,6),(168,14,12),(232,38,26),(255,96,60),(255,170,120),(255,240,214))         # VAMPA: la lampada della boa
SCARICA=R((60,150,220),(120,204,250),(180,236,255),(220,250,255),(244,255,255),(255,255,255))
RAW=qui.parent/'engine/build/cisterne056.raw'
def colora(k,q):
    era=o.RAMPE[22];o.RAMPE[22]=SCARICA if k==510 else era;r=o.colora(q);o.RAMPE[22]=era;return r
def rendi(uscita,numeri=(),vista=None):
    amb=dict(os.environ)
    if vista is not None:amb['UNA_VISTA']=str(vista)
    with tempfile.TemporaryDirectory() as d:
        e=Path(d)/'b';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/'cisterne056.cpp','-pthread'],check=True)
        subprocess.run([e,uscita,str(max(2,(os.cpu_count() or 4)//2)),*map(str,numeri)],check=True,env=amb)
def arredi(pacco):
    if not RAW.exists() or RAW.stat().st_mtime<max((qui/n).stat().st_mtime for n in ('cisterne056.hpp','cisterne056.cpp')):rendi(RAW)
    for k,v,x,y,q in o.leggi(RAW):
        q=colora(k,q);ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();pacco.metti(f'oggetto.{NOMI[k]}.{v}',q[b:ys.max()+1,a:xs.max()+1],x-a,y-b,k in(508,510))
def foglio(uscita,vista=1,numeri=()):
    with tempfile.TemporaryDirectory() as d:rendi(Path(d)/'o.raw',numeri,vista);l=list(o.leggi(Path(d)/'o.raw'))
    W=6;f=Image.new('RGB',(W*230,-(-len(l)//W)*250),(70,80,95))
    for i,(k,v,x,y,q) in enumerate(l):im=Image.fromarray(colora(k,q)).crop((x-114,y-234,x+114,y+16));f.paste(im,(i%W*230,i//W*250),im)
    f.save(uscita)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['superfici']:
        v=superfici();n=[k for k in v if not k.startswith(('oblo.','acqua.')) or k in('oblo.0','oblo.3','acqua.0','acqua.5')];f=Image.new('RGB',(6*266,-(-len(n)//6)*266),(20,60,66))
        for i,k in enumerate(n):
            im=v[k] if isinstance(v[k],Image.Image) else Image.fromarray(np.clip(v[k],0,255).astype('uint8'));im=im.convert('RGBA')
            for x in (0,128):
                for y in (0,128):f.paste(im,(i%6*266+x,i//6*266+y),im)
        f.save(a[1])
    elif a[:1]==['pose']:prova_pose(a[1],a[2:])
    elif a[:1]==['foglio']:foglio(a[1],int(a[2]) if len(a)>2 else 1,[int(q) for q in a[3:]])
    else:
        p=s.Pacco()
        for n,im in superfici().items():p.metti(n,im,brilla=n.startswith(BRILLA))
        arredi(p);palombaro(p);p.scrivi(s.root/'data/serie/cisterne.pak')
