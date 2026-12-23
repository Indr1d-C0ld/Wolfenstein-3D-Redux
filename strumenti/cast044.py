"""SS, ufficiale, mutante e cane ridisegnati come la guardia, dai fotogrammi 64 x 64 del VSWAP posseduto."""
import sys
import numpy as np
from scipy.ndimage import gaussian_filter,distance_transform_edt,label,binary_dilation,binary_erosion
import guardia043 as g
from guardia043 import Vswap,Figura,rampa,ingrandisci,pal,Z,N,U,W,SMUSSO,VUOTO,PANNO,PELLE,ELMO,CUOIO,STIVALE,SANGUE,CAPELLI,FUOCO,ARGENTO
ARMA,ROSSO,GRIGIO,ORO,ARTO=range(10,15);TIPI=15
forza=pal.max(1)                                             # i blu puri hanno poca luminanza: il tono si legge sul canale piu' forte
ACCIAIO=rampa((8,9,12),(26,29,35),(50,55,63),(82,89,98),(124,132,139),(178,186,188),(236,238,230))
PELLI={'viva':g.RAMPE[PELLE],'morta':rampa((26,28,30),(58,62,60),(92,98,92),(128,134,124),(164,168,154),(200,202,186),(232,232,216))}
BASE={**g.RAMPE,ARMA:ACCIAIO,ROSSO:rampa((44,6,8),(96,14,14),(148,28,24),(190,56,44),(226,112,88)),ORO:rampa((58,32,8),(120,76,18),(182,128,36),(226,180,72),(252,226,140),(255,250,214))}
FISSI=(178,182,186,278,282,286,287,235,237)
CLASSI={
 'ss':dict(inizio=138,RAMPE={PANNO:rampa((9,12,26),(20,27,54),(33,45,86),(50,66,118),(74,94,148),(108,130,176),(154,172,204)),ELMO:rampa((5,6,12),(14,17,28),(26,31,48),(42,50,72),(66,78,102),(108,122,144)),STIVALE:rampa((5,5,8),(14,14,19),(27,27,34),(46,47,56),(76,78,90),(124,128,140),(188,192,200))},
   SCALA={PANNO:(30,205),PELLE:(130,255),ELMO:(30,226),CUOIO:(0,60),STIVALE:(-20,120),SANGUE:(60,230),CAPELLI:(110,255),ARGENTO:(90,200),ARMA:(40,190)}),
 'ufficiale':dict(inizio=238,RAMPE={PANNO:rampa((34,36,40),(74,77,80),(116,118,116),(154,155,148),(190,189,178),(220,218,206),(246,244,234)),ELMO:rampa((8,10,20),(20,25,42),(36,45,70),(58,70,98),(90,104,130),(142,154,172)),STIVALE:rampa((5,5,8),(14,14,19),(27,27,34),(46,47,56),(76,78,90),(124,128,140),(188,192,200))},
   SCALA={PANNO:(22,250),PELLE:(130,255),ELMO:(30,200),CUOIO:(0,70),STIVALE:(-10,82),SANGUE:(60,230),CAPELLI:(110,255),ARGENTO:(90,250),ARMA:(20,150),ORO:(100,255)}),
 'mutante':dict(inizio=187,RAMPE={PANNO:rampa((10,16,8),(24,38,16),(42,62,26),(64,88,38),(92,118,56),(128,150,84),(172,188,124)),GRIGIO:rampa((9,10,11),(23,25,26),(40,43,43),(60,64,62),(86,90,86),(120,124,116),(160,162,150)),ELMO:rampa((4,4,6),(12,12,15),(22,22,26),(36,36,42),(58,58,66)),PELLE:PELLI['morta'],SANGUE:rampa((26,4,32),(60,10,70),(100,22,112),(144,48,152),(196,104,196)),STIVALE:rampa((8,8,9),(20,20,21),(36,36,36),(56,56,54),(84,82,78),(122,118,110))},
   SCALA={PANNO:(20,120),GRIGIO:(0,110),PELLE:(56,235),ELMO:(0,90),CUOIO:(0,90),STIVALE:(0,95),SANGUE:(40,150),CAPELLI:(0,200),ARGENTO:(90,200),ARMA:(30,170),ROSSO:(60,220)}),
 'cane':dict(inizio=99,RAMPE={PANNO:rampa((34,19,10),(70,42,22),(110,70,36),(150,100,54),(184,132,78),(212,166,110),(238,206,156)),GRIGIO:rampa((7,7,8),(19,18,18),(35,33,32),(54,51,48),(80,75,69),(114,107,98)),CUOIO:rampa((4,4,5),(12,11,12),(24,22,22),(42,39,38),(78,74,72))},
   SCALA={PANNO:(48,205),GRIGIO:(20,125),CUOIO:(0,60),SANGUE:(40,230),ARGENTO:(90,255),PELLE:(100,255)})}
def blu(a):return ((a>=144)&(a<=159))|np.isin(a,(1,9,142,143,227,228,232))
def macchia(m):
    l,n=label(m,np.ones((3,3)));return l==1+int(np.bincount(l.ravel())[1:].argmax()) if n else m
