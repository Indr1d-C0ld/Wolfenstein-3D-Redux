"""Prepara le risorse del nuovo motore: 128 texel per cella, un solo formato.

  originale  data/serie/originale.pak   distribuibile: pareti e figure di Ironward (PixelLab), macchinari, oggetti e mitra di Officina
  oggetti    data/serie/oggetti.pak     distribuibile: arredi e tesori classici, modelli nostri di oggetti044.cpp
  soldati    data/serie/soldati.pak     distribuibile: guardia, SS, ufficiale e mutante, modelli nostri di soldati049.cpp, ogni gesto da otto o sedici angoli
  classica   data/locale/guardia.pak    solo in locale: la guardia ridisegnata dai file WL6 posseduti, che copre quella distribuibile
  pareti     data/locale/pareti.pak     solo in locale: i muri WL6 restaurati nella 023, a 128 texel; niente simboli del regime
  cast       data/locale/cast.pak       solo in locale: SS, ufficiale, mutante e cane, con lo stesso metodo

Uso: python3 strumenti/serie042.py [originale] [oggetti] [soldati] [classica] [pareti] [cast]      senza argomenti le prepara tutte
Le immagini restano a colori pieni con una tavolozza propria: e' il motore a portarle nella palette scelta.
"""
from pathlib import Path
import io,math,struct,sys,zipfile
import numpy as np
from PIL import Image,ImageDraw
import arma043
root=Path(__file__).resolve().parents[1]
iron=root/'.re/042/ironward/assets/pixellab'
pk3=root/'mod/pk3'
Y,X=np.mgrid[:128,:128]

