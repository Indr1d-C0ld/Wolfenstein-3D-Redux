"""La guardia classica ridisegnata a definizione quadrupla, a partire dai fotogrammi 64 x 64 del VSWAP posseduto.

Ogni punto originale si assegna a un materiale (panno, pelle, elmo, cuoio, stivali, sangue...). I contorni dei materiali e
i toni si ricostruiscono a 256 x 256, poi ogni materiale riceve la propria tavolozza, le pieghe, i riflessi e le finiture.
"""
import numpy as np
from scipy.ndimage import gaussian_filter,distance_transform_edt,label,binary_dilation,binary_erosion,median_filter
from vswap042 import Vswap,GUARDIA,root
Z=4;N=64*Z
VUOTO,PANNO,PELLE,ELMO,CUOIO,STIVALE,SANGUE,CAPELLI,FUOCO,ARGENTO=range(10)
pal=np.frombuffer((root/'data/locale/wl6.pal').read_bytes(),'uint8').reshape(-1,3).astype(float)
luma=pal@np.array((.30,.59,.11))
def rampa(*c):
    """Tavolozza di un materiale: dai toni in ombra alle luci, con la tinta che gira."""
    c=np.array(c,float);x=np.linspace(0,1,len(c));q=np.linspace(0,1,11);return np.stack([np.interp(q,x,c[:,k]) for k in range(3)],1)
RAMPE={PANNO:rampa((26,17,12),(58,38,24),(94,64,38),(128,90,54),(160,117,72),(190,146,94),(220,182,130)),
       PELLE:rampa((58,26,18),(112,58,40),(164,96,68),(204,138,100),(232,176,136),(250,214,182)),
       ELMO:rampa((16,19,20),(38,43,43),(64,71,68),(94,102,95),(128,136,124),(168,175,160),(222,226,212)),
       CUOIO:rampa((8,8,10),(22,20,22),(40,36,36),(66,58,54),(104,92,84),(160,146,132)),
       STIVALE:rampa((6,7,12),(15,17,27),(27,31,46),(44,51,72),(72,82,108),(120,134,160),(188,200,218)),
       SANGUE:rampa((44,2,4),(94,6,8),(142,12,12),(188,26,20),(226,62,44)),
       CAPELLI:rampa((70,44,14),(126,86,28),(178,132,52),(218,178,86),(246,220,142)),
       ARGENTO:rampa((40,42,46),(92,96,100),(150,154,156),(204,208,206),(246,248,242))}

def materiali(a,testa):
    """Un materiale per ogni punto dell'originale. testa: riga sotto cui finisce l'elmo (-1 se non si sa)."""
    m=np.zeros(a.shape,int);y=np.mgrid[:64,:64][0]
    tan=(a>=199)&(a<=223);grigio=((a>=16)&(a<=31))|(a==7)|(a==8)|(a==15);nero=a==0
    blu=((a>=144)&(a<=159))|(a==1)|(a==9);rosso=((a>=32)&(a<=47))|(a==4)|(a==12)
    m[tan]=PANNO;m[grigio]=CUOIO;m[nero]=CUOIO;m[blu]=STIVALE;m[rosso]=SANGUE;m[(a>=48)&(a<=79)|(a==14)]=CAPELLI
    resto=(a>=0)&(m==0);m[resto]=PANNO
    chiaro=grigio&(luma[np.clip(a,0,255)]>135)&(y>testa);m[chiaro]=ARGENTO
    return m
def elmo(a):
    """L'elmo e' la macchia grigia piu' grande: la si riconosce anche quando vola via."""
    g=((a>=16)&(a<=31))|(a==7)|(a==8);l,n=label(g,np.ones((3,3)));
    if not n:return np.zeros_like(g)
    d=[((l==i+1)*(luma[np.clip(a,0,255)]>50)).sum() for i in range(n)];return l==1+int(np.argmax(d))