class Nemico(Figura):
    soggolo=False
    def __init__(s,classe,a,vista,ritto=True,k=0):
        s.k=k
        C=CLASSI[classe];s.classe,s.a,s.vista,s.mani,s.ritto=classe,a,vista,(),ritto;y,x=np.mgrid[:64,:64];s.cima=y0=18 if k in (235,237) else int(np.where(a>=0)[0].min())   # col braccio alzato la testa non e' il punto piu' alto
        m=getattr(s,'_'+classe)(a,y,x,y0);s.m=m;s.RAMPE={**BASE,**C['RAMPE']};s.M,L=ingrandisci(a,m,TIPI,forza);s.T=np.zeros((N,N));s.elmo=None
        for k,(lo,hi) in C['SCALA'].items():q=s.M==k;s.T[q]=np.clip((L[q]-lo)/(hi-lo),0,1)
    # ---- quale materiale e' ogni punto
    def _occhi(s,a,m,colore,y,y0,alto,basso):
        s.occhi=None;pelle=(m==PELLE);o=colore&(y>=y0+alto)&(y<=y0+basso)&(np.roll(pelle,1,1)|np.roll(pelle,-1,1))
        if s.vista is not None and o.any():ys,xs=np.where(o);r=ys==np.bincount(ys).argmax();s.occhi=(xs[r].mean()+.5,ys[r].min()+.5);m[o]=PELLE;a[o]=201 if s.classe!='mutante' else 21
        if s.vista is not None and s.vista in (0,1,2,6,7) and (s.occhi is None or s.k in FISSI):
            r=np.where(s.a[s.cima+2:s.cima+6,24:41]>=0)[1]+24 if s.k in (235,237) else np.where(s.a[s.cima+2:s.cima+6]>=0)[1];s.occhi=((r.min()+r.max()+1)/2+{0:0,1:-1.6,2:-2.6,6:2.6,7:1.6}[s.vista],s.cima+{'ss':6.5,'ufficiale':5.6,'mutante':4.4}[s.classe])
        return m
    def _ss(s,a,y,x,y0):
        m=np.zeros(a.shape,int);gr=((a>=15)&(a<=31))|(a==7)|(a==8);m[a>=0]=PANNO;m[gr]=ARMA;m[(a==0)|(a==30)|(a==31)]=CUOIO;m[(a>=199)&(a<=223)|np.isin(a,(195,196,197,198))]=PELLE
        m[((a>=48)&(a<=79))|(a==14)]=CAPELLI;m[((a>=32)&(a<=47))|(a==4)|(a==12)]=SANGUE;m[gr&(y<y0+17)&(a<=28)]=ARGENTO
        if s.ritto:
            m[(a>=0)&(y<=y0+4)&(m!=CAPELLI)&(m!=PELLE)]=ELMO;m[(a==0)&(y>y0+27)]=PANNO;m[(y>=53)&np.isin(a,(0,227,228,232,233,159,31,30))]=STIVALE;m[(y>=56)&(m==PANNO)]=STIVALE
        else:
            l,n=label(np.isin(a,(0,227,228,232,233,159))&(y>42),np.ones((3,3)))
            for i in range(1,n+1):
                if (l==i).sum()>9:m[l==i]=STIVALE
        return s._occhi(a,m,blu(a),y,y0,5,7)
    def _ufficiale(s,a,y,x,y0):
        m=np.zeros(a.shape,int);m[a>=0]=PANNO;m[(a==0)|(a==30)|(a==31)]=CUOIO;m[(a>=199)&(a<=223)]=PELLE;m[blu(a)]=STIVALE;m[((a>=32)&(a<=47))|(a==4)|(a==12)]=SANGUE
        giallo=((a>=48)&(a<=79))|(a==14);m[giallo]=ORO
        if s.ritto:
            m[giallo&(y<y0+14)]=CAPELLI;m[(a>=0)&(y<=y0+4)]=ELMO;m[np.isin(a,(0,30,31))&(y>y0+30)]=PANNO;m[(y>=54)&np.isin(a,(0,30,31))]=STIVALE;m[(y>=y0+9)&(y<=y0+14)&(np.abs(x-31.5)<4.6)&np.isin(a,(28,29,30,31,0))]=CUOIO
        return s._occhi(a,m,blu(a),y,y0,5,7)
    def _mutante(s,a,y,x,y0):
        if s.k in (227,231):s.vista=4                                                # testa china: si vedono solo i capelli
        m=np.zeros(a.shape,int);l=forza[np.clip(a,0,255)];m[a>=0]=GRIGIO;m[(a>=104)&(a<=127)]=PANNO;gr=(a>=15)&(a<=27);m[gr&(l>=138)]=PELLE;m[(a>=128)&(a<=143)|(a>=176)&(a<=191)]=SANGUE;rosso=((a>=32)&(a<=47))|(a==4)|(a==12);m[rosso]=ROSSO
        m[((a>=199)&(a<=223))]=GRIGIO;m[((a>=48)&(a<=79))|(a==14)]=GRIGIO
        if s.ritto:
            t=(y<y0+12)&(y>y0+1)&(np.abs(x-31.5)<(5 if s.k in (235,237) else 32));m[t&(a>=16)&(a<=29)]=PELLE;m[(y<=y0+1)&(y>=y0)&(np.abs(x-31.5)<9)&(a>=0)&(m!=PELLE)]=ELMO;m[t&np.isin(a,(30,31,0,238,160))&(y<y0+7)]=ELMO;m[(y<=y0+2)&(a>=26)&(a<=31)]=ELMO;m[(y>=y0+12)&(y<y0+21)&(a>=16)&(a<=29)&(l<138)]=ARMA
            if s.vista==0:m[(m==PELLE)&(y>y0+13)&(y<y0+24)&(np.abs(x-31)<4)]=ARMA
            m[(y>=56)&(m==GRIGIO)]=STIVALE
            if s.k in (227,231):m[(y<=y0+9)&(a>=0)&(np.abs(x-np.median(x[(y<y0+4)&(a>=0)]))<6)]=ELMO
        else:m[(y<=y0+4)&(m==GRIGIO)]=ELMO
        return s._occhi(a,m,rosso,y,y0,3,6)
    def _cane(s,a,y,x,y0):
        m=np.zeros(a.shape,int);m[a>=0]=GRIGIO;m[(a>=199)&(a<=223)]=PANNO;m[a==0]=CUOIO;m[((a>=32)&(a<=47))|(a==4)|(a==12)]=SANGUE;m[np.isin(a,(15,16,17,18,19,20))]=ARGENTO
        m[(y>=(64 if s.k==134 else 59 if s.ritto else 61))&(a>=16)&(a<=31)]=VUOTO                         # l'ombra a terra la fa il motore
        s.occhi=None;return m
    # ---- volume: ogni pezzo si gonfia, luce da sinistra in alto
    def volume(s,quanto,raggio=15,mat=(PANNO,GRIGIO)):
        q=np.isin(s.M,mat);corpo=s.M!=VUOTO;d=np.minimum(distance_transform_edt(np.pad(corpo,1))[1:-1,1:-1],raggio);h=gaussian_filter(np.sqrt(d*(2*raggio-d)),2.2);gy,gx=np.gradient(h);n=np.sqrt(gx*gx+gy*gy+1.0)
        luce=np.clip((gx*.52+gy*.58+.63)/n,0,1);t=s.T.copy();t[q]=(t*(1-quanto)+(.10+.72*luce)*quanto)[q];s.T=np.clip(t,0,1)
    def pieghe(s,forza_=.13):
        """Pieghe larghe e oblique, piu' fitte a gomiti, vita e ginocchia: due toni sopra e sotto."""
        q=np.isin(s.M,(PANNO,GRIGIO));f=np.sin(U*.55+W*1.55+1.3*np.sin(U*.42+.6)+1.1*np.sin(W*.31))
        dove=np.exp(-((W-s.cima-30)/3.4)**2)+np.exp(-((W-s.cima-43)/3.2)**2)+.7*np.exp(-((W-s.cima-20)/3.)**2);s.T[q]=np.clip(s.T-forza_*dove*np.clip(f-.55,0,1)*2.2+forza_*.5*dove*np.clip(-f-.6,0,1)*2.2,0,1)[q]
    # ---- copricapi
    def testa(s):
        """Centro e direzione della testa: dagli occhi se si vedono, altrimenti dalla sagoma."""
        r=np.where(s.a[s.cima+2:s.cima+6]>=0)[1];return (r.min()+r.max()+1)/2,(r.max()+1-r.min())/2,{0:0,1:-1,2:-1,3:-1,4:0,5:1,6:1,7:1}[s.vista]
    def berretto_visiera(s):
        c,_,d=s.testa();y0=s.cima;fronte=s.vista in (0,1,2,6,7);lato=s.vista in (2,6);u=U-c;w=W-y0;s.M[(W<y0+3.2)&(np.abs(u)<9)]=VUOTO;sotto=(np.abs(u)<4.5)&(w>=3.2)&(w<6.2)&((s.M==VUOTO)|(s.M==ELMO)|(s.M==CUOIO)|(s.M==PANNO));s.M[(w<5.6)&(np.abs(u)>=4.5)&(np.abs(u)<9)]=VUOTO;s.tinta(sotto,CAPELLI,np.clip(.34-.03*u,.1,.6));c-=d*(.7 if lato else .5 if fronte else 0);u=U-c
        piatto=6.5 if not lato else 6.2;su=-.9+.30*(u/piatto)**2-(.55 if fronte else -.1)*np.exp(-((u-d*2.6)/3.2)**2);giu=1.9+.25*np.cos(u/piatto*1.5);p=(np.abs(u)<piatto*np.clip(1-np.clip((w-.3)/2.2,0,1)**1.6*.26,0,1))&(w>su)&(w<giu)
        s.tinta(p,ELMO,np.clip(.52-.045*u-.24*np.clip(w-.2,0,2)+.22*np.exp(-((u+2.6)/1.8)**2-((w-su-.7)/.7)**2),.05,.95));s.tinta(p&(w<su+.32),ROSSO,np.clip(.66-.05*u,0,1))
        fascia=(np.abs(u)<4.75)&(w>=giu-.15)&(w<3.7);s.tinta(fascia,CUOIO,np.clip(.42-.055*u,.05,.8));s.tinta(fascia&(w<giu+.28),ROSSO,np.clip(.62-.06*u,0,1))
        if s.vista in (3,4,5):s.tinta((np.abs(u)<4.5)&(w>=3.6)&(w<8.8-.09*u*u),CAPELLI,np.clip(.50-.06*u-.05*(w-3.6)+.12*(np.sin(u*5.4+.4*w)>.55)-.10*(np.sin(u*5.4+.4*w)<-.75),0,1));return
        cu=d*(2.6 if lato else 1.2);a=u-cu;largo=4.9 if not lato else 4.3;orlo=5.15-.075*a*a if not lato else 4.65-.5*np.clip(-(u*d),0,9)*.1+.34*np.clip(u*d-1.5,0,9)*.45
        v=(np.abs(a)<largo)&(w>=3.45)&(w<orlo) if not lato else (u*d>-.6)&(u*d<7.0)&(w>=3.35+.12*np.clip(u*d-3.5,0,9))&(w<orlo)
        s.tinta(v,CUOIO,np.clip(.16+.75*np.exp(-((a+1.7)/1.3)**2-((w-4.05)/.42)**2)+.18*np.exp(-((a-2.3)/1.0)**2-((w-4.2)/.4)**2),0,1));s.tinta(fascia&(np.abs(w-3.32)<.15),ARGENTO,np.clip(.62-.05*u,0,1))
        if not lato:r=np.hypot(u-d*1.9,w-1.0);s.tinta(r<.62,ARGENTO,.72);s.tinta((r<.62)&(u-d*1.9+w-1.0>.25),ARGENTO,.38)
    def basco(s):
        c,_,d=s.testa();y0=s.cima;u=U-c;w=W-y0;s.M[(W<y0+5.0)&(np.abs(u)<9)]=VUOTO;cala=1.0 if d<=0 else -1.0;k=u*cala;r=np.where(k>0,6.5,5.4)
        su=2.2-2.75*np.sqrt(np.clip(1-(u/r)**2,0,1));giu=4.35+.35*np.clip(k-1.5,0,9)*.55;q=(np.abs(u)<r)&(w>su)&(w<giu)
        t=.50-.06*u-.13*(w-1.5)+.24*np.exp(-((u+2.3)/2.0)**2-((w-su-1.0)/.9)**2)-.16*(np.abs(np.sin((k*.55+w*.9)))<.13)*(k>-.5);s.tinta(q,ELMO,np.clip(t,.04,.95));f=(np.abs(u)<4.8)&(w>=3.95)&(w<4.95)
        s.tinta(f,CUOIO,np.clip(.40-.06*u,.05,.9));s.tinta(f&(w<4.18),CUOIO,np.clip(.62-.06*u,.1,1))
        if s.vista in (0,1,7):r=np.hypot(u-(-1 if d<=0 else 1)*2.4,w-3.0);s.tinta(r<.66,ARGENTO,.72);s.tinta(r<.30,ARGENTO,.35)
        sotto=(np.abs(u)<4.9)&(w>=4.9)&(w<7.4)&((s.M==ELMO)|(s.M==PANNO)|(s.M==CUOIO)|(s.M==VUOTO)&(np.abs(u)<4.2));s.tinta(sotto,PELLE if s.vista in (0,1,2,6,7) else CAPELLI,.34)
        if s.vista in (3,4,5):s.tinta((np.abs(u)<4.5)&(w>=4.95)&(w<9.6-.09*u*u),CAPELLI,np.clip(.54-.06*u-.05*(w-5)+.12*(np.sin(u*5.4+.4*w)>.55)-.10*(np.sin(u*5.4+.4*w)<-.75),0,1))
    def capelli(s):
        """Mutante: capelli neri a spazzola, cicatrice e punti sulla fronte."""
        q=s.M==ELMO;t=(.30-.03*(U-32)+.32*(np.sin(U*4.4+.7*W)>.5)*np.exp(-((W-s.cima-1.1)/1.2)**2));s.T[q]=np.clip(t,0,1)[q]
        if s.vista==0 and s.occhi:
            cx,ey=s.occhi;u,w=U-cx,W-ey;a=(u+1.9)*.78+(w-2.9)*.62;b=-(u+1.9)*.62+(w-2.9)*.78;pelle=s.M==PELLE;s.tinta((np.abs(b)<.14)&(np.abs(a)<1.7)&pelle,CUOIO,.25)
            for k in (-1.1,-.1,.9):s.tinta((np.abs(a-k)<.13)&(np.abs(b)<.50)&pelle,CUOIO,.25)
            for k in (-2.4,-1.5,-.6,.3,1.2,2.1):s.tinta((np.abs(u-k)<.12)&(np.abs(w+1.5)<.34)&pelle,CUOIO,.25)
            s.tinta((np.abs(w+1.5)<.12)&(np.abs(u)<3.2)&pelle,CUOIO,.35)
    def petto(s):
        """La bocca da fuoco impiantata nel petto, vista di fronte."""
        cx,cy=s.occhi[0]+.2,s.cima+16.6;u,w=U-cx,W-cy;q=(np.abs(u)<5)&(np.abs(w)<7.5)&((s.M==ARMA)|(s.M==PELLE)|(s.M==ARGENTO));s.M[q]=GRIGIO;s.T[q]=.28;r=np.hypot(u,w)
        s.tinta((np.abs(u)<1.0)&(w>1)&(w<6.4),ARMA,np.clip(.30-.18*u,0,1));s.tinta((np.abs(u)<1.0)&(np.abs(w%1.3-.2)<.18)&(w>2)&(w<6.4),ARMA,.10);s.tinta(r<3.0,ARMA,np.clip(.36-.11*u-.11*w,.08,.9));s.tinta(r<2.25,ARMA,np.clip(.34+.10*u+.10*w,.08,.8));s.tinta(r<1.75,ARMA,np.clip(.52-.14*u-.14*w,.1,1));s.tinta(r<1.0,CUOIO,0)
        for a in range(6):t=a*np.pi/3+.5;h=np.hypot(u-2.62*np.cos(t),w-2.62*np.sin(t));s.tinta(h<.30,ARMA,.8)
    def volto(s,k):
        if s.occhi is None:return
        cx,ey=s.occhi;u,w=g.U,g.W;q=(s.M==PELLE)&(W<ey+9)&(np.abs(U-cx)<8);s.T[q]=np.clip(.40*s.T+.24-.012*(U-cx),0,1)[q]
        try:g.U,g.W=cx+(u-cx)/k,ey+(w-ey)/k;s.viso()
        finally:g.U,g.W=u,w
        d={1:-1,2:-1,6:1,7:1}.get(s.vista)
        if d:                                                                      # sotto il mento resta solo il collo
            a=(U-cx)*d;q=(s.M==PELLE)&(W-ey>5.2*k)&(W-ey<9)&(a>(.2 if s.vista in (1,7) else -.6)*k+.35*np.clip(W-ey-5.2*k,0,9)*-1);s.M[q&(a>.2)]=VUOTO if s.vista in (2,6) else CUOIO;s.T[q&(a>.2)]=.15
        n=(s.M==PELLE)&(W-ey>5.0*k)&(W-ey<10);s.T[n]=np.clip(s.T[n]*.62,0,1)
    def sguardo(s):
        """Il mutante ha iridi rosse accese in orbite scure."""
        if s.occhi is None:return
        cx,ey=s.occhi;q=(s.M==STIVALE)&(np.abs(W-ey-.5)<.6)&(np.abs(U-cx)<4);s.tinta(q,ROSSO,.95);o=(s.M==PELLE)&(np.abs(W-ey-.3)<1.0);
        for k in ((-1.62,1.62) if s.vista==0 else (-1.45,1.05) if s.vista==1 else (1.45,-1.05) if s.vista==7 else (-.55,) if s.vista==2 else (.55,)):r=np.hypot((U-cx-k)/1.15,(W-ey-.4)/.95);s.T[o&(r<1)]*=.55
    # ---- armi
    def mitra(s):
        """Il mitra dell'originale e' una striscia grigia: se ne prende l'asse e lo si ridisegna come un MP40 di fianco."""
        y,x=np.where(macchia(binary_dilation(s.m==ARMA)&(s.m!=VUOTO)&((s.m==ARMA)|(s.m==CUOIO)))&(s.m==ARMA))
        if len(x)<9 or x.max()-x.min()<6:return
        verso=1 if s.vista in (5,6,7) else -1;x0,x1=x.min(),x.max()+1;b=np.polyfit(x+.5,y+.5,1) if x1-x0>8 else (0,y.mean()+.5);pend=float(np.clip(b[0],-.35,.35));cx=cx0=(x0+x1)/2;righe=np.bincount(y,minlength=64);cy=float(np.where(righe>=righe.max()*.8)[0].mean())+.5;mano=s.M==PELLE
        yy,xx=np.mgrid[:64,:64];co=np.isin(s.m,(PANNO,GRIGIO))&(np.abs(yy-cy)<11)&(np.abs(yy-cy)>4);xs=np.where(co)[1];bx0,bx1=(np.percentile(xs,4),np.percentile(xs,96)+1) if len(xs) else (0,64);s.M[((U<bx0-.3)|(U>bx1+.3))&(W>cy-6)&(W<cy+(6 if s.k<195 else 9))&~mano&(s.classe=='mutante')]=VUOTO
        s.M[(s.M==ARMA)]=PANNO if s.classe=='ss' else GRIGIO;s.T[(s.M==(PANNO if s.classe=='ss' else GRIGIO))&(np.abs(W-cy-pend*(U-cx))<3)&(np.abs(U-cx)<(x1-x0)/2+1)]*=.55
        c,z=np.cos(np.arctan(pend)),np.sin(np.arctan(pend));u=((U-cx0)*c+(W-cy)*z)*verso;w=-(U-cx0)*z+(W-cy)*c;l=max((x1-x0)/2,7.);libero=~mano|(w<-.2)
        def pezzo(q,t,k=ARMA):s.tinta(q&libero,k,np.clip(t,0,1))
        tubo=lambda r,e=0.:.36+.46*np.exp(-((w-e+r*.45)/(r*.34))**2)-.24*np.clip((w-e)/r,0,1)
        pezzo((u>-.98*l)&(u<-.50*l)&(np.abs(w-.35-.08*(u+.5*l))<.26),.50);pezzo((np.abs(u+.96*l)<.32)&(w>-.3)&(w<1.9),.42)
        pezzo((np.abs(u+.32*l-.10*w)<.62)&(w>.4)&(w<3.2),.34-.06*u,CUOIO);pezzo((u>-.52*l)&(u<.34*l)&(np.abs(w-.75)<.42),.30,CUOIO);pezzo((np.abs(u-.30*l)<.62)&(w>.5)&(w<4.9),.26+.20*(u-.30*l<-.2));pezzo((np.abs(u-.30*l)<.78)&(np.abs(w-1.0)<.35),.55)
        pezzo((u>-.54*l)&(u<.46*l)&(np.abs(w)<.86),tubo(.86));pezzo((np.abs(u-.40*l)<.26)&(np.abs(w)<.98),.62);pezzo((u>.44*l)&(u<l)&(np.abs(w+.02)<.42),tubo(.42)-.10);pezzo((np.abs(u-.97*l)<.35)&(np.abs(w)<.56),.30);pezzo((np.abs(u-.90*l)<.18)&(w<-.3)&(w>-1.25),.45)
    def bocca(s,cx,cy):
        """Il mitra puntato verso chi guarda: volata, mirino, castello in scorcio e caricatore."""
        s.M[(s.M==ARMA)&(np.hypot(U-cx,W-cy)<9)]=PANNO;u,w=U-cx,W-cy;k=np.clip((u-.4)/7,0,1);libero=(s.M!=PELLE)|(np.hypot(u,w)<2.2)
        s.tinta((np.abs(u-.75)<.72)&(w>.8)&(w<5.6)&libero,ARMA,np.clip(.30-.22*(u-.7),.04,1));s.tinta((np.hypot(u-1.1,w+.3)<2.0)&libero,ARMA,np.clip(.34-.12*u-.12*w,.06,.9));s.tinta((np.hypot(u-1.1,w+.3)<1.5)&libero,ARMA,np.clip(.22-.06*u-.06*w,.04,.9))
        s.tinta((np.abs(u)<.20)&(w>-2.7)&(w<-1.0),ARMA,.5);r=np.hypot(u,w);s.tinta(r<1.18,ARMA,np.clip(.56-.22*u-.22*w,.1,1));s.tinta(r<.62,CUOIO,0)
    # ---- finiture dell'uniforme
    def uniforme(s):
        def segna(q,d,k=(PANNO,GRIGIO)):q=q&np.isin(s.M,k);s.T[q]=np.clip(s.T[q]+d,0,1)
        def tondo(x,y,k=ORO,r0=.40):r=np.hypot(U-x,W-y);segna(np.hypot(U-x-.2,W-y-.25)<r0+.04,-.26);q=(r<r0)&np.isin(s.M,(PANNO,GRIGIO));s.tinta(q,k,.45);s.tinta(q&(U<x)&(W<y),k,.95)
        c=s.classe;y0=s.cima
        if s.vista in (0,1,7) and s.occhi:
            cx=s.occhi[0]+{0:0,1:1.1,7:-1.1}[s.vista];lato={0:0,1:-1.3,7:1.3}[s.vista];asse=cx+lato
            if c=='ufficiale':
                segna((np.abs(U-asse)<.14)&(W>y0+15)&(W<y0+36),-.26);segna((np.abs(U-asse-.27)<.14)&(W>y0+15)&(W<y0+36),.08)
                for k in (16.6,19.0,21.4,26.6):tondo(asse-.6,y0+k)
                for d in (-1,1):
                    px,py=asse+d*4.2,y0+16.6;du,dw=np.abs(U-px),W-py;p=(du<1.7)&(dw>0)&(dw<1.1+.45*(1-du/1.7));t=(du<1.55)&(dw>0)&(dw<3.6);segna(t&~binary_erosion(t),-.20);segna(p&~binary_erosion(p),-.30);tondo(px,py+1.0,ORO,.34)
                tondo(asse-4.2,y0+21.6,ARGENTO,.85);segna((np.abs(U-asse-3.6)<1.5)&(np.abs(W-y0-15.7)<.42),0)
                for i,k in enumerate((ROSSO,ORO,ROSSO)):s.tinta((np.abs(U-asse-3.2-.95*i)<.47)&(np.abs(W-y0-15.5)<.42)&(s.M==PANNO),k,.6)
            if c=='ss':
                for d in (-1,1):
                    px,py=asse+d*4.4,y0+17.2;du,dw=np.abs(U-px),W-py;p=(du<1.8)&(dw>0)&(dw<1.1+.45*(1-du/1.8));segna(p&~binary_erosion(p),-.26);segna((du<1.6)&(np.abs(dw-.35)<.13),.10);tondo(px,py+1.0,ARGENTO,.32)
                segna((np.abs(U-asse)<.14)&(W>y0+31)&(W<y0+45),-.22)
        # fibbia: un rettangolo liscio
        o=(s.m==ORO)&(np.mgrid[:64,:64][0]>y0+18)
        if o.any() and s.vista in (0,1,2,6,7):
            ys,xs=np.where(o);bx,by=xs.mean()+.5,ys.mean()+.5;q=(np.abs(U-bx)<1.2)&(np.abs(W-by)<.95);s.M[(s.M==ORO)&(np.hypot(U-bx,W-by)<3.2)]=CUOIO;s.tinta(q,ORO,.42);s.tinta(q&(W<by-.6),ORO,.9);s.tinta((np.abs(U-bx)<.62)&(np.abs(W-by)<.42),ORO,.2)
        # mostrine: rettangoli chiari e lisci
        r=(s.M==ARGENTO)&(W>y0+9.5)&(W<y0+17);l,n=label(binary_dilation(r,iterations=2))
        for i in range(1,n+1):
            q=(l==i)&r
            if q.sum()<8:continue
            ys,xs=np.where(q);x,y=xs.mean(),ys.mean();yy,xx=np.mgrid[:N,:N];s.M[(np.hypot(xx-x,yy-y)<9)&(s.M==ARGENTO)]=CUOIO;q=(np.abs(xx-x)<3.6)&(np.abs(yy-y)<2.6)&(s.M!=VUOTO)&(s.M!=PELLE);s.tinta(q,ARGENTO,.32);s.tinta(q&(np.abs(yy-y)<1.6)&(np.abs(xx-x)<2.6),ARGENTO,.70)
        # polsini: dove la mano tocca il panno, un risvolto
        q=(s.M==PELLE)&(W>y0+16)
        if q.any():
            l,n=label(q)
            for i in range(1,n+1):
                h=l==i;ys,xs=np.where(h)
                if len(xs)<40:continue
                x,y=xs.mean(),ys.mean();yy,xx=np.mgrid[:N,:N];d=distance_transform_edt(~h);sopra=(yy<y-2)&(np.abs(xx-x)<(xs.max()-xs.min())/2+3)&(d>=1);segna(sopra&(d<2.2),-.28);segna(sopra&(d>=2.2)&(d<5.2),.07);segna(sopra&(d>=5.2)&(d<6.2),-.16)
                for k in (-3.4,0,3.4):s.T[h&(np.abs(xx-x-k)<.6)&(yy>y+.5)]-=.24
            s.T[q]=np.clip(s.T[q]*.8+.16,0,1)
    # ---- cane
    def pelo(s):
        """Ciocche corte: si vedono dove il pelo chiaro incontra lo scuro e lungo la sagoma, quasi niente altrove."""
        q=np.isin(s.M,(PANNO,GRIGIO));d=distance_transform_edt(s.M!=VUOTO);r=np.random.default_rng(44).normal(size=(N,N));r=gaussian_filter(r,(2.4,1.0))+.6*np.roll(gaussian_filter(r,(2.0,1.0)),(3,1),(0,1));r/=r.std()
        bordo=distance_transform_edt(~((s.M==GRIGIO)&binary_dilation(s.M==PANNO)));k=.11*np.exp(-(bordo/6)**2)+.09*np.exp(-((d-3)/3)**2)+.02;s.T[q]=np.clip(s.T+k*np.where(r>.8,1,np.where(r<-.8,-1,0)),0,1)[q]
        a=(s.M==GRIGIO)&(bordo<3.5)&(r>1.0);b=(s.M==PANNO)&(distance_transform_edt(~((s.M==PANNO)&binary_dilation(s.M==GRIGIO)))<3.5)&(r<-1.0);s.M[a]=PANNO;s.T[a]=.36;s.M[b]=GRIGIO;s.T[b]=.42
    def muso(s):
        if s.vista is None or s.vista in (3,4,5):return
        y,x=np.where((s.a==0)&(np.mgrid[:64,:64][0]<s.cima+12))
        q=(x>s.cima*0+20)&(x<44) if s.vista==0 else np.ones(len(x),bool);x,y=x[q],y[q]
        if not len(x):r=np.where(s.a[s.cima+3:s.cima+8]>=0)[1];x,y=np.array([(r.min()+r.max())/2]),np.array([s.cima+8.])
        def occhio(cx,cy,l=1.):r=np.hypot((U-cx)/(l*1.05),(W-cy)/.78);s.tinta(r<.92,CUOIO,0);s.tinta(r<.56,ORO,.30);s.tinta(np.hypot(U-cx,W-cy)<.26,CUOIO,0);s.tinta(np.hypot(U-cx+.22,W-cy+.22)<.15,ARGENTO,.9)
        if s.vista==0:
            nx,ny=x.mean()+.5,y.max()+.5;r=np.hypot((U-nx)/1.5,(W-ny)/1.0);s.tinta(r<1,CUOIO,.10);s.tinta(np.hypot((U-nx+.4)/.55,(W-ny+.45)/.28)<1,CUOIO,.85);s.tinta((np.abs(U-nx)<.14)&(W>ny+.9)&(W<ny+2.2),CUOIO,0);s.tinta((np.abs(W-ny-2.3+.10*(U-nx)**2)<.16)&(np.abs(U-nx)<2.1),CUOIO,0)
            for k in (-2.5,2.5):
                occhio(nx+k,ny-2.7);q=(np.hypot((U-nx-k*1.7)/.75,(W-s.cima-2.6)/1.7)<1)&np.isin(s.M,(PANNO,GRIGIO));s.tinta(q,PELLE,.34)
            return
        d=1 if s.vista in (6,7) else -1;n=(x*d).max();naso=np.abs(x-n*d)<=1;nx,ny=x[naso].mean()+.5,y[naso].mean()+.5;r=np.hypot((U-nx)/1.15,(W-ny)/1.0);s.tinta(r<1,CUOIO,.10);s.tinta(np.hypot((U-nx-d*.2)/.45,(W-ny+.45)/.25)<1,CUOIO,.85)
        lontani=(np.abs(x-nx)>2.5)&(np.abs(x-nx)<10)&(y<ny+.5)
        if lontani.any():occhio(x[lontani].mean()+.5,y[lontani].mean()+.5,.95)
        else:occhio(nx-d*6.0,ny-1.9,.95)
        u=(U-nx)*-d;q=(u>-.4)&(u<5.6)&(np.abs(W-ny-1.9-.22*u)<.15)&(s.M!=VUOTO);s.tinta(q,CUOIO,0)
    def contorno(s):
        pieno=s.M!=VUOTO;P=np.pad(pieno,1);dx=~P[1:-1,2:]|~P[2:,1:-1];sx=~P[1:-1,:-2]|~P[:-2,1:-1];no=np.isin(s.M,(SANGUE,ARGENTO,ORO));s.T[pieno&dx&~no]*=.42;s.T[pieno&sx&~dx&~no]*=.70
        c=np.isin(s.M,(CUOIO,ELMO,ARMA));q=np.isin(s.M,(PANNO,GRIGIO))&(np.roll(c,1,0)|np.roll(c,1,1));s.T[q]*=.62;k=(s.M==PELLE);q=np.isin(s.M,(PANNO,GRIGIO))&(np.roll(k,1,0)|np.roll(k,-1,0)|np.roll(k,1,1)|np.roll(k,-1,1));s.T[q]*=.72
    def colora(s):
        o=np.zeros((N,N,4),'uint8')
        for k,r in s.RAMPE.items():q=s.M==k;o[q,:3]=r[np.round(np.clip(s.T,0,1)*10).astype(int)][q];o[q,3]=255
        n=int(N*SMUSSO);return o[(np.arange(n)/SMUSSO).astype(int)]
