"""Le superfici del Mulino, disegnate da zero e distribuibili: muri di casa, assiti, cotto, il solaio e l'uscio.

  pareti062.py uscita.png [nome ...]     foglio, ogni superficie affiancata due volte
Entrano in data/serie/rifugio.pak con rifugio062.py. Servono anche da ripiego ai muri del castello quando non ci sono quelli del gioco originale."""
import math,sys
import numpy as np
from PIL import Image
from serie042 import X,Y,campo,nuvola,sporca
from rovine060 import sassi
C=lambda *v:np.array(v,float)
def giro(d):return (d+64)%128-64
def macchie(seme,passo,soglia):return campo(seme,passo)>soglia

def assi(seme,larghe,tinta,verticali=True,teste=True,vario=.13,fessura=(20,12,8)):
    """Tavole affiancate: vena lunga a fiamme, nodi con gli anelli, teste sfalsate coi chiodi, spigolo in luce."""
    r=np.random.default_rng(seme);u,v=(X,Y) if verticali else (Y,X);n=-(-128//larghe);j=u//larghe;w=u%larghe
    taglio=r.integers(0,128,n)[j];k=((v-taglio)%128)//(64 if n>4 else 128) if teste else np.zeros_like(u)
    pezzo=(j*2+k)%64;tono=(1+r.uniform(-vario,vario,64))[pezzo];caldo=r.uniform(-.05,.05,64)[pezzo]
    a=campo(seme+1,32).T if not verticali else campo(seme+1,32);b=campo(seme+2,16)
    fase=r.uniform(0,9,64)[pezzo];vena=np.sin(w*(2.1+.5*np.sin(fase))+fase+2.4*np.sin(v*math.tau/128+fase)+.9*b)
    im=np.array(tinta,float)*(tono*(1+.11*(vena>.45)-.13*(vena<-.62)))[...,None];im[...,0]*=1+caldo;im[...,2]*=1-caldo
    for q in range(n):                                      # un nodo ogni tanto, e la vena che gli gira attorno
        if r.random()>.55:continue
        cu=q*larghe+r.uniform(.35,.65)*larghe;cv=r.uniform(8,120);d=np.hypot(giro(u-cu)*1.5,giro(v-cv)*.62);dentro=(j==q)
        im[dentro&(d<5.5)&(d>=3.4)]*=1.16;im[dentro&(d<3.4)]*=.62;im[dentro&(d<1.5)]*=.7
    im[w==1]*=1.24;im[w==larghe-1]*=.62;im[w==0]=fessura
    if teste:
        t=(v-taglio)%64 if n>4 else (v-taglio)%128
        im[(t==0)&(w>0)]=fessura;im[(t==1)&(w>0)]*=1.2
        for q in (4,larghe-4):
            for g in (5,(63 if n>4 else 127)-4):im[(w==q)&(t==g)]=(38,34,34);im[(w==q)&(t==g-1)]*=1.3
    return im
def calce(seme=1001,scrostata=True):
    """Calce data a pennello sull'argilla: pennellate larghe, il muro che si gonfia, un angolo caduto con i sassi sotto."""
    n=nuvola(seme);p=np.round(1.6*np.sin(Y*.33+1.9*campo(seme+1,16)+X*.05)+.8*campo(seme+2,8))/2
    im=C(206,196,172)*(1+.035*np.round(n*1.3)+.022*p)[...,None]
    g=campo(seme+3,16)+.5*campo(seme+4,8);im[g>1.35]*=C(.93,.90,.83)
    if scrostata:
        r=np.random.default_rng(seme+5);cx,cy=r.uniform(34,94),r.uniform(60,92);d=np.hypot(X-cx,(Y-cy)*1.25)+5*campo(seme+6,16)+2.4*campo(seme+7,4);sotto=sassi(seme+8,16,3.,((150,128,98),(128,110,86),(168,146,112)),(84,66,48),1.4)
        m=d<19;im[(d<22)&~m]*=1.09;im[m]=sotto[m]*.92;o=m&~np.roll(m,1,0);im[o|(m&~np.roll(m,1,1))]*=.45;o=m&~np.roll(m,-1,0);im[o]*=1.2
    for k in range(2):                                      # crepe sottili, a scatti
        r=np.random.default_rng(seme+20+k);x,y=int(r.integers(20,108)),int(r.integers(4,30))
        for _ in range(int(r.integers(18,40))):
            im[y%128,x%128]*=.58;im[y%128,(x+1)%128]*=1.06;y+=1;x+=int(r.choice((-1,0,0,1)))
    return sporca(im,seme+9,.05,3,(.88,.80,.64),.20)
def graticcio(seme=1011):
    """Muro a traliccio: montanti e traversa di quercia, una saetta, la calce nei riquadri e i pioli di legno."""
    im=calce(seme,False);r=np.random.default_rng(seme);l=assi(seme+3,16,(104,70,44),True,False,.06);o=assi(seme+4,16,(104,70,44),False,False,.06)
    def trave(m,q,x0,x1,verticale):
        im[np.roll(m,3,0)&~m]*=.80;im[np.roll(m,2,1)&~m]*=.72;im[m]=q[m]
        c=X if verticale else Y;im[m&(c==x0)]*=1.35;im[m&(c==x1)]*=.5
    d=(Y-72)*.80+(X-70);s_=(abs(d)<8.5)&(Y>=22)&(Y<112)&(X>=16)&(X<120);im[np.roll(s_,3,1)&~s_]*=.76;im[s_]=l[s_]*.96;im[s_&(d<-7)]*=1.3;im[s_&(d>7)]*=.52
    trave((X<14),l,0,13,True);trave((Y<18),o,0,17,False);trave((Y>=112),o,112,127,False)
    for x,y in ((7,9),(7,119),(40,9),(102,9),(34,119),(96,119)):
        e=(X-x)**2+(Y-y)**2;im[e<=5]=(62,40,24);im[e<=1]=(150,108,70)
    return sporca(im,seme+9,.05,2,(.88,.80,.64),.16)
def tavolato(seme=1021):return sporca(assi(seme,16,(138,94,56)),seme+9,.08,2,(.80,.70,.58),.22)
def sasso(seme=1031):
    """Muro a secco: sassi di fiume e scaglie, malta magra incavata, muschio nelle fughe basse."""
    im=sassi(seme,26,6.,((138,130,118),(118,114,108),(152,140,120),(104,102,100),(130,116,98)),(50,46,42),1.9)
    m=(campo(seme+4,16)+(Y-70)/60>1.0)&(campo(seme+5,4)>-.2);im[m]=im[m]*.62+C(58,72,34)*.38
    return sporca(im,seme+9,.09,2,(.82,.78,.68),.18)
def cotto(seme=1041):
    """Mattoni fatti a mano: storti, di cottura diversa, malta chiara a filo."""
    r=np.random.default_rng(seme);j=Y//12%10+0;y=(Y*120//128);j=y//12;w=y%12;x=X+16*(j%2);i,u=(x//32)%4,x%32
    st=np.round(campo(seme+1,16)*.8).astype(int);u=(u+0)%32;w2=np.clip(w+st*(w>2)*(w<10),0,11);b=j*4+i
    t=np.array(((166,82,54),(150,72,50),(178,96,62),(132,62,46),(186,112,76),(116,58,48)),float)[r.choice(6,48,p=(.30,.22,.20,.12,.10,.06))][b]
    im=t*(1+r.normal(0,.05,48))[b][...,None];im*=(1+.09*(campo(seme+2,4)>.8)-.10*(campo(seme+3,4)>1.0))[...,None]
    im[(w2==2)|(u==2)]*=1.20;im[(w2>=11)|(u>=31)]*=.68
    g=(w2<2)|(u<2);im[g]=C(176,162,136)*(1+.10*np.round(campo(seme+4,8)[g]))[:,None];im[g&(campo(seme+5,8)>1.0)]*=.62
    return sporca(im,seme+9,.08,2,(.84,.76,.66),.18)
def parato(seme=1051,fondo=(58,86,74),segno=(148,150,104),scuro=(36,58,52)):
    """Carta da parati sopra la boiserie: foglie a losanga, il bordo dorato, la polvere dove c'era un quadro."""
    im=np.ones((128,128,3))*np.array(fondo,float)
    im[(X%16)<8]*=1.07                                      # righe tono su tono, e un ramoscello a righe alterne
    for r_,cy in enumerate((12,38,64)):
        for cx in range(-16*(r_%2)+12,150,32):
            dx,dy=X-cx,Y-cy;q=abs(dx);im[(dx==0)&(dy>-2)&(dy<=9)]=np.array(segno)*.62
            for oy,l in ((-1,6.5),(4,5.)):                  # due coppie di foglie, chiare a sinistra
                m=(q>0)&(((q-l*.55)/(l*.55))**2+((dy-oy+q*.55)/2.1)**2<=1);im[m]=np.array(segno)*.98;im[m&(dx>0)]=np.array(segno)*.72
            f=dx*dx+(dy+6)**2;im[f<=10]=C(196,150,92);im[(f<=10)&(dx+dy+6<-1)]=C(232,196,132);im[f<=1]=C(120,64,40)
    im*=(1+.03*np.round(nuvola(seme)))[...,None]
    q=(X>=38)&(X<90)&(Y>=18)&(Y<52);im[q]*=1.13;im[(Y==17)&(X>=38)&(X<90)]*=.8
    l=assi(seme+3,16,(92,56,36),True,False,.05);b=Y>=84;im[b]=l[b]
    for y,t in ((80,1.5),(81,1.15),(82,.95),(83,.45)):im[Y==y]=C(136,92,54)*t
    for y,t in ((118,1.4),(119,1.0),(120,.9)):im[Y==y]=C(110,70,44)*t
    im[Y==84]*=.5;im[Y==117]*=.6
    return sporca(im,seme+9,.05,1,(.86,.80,.66),.12)
def assito(seme=1061):
    im=assi(seme,16,(120,84,54),True,True,.12);c=nuvola(seme+4);im[c>1.1]*=.86;im[c<-1.2]*=1.10;return sporca(im,seme+9,.05,0,basso=0)
def ammattonato(seme=1071):
    """Pianelle di cotto a spina: consumate al centro, fughe di terra."""
    r=np.random.default_rng(seme);p,q=X//16,Y//16;u,w=X%16,Y%16;f=(p+q)%4
    # spina di pesce 2:1 su moduli da 16
    oriz=(f==0)|(f==1);b=np.where(oriz,((p-(f==1))%8)*8+q,64+p*8+((q-(f==3))%8));uu=np.where(oriz,u+16*(f==1),u);ww=np.where(oriz,w,w+16*(f==3))
    L=np.where(oriz,31,15);H=np.where(oriz,15,31);t=np.array(((160,92,62),(146,82,56),(172,106,74),(130,76,56)),float)[r.integers(0,4,128)][b]*(1+r.normal(0,.06,128))[b][...,None]
    im=t*(1+.07*(campo(seme+1,8)>.7)-.08*(campo(seme+2,4)>1.1))[...,None];im[(uu==1)|(ww==1)]*=1.18;im[(uu==L)|(ww==H)]*=.68;g=(uu==0)|(ww==0);im[g]=C(62,50,40)*(1+.2*campo(seme+3,8)[g])[:,None]
    return sporca(im,seme+9,.08,0,basso=0)
def solaio(seme=1081):
    """Il soffitto: assi scure e una trave squadrata per cella, con i segni dell'ascia."""
    im=assi(seme,16,(88,60,40),False,True,.12)*.86;l=assi(seme+2,32,(118,80,50),True,False,.04);m=(X>=50)&(X<78)
    im[(X>=78)&(X<84)]*=.42;im[(X>=46)&(X<50)]*=.72;im[m]=l[m]*1.02;im[m&(X<53)]*=1.28;im[m&(X>=74)]*=.55
    r=np.random.default_rng(seme+3)
    for _ in range(13):
        x,y=int(r.integers(54,70)),int(r.integers(0,124));d=(abs(giro(Y-y)-(X-x)*.4)<1.1)&(abs(X-x)<5);im[d&m]*=.70;im[np.roll(d,1,0)&m]*=1.16
    return im
def uscio(seme=1091):
    """La porta di casa: sei assi, due bandelle di ferro battuto, il saliscendi."""
    im=assi(seme,21,(126,80,46),True,False,.10);im[(X>=126)]*=.6;r=np.random.default_rng(seme)
    ferro=lambda m,o:(im.__setitem__(np.roll(np.roll(m,2,0),1,1)&~m,im[np.roll(np.roll(m,2,0),1,1)&~m]*.5),im.__setitem__(m,C(62,64,70)*(1+.1*np.round(campo(seme+5,4)[m]))[:,None]),im.__setitem__(m&~np.roll(m,1,0),C(132,136,142)),im.__setitem__(m&~np.roll(m,-1,0),C(26,26,30)))
    for y in (24,98):
        m=((abs(Y-y)<=5)&(X<84))|(np.hypot(X-88,Y-y)<9);m&=~(np.hypot(X-88,Y-y)<3);ferro(m,0)
        for x in (8,28,50,72):e=(X-x)**2+(Y-y)**2;im[e<=6]=(30,30,34);im[(X-x+1)**2+(Y-y+1)**2<=2]=(176,180,186)
    m=(abs(X-108)<=6)&(abs(Y-62)<=14);ferro(m,0);m=(abs(X-102)<=13)&(abs(Y-58)<=2);ferro(m,0);e=(X-108)**2+(Y-69)**2;im[e<=5]=(12,10,12)
    im[Y<3]*=.6;im[Y>=124]*=.5;im[X<2]*=1.2
    return sporca(im,seme+9,.06,2,(.80,.70,.58),.22)
SUP={'calce':calce,'graticcio':graticcio,'tavolato':tavolato,'sasso':sasso,'cotto':cotto,'parato':parato,'assito':assito,'ammattonato':ammattonato,'solaio':solaio,'uscio':uscio}
SEMI={n:1001+10*i for i,n in enumerate(SUP)}
def superfici():
    v={n:f() for n,f in SUP.items()}
    for k in (1,2):v.update({f'{n}.v{k}':f(SEMI[n]+100*k) for n,f in SUP.items() if n not in ('uscio','parato','solaio')})
    v['calce.v1']=calce(SEMI['calce']+100,False);return v
if __name__=='__main__':
    n=sys.argv[2:] or list(SUP);W=5;f=Image.new('RGB',(W*262,-(-len(n)//W)*262),(20,60,66));v=superfici()
    for i,k in enumerate(n):
        for q in (0,1):
            for z in (0,1):f.paste(Image.fromarray(np.clip(v[k],0,255).astype('uint8')),(i%W*262+q*128,i//W*262+z*128))
    f.save(sys.argv[1])