def ingrandisci(a,m,n=10,luma=luma):
    """Contorni e toni a definizione quadrupla: vince il materiale con piu' peso attorno al punto."""
    g=lambda x,s:gaussian_filter(np.kron(x.astype(float),np.ones((Z,Z))),s*Z,mode='constant')
    peso=np.stack([g(m==k,.42) for k in range(n)]);peso[VUOTO]*=.94
    M=peso.argmax(0);L=np.zeros((N,N));l=luma[np.clip(a,0,255)]
    for k in range(1,n):
        w=g(m==k,.50)+1e-6;v=g((m==k)*l,.50)/w;fino=g((m==k)*l,.34)/(g(m==k,.34)+1e-6)
        L[M==k]=(v+.75*(fino-v)+.55*(v-g((m==k)*l,1.1)/(g(m==k,1.1)+1e-6)))[M==k]
    return M,L
"""Toni estremi dell'originale per ogni materiale, per portarli su 0..1."""
SCALA={PANNO:(38,205),PELLE:(95,215),ELMO:(6,196),CUOIO:(0,165),STIVALE:(0,24),SANGUE:(20,110),CAPELLI:(60,230),ARGENTO:(120,220),FUOCO:(0,255)}
OCCHI=(0x8f,0xc6)
# mani: centro nell'originale, fotogramma per fotogramma (li' pelle e panno hanno gli stessi colori)
MANI={50:((23.5,43.7),(41,43.6)),51:((36.6,44.6),),52:((32.4,42.6),),53:((24,43.2),),54:((24.6,42.8),(40,43.2)),55:((39.4,44.6),),56:((31.4,43),),57:((28,45.6),),
58:((31,38),),59:((21.6,35.6),(39.6,39.6)),60:((24.6,38.6),(37.6,41.6)),62:((40,43.6),),63:((37,43.8),),64:((37.4,40.6),),65:((26,38.6),(41.2,36.2)),
66:((24,40),(42.2,39.8)),67:((22.4,38.6),(36.4,39.8)),69:((24,43.2),),70:((24.6,42.8),(40.4,43.6)),71:((40.6,44.6),),72:((32.2,43),),73:((31.2,41.2),(43.6,38.6)),
74:((24.6,38.6),(35,37.2)),75:((26.6,39),),76:((25.2,38),),77:((21.2,41.4),),79:((43.6,41.4),),80:((38,41.4),),
82:((23.6,40),(41.6,39.8)),83:((22.4,38.2),(36.2,39.8)),85:((24,43.2),),86:((24.6,42.4),(41,43.6)),87:((40.6,43.6),),88:((32.2,43),),89:((31.2,40.6),(43.6,38.2)),
90:((23,30.6),(43.2,37.8)),94:((19.4,41.2),(43.6,39.2)),91:((46,30.6),),92:((58.5,39.2),),93:((40,56.8),(57.6,52)),96:((22.6,39.2),(41.6,41.8))}
Yp,Xp=np.mgrid[:N,:N];U,W=(Xp+.5)/Z,(Yp+.5)/Z                 # coordinate in punti dell'originale
SMUSSO=1.10                                                  # i monitor dell'epoca allungavano i punti: la figura torna slanciata