def nemico(v,classe,k,vista,ritto=True):
    s=Nemico(classe,v.figura(k).copy(),vista,ritto,k)
    if classe=='cane':s.volume(.40,17);s.pelo();s.muso();s.contorno();return s.colora()
    s.volume({'ss':.42,'ufficiale':.30,'mutante':.80}[classe])
    if ritto:s.pieghe()
    if vista is not None and ritto:
        if classe=='ufficiale':s.berretto_visiera()
        if classe=='ss':s.basco()
        s.volto(1.17 if classe=='ss' else 1.0)
        if classe=='mutante':
            s.sguardo();s.capelli()
            if s.vista==0 and s.occhi:s.petto()
        if classe=='ss' and k not in (185,186) or classe=='mutante' and s.vista not in (0,4):s.mitra()
        s.uniforme()
    if k in (286,287):s.pistola(29.4,25.6)
    if k in (185,186):s.bocca(27.4,33.0)
    s.contorno();o=s.colora()
    if k==287:g.vampata(o,29.4*Z,25.0*Z*SMUSSO,3)
    if k==186:g.vampata(o,27.4*Z,33.0*Z*SMUSSO,4)
    if k in (235,237):g.vampata(o,(s.occhi[0]+.2)*Z,(s.cima+16.6)*Z*SMUSSO,5+k%3)
    return o
