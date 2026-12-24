"""Effetti delle armi: vampe, sbuffi per materiale, schegge, fumo, esplosioni. Tutto disegnato qui, a tinte piene e bordi netti.
Uso: python3 strumenti/effetti050.py [foglio uscita.png]"""
import math,sys
import numpy as np
TAU=math.tau
# --- tavolozze a gradini, dal buio alla luce ------------------------------------------------------------------------
def rampa(*c):
    c=np.array(c,float);i=np.linspace(0,len(c)-1,24);k=np.minimum(i.astype(int),len(c)-2);u=(i-k)[:,None];return (c[k]*(1-u)+c[k+1]*u).round().astype('uint8')
FUOCO=rampa((66,14,10),(122,26,10),(186,52,14),(236,104,24),(255,166,52),(255,214,112),(255,244,196),(255,255,246))
POLVERE={'pietra':rampa((44,42,44),(78,74,74),(116,112,108),(156,150,142),(196,190,178)),'mattone':rampa((52,24,18),(92,42,30),(136,68,48),(176,104,76),(214,154,122)),
         'intonaco':rampa((70,64,58),(112,104,94),(156,148,134),(196,188,172),(232,226,212)),'legno':rampa((40,22,12),(78,44,22),(122,76,40),(168,116,66),(212,168,112)),
         'terra':rampa((32,26,20),(60,50,38),(94,80,60),(130,114,88),(168,152,122)),'stoffa':rampa((46,38,40),(82,70,70),(124,108,104),(166,150,140),(204,190,176)),
         'ferro':rampa((26,28,32),(52,56,62),(88,94,100),(130,136,140),(178,182,182)),'coccio':rampa((60,34,24),(108,62,42),(156,98,68),(198,144,108),(232,196,164)),
         'fumo':rampa((22,20,22),(42,40,42),(66,62,64),(96,92,92),(132,126,124)),'vapore':rampa((92,98,106),(130,136,142),(168,174,178),(206,210,210),(240,242,240)),
         'osso':rampa((70,58,42),(118,100,74),(166,148,116),(206,190,158),(240,230,204)),'foglia':rampa((14,30,14),(26,56,24),(46,88,36),(80,124,52),(128,166,82))}
SANGUE=rampa((44,4,6),(78,6,8),(118,12,10),(158,22,16),(204,52,34),(242,128,96))
ACQUA=rampa((18,28,44),(36,56,78),(66,94,118),(112,144,162),(172,198,206),(238,248,248))
VINO=rampa((26,4,14),(56,8,26),(92,16,38),(134,34,54),(188,84,96))
VELENO=rampa((26,40,26),(50,72,38),(84,110,52),(126,150,72),(170,188,102),(222,230,158))
VETRO=rampa((26,48,58),(56,92,104),(104,148,156),(164,204,206),(218,242,240),(255,255,255))
ACCIAIO=rampa((20,22,28),(46,50,58),(80,86,96),(124,130,138),(176,182,184),(238,240,234))