def gobba(cx,cy,sx,sy):return np.exp(-((U-cx)/sx)**2-((W-cy)/sy)**2)
class Figura:
    soggolo=True                                             # sottogola dell'elmo e mascella in ombra
    def __init__(s,a,vista,mani=()):
        s.a,s.vista,s.mani=a,vista,mani;h=elmo(a);m=materiali(a,26);m[h]=ELMO
        occhi=np.isin(a,OCCHI)|((((a>=144)&(a<=159))|(a==1)|(a==9))&(np.mgrid[:64,:64][0]<28));ys,xs=np.where(occhi);s.occhi=(xs.mean()+.5,ys.min()+.5) if len(xs) else None
        m[occhi]=PANNO;a=a.copy();a[occhi]=206
        gy,gx=np.mgrid[:64,:64]+.5
        for x,y in mani:m[(m==PANNO)&(((gx-x)/2.1)**2+((gy-y)/2.7)**2<1)]=PELLE
        # nuca, collo e guance: panno solo sotto il colletto
        ey,ex=np.where(h);s.elmo=(ex.min(),ey.min(),ex.max()+1,ey.max()+1)
        vicino=np.zeros_like(h);vicino[s.elmo[1]:s.elmo[3]+4,s.elmo[0]-1:s.elmo[2]+1]=True;vicino&=np.abs(gx-(s.occhi[0] if s.occhi else (s.elmo[0]+s.elmo[2])/2))<6.5
        if vista is not None:m[vicino&(m==PANNO)&(np.mgrid[:64,:64][0]<s.elmo[3]+(3 if s.occhi is None else 2.6))]=PELLE
        if vista is not None:m[vicino&(m==CUOIO)&(gy<s.elmo[1]+5.4)]=ELMO                 # niente buchi nella calotta
        s.m=m;s.M,L=ingrandisci(a,m);s.T=np.zeros((N,N))
        for k,(lo,hi) in SCALA.items():q=s.M==k;s.T[q]=np.clip((L[q]-lo)/(hi-lo),0,1)
        s.T[s.M==STIVALE]=s.T[s.M==STIVALE]**1.35*.86
    def tinta(s,masc,mat,tono):s.M[masc]=mat;s.T[masc]=np.broadcast_to(tono,s.T.shape)[masc]
    def cupola(s):
        """L'originale taglia la cima dell'elmo a gradini: la si arrotonda, e si liscia la falda."""
        if s.vista is None:return
        y0=int(s.elmo[1]*Z);base=y0+13;xs=np.where(s.M[base]==ELMO)[0]
        if len(xs)<12:return
        c,h=(xs[0]+xs[-1])/2,max(20.5,(xs[-1]-xs[0])/2+.5);y,x=np.mgrid[:N,:N]
        sotto=(y>base)&(y<s.elmo[3]*Z-5)&(np.abs(x-c)<=h)&(s.M==VUOTO)
        dentro=(y<=base)&(y>=y0-3)&(np.abs(x-c)<=h*np.clip(1-np.clip((base-y)/16.5,0,1)**2.3,0,1)**.5)
        e=s.M==ELMO;via=distance_transform_edt(~e,return_indices=True)[1];tono=s.T[via[0],via[1]]
        # volume della calotta: luce da sinistra in alto, il lato destro gira in ombra
        n=(x-c)/h;volume=.62-.30*n-.34*n*n+.16*np.exp(-((n+.42)/.22)**2-((y-y0-6)/5.)**2)
        s.M[sotto]=ELMO;s.T[sotto]=np.clip(tono,.12,1)[sotto];s.M[dentro]=ELMO;s.T[dentro]=(.45*tono+.55*np.clip(volume,.08,1))[dentro]
        s.M[(y<base-1)&(y>=y0-4)&e&~dentro]=VUOTO
        e=s.M==ELMO;col=np.where(e.any(0))[0];basso=np.zeros(N,int);basso[col]=N-1-np.argmax(e[::-1],0)[col];liscio=basso.copy();liscio[col]=median_filter(basso[col],9,mode='nearest')
        for x in col:
            a,b=basso[x],liscio[x]
            if b>a and b-a<9:s.T[a+1:b+1,x]=s.T[a,x];s.M[a+1:b+1,x]=ELMO
            elif a>b and a-b<9:s.M[b+1:a+1,x]=PELLE if s.M[min(N-1,a+1),x]!=VUOTO else VUOTO;s.T[b+1:a+1,x]=.3
        s.falda=(col,liscio)
    def orlo_elmo(s):
        if s.vista is None:return
        for x,b in zip(s.falda[0],s.falda[1][s.falda[0]]):
            for d,(k,q) in enumerate(((.55,0),(.8,.34),(.9,.24),(.5,0))):
                if s.M[b-d,x]==ELMO:s.T[b-d,x]=np.clip(s.T[b-d,x]*k+q,0,1)
    def viso(s):
        if s.occhi is None or s.vista not in (0,1,2,6,7):return
        cx,ey=s.occhi;destra=s.vista in (6,7);d=-1 if destra else 1     # si disegna rivolto a sinistra, poi si specchia
        e=s.M==ELMO
        if s.vista==0:
            u,w=U-cx,W-ey;meta=np.where(w<2,4.0,4.0-1.55*np.clip((w-2)/3.4,0,1)**1.5);f=(np.abs(u)<meta)&(w>-1.2)&(w<5.35)&~e
            t=.66-.045*u-.26*np.clip(np.abs(u)/meta,0,1)**3-.34*np.clip((.35-w)/1.2,0,1)-.05*np.clip(w-3,0,2)
            g=lambda a,b,sx,sy:np.exp(-((u-a)/sx)**2-((w-b)/sy)**2)
            t+=.12*g(-2.4,1.7,.8,.6)+.07*g(2.3,1.7,.8,.6)-.22*g(-1.55,.35,.9,.5)-.24*g(1.55,.35,.9,.5)-.10*g(-2.9,3.4,.8,1.1)-.14*g(2.9,3.4,.9,1.1)
            t+=.16*((np.abs(u+.12)<.32)&(w>.5)&(w<2.5))-.18*((u>.22)&(u<.85)&(w>.6)&(w<2.6))+.06*g(0,2.35,.5,.3)+.09*g(0,4.85,.8,.35)+.09*((np.abs(u)<.9)&(np.abs(w-4.05)<.17))
            t=np.where((np.abs(u)<.85)&(np.abs(w-2.75)<.13),.22,t);t=np.where((np.abs(u)<1.45)&(np.abs(w-3.62)<.13),.10,t);t-=.12*((np.abs(u)<1.0)&(np.abs(w-4.45)<.15))
            s.tinta(f,PELLE,np.clip(t,0,1))
            for q in (-1.62,1.62):
                s.tinta(f&(np.abs(u-q)<.88)&(np.abs(w-.12)<.14),CUOIO,.18);s.tinta(f&(np.abs(u-q)<.62)&(w>.24)&(w<.62),ARGENTO,.55);s.tinta(f&(np.abs(u-q)<.26)&(w>.24)&(w<.66),STIVALE,.52)
                s.tinta(f&(np.abs(u-q)<1.0)&(np.abs(w+.42)<.13),CAPELLI,.05)
            for q in (-1,1) if s.soggolo else ():s.tinta((np.abs(u*q-meta+.05)<.20)&(w>-.4)&(w<4.6)&~e,CUOIO,.42);
            if s.soggolo:s.tinta((np.abs(w-5.3+.06*u*u)<.17)&(np.abs(u)<2.2),CUOIO,.40)
        else:
            u,w=(U-cx)*d,W-ey
            if s.vista in (1,7):
                u=u+.15;sin=np.where(w<.9,-2.05,np.where(w<2.4,-2.05-.10*(w-.9),-1.9+.32*np.clip(w-3.6,0,2)))
                f=(u>sin)&(u<3.3-.55*np.clip(w-2.2,0,3))&(w>-1.2)&(w<5.2)&~e
                g=lambda a,b,sx,sy:np.exp(-((u-a)/sx)**2-((w-b)/sy)**2)
                t=.70-.075*np.clip(u-.4,0,4)-.32*np.clip((.35-w)/1.2,0,1)-.05*np.clip(w-3,0,2)+.13*g(.9,1.75,.9,.6)-.22*g(1.1,.35,.8,.45)-.2*g(-1.3,.35,.5,.45)-.12*g(1.7,3.4,.9,1.0)
                t+=.14*((np.abs(u+.75)<.30)&(w>.4)&(w<2.5))-.16*((u>-.45)&(u<.05)&(w>.7)&(w<2.6))+.08*g(-.6,4.85,.7,.35)
                t=np.where((u>-1.25)&(u<.0)&(np.abs(w-2.75)<.13),.22,t);t=np.where((u>-1.55)&(u<.55)&(np.abs(w-3.62)<.13),.10,t);t+=.08*((u>-1.2)&(u<.1)&(np.abs(w-4.05)<.17))
                s.tinta(f,PELLE,np.clip(t,0,1))
                for q,l in ((-1.45,.42),(1.05,.62)):
                    s.tinta(f&(np.abs(u-q)<l+.22)&(np.abs(w-.12)<.14),CUOIO,.18);s.tinta(f&(np.abs(u-q)<l)&(w>.24)&(w<.62),ARGENTO,.55);s.tinta(f&(np.abs(u-q+.12)<.25)&(w>.24)&(w<.66),STIVALE,.52)
                    s.tinta(f&(np.abs(u-q)<l+.32)&(np.abs(w+.42)<.13),CAPELLI,.05)
                if s.soggolo:s.tinta((np.abs(u-3.15+.62*np.clip(w-.6,0,9))<.20)&(w>-.4)&(w<4.9)&~e,CUOIO,.42)
            else:
                # profilo: si ritaglia la sagoma di fronte, naso, labbra e mento
                punti=np.array([(-1.4,-1.1),(-1.4,.05),(-1.15,.45),(-1.75,1.55),(-2.3,2.15),(-2.0,2.55),(-1.3,2.72),(-1.62,3.2),(-1.25,3.55),(-1.55,3.95),(-1.2,4.3),(-1.45,4.85),(-1.05,5.35),(.3,5.4)])
                sin=np.interp(w,punti[:,1],punti[:,0]);zona=(w>-1.1)&(w<5.4)&(u<1.2)&(u>-5)&~e
                fuori=zona&(u<sin)&((s.M==PANNO)|(s.M==PELLE)|(s.M==CUOIO)|(s.M==STIVALE));s.M[fuori]=VUOTO
                f=zona&(u>=sin)&(u<1.2)|((u>=1.2)&(u<2.7-.5*np.clip(w-3,0,3))&(w>-1.1)&(w<4.9)&~e)
                g=lambda a,b,sx,sy:np.exp(-((u-a)/sx)**2-((w-b)/sy)**2)
                t=.76-.10*np.clip(u+.6,0,4)-.30*np.clip((.35-w)/1.2,0,1)+.10*g(.2,1.8,.9,.6)-.20*g(-.5,.4,.6,.4)-.12*g(.9,3.6,.9,.9)-.05*np.clip(w-3,0,2)
                t=np.where((u<-.35)&(np.abs(w-3.55)<.13),.10,t);t=np.where((u>-1.9)&(u<-1.05)&(np.abs(w-2.62)<.13),.26,t)
                s.tinta(f,PELLE,np.clip(t,0,1));s.tinta(f&(np.abs(u+.55)<.62)&(np.abs(w-.12)<.14),CUOIO,.18);s.tinta(f&(np.abs(u+.62)<.42)&(w>.24)&(w<.60),ARGENTO,.55);s.tinta(f&(np.abs(u+.80)<.22)&(w>.24)&(w<.64),STIVALE,.52)
                s.tinta(f&(np.abs(u+.6)<.75)&(np.abs(w+.42)<.13),CAPELLI,.05)
                if s.soggolo:s.tinta((np.abs(u-2.3+.50*np.clip(w-.4,0,9))<.20)&(w>-.4)&(w<5.0)&~e,CUOIO,.42)
    def pistola(s,cx,cy):
        """Vista di fronte: due mani strette sotto il carrello."""
        u,w=U-cx,W-cy;mani=((u/3.5)**2+((w-2.3)/1.95)**2<1);t=.74-.05*u-.13*np.clip(w-2.3,0,3)
        for k in range(4):t=np.where((np.abs(w-(.95+.78*k)-.05*u)<.13)&(np.abs(u)>.5),.26,t)
        t=np.where(np.abs(u-.15)<.13,.24,t);s.tinta(mani,PELLE,np.clip(t,0,1))
        s.tinta((np.abs(u)<1.05)&(w>-1.75)&(w<1.15),ELMO,.16+.10*(u<-.55)-.08*(u>.6));s.tinta((np.abs(u+.80)<.14)&(w>-1.6)&(w<1.0),ELMO,.62);s.tinta((np.abs(u)<1.05)&(np.abs(w+1.62)<.14),ELMO,.50)
        s.tinta((np.abs(u)<.20)&(w>-2.2)&(w<-1.7),ELMO,.40);r=np.hypot(u,w+.35);s.tinta(r<.72,ELMO,.66);s.tinta(r<.46,CUOIO,.0);s.tinta((np.abs(u)<.5)&(w>.62)&(w<.95),CUOIO,.05)
    def finiture(s):
        c=s.M==CUOIO;y=np.mgrid[:64,:64][0];b=(s.m==ARGENTO)&(y>=31)&(y<=41);p=s.M==PANNO
        def segna(q,d):s.T[q&(s.M==PANNO)]=np.clip(s.T[q&(s.M==PANNO)]+d,0,1)
        def bottone(x,y0):r=np.hypot(U-x,W-y0);q=(r<.42)&(s.M==PANNO);segna((np.hypot(U-x-.18,W-y0-.22)<.46),-.28);s.tinta(q,ARGENTO,.45);s.tinta(q&(U<x)&(W<y0),ARGENTO,.95)
        if b.any() and s.vista in (0,1,7):
            ys,xs=np.where(b);l,n=label(b);k=1+int(np.argmax([(l==i+1).sum() for i in range(n)]));ys,xs=np.where(l==k);bx,by=xs.mean()+.5,ys.mean()+.5
            lato={0:0,1:1.0,7:-1.0}[s.vista];asse=lambda w:bx+lato*.12*(by-w)
            segna((np.abs(U-asse(W))<.14)&(W>by-9)&(W<by+5.6),-.30);segna((np.abs(U-asse(W)-.27)<.14)&(W>by-9)&(W<by+5.6),.10)
            for q in (-7.2,-5.0,-2.8,2.4):bottone(asse(by+q)-.55,by+q)
            for d in ((-1,1) if s.vista==0 else (1,) if s.vista==1 else (-1,)):
                px,py=bx+d*(4.0 if s.vista==0 else 4.6),by-6.6;du,dw=np.abs(U-px),W-py;patta=(du<1.75)&(dw>0)&(dw<1.15+.45*(1-du/1.75));tasca=(du<1.6)&(dw>0)&(dw<3.8)
                segna(tasca&~binary_erosion(tasca),-.22);segna(patta&~binary_erosion(patta),-.34);segna((du<1.6)&(np.abs(dw-.35)<.13),.12);bottone(px,py+1.05)
                gx=bx+d*(3.7 if s.vista==0 else 4.0);q=(np.abs(U-gx)<1.35)&(W>by-1.0)&(W<by+2.0);s.tinta(q,CUOIO,.42-.10*(U-gx));s.tinta(q&(W<by-.75),CUOIO,.80);s.tinta(q&(np.abs(W-by-.55)<.13),CUOIO,.10);s.tinta(q&((np.abs(U-gx)>1.12)|(W>by+1.75)),CUOIO,.14);s.tinta(q&(np.abs(U-gx)<.2)&(np.abs(W-by-.55)<.35),ARGENTO,.5)
            q=(np.abs(U-bx)<1.15)&(np.abs(W-by)<.95);s.tinta(q,ARGENTO,.42);s.tinta(q&(W<by-.6),ARGENTO,.95);s.tinta((np.abs(U-bx)<.65)&(np.abs(W-by)<.45),ARGENTO,.18)
        # mostrine: due rettangoli chiari e lisci sul colletto
        g=(s.M==ARGENTO)&(W<30)&(W>24);l,n=label(binary_dilation(g,iterations=3))
        for i in range(1,n+1):
            q=(l==i)&g
            if q.sum()<8:continue
            ys,xs=np.where(q);x,y=xs.mean(),ys.mean();v=(np.hypot(Xp-x,Yp-y)<11)&np.isin(s.M,(ARGENTO,CUOIO));s.M[v]=CUOIO;s.T[v]=.17
            u=Xp-x+.25*(Yp-y);q=(np.abs(u)<4)&(np.abs(Yp-y)<3.2)&(s.M!=VUOTO);s.tinta(q,ARGENTO,.30);s.tinta(q&(np.abs(Yp-y)<2.2)&(np.abs(u)<3),ARGENTO,.60);s.tinta(q&(Yp<y-1.2)&(np.abs(u)<3),ARGENTO,.82)
        # polsini: il risvolto dalla parte della spalla, e le dita verso il basso
        for x,y in s.mani:
            q=(s.M==PELLE)&(np.hypot(U-x,W-y)<4.5)
            if not q.any():continue
            d=distance_transform_edt(~q);bx=32+np.sign(x-32)*5;v=np.array((bx-x,min(-3,30-y)),float);v/=np.hypot(*v);su=((U-x)*v[0]+(W-y)*v[1])>1.1
            segna((d>=1)&(d<2.1)&su,-.30);segna((d>=2.1)&(d<5.0)&su,.07);segna((d>=5.0)&(d<6.0)&su,-.18)
            lungo=-((U-x)*v[0]+(W-y)*v[1]);lato=(U-x)*v[1]-(W-y)*v[0]
            for k in (-.95,-.1,.75):s.T[q&(np.abs(lato-k)<.13)&(lungo>.4)]-=.26
            s.T[q]=np.clip(s.T[q]*.8+.16,0,1)
    def contorno(s):
        pieno=s.M!=VUOTO;P=np.pad(pieno,1);dx=~P[1:-1,2:]|~P[2:,1:-1];sx=~P[1:-1,:-2]|~P[:-2,1:-1];no=np.isin(s.M,(SANGUE,ARGENTO,CAPELLI))
        s.T[pieno&dx&~no]*=.42;s.T[pieno&sx&~dx&~no]*=.74
        c=(s.M==CUOIO)|(s.M==ELMO);q=(s.M==PANNO)&(np.roll(c,1,0)|np.roll(c,1,1));s.T[q]*=.62
    def colora(s):
        o=np.zeros((N,N,4),'uint8')
        for k,r in RAMPE.items():q=s.M==k;o[q,:3]=r[np.round(np.clip(s.T,0,1)*10).astype(int)][q];o[q,3]=255
        n=int(N*SMUSSO);return o[(np.arange(n)/SMUSSO).astype(int)]