def gesti(classe):
    """(nome, fotogramma, vista nell'originale, in piedi). Le viste dell'originale girano nello stesso verso delle nostre: la 2 guarda a sinistra di chi osserva."""
    i=CLASSI[classe]['inizio'];c=[]
    if classe=='cane':
        for n in range(8):w=n;c+=[(f'fermo.{n}',i+w,w,True)]+[(f'passo{p}.{n}',i+8*p+w,w,True) for p in range(4)]
        return c+[('mira',135,0,True),('fuoco0',136,None,True),('fuoco1',137,None,True),('dolore0',131,None,False),('dolore1',131,None,False)]+[(f'cade{k}',f,None,False) for k,f in enumerate((131,132,133,133,134,134))]
    for n in range(8):w=n;c+=[(f'fermo.{n}',i+w,w,True)]+[(f'passo{p}.{n}',i+8+8*p+w,w,True) for p in range(4)]
    e,m,f0,f1,d0,d1,cade={'ss':(184,185,186,186,178,182,(179,180,180,181,181,183)),'ufficiale':(285,286,287,287,278,282,(279,280,281,281,283,284)),'mutante':(234,236,235,237,227,231,(228,229,230,230,232,233))}[classe]
    return c+[('estrae',e,0,True),('mira',m,0,True),('fuoco0',f0,0,True),('fuoco1',f1,0,True),('dolore0',d0,0,True),('dolore1',d1,0,True)]+[(f'cade{k}',f,None,False) for k,f in enumerate(cade)]