class Pacco:
    """Ogni voce: nome, misure, punto di appoggio, segnali (1 = brilla al buio), tavolozza, pixel per colonne (255 = vuoto)."""
    def __init__(s):s.v={}
    def metti(s,nome,im,ax=None,ay=None,brilla=False):
        assert len(nome.encode())<=24,f'nome troppo lungo per il formato: {nome}'
        im=im if isinstance(im,Image.Image) else Image.fromarray(np.clip(im,0,255).astype('uint8'))
        a=np.array(im.convert('RGBA'));pieno=a[...,3]>=128
        rgb=Image.fromarray(a[...,:3]);col=np.unique(a[pieno][:,:3],axis=0) if pieno.any() else np.zeros((1,3),'uint8')
        if len(col)>250:
            q=rgb.quantize(250,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE);pal=np.array(q.getpalette()[:750],'uint8').reshape(-1,3);idx=np.array(q)
        else:
            pal=col.astype('uint8');chiave=lambda c:(c[...,0].astype(int)<<16)|(c[...,1].astype(int)<<8)|c[...,2]
            idx=np.searchsorted(chiave(pal),chiave(a[...,:3])).clip(0,len(pal)-1)
        idx=np.where(pieno,idx,255).astype('uint8');h,w=idx.shape
        s.v[nome]=(w,h,w//2 if ax is None else ax,h if ay is None else ay,int(brilla),pal,idx.T.tobytes())
    def scrivi(s,f):
        f.parent.mkdir(parents=True,exist_ok=True)
        with open(f,'wb') as o:
            o.write(b'OFC1'+struct.pack('<I',len(s.v)))
            for n,(w,h,ax,ay,b,pal,px) in s.v.items():
                o.write(n.encode().ljust(24,b'\0')+struct.pack('<HHhhHH',w,h,ax,ay,b,len(pal))+pal.tobytes()+px)
        print(f.relative_to(root),len(s.v),'immagini',f.stat().st_size//1024,'KiB')

# --- pennelli -------------------------------------------------------------------------------------------------------
def campo(seme,passo,forma=(128,128)):
    """Rumore periodico a grappoli di pixel: valori lisci, bordi netti dopo la soglia."""
    r=np.random.default_rng(seme).standard_normal((forma[0]//passo,forma[1]//passo))
    r=np.pad(r,((0,1),(0,1)),mode='wrap')
    y,x=np.mgrid[:forma[0],:forma[1]]/passo
    i,j=y.astype(int),x.astype(int);u,v=y-i,x-j;u,v=u*u*(3-2*u),v*v*(3-2*v)
    return (r[i,j]*(1-u)+r[i+1,j]*u)*(1-v)+(r[i,j+1]*(1-u)+r[i+1,j+1]*u)*v
def nuvola(seme,forma=(128,128)):return campo(seme,32,forma)+.6*campo(seme+1,16,forma)+.35*campo(seme+2,8,forma)
def gradini(v,n):return np.round(v*n)/n
def tessera(i):
    a=np.array(Image.open(iron.parent.parent/'client/sprites/walls.png').convert('RGB')).astype(float)
    return np.tile(a[:,i*64:i*64+64],(2,2,1))
BORDO=np.minimum(1,np.minimum(np.minimum(X,127-X),np.minimum(Y,127-Y))/26)
def sporca(rgb,seme,forza=.16,colature=6,tinta=(.92,.80,.62),basso=.25):
    """Usura coerente: chiazze di tono, colature dall'alto, sporco che sale dal pavimento.
    Le chiazze non toccano il bordo, cosi' le varianti della stessa superficie si affiancano senza salti."""
    r=np.random.default_rng(seme);n=nuvola(seme)*BORDO
    m=1-forza*(n>.55)-forza*(n>1.15)+forza*.6*(n<-1.0)
    rgb=rgb*m[...,None]
    for _ in range(colature):
        x=int(r.integers(0,128));y0=int(r.integers(0,50));l=int(r.integers(20,70));w=int(r.integers(1,4))
        for k in range(l):
            y=y0+k
            if y<128:rgb[y,np.arange(x,x+w)%128]*=np.array(tinta)*(1-.10*(1-k/l))
    f=gradini(np.clip((Y-92+8*campo(seme+7,8))/36,0,1),4)*basso
    return rgb*(1-f)[...,None]
FERRO=np.array((.80,.92,1.));OTTONE=np.array((1,.74,.36));RAME=np.array((1,.52,.28));ROSSO=np.array((1,.22,.14))

class Officina:
    """I macchinari della 030 ridisegnati senza palette, su una base qualsiasi."""
    def __init__(s,base,scuro=.72,seme=30):
        s.a=base.astype(float)*scuro;s.g=np.random.default_rng(seme).normal(0,3,(64,64)).repeat(2,0).repeat(2,1)
    def riempi(s,m,l,tono=(1,1,1)):
        v=(l+s.g)[...,None]*np.array(tono);s.a[m]=np.broadcast_to(v,s.a.shape)[m]
    def scatola(s,a,b,x,y,l,tono=FERRO):s.riempi((X>=a)&(X<=x)&(Y>=b)&(Y<=y),l,tono)
    def anello(s,cx,cy,r,w,tono):
        dx,dy=X-cx,Y-cy;u=(np.hypot(dx,dy)-r+w)/w;z=np.sqrt(np.clip(1-(2*u-1)**2,0,1))
        s.riempi((u>=0)&(u<=1),42+72*z-(dx+dy)*55/r+60*(abs(u-.29)<.08),tono)
    def bullone(s,cx,cy):
        d=(X-cx)**2+(Y-cy)**2;s.riempi(d<=10,19);s.riempi(d<=5,120-32*(X-cx+Y-cy),FERRO)
    def tubo(s,cx,r,tono,staffe=(19,103)):
        u=(X-cx)/r;s.riempi((u>.5)&(u<1.6),20)
        def corpo(z,m):s.riempi((abs(z)<=1)&m,46+92*np.sqrt(np.maximum(0,1-z*z))-48*z+52*(abs(z+.43)<.11),tono)
        corpo(u,Y>=0)
        for h in staffe:
            corpo((X-cx)/(r+4),abs(Y-h)<=5);s.riempi((abs(Y-h)==5)&(abs(X-cx)<=r+4),105-(Y-h)*15,FERRO);s.bullone(cx+1,h)
    def pozzo(s,cx,cy,r):
        d=np.hypot(X-cx,Y-cy);s.riempi(np.hypot(X-cx-4,Y-cy-5)<r+3,17);s.riempi(d<=r,15+(Y-cy)*.28);s.anello(cx,cy,r,9,FERRO)
        for i in range(8):
            a=math.tau*i/8;s.bullone(round(cx+(r-4)*math.cos(a)),round(cy+(r-4)*math.sin(a)))
    def cassetta(s,l,r,su,giu):
        s.scatola(l+4,su+5,r+5,giu+6,21);s.scatola(l,su,r,giu,47);s.scatola(l,su,r-3,giu-4,164);s.scatola(l+2,su+2,r-3,giu-4,84);s.scatola(l+8,su+9,r-10,giu-10,27)
        for u in (l+5,r-7):
            for v in (su+6,giu-8):s.bullone(u,v)
    def ruggine(s,seme,quanta=.9):
        n=nuvola(seme);m=n>quanta+.35;s.a[m]=s.a[m]*.45+np.array((112,58,22))*.62
        m=(n>quanta)&~m;s.a[m]=s.a[m]*.62+np.array((130,72,30))*.34

def ringhiera():
    a=np.zeros((56,128,4),'uint8');y,x=np.mgrid[:56,:128]
    def f(m,l,t=(.86,.94,1.)):a[m]=np.append(np.clip(np.array(t)*l,0,255),255)
    for c in (4,46,88):                                    # montanti; il quarto e' il primo della cella accanto
        for k,l in enumerate((46,150,104,70,40)):f((x==c+k)&(y>5),l)
    for c in range(12,128,14):
        if min(abs(c-q) for q in (6,48,90))>5:f((x==c)&(y>8)&(y<50),92);f((x==c+1)&(y>8)&(y<50),44)
    for k,l in enumerate((70,206,176,128,84,40)):f(y==2+k,l,(1,.80,.30))
    for k,l in enumerate((120,84,44)):f(y==49+k,l)
    return Image.fromarray(a)

def tubi(base):
    o=Officina(base);o.tubo(24,12,FERRO);o.tubo(62,16,RAME);o.tubo(99,8,OTTONE);o.pozzo(61,62,27);o.anello(61,62,20,6,ROSSO)
    for i in range(3):
        a=i*math.tau/3+.4;u=(X-61)*math.cos(a)+(Y-62)*math.sin(a);v=(Y-62)*math.cos(a)-(X-61)*math.sin(a);o.riempi((u>=0)&(u<17)&(abs(v)<2.6),158-v*37,ROSSO)
    o.anello(61,62,7,6,OTTONE);o.ruggine(311,1.0);return o.a
def ventola(base,t):
    o=Officina(base);o.pozzo(63,63,54);d=np.hypot(X-63,Y-63);th=np.arctan2(Y-63,X-63);q=(th-t/6+d*.013)%(math.tau/6)
    o.riempi((d<44)&(q<.74),50+88*q+38*np.cos(th+1)+36*(q<.08)+15*(d>40),FERRO);o.anello(63,63,14,12,OTTONE);o.bullone(63,63)
    k=o.a.copy();o.ruggine(312,1.05);m=d<45;o.a[m]=k[m];return o.a
def forno(base,t):
    """Bocca dell'altoforno: un arco murato con la grata davanti al metallo fuso."""
    o=Officina(base,.62);cx=63.5
    fuori=((abs(X-cx)<52)&(Y>54))|(np.hypot(X-cx,Y-54)<52);dentro=((abs(X-cx)<38)&(Y>52))|(np.hypot(X-cx,Y-52)<38)
    a=np.arctan2(Y-54,X-cx);conci=((a*9.5)%1<.10)&(Y<=54)|((Y%15<2)&(Y>54))
    o.riempi(fuori,np.where(conci,34,112-(X-cx)*.45-(Y-54)*.12+14*(nuvola(77)>.5)),(1,.80,.62))
    o.riempi((((abs(X-cx)<41)&(Y>52))|(np.hypot(X-cx,Y-52)<41))&~dentro,26,(1,.6,.4))
    n=np.sin(X*.17+3*np.sin(Y*.09-t)+2*campo(5,16))*.5+np.sin(Y*.21+2*t+2*campo(6,16))*.5
    c=np.clip(1.05-np.hypot((X-cx)/46,(Y-98)/72)+.22*n,0,1)
    fuoco=np.select([c>.80,c>.62,c>.46,c>.32,c>.18],[0,1,2,3,4],5)
    colori=np.array([(255,250,205),(255,218,96),(255,160,38),(232,92,16),(158,38,10),(74,16,10)],float)
    o.a[dentro]=colori[fuoco][dentro]
    for x in (38,51,64,77,90):
        m=dentro&(abs(X-x)<=2);o.riempi(m,30+26*(X-x==-2)+80*((X-x==2)&(c>.4)),(1,.55,.32))
    m=dentro&(abs(Y-70)<=2);o.riempi(m,34+34*(Y==68),(1,.55,.32))
    o.scatola(8,118,119,127,70,(1,.8,.62));o.scatola(8,118,119,119,140,(1,.8,.62));return o.a
def neon(base,t):
    o=Officina(base);o.tubo(18,6,FERRO);o.tubo(111,6,FERRO)
    for cx in (49,79):
        u=(X-cx)/10;o.riempi((abs(u)<1.4)&(abs(Y-63)<44),25);g=.93+.07*math.sin(t+cx)
        o.riempi((abs(u)<=1)&(abs(Y-63)<37),(268-95*u*u+18*(u<0))*g,(.62,1,1.06))
        for h in (24,102):o.riempi((abs(u)<1.5)&(abs(Y-h)<7),135-45*u*u-28*u-(Y-h)*4,FERRO);o.bullone(cx,h)
    return o.a
def quadro(base,acceso):
    o=Officina(base)
    for x in (43,62,81):o.tubo(x,5,FERRO,())
    o.cassetta(26,102,18,108)
    for x in (44,63,82):
        for h in (39,79):o.scatola(x-6,h-4,x+6,h+4,137,OTTONE);o.bullone(x,h)
        o.scatola(x-4,44,x+4,74,78);o.scatola(x-3,44,x+2,74,190 if acceso else 84,(.75,1,1) if acceso else FERRO);o.scatola(x-2,44,x-1,74,250 if acceso else 120)
        o.riempi((X-x)**2/25+(Y-91)**2/16<=1,36);o.riempi((X-x)**2/16+(Y-90)**2/9<=1,235,(.25,1,.62) if acceso else (1,.18,.10))
    return o.a
def leva(base,giu):
    o=Officina(base);o.tubo(63,7,FERRO,());o.cassetta(32,96,23,105);y=82 if giu else 41
    for x in (49,78):o.scatola(x-3,min(63,y),x+3,max(63,y),177,OTTONE);o.riempi((X-x)**2+(Y-63)**2<=36,82);o.bullone(x,63)
    m=(X>=41)&(X<=86)&(abs(Y-y)<=6);o.riempi(m,50+176*np.maximum(0,1-abs((Y-y)/6+.3)),ROSSO)
    o.riempi(((X-63)/6)**2+((Y-61)/5)**2<=1,240,(.21,1,.62) if giu else (1,.30,.10));return o.a

ORO=((255,214,92),(214,150,34),(122,74,14));ARGENTO=((226,240,252),(140,164,190),(62,76,98));ROSSA=((255,120,84),(196,40,26),(84,14,12))
def targa(a,serra,cx=64,cy=64):
    """La targa di smalto che dice quale chiave serve: colore pieno, bordo, toppa. Si legge anche da lontano."""
    c,m,s=serra;x,y=X-cx,Y-cy
    q=(abs(x)<=17)&(abs(y)<=17)&(abs(x)+abs(y)<=29);a[(abs(x-2)<=17)&(abs(y-2)<=17)&(abs(x-2)+abs(y-2)<=29)]*=.45
    a[q]=m;a[q&((x<=-15)|(y<=-15)|((x+y<=-27)))]=c;a[q&((x>=16)|(y>=16)|(x+y>=28))]=s
    a[q&(abs(x+y+9)<=1)&(abs(x)<12)]=c
    t=(x*x+(y+3)**2<=22)|((abs(x)<=2)&(y>0)&(y<=9))|((abs(x)<=3)&(y>6)&(y<=9));a[t]=(16,12,14);a[(x*x+(y+3)**2<=34)&(x*x+(y+3)**2>22)]=s
    for u in (4,14,109,119):                               # due fasce per lato, dello stesso smalto
        k=(X>=u)&(X<u+4)&(Y>=14)&(Y<116);a[k]=m;a[k&(X==u)]=c;a[k&(X==u+3)]=s
    return a
def calamita(a):
    """Porta magnetica: fascia di pericolo in alto e due spie rosse."""
    m=(Y>=10)&(Y<24)&(X>=8)&(X<120);a[m]=np.where((((X+Y)%20)<10)[m][:,None],np.array((226,170,34)),np.array((30,28,30)));a[(Y==10)&(X>=8)&(X<120)]=(255,226,130);a[(Y==24)&(X>=8)&(X<120)]*=.4
    for cx in (34,94):
        d=(X-cx)**2+(Y-64)**2;a[(X-cx-1)**2+(Y-65)**2<=81]*=.4;a[d<=72]=(58,62,68);a[d<=36]=ROSSA[1];a[(X-cx+2)**2+(Y-62)**2<=5]=(255,214,180);a[(d<=36)&(X-cx+Y-64>=6)]=ROSSA[2]
    return a
def battente(base,serra=None):
    """La porta della serie libera: telaio imbullonato, due specchi incassati, maniglia."""
    o=Officina(base,.92,31);o.scatola(0,0,127,3,150);o.scatola(0,124,127,127,40);o.scatola(0,0,3,127,132);o.scatola(124,0,127,127,46)
    for b,y in ((12,56),(70,114)):
        o.scatola(20,b,107,y,38);o.scatola(23,b+3,107,y,146);o.scatola(23,b+3,104,y-3,92)
        for h in range(b+9,y-6,8):o.scatola(29,h,98,h+1,60);o.scatola(29,h+2,98,h+2,128)
    for x in (10,117):
        for y in (12,38,64,90,116):o.bullone(x,y)
    o.scatola(12,56,16,76,40);o.scatola(10,54,14,74,190,OTTONE)
    return targa(o.a,serra) if serra else o.a
def guida(base):
    """Lo stipite: la gola scura in cui scorre il battente, fra due montanti."""
    o=Officina(base,.9,32)
    for a,x in ((0,51),(76,127)):
        o.scatola(a,0,x,127,96);o.scatola(a,0,a+2,127,168);o.scatola(x-2,0,x,127,48)
        for y in (10,42,84,116):o.bullone((a+x)//2,y)
    o.a[(X>51)&(X<76)]=(12,11,14);o.a[(X>=52)&(X<=54)]=(40,42,46);o.a[(X>=73)&(X<=75)]=(26,27,30);return o.a

# --- superfici originali --------------------------------------------------------------------------------------------
def lastre(l,a,tono,seme,smusso=26,crepe=3,fughe=.45):
    n=nuvola(seme);v=np.full((128,128),1.)
    v+=.09*(n>.5)+.07*(n>1.2)-.10*(n<-.6)-.08*(n<-1.3);v+=.05*(campo(seme+5,4)>1.0)-.06*(campo(seme+6,4)>1.3)
    u=(X+(l//2)*((Y//a)%2))%l;w=Y%a;quale=((X+(l//2)*((Y//a)%2))//l*7+(Y//a)*13)%5
    v*=np.array([1,.93,1.05,.97,1.02])[quale]
    rgb=v[...,None]*np.array(tono,float)
    rgb[(u==0)|(w==0)]*=fughe;rgb[((u==1)|(w==1))]+=smusso*.6;rgb[(u==l-1)|(w==a-1)]*=.80
    r=np.random.default_rng(seme+9)
    for _ in range(crepe):
        x,y=r.integers(0,128,2);d=r.uniform(0,math.tau)
        for _ in range(int(r.integers(18,46))):
            rgb[int(y)%128,int(x)%128]*=.52;rgb[int(y+1)%128,int(x)%128]+=9
            d+=r.normal(0,.5);x+=math.cos(d);y+=math.sin(d)
    return rgb
def selciato():
    r=np.random.default_rng(91);p=[]
    for j in range(9):
        for i in range(8):p.append((i*16+8*(j%2)+r.uniform(-2.5,2.5),j*14.22+r.uniform(-2,2)))
    p=np.array(p);dx=np.abs(X[...,None]-p[:,0]);dy=np.abs(Y[...,None]-p[:,1]);dx=np.minimum(dx,128-dx);dy=np.minimum(dy,128-dy)
    d=np.sqrt(dx**2+(dy*1.12)**2);o=np.sort(d,2);k=d.argmin(2);b=o[...,1]-o[...,0]
    q=p[k];sx=(X-q[...,0]+64)%128-64;sy=(Y-q[...,1]+64)%128-64
    v=88+r.uniform(-14,14,len(p))[k]-sx*2.0-sy*2.6;v=gradini(v/255,20)*255
    v=np.where(b<1.8,30,np.where(b<3.4,v*.72,v));return v[...,None]*np.array((.86,.94,1.06))
def pav_lamiera(b):
    a=b*.80;x,y=X%16,Y%16
    for ox,oy,s in ((0,0,1),(8,8,-1)):
        u=(X-ox)%16-7.5;v=(Y-oy)%16-7.5;p=(u+s*v)/1.41;q=(u-s*v)/1.41;m=(abs(q)<4.2)&(abs(p)<1.5);a[m]=a[m]*1.18+np.where((p<0)[m],34,-22)[:,None]
    return sporca(a,71,.12,0,basso=0)
def grata():
    a=np.full((128,128,3),13.);u,v=X%8,Y%16
    a[(u<3)]=np.array((96,104,112));a[u==0]=np.array((150,160,168));a[u==2]=np.array((58,64,72));a[(v<3)]=np.array((108,116,122));a[v==0]=np.array((164,172,178));a[v==2]=np.array((62,68,76))
    b=(X%64<4)|(Y%64<4);a[b]=np.array((84,92,100));a[(X%64==0)|(Y%64==0)]=np.array((150,158,166));pieno=(u<3)|(v<3)|b
    a=np.clip(sporca(a,72,.14,0,(1,.8,.6),0),0,255);return Image.fromarray(np.dstack([a,np.where(pieno,255,0)]).astype('uint8'))
def soffitto():
    a=lastre(128,64,(58,54,54),51,8,2);b=X%64
    m=(b>=22)&(b<42);v=np.select([b==22,b<26,b<38,b<41],[118,78,52,40],22);a[m]=(v[...,None]*np.array((1,.86,.74)))[m]
    a[(b>=42)&(b<47)]*=.45
    for y in range(8,128,16):
        for c in (24,39):
            d=(b-c)**2+((Y-y)**2);a[d<=2]=(124,106,92)
    return a
def trave():
    a=np.zeros((128,128,3));s=((X+Y)%32)<16
    a[:]=np.where(s[...,None],np.array((226,170,34)),np.array((34,32,34)))
    a*=(1-.16*(nuvola(61)>.6)-.14*(nuvola(61)>1.2))[...,None];a[Y==0]=(255,226,130);a[(Y>13)]=(24,22,26);a[Y==13]*=.5
    m=Y>=16;v=np.select([Y%64<3,Y%64<50],[130,82],54)+8*(nuvola(62)>.7);a[m]=(v[...,None]*np.array((1,.84,.70)))[m];return a
def gradino():
    a=sporca(tessera(2)*.86,63,.12,2);g=Y%32;a[g<5]=np.where((((X+Y)%24)<12)[g<5][:,None],np.array((222,168,36)),np.array((40,38,40)));a[g==0]=(250,222,140);a[g==5]*=.4;a[g>28]*=.55;return a
def asse(a,x0,y0,x1,y1,legno,chiaro=1.,seme=0):
    h,w=y1-y0,x1-x0;t=legno if h>=w else legno.transpose(1,0,2);r=np.random.default_rng(seme);oy,ox=r.integers(0,64),r.integers(0,8)
    p=np.roll(np.roll(t,oy,0),ox,1)[:h,:w]*chiaro;p=p*(np.array((1.12,1.0,.86)))
    p[0]=p[0]*1.30+16;p[:,0]=p[:,0]*1.2+10;p[-1]*=.45;p[:,-1]*=.55;a[y0:y1,x0:x1]=p
def cassa(alta):
    legno=tessera(4);a=np.full((128,128,3),18.)
    if alta:
        for i in range(6):asse(a,12+i*17+(i>0),10,12+(i+1)*17+2,118,legno,.80+.05*(i%2),i)
        for k in range(-7,8):
            for i in range(100):
                x=14+i;y=int(16+i*.96)+k
                if 0<=y<128:a[y,x]=legno[(i)%128,(k+40)%128]*np.array((1.2,1.02,.84))*(1.35 if k==-7 else .5 if k==7 else 1.05)
        for q in ((0,0,128,14),(0,114,128,128)):asse(a,*q,legno,1.08,q[1])
        for q in ((0,12,14,116),(114,12,128,116)):asse(a,*q,legno,1.02,q[0]+3)
        angoli=[(0,0),(104,0),(0,104),(104,104)]
    else:
        for i in range(3):asse(a,10,8+i*16,118,24+i*16,legno,.82+.06*(i%2),i+20)
        for q in ((0,0,128,10),(0,54,128,64)):asse(a,*q,legno,1.08,q[1]+5)
        for x in (0,57,114):asse(a,x,8,x+14,56,legno,1.02,x+9)
        a[64:]=a[:64];angoli=[(0,0),(104,0),(0,40),(104,40)]
    for x,y in angoli:
        m=(X>=x)&(X<x+24)&(Y>=y)&(Y<y+24)&(((X-x<8)|(Y-y<8)) if (x==0 and y==0) else ((x+23-X<8)|(Y-y<8)) if y==0 else ((X-x<8)|(y+23-Y<8)) if x==0 else ((x+23-X<8)|(y+23-Y<8)))
        a[m]=np.array((92,98,104))*(1+.25*((X+Y)%64<20))[m][:,None];
        for bx,by in ((x+4 if x==0 else x+19,y+4 if y==0 else y+19),(x+18 if x==0 else x+5,y+4 if y==0 else y+19),(x+4 if x==0 else x+19,y+18 if y==0 else y+5)):
            d=(X-bx)**2+(Y-by)**2;a[d<=4]=(38,40,44);a[d<=1]=(196,204,206)
    n=nuvola(81 if alta else 82);a*=(1-.13*(n>.7)-.12*(n>1.3))[...,None];return a
def saracinesca():
    a=np.zeros((128,128,3));u=Y%12;v=np.select([u==0,u<4,u<8,u<11],[158,118,98,74],34);a[:]=v[...,None]*np.array((.84,.95,1.04))
    a=sporca(a,64,.13,10,(1,.72,.46),.2);m=Y>=106;s=((X+Y)%28)<14;a[m]=np.where(s[m][:,None],np.array((224,168,34)),np.array((32,30,34)));a[Y==106]=(250,224,140);a[Y==105]*=.3
    for x in (0,1,126,127):a[:,x]*=.4
    return a
def uscita(base):
    o=Officina(base,.9);o.cassetta(24,104,14,66);m=(X>=33)&(X<=93)&(Y>=24)&(Y<=54);o.riempi(m,46,(.2,1,.5))
    f=((X-63.5)>-6)&((X-63.5)<6)&(Y>=36)&(Y<=50)|((abs(X-63.5)<(Y-25)*1.1)&(Y>=26)&(Y<=38));o.riempi(f,238,(.35,1,.55))
    o.cassetta(50,78,78,116);o.riempi((X-63)**2+(Y-95)**2<=49,40);o.riempi((X-63)**2+(Y-95)**2<=30,232,(.35,1,.55));return o.a
def colata(j,n):
    t=math.tau*j/n;f1,f2,f3=(campo(s,32)*2.6 for s in (101,102,103))
    v=np.sin(f1*1.7+t)+np.sin(f2*1.9-t)+.8*np.sin(f3*2.1+2*t)+.5*campo(104,8)
    k=np.select([v>1.35,v>.75,v>.05,v>-.75,v>-1.45],[0,1,2,3,4],5)
    return np.array([(255,248,196),(255,214,92),(255,164,42),(238,104,20),(176,52,14),(88,26,18)],float)[k]
def cielo():
    """Panorama notturno a tutto giro, 1024 x 256: nubi basse, luna, ciminiere e tetti."""
    w,h=1024,256;y,x=np.mgrid[:h,:w];r=np.random.default_rng(12)
    a=np.zeros((h,w,3));g=(y/h)[...,None];a[:]=np.array((14,18,42))*(1-g)+np.array((52,60,96))*g;a=gradini(a/255,40)*255
    for _ in range(220):a[int(r.integers(0,170)),int(r.integers(0,w))]=np.array((190,200,230))*r.uniform(.45,1)
    d=np.hypot(x-640,y-70);a[d<26]=(214,222,232);a[(d<26)&(np.hypot(x-648,y-64)<9)]=(180,190,206);a[(d<26)&(np.hypot(x-630,y-80)<6)]=(186,196,212);a[(d<26)&(np.hypot(x-634,y-62)<4)]=(190,198,214)
    al=np.clip(1-(d-26)/60,0,1);a+=gradini(al,6)[...,None]*np.array((26,32,44))*(d>=26)[...,None]
    n=campo(21,128,(h,w))+.7*campo(22,64,(h,w))+.45*campo(23,32,(h,w))+.22*campo(24,16,(h,w))
    for s,c in ((.35,(38,44,74)),(.75,(54,60,92)),(1.15,(74,80,112))):m=(n+y/500>s)&(d>30);a[m]=a[m]*.35+np.array(c)*.65
    base=205
    for i in range(46):
        x0=int(r.integers(0,w));l=int(r.integers(18,70));t=base-int(r.integers(0,34));c=np.array((13,14,24))+r.integers(0,7)
        xs=(x-x0)%w<l;a[xs&(y>=t)]=c;a[xs&(y==t)]=c*2.2
        if i%4==0:
            cx=x0+l//2;ht=int(r.integers(40,88));s=((x-cx)%w<7)&(y>=t-ht);a[s&(y<base)]=(17,17,28);a[((x-cx)%w==0)&(y>=t-ht)&(y<base)]=(48,52,74);a[((x-cx)%w<7)&(y>=t-ht)&(y<t-ht+2)]=(196,60,34)
            for q in range(26):
                yy=t-ht-4-q;xx=cx+3+int(q*1.6+3*math.sin(q*.5));rr=2+q*.32
                if yy>0:m=(((x-xx+w//2)%w-w//2)**2+(y-yy)**2<rr*rr);a[m]=a[m]*.55+np.array((74,66,78))*.45
        for _ in range(3):
            wx=x0+int(r.integers(3,max(4,l-4)));wy=t+int(r.integers(5,20));a[wy:wy+3,wx%w]=(238,176,74)
    a[y>=base+14]=(10,11,18);return a
def lampada():
    im=Image.new('RGBA',(64,64));d=ImageDraw.Draw(im)
    d.rectangle((31,0,32,24),fill=(40,40,44));d.rectangle((28,22,35,27),fill=(66,70,76));d.rectangle((28,22,29,27),fill=(120,126,130))
    d.polygon([(27,27),(36,27),(52,42),(11,42)],fill=(44,84,72));d.polygon([(27,27),(30,27),(20,42),(11,42)],fill=(92,140,120));d.polygon([(40,33),(52,42),(44,42)],fill=(24,48,44))
    d.rectangle((10,42,53,44),fill=(24,34,34));d.line((10,42,53,42),fill=(128,172,150));d.ellipse((22,41,41,51),fill=(255,214,120));d.ellipse((25,42,38,49),fill=(255,248,214));return im
def vampa(k):
    """Fiammata alla volata: petali disuguali a tinte piene, cuore bianco."""
    r=np.random.default_rng(400+k);y,x=np.mgrid[:200,:200]-99.5;d=np.hypot(x,y);t=np.arctan2(y,x);raggio=np.full(d.shape,20.)
    for i in range(11):
        a=math.tau*i/11+k*.9+r.normal(0,.10);l=r.uniform(26,88) if i%2 else r.uniform(18,46);da=np.angle(np.exp(1j*(t-a)));raggio=np.maximum(raggio,20+l*np.exp(-(da/(.10+.10*r.random()))**2))
    raggio*=1+.10*np.sin(t*13+k*2)*np.sin(t*7+k);im=np.zeros((200,200,4),'uint8')
    for f,c in ((1.,(118,24,8)),(.90,(186,52,14)),(.76,(236,104,24)),(.60,(255,166,52)),(.44,(255,214,112)),(.28,(255,244,196)),(.16,(255,255,246))):q=d<raggio*f;im[q,:3]=c;im[q,3]=255
    return Image.fromarray(im)

def png(p):return Image.open(p).convert('RGBA')

def originale():
    p=Pacco();mattone=sporca(tessera(8)*np.array((1.0,.92,.88)),41,.09,4);scuro=sporca(tessera(9)*np.array((1.36,1.18,1.08)),42,.14,5);acciaio=sporca(tessera(6)*np.array((.86,.96,1.0)),43,.12,7,(1,.70,.42));riv=sporca(tessera(7)*np.array((.9,.98,1.0)),44,.12,6,(1,.68,.40))
    cem=sporca(tessera(2)*np.array((1.0,.96,.88)),45,.13,5)
    for n,a in dict(mattone=mattone,mattone_scuro=scuro,cemento=cem,lamiera=acciaio,rivetti=riv,pavimento=lastre(64,64,(104,94,86),50),pav_lamiera=pav_lamiera(tessera(14)*np.array((.86,.92,.96))),
        grata=grata(),soffitto=soffitto(),trave=trave(),gradino=gradino(),cassa=cassa(True),cassa_bassa=cassa(False),tubi=tubi(mattone),saracinesca=saracinesca(),uscita=uscita(riv),selciato=selciato()).items():p.metti(n,a)
    # varianti: stessa muratura, usura diversa, per non leggere la ripetizione sulle pareti alte
    for k,s in ((1,141),(2,241)):
        for n,a in dict(mattone=sporca(tessera(8)*np.array((1.0,.92,.88)),s,.08,3,basso=.10),mattone_scuro=sporca(tessera(9)*np.array((1.36,1.18,1.08)),s+1,.12,3,basso=.10),cemento=sporca(tessera(2)*np.array((1.0,.96,.88)),s+4,.12,3,basso=.10),
            pavimento=lastre(64,64,(104,94,86),50,crepe=k-1)*(1-.10*((nuvola(s+9)*BORDO)>.6))[...,None],soffitto=soffitto()*(1-.12*((nuvola(s+11)*BORDO)>.5))[...,None]).items():p.metti(f'{n}.v{k}',a)
    p.metti('ringhiera',ringhiera(),0,56)
    p.metti('porta',battente(acciaio));p.metti('porta_oro',battente(riv,ORO));p.metti('porta_arg',battente(riv,ARGENTO));p.metti('porta_mag',calamita(battente(riv)));p.metti('stipite',guida(acciaio))
    st=sporca(tessera(3),46,.12,4);p.metti('striscia',np.vstack([cem[:64],st[64:]]))
    pil=cem.copy();pil[54:86]=st[24:56] if False else pil[54:86];s=((X+Y)%28)<14;m=(Y>=56)&(Y<80);pil[m]=np.where(s[m][:,None],np.array((214,160,34)),np.array((36,34,38)));pil[(X<3)]*=1.25;pil[(X>124)]*=.6;p.metti('pilastro',sporca(pil,47,.12,3))
    for j in range(8):
        t=math.tau*j/8;p.metti(f'ventola.{j}',ventola(acciaio,t));p.metti(f'forno.{j}',forno(mattone,t),brilla=True);p.metti(f'neon.{j}',neon(acciaio,t),brilla=True)
    for j in range(16):p.metti(f'colata.{j}',colata(j,16),brilla=True)
    p.metti('quadro.0',quadro(mattone,True),brilla=True);p.metti('quadro.1',quadro(mattone,False),brilla=True);p.metti('leva.0',leva(riv,False),brilla=True);p.metti('leva.1',leva(riv,True),brilla=True)
    p.metti('cielo',cielo());p.metti('lampada',lampada(),32,0,True)
    for n,f in dict(munizioni='ammo',medicina='medkit').items():
        im=png(iron/f'items/{f}.png');p.metti(n,im,32,im.getbbox()[3])
    # oggetti e fuochi disegnati per Officina nelle note 033-035
    def pagina(z,nome,k,n,ay=None,brilla=False,ogni=1):
        for j in range(n):
            im=Image.open(io.BytesIO(z.read(f'textures/R{k:03d}00{j*ogni:02d}.png'))).convert('RGBA');im=Image.fromarray(np.array(im)[::2,::2]);p.metti(nome if n==1 else f'{nome}.{j}',im,64,ay or im.getbbox()[3],brilla)
    with zipfile.ZipFile(pk3/'rottami035.pk3') as z:pagina(z,'barile',213,1);pagina(z,'barile_rotto',214,1);pagina(z,'scoppio',216,12,124,True,2)
    with zipfile.ZipFile(pk3/'nebbia033.pk3') as z:
        pagina(z,'fiamma',195,12,124,True,2)
        for j in range(16):
            im=Image.fromarray(np.array(Image.open(io.BytesIO(z.read(f'textures/R19900{j*2:02d}.png'))).convert('RGBA'))[::2,::2]);p.metti(f'vapore.{j}',im,64,124)
    arma043.metti(p)                                         # modelli nostri, uguali nelle due serie
    for k in range(3):p.metti(f'vampa.{k}',vampa(k),100,100,True)
    p.scrivi(root/'data/serie/originale.pak')

# --- serie WL6, solo locale -----------------------------------------------------------------------------------------
def classica():
    """La guardia di Wolfenstein 3D ridisegnata a definizione quadrupla dai fotogrammi del VSWAP: resta in locale."""
    import guardia043
    p=Pacco();quali={'cade0':('cade0','cade1'),'cade1':('cade2','cade3'),'cade2':('cade4',),'cade3':('cade5',)}
    for n,im in guardia043.tutte():
        ys,xs=np.where(im[...,3]>0);x,y=xs.min(),ys.min();f=im[y:ys.max()+1,x:xs.max()+1]
        for q in quali.get(n,(n,)):p.metti('guardia.'+q,f,128-x,len(f) if n.startswith('cade') else len(im)-y)
    p.scrivi(root/'data/locale/guardia.pak')
    # la palette del gioco, dal campione locale a sei bit
    pal=np.frombuffer((root/'.re/run/lab/gamepal.dac').read_bytes(),dtype=np.uint8).astype(int)*255//63;(root/'data/locale/wl6.pal').write_bytes(pal.astype('uint8').tobytes()[:768])
def oggetti():
    import oggetti044
    p=Pacco();oggetti044.metti(p);p.scrivi(root/'data/serie/oggetti.pak')
def soldati():
    import soldati049
    p=Pacco();soldati049.metti(p);p.scrivi(root/'data/serie/soldati.pak')
# nome nel motore e pagina VSWAP. Stemmi, ritratti e bandiere del regime restano fuori apposta
PARETI={'pietra':0,'pietra_alta':2,'muschio':50,'marmo':68,'marmo_crepa':76,'marmo_scarico':72,'carta':84,'blu':14,'blu_alta':16,'cella_blu':8,'cella_ossa':12,'legno':22,'acciaio':28,'divieto':26,'porta_acciaio':98,'mattone_rosso':32,'mattone_misto':74,'roccia':56,'tessera':86,'intonaco':94,'grigio':42,'binario':40}
def pareti():
    p=Pacco()
    with zipfile.ZipFile(pk3/'ambiente023.pk3') as z:
        for n,k in PARETI.items():p.metti(n,Image.open(io.BytesIO(z.read(f'textures/R{k:03d}0000.png'))).convert('RGB').resize((128,128),Image.Resampling.NEAREST))
        # le porte del 1992: battente turchese, stipite, e la porta con serratura distinta dal colore della targa
        def pagina(k):return np.array(Image.open(io.BytesIO(z.read(f'textures/R{k:03d}0000.png'))).convert('RGB').resize((128,128),Image.Resampling.NEAREST)).astype(float)
        for n,a in dict(porta=pagina(98),stipite=pagina(100),porta_oro=targa(pagina(104),ORO),porta_arg=targa(pagina(104),ARGENTO),porta_mag=calamita(pagina(104))).items():p.metti(n,a)
    p.scrivi(root/'data/locale/pareti.pak')
def cast():
    import cast044
    p=Pacco()
    for c,n,im in cast044.tutti():
        ys,xs=np.where(im[...,3]>0);x,y=xs.min(),ys.min();f=im[y:ys.max()+1,x:xs.max()+1];p.metti(f'{c}.{n}',f,128-x,len(f) if n.startswith('cade') else len(im)-y)
    p.scrivi(root/'data/locale/cast.pak')
if __name__=='__main__':
    for q in sys.argv[1:] or ['originale','oggetti','soldati','classica','pareti','cast']:{'originale':originale,'oggetti':oggetti,'soldati':soldati,'classica':classica,'pareti':pareti,'cast':cast}[q]()