def guardia(v,k,vista):
    f=Figura(v.figura(k),vista,MANI.get(k,()));f.cupola();f.viso();f.orlo_elmo()
    if k==97:f.pistola(31.6,27.2)
    f.finiture();f.contorno();return f.colora()
def vampata(im,cx,cy,seme=3):
    """Fiammata della pistola vista di fronte: stella irregolare a tinte piene."""
    r=np.random.default_rng(seme);n=len(im);y,x=np.mgrid[:n,:N];d=np.hypot(x-cx,y-cy);t=np.arctan2(y-cy,x-cx);raggio=np.zeros_like(d)
    for k in range(9):a=2*np.pi*k/9+r.normal(0,.12);raggio=np.maximum(raggio,(9+r.uniform(6,19))*np.exp(-(np.angle(np.exp(1j*(t-a)))/.20)**2)+8.5)
    for f,c in ((1.,(150,34,10)),(.82,(226,86,16)),(.62,(250,156,38)),(.42,(255,220,110)),(.24,(255,250,226))):q=d<raggio*f;im[q,:3]=c;im[q,3]=255
    return im
def _fai(c):n,k,w=c;return n,guardia(Vswap(),k,w)
def tutte(fili=6):
    """Tutti i gesti: nome e immagine RGBA. Le viste dell'originale girano nello stesso verso delle nostre: la 2 guarda a sinistra di chi osserva."""
    from concurrent.futures import ProcessPoolExecutor
    G=GUARDIA;c=[]
    for i in range(8):
        w=i;c+=[(f'fermo.{i}',G['fermo'][w],w)]+[(f'passo{p}.{i}',G['passo'][p][w],w) for p in range(4)]
    c+=[('estrae',96,0),('mira',97,0),('dolore0',94,1),('dolore1',90,None)]+[(f'cade{i}',k,None) for i,k in enumerate(G['cade'])]
    with ProcessPoolExecutor(fili) as e:tutti=dict(e.map(_fai,c,chunksize=4))
    for k in (0,1):tutti[f'fuoco{k}']=vampata(tutti['mira'].copy(),31.6*Z,26.6*Z*SMUSSO,3+k)
    return tutti.items()
if __name__=='__main__':
    from PIL import Image
    import sys
    v=Vswap();L=[(50,0),(51,1),(52,2),(97,0),(58,0),(60,2),(65,7),(94,1),(56,6),(54,4)];sh=Image.new('RGB',(5*420,2*580),(70,80,95))
    for i,(k,w) in enumerate(L):
        im=Image.fromarray(guardia(v,k,w)).crop((44,50,184,282)).resize((350,580),0);sh.paste(im,(i%5*420+30,i//5*580),im)
    sh.save(sys.argv[1])
    a=Image.fromarray(np.hstack([guardia(v,k,w)[62:142,88:168] for k,w in ((50,0),(51,1),(52,2),(97,0))]));b=Image.new('RGB',(320*6,80*6),(70,80,95));a=a.resize(b.size,0);b.paste(a,(0,0),a);b.save(sys.argv[1].replace('.png','-viso.png'))