def _fai(c):classe,(n,k,w,r)=c;return classe,n,nemico(Vswap(),classe,k,w,r)
def tutti(classi=tuple(CLASSI),fili=8):
    """Tutti i quadri del cast: classe, nome, immagine RGBA. I fotogrammi ripetuti si disegnano una volta sola."""
    from concurrent.futures import ProcessPoolExecutor
    lista=[(c,q) for c in classi for q in gesti(c)];unici={}
    for c,q in lista:unici.setdefault((c,)+q[1:],(c,q))
    with ProcessPoolExecutor(fili) as e:fatti={(c,)+q[1:]:r[2] for (c,q),r in zip(unici.values(),e.map(_fai,unici.values(),chunksize=3))}
    for c,q in lista:yield c,q[0],fatti[(c,)+q[1:]]
def foglio(L,uscita,colonne=8,scala=2,box=(40,20,216,282)):
    from PIL import Image,ImageDraw
    v=Vswap();w,h=(box[2]-box[0])*scala,(box[3]-box[1])*scala;sh=Image.new('RGB',(colonne*w,-(-len(L)//colonne)*h),(70,80,95));d=ImageDraw.Draw(sh)
    for i,(c,k,vi,r) in enumerate(L):im=Image.fromarray(nemico(v,c,k,vi,r)).crop(box).resize((w,h),0);sh.paste(im,(i%colonne*w,i//colonne*h),im);d.text((i%colonne*w+4,i//colonne*h+4),f'{c} {k}',fill='white')
    sh.save(uscita);print(sh.size)
if __name__=='__main__':                                                             # cast044.py uscita.png [fermi|gesti]
    if len(sys.argv)>2:
        c=sys.argv[2];i=CLASSI[c]['inizio']
        if c=='cane':foglio([(c,i+8*p+w,w,True) for p in (0,2) for w in range(8)]+[(c,131+k,None,False) for k in range(4)]+[(c,135+k,0 if not k else None,k==0) for k in range(3)],sys.argv[1],8,1,(30,110,256,282))
        else:
            n=40;m={'ss':(178,182,(179,180,181,183),(184,185,186)),'ufficiale':(278,282,(279,280,281,283,284),(285,286,287)),'mutante':(227,231,(228,229,230,232,233),(234,235,236,237))}[c]
            foglio([(c,i+w,w,True) for w in range(8)]+[(c,i+8+8*p+w,w,True) for p,w in ((0,0),(0,2),(1,0),(1,2),(2,1),(2,7),(3,2),(3,6))]+[(c,k,0,True) for k in m[:2]]+[(c,k,None,False) for k in m[2]]+[(c,k,0,True) for k in m[3]],sys.argv[1],8,1,(20,0,236,282))
    else:foglio([(c,CLASSI[c]['inizio']+w,w,True) for c in ('ufficiale','ss','mutante') for w in (0,1,2,4,6)]+[('cane',99,0,True),('cane',100,1,True),('cane',101,2,True),('cane',103,4,True),('cane',133,None,False)],sys.argv[1],5,2)