def rumore(r,forma,passo):
    """Rumore liscio a grappoli."""
    g=r.standard_normal((forma[0]//passo+3,forma[1]//passo+3));y,x=np.mgrid[:forma[0],:forma[1]]/passo;i,j=y.astype(int),x.astype(int);u,v=y-i,x-j;u,v=u*u*(3-2*u),v*v*(3-2*v)
    return (g[i,j]*(1-u)+g[i+1,j]*u)*(1-v)+(g[i,j+1]*(1-u)+g[i+1,j+1]*u)*v
def tinge(im,s,ramp,v,gradini=8):
    k=(np.clip(np.round(np.clip(v[s],0,1)*gradini)/gradini,0,1)*(len(ramp)-1)).round().astype(int);im[s,:3]=ramp[k];im[s,3]=255
def vuota(h,w):return np.zeros((h,w,4),'uint8')
def pulisci(s,minimo=3):
    """Toglie i punti isolati: restano solo grappoli."""
    n=sum(np.roll(s,(a,b),(0,1)) for a in(-1,0,1) for b in(-1,0,1) if a or b);return s&(n>=minimo)

# --- nuvole di lobi, illuminate dall'alto a sinistra -----------------------------------------------------------------
class Lobi:
    """Bolle che si aprono, salgono e si consumano: ognuna ha la sua luce, cosi' la nuvola ha volume."""
    def __init__(s,seme,n,raggio,largo,su,lato=1.,cono=TAU,verso=-TAU/4):
        r=np.random.default_rng(seme);s.a=verso+r.uniform(-.5,.5,n)*cono;s.v=r.uniform(.35,1.,n);s.r=raggio*r.uniform(.55,1.15,n);s.largo,s.su,s.lato=largo,su,lato;s.nasce=r.uniform(0,.16,n);s.vive=r.uniform(.62,1.,n);s.seme=seme
    def quadro(s,h,w,cx,cy,t,volume=1.):
        y,x=np.mgrid[:h,:w]+.5;alto=np.full((h,w),-1e9);luce=np.zeros((h,w));eta=np.zeros((h,w))
        for a,v,r0,n,d in zip(s.a,s.v,s.r,s.nasce,s.vive):
            u=(t-n)/(d-n*.5)
            if u<=0 or u>=1:continue
            corsa=1-(1-u)**2.6;px=cx+math.cos(a)*v*s.largo*corsa*s.lato;py=cy+math.sin(a)*v*s.largo*corsa-s.su*u**1.3;r=r0*(.42+.75*min(1,u*2.2))*(1-max(0,u-.55)*1.25)
            dx,dy=(x-px)/max(r,.5),(y-py)/max(r,.5);q=1-dx*dx-dy*dy;m=q>0;z=np.where(m,np.sqrt(np.maximum(q,0))*r+v*3,-1e9);k=z>alto
            alto[k]=z[k];nz=np.sqrt(np.maximum(q,0));luce[k]=(.52+volume*(-.06-.34*dx-.42*dy+.26*nz))[k];eta[k]=u
        # si consuma dai bordi: i grappoli piu' vecchi si aprono, quelli giovani restano pieni
        g=rumore(np.random.default_rng(s.seme+7),(h,w),4);s1=alto>-1e8;s1&=(g*.30+1.02>eta*1.12)|(eta<.45);return pulisci(s1),luce+g*.06,eta

def sbuffo(seme,ramp,n=16,lato=64,k=8,raggio=8.,largo=17.,su=6.,scuro=.0):
    """Polvere: tanti lobi piccoli, poco volume, orlo che si sfrangia."""
    f=Lobi(seme,n*3,raggio*.56,largo*1.15,su)
    for j in range(k):
        t=(j+.7)/k;im=vuota(lato,lato);s,l,e=f.quadro(lato,lato,lato/2,lato*.58,t,.52);orlo=s&~(np.roll(s,1,0)&np.roll(s,-1,0)&np.roll(s,1,1)&np.roll(s,-1,1));tinge(im,s,ramp,np.where(orlo,l*.8,l+.10)*(1-.22*e)-scuro*e,7);yield im
def raggi(im,cx,cy,t,seme,n,lung,ramp,largo=1.,giu=0.,apre=TAU,verso=-TAU/4):
    """Schegge luminose: tratti sottili che partono dal colpo, si allungano e si staccano."""
    r=np.random.default_rng(seme);h,w=im.shape[:2]
    for q in range(n):
        a=verso+r.uniform(-.5,.5)*apre;l=lung*r.uniform(.35,1.);d1=l*min(1,(t+.12)*1.5)**.7;d0=max(0,d1-l*(.55 if t<.35 else .30)*(1-t));v=r.uniform(.6,1.)
        for s in np.arange(d0,d1,.5):
            x=cx+math.cos(a)*s;y=cy+math.sin(a)*s+giu*(s/lung)**2*t*lung;c=v*(1-t*.75)*(.35+.65*(s-d0)/max(1,d1-d0))
            g=1 if largo*(1-t)<1.4 else 2
            i,j=int(y),int(x)
            if 0<=i<h-1 and 0<=j<w-1:im[i:i+g,j:j+g,:3]=ramp[int(np.clip(c,0,1)*(len(ramp)-1))];im[i:i+g,j:j+g,3]=255
def lampo(im,cx,cy,r,ramp,punte,seme):
    h,w=im.shape[:2];y,x=np.mgrid[:h,:w]+.5;dx,dy=x-cx,y-cy;d=np.hypot(dx,dy);a=np.arctan2(dy,dx);g=np.random.default_rng(seme);raggio=np.full((h,w),r*.45)
    for q in range(punte):
        b=TAU*q/punte+g.uniform(-.25,.25);l=r*g.uniform(.65,1.15);u=np.angle(np.exp(1j*(a-b)));raggio=np.maximum(raggio,l*np.exp(-(u/.17)**2))
    s=d<raggio;tinge(im,s,ramp,1.12-d/np.maximum(raggio,1)*.8,7)

def ferro(k=8,lato=64):
    for j in range(k):
        im=vuota(lato,lato);t=j/k;c=lato/2
        if j>=2:
            f=Lobi(77,7,4.6,9,7);s,l,e=f.quadro(lato,lato,c,c,t);tinge(im,s,POLVERE['fumo'],l*.8+.1)
        raggi(im,c,c,t,31,22,30,FUOCO,2.,.35)
        if j<3:lampo(im,c,c,(15,11,6)[j],FUOCO,7,5+j)
        yield im
def vetro(k=8,lato=64):
    r=np.random.default_rng(9);n=26;a=r.uniform(0,TAU,n);v=r.uniform(.25,1,n);g=r.uniform(2.,5.2,n);w=r.uniform(-5,5,n)
    for j in range(k):
        im=vuota(lato,lato);t=(j+.6)/k;c=lato/2
        for q in range(n):
            if t>.55+.45*v[q]:continue
            d=v[q]*29*(1-(1-t)**2);px,py=c+math.cos(a[q])*d,c+math.sin(a[q])*d+16*t*t;scheggia_in(im,px,py,g[q]*(1.15-t*.5),a[q]+w[q]*t,VETRO,q,3)
        if j<2:lampo(im,c,c,(12,7)[j],VETRO,8,3+j)
        yield im
def scheggia_in(im,cx,cy,r,giro,ramp,seme,lati=5,stretto=1.):
    """Un pezzo piatto: poligono irregolare con una faccia in luce e uno spigolo scuro."""
    g=np.random.default_rng(1000+seme);a=np.sort(g.uniform(0,1,lati)*.7+np.arange(lati))/lati*TAU;l=r*g.uniform(.65,1.2,lati);h,w=im.shape[:2]
    x0,x1,y0,y1=max(0,int(cx-r*1.6)),min(w,int(cx+r*1.6)+2),max(0,int(cy-r*1.6)),min(h,int(cy+r*1.6)+2)
    if x1<=x0 or y1<=y0:return
    y,x=np.mgrid[y0:y1,x0:x1]+.5;dx,dy=x-cx,y-cy;ca,sa=math.cos(giro),math.sin(giro);u,v=dx*ca+dy*sa,(-dx*sa+dy*ca)/stretto
    p=np.c_[np.cos(a)*l,np.sin(a)*l];dentro=np.ones(u.shape,bool);bordo=np.full(u.shape,9.)
    for i in range(lati):
        q,s=p[i],p[(i+1)%lati];e=s-q;m=(e[0]*(v-q[1])-e[1]*(u-q[0]))/max(.1,math.hypot(*e));dentro&=m>-.35;bordo=np.minimum(bordo,m)
    lume=.56-.30*(dx*.6+dy*.8)/max(r,1)+.10*math.sin(giro*2);lume=np.where(bordo<.75,np.where(dx+dy>0,.12,.86),lume);z=im[y0:y1,x0:x1];tinge(z,dentro,ramp,lume,6)
def liquido(seme,ramp,k=8,lato=64,avanti=1.,gocce=20,corona=False):
    """Schizzo: un corpo che si straccia in filamenti e gocce."""
    r=np.random.default_rng(seme);a=r.uniform(-1.25,1.25,gocce)-TAU/4 if corona else r.uniform(0,TAU,gocce);v=r.uniform(.3,1.,gocce);g=r.uniform(1.6,4.6,gocce);y,x=np.mgrid[:lato,:lato]+.5;c=lato/2;b=lato*(.80 if corona else .5)
    for j in range(k):
        t=(j+.6)/k;f=np.zeros((lato,lato));im=vuota(lato,lato)
        for q in range(gocce):
            d=v[q]*(26 if corona else 25)*avanti*(1-(1-t)**2.2);gy=(30 if corona else 15)*t*t
            for z in np.linspace(.35 if t<.5 else .72,1,4):
                px,py=c+math.cos(a[q])*d*z,b+math.sin(a[q])*d*z*(1.25 if corona else 1)+gy*z;ra=g[q]*(1.15-t*.95)*(.55+.45*z)
                if ra>.4:f+=np.clip(1-((x-px)**2+(y-py)**2)/(ra*1.55)**2,0,1)**2*2.4
        corpo=(5.5+7*math.sin(min(1,t*2.2)*math.pi)) if t<.46 else 0
        if corpo:f+=np.clip(1-((x-c)**2+((y-b)*(1.9 if corona else 1.))**2)/(corpo*1.35)**2,0,1)**2*2.2
        f+=rumore(np.random.default_rng(seme+1),f.shape,4)*.16*(f>.4);s=pulisci(f>1.,2);l=.30+.22*np.clip(f-1,0,2)+.30*((np.roll(f,2,0)<1.)|(np.roll(f,2,1)<1.));giu=(np.roll(f,-2,0)<1.)|(np.roll(f,-2,1)<1.);tinge(im,s,ramp,np.where(giu,.10,l),6);yield im
def fuso(k=8,lato=64):
    for im,f in zip(liquido(21,FUOCO,k,lato,1.,18,True),range(k)):yield im
def misto(a,b):
    for p,q in zip(a,b):
        s=q[...,3]>0;p=p.copy();p[s]=q[s];yield p
def con_schegge(base,seme,ramp,n,lunghe=False,k=8,lato=64):
    r=np.random.default_rng(seme);a=r.uniform(-2.6,2.6,n)-TAU/4;v=r.uniform(.45,1,n);g=r.uniform(1.8,3.6,n);w=r.uniform(-6,6,n)
    for j,im in enumerate(base):
        t=(j+.6)/k;im=im.copy()
        for q in range(n):
            if t>.7+.3*v[q]:continue
            d=v[q]*29*(1-(1-t)**2);scheggia_in(im,lato/2+math.cos(a[q])*d,lato*.52+math.sin(a[q])*d+20*t*t,g[q]*(1.9 if lunghe else 1),a[q]+w[q]*t,ramp,q+seme*50,4 if lunghe else 5,.26 if lunghe else .8)
        yield im
def foglie(k=8):return con_schegge([vuota(64,64)]*k,61,POLVERE['foglia'],17,False)

# --- vampe: una per arma, tre varianti, due istanti ------------------------------------------------------------------
def vampa(petali,raggio,lato,seme,istante,cuore=1.,vuoto=False):
    """petali: (angolo, lunghezza, larghezza). Il gas esce a lingue che si arricciano; al secondo istante il cuore si spegne e le punte si staccano."""
    r=np.random.default_rng(seme);y,x=np.mgrid[:lato,:lato]-lato/2+.5
    x=x+rumore(r,x.shape,11)*2.4+rumore(r,x.shape,5)*1.1;y=y+rumore(r,x.shape,11)*2.4+rumore(r,x.shape,5)*1.1
    d=np.hypot(x,y);f=cuore*(1.32-d/raggio)
    for a,l,w in petali:
        a+=r.normal(0,.05);l*=r.uniform(.86,1.14);u=x*math.cos(a)+y*math.sin(a);v=-x*math.sin(a)+y*math.cos(a);v=v+np.sin(u*.11+r.uniform(0,6))*w*.18*np.clip(u/l,0,1)
        s=np.clip(u/l,0,1.2);largo=w*(np.sqrt(np.clip(s*3.2,0,1))*np.clip(1-s,0,1)**.75+.02);g=np.where((u>0)&(s<1),(1-(np.abs(v)/np.maximum(largo,.3))**1.6)*(1.12-s*.95),-1);f=np.maximum(f,g)
    f+=rumore(r,x.shape,7)*.07
    if istante:f=f*.86-.10*np.clip(1-d/(raggio*1.4),0,1)*3.2;f-=.20*(rumore(r,x.shape,9)>.35)
    if vuoto:f=np.where(d<raggio*.38,-1,f)
    im=vuota(lato,lato);s=pulisci(f>.10,4);tinge(im,s,FUOCO,(f-.06)*(1.05 if not istante else .82),9);return im
def vampe():
    r=np.random.default_rng(12);su=-TAU/4
    for v in range(3):
        g=r.uniform(-.12,.12)
        # pistola: una fiammata raccolta, tre lingue corte
        p=[(su+g,46,13),(su-.95+g,34,10),(su+.95+g,34,10),(su-1.9,20,8),(su+1.9,20,8)];yield 'pistola',v,p,21,120,1.
        # MP40: stella a cinque punte disuguali
        p=[(su+g,64,14),(su-.72+g,52,11),(su+.72-g,52,11),(su-1.55,46,10),(su+1.55,46,10),(su-2.4,26,9),(su+2.4,26,9)];yield 'mitra',v,p,24,160,1.
        # fucile: lingua lunga e due getti di lato
        p=[(su+g*.5,112,20),(su-.36,70,12),(su+.36,70,12),(su-1.45+g,98,15),(su+1.45+g,98,15),(su-2.3,34,11),(su+2.3,34,11)];yield 'fucile',v,p,33,256,1.1
        # rotante: corona larga che gira con le canne
        p=[(su+g+TAU*q/9+v*.23,(84 if q%2 else 60)*r.uniform(.85,1.15),13) for q in range(9)];yield 'rotante',v,p,36,224,1.15
def fumata(seme,k=10,w=72,h=132):
    """Il filo di fumo che sale dalla canna calda."""
    y,x=np.mgrid[:h,:w]+.5;r=np.random.default_rng(seme);f1,f2=r.uniform(0,6,2)
    for j in range(k):
        t=j/k;im=vuota(h,w);s=(h-y)/h;cx=w/2+np.sin(s*6.2-t*TAU+f1)*(1.5+s*13)+np.sin(s*11+t*TAU*2+f2)*s*4.;largo=1.6+s*8.;q=np.abs(x-cx)/largo;g=rumore(np.random.default_rng(seme+3),(h*2,w),7)[int(t*h):int(t*h)+h]
        m=pulisci((q<1-.35*s+g*.22)&(g*.5+1.05>s*1.5)&(s>.01));tinge(im,m,POLVERE['vapore'],.62-q*.4-s*.35-.2*(x>cx),6);yield im
def nube(seme,k=8,lato=56):
    f=Lobi(seme,26,6.4,13,9)
    for j in range(k):
        im=vuota(lato,lato);s,l,e=f.quadro(lato,lato,lato/2,lato*.62,(j+1.2)/(k+1),.5);tinge(im,s,POLVERE['fumo'],l*.95+.08);yield im
def veleno(seme,k=10,lato=88):
    """Il vapore delle fiale: un banco basso e largo che striscia, si sfilaccia dai bordi e lascia salire qualche bolla."""
    f=Lobi(seme,40,9.0,34,16);g=Lobi(seme+50,26,6.0,44,34);r=np.random.default_rng(seme+9);b=[(r.uniform(-24,24),r.uniform(-12,8),r.uniform(0,.75),r.uniform(1.6,3.0)) for _ in range(6)]
    alto=int(lato*1.75);righe=(np.arange(lato)*1.75).astype(int)                      # disegnato alto e poi schiacciato: i lobi diventano lenti distese
    for j in range(k):
        t=(j+1.)/(k+.6);im=vuota(lato,lato);cx=lato/2;buchi=rumore(np.random.default_rng(seme+3),(lato,lato),7)+rumore(np.random.default_rng(seme+4),(lato,lato),3)*.5
        for q,volume,peso,piu,lascia in ((g,.30,.55,.02,.25),(f,.42,.74,.14,.95)):
            s,l,e=(z[righe] for z in q.quadro(alto,lato,cx,alto*.66,t,volume));s=pulisci(s&(buchi<lascia+1.1*(1-t)));tinge(im,s,VELENO,(l*peso+piu)*(1-.22*e),7)
        for x,y,n,raggio in b:                                      # bolle: un anello chiaro col suo riflesso, poi niente
            u=(t-n)/.24
            if 0<u<1:
                yy,xx=np.mgrid[:lato,:lato]+.5;by=lato*.62+y-u*9;d=np.hypot(xx-cx-x,yy-by);q=np.abs(d-raggio*(.5+.6*u))<.62;im[q,:3]=VELENO[-4];im[q,3]=255
                px,py=int(cx+x-raggio*.4),int(by-raggio*.4);im[py,px,:3]=VELENO[-1];im[py,px,3]=255
        yield im
def boato(k=16,lato=176):
    """L'esplosione: palla di fuoco che si apre in lobi, si raffredda dai bordi e lascia fumo."""
    a=Lobi(3,54,18,56,18,1.08);b=Lobi(8,46,16,46,46,1.1);r=np.random.default_rng(4);n1=rumore(r,(lato,lato),9);y,x=np.mgrid[:lato,:lato]+.5;c,b0=lato/2,lato*.60
    for j in range(k):
        t=(j+.8)/k;im=vuota(lato,lato)
        if j>=3:s,l,e=b.quadro(lato,lato,c,b0,min(.98,(t-.12)*1.08));tinge(im,s,POLVERE['fumo'],l*.95+.02)
        s,l,e=a.quadro(lato,lato,c,b0,min(.99,t*1.12));calore=np.clip(1.10-t*1.45+(l-.62)*.95+n1*.10-.42*np.hypot(x-c,(y-b0))/lato*2,0,1.1);q=s&(calore>.13);tinge(im,q,FUOCO,calore,10);z=s&(calore<=.13);tinge(im,z,POLVERE['fumo'],l*.8)
        if j<9:raggi(im,c,b0,j/9,17,34,lato*.52,FUOCO,3.,.25)
        if j<3:lampo(im,c,b0,(46,66,52)[j],FUOCO,11,40+j)
        yield im
SCHEGGE={'pietra':(POLVERE['pietra'],5,.8),'mattone':(POLVERE['mattone'],5,.75),'intonaco':(POLVERE['intonaco'],5,.6),'legno':(POLVERE['legno'],4,.28),'ferro':(ACCIAIO,4,.5),'vetro':(VETRO,3,.8),
         'stoffa':(POLVERE['stoffa'],4,.7),'coccio':(POLVERE['coccio'],4,.6),'foglia':(POLVERE['foglia'],5,.45),'terra':(POLVERE['terra'],6,.9),'osso':(POLVERE['osso'],4,.35)}
def tutto():
    """nome -> (immagine, appoggio x, appoggio y, brilla)"""
    o={}
    def mette(n,g,brilla=False,ay=None):
        for j,im in enumerate(g):o[f'{n}.{j}']=(im,im.shape[1]//2,im.shape[0]//2 if ay is None else ay,brilla)
    P=POLVERE
    mette('urto.pietra',misto(con_schegge(sbuffo(11,P['pietra']),2,P['pietra'],7),(q for q in scintille(5))));mette('urto.mattone',con_schegge(sbuffo(12,P['mattone'],18),3,P['mattone'],9));mette('urto.intonaco',con_schegge(sbuffo(13,P['intonaco'],20,raggio=9),4,P['intonaco'],7))
    mette('urto.legno',con_schegge(sbuffo(14,P['legno'],8,raggio=6,largo=12),5,P['legno'],15,True));mette('urto.terra',con_schegge(sbuffo(15,P['terra'],20,raggio=9,su=3),6,P['terra'],7));mette('urto.stoffa',con_schegge(sbuffo(16,P['stoffa'],9,raggio=6,largo=11),7,P['stoffa'],8))
    mette('urto.coccio',con_schegge(sbuffo(17,P['intonaco'],8,raggio=6,largo=12),8,P['coccio'],15));mette('urto.osso',con_schegge(sbuffo(18,P['osso'],8,raggio=6,largo=12),9,P['osso'],10,True))
    mette('urto.ferro',ferro(),True);mette('urto.vetro',vetro(),True);mette('urto.foglia',foglie())
    mette('urto.carne',liquido(41,SANGUE));mette('urto.acqua',liquido(42,ACQUA,corona=True),ay=51);mette('urto.vino',liquido(43,VINO));mette('urto.fuso',fuso(),True,51);mette('urto.vapore',sbuffo(19,P['vapore'],12))
    for v in range(2):mette(f'nube.{v}',nube(70+v))
    for v in range(3):mette(f'veleno.{v}',veleno(210+v),ay=66)
    mette('boato',boato(),True,int(176*.60)+38);mette('filo',fumata(5),ay=132)
    for n,(ramp,lati,stretto) in SCHEGGE.items():
        for j in range(6):im=vuota(14,14);scheggia_in(im,7,7,5.6 if stretto<.5 else 4.6,TAU*j/6+.3,ramp,j%3+len(n),lati,stretto);o[f'pezzo.{n}.{j}']=(im,7,11,False)
    for k,(n,v,p,raggio,lato,cuore) in enumerate(vampe()):
        for q in range(2):o[f'vampa.{n}.{v}.{q}']=(vampa([(a,l*(1 if not q else 1.12),w*(1 if not q else .8)) for a,l,w in p],raggio*(1 if not q else .8),lato,900+k,q,cuore),lato//2,lato//2,True)
    return o
def scintille(seme,k=8,lato=64):
    for j in range(k):
        im=vuota(lato,lato)
        if j<4:raggi(im,lato/2,lato*.52,j/4,seme,7,22,FUOCO,1.2,.3)
        yield im
def metti(pacco):
    for n,(im,ax,ay,b) in tutto().items():pacco.metti(n,im,ax,ay,b)
def foglio(f,solo=''):
    from PIL import Image
    o=tutto();gruppi={}
    for n,v in o.items():
        if not n.startswith(tuple(solo.split(',')) if solo else ''):continue
        gruppi.setdefault(n.rsplit('.',1)[0] if not n.startswith('vampa') else 'vampa.'+n.split('.')[1],[]).append(v[0])
    righe=[];w=1880
    for g in gruppi.values():
        h=max(i.shape[0] for i in g);r=np.full((h+4,w,3),(66,60,58),'uint8');x=2
        for i in g:
            if x+i.shape[1]>w:break
            s=i[...,3]>0;z=r[2:2+i.shape[0],x:x+i.shape[1]];z[s]=i[s][:,:3];x+=i.shape[1]+4
        righe.append((x,r))
    fogli=np.vstack([r for _,r in righe]);Image.fromarray(fogli).save(f);print(fogli.shape)
if __name__=='__main__':
    if sys.argv[1:2]==['foglio']:foglio(*sys.argv[2:4])
    else:
        import serie042
        p=serie042.Pacco();metti(p);p.scrivi(serie042.root/'data/serie/effetti.pak')
