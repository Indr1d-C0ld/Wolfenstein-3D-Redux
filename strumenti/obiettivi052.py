"""Le icone dei centosessantotto obiettivi: emblemi modellati in obiettivi052.hpp, medaglione disegnato qui, colori di oggetti044.py.
  obiettivi052.py                        rende tutto (se i modelli sono cambiati) e scrive data/serie/obiettivi.pak
  obiettivi052.py foglio uscita.png [lato] [numeri ...]     foglio di prova, senza toccare il pacchetto; numeri da 0 a 168
Il metallo e la forma dicono quanto costa arrivarci (ferro quadro, bronzo tondo, argento scudo, oro stella), il fondo dice il capitolo.
Ogni icona c'e' due volte, resa apposta per ciascuna misura: ob.<sigla> a 48 punti per l'elenco e l'avviso, og.<sigla> a 96 per la scheda."""
from pathlib import Path
import os,re,struct,subprocess,sys,tempfile
import numpy as np
import reperti051                                                                  # aggiunge a oggetti044 i colori dei tessuti
import oggetti044 as o
from guardia043 import rampa as R
qui=Path(__file__).resolve().parent;root=qui.parent
MISURE=(48,96)
SORGENTI=[qui/n for n in ('obiettivi052.hpp','fisica064.hpp','obiettivi052.cpp','reperti051.hpp','terra054.hpp','oggetti044.cpp','solidi.hpp')]
QUANTI=168;METALLI=('FERRO','BRONZO','ARGENTO','ORO')
def tavola():
    """Sigla e metallo di ogni obiettivo, letti dal nucleo: l'elenco vero sta solo la'."""
    t=(root/'engine/nucleo/src/obiettivi.cpp').read_text();t=t[t.index('TAVOLA{{'):t.index('}};\nconstexpr')]
    v=re.findall(r'^    \{"(\w+)", ".*?(FERRO|BRONZO|ARGENTO|ORO), (?:IN_VISTA|NASCOSTO)',t,re.M);assert len(v)==QUANTI,len(v);return [(s,METALLI.index(m)) for s,m in v]
# --- resa degli emblemi -----------------------------------------------------------------------------------------------
def rendi(lato,numeri=(),fili=max(2,(os.cpu_count() or 4)//2)):
    with tempfile.TemporaryDirectory() as d:
        subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math',f'-DLATO={lato}','-o',Path(d)/'banco',qui/'obiettivi052.cpp','-pthread'],check=True)
        subprocess.run([Path(d)/'banco',Path(d)/'o.raw',str(fili),*(str(200+k) for k in numeri)],check=True);return (Path(d)/'o.raw').read_bytes()
def emblemi(lato,numeri=()):
    raw=root/f'engine/build/obiettivi052-{lato}.raw'
    if numeri:
        raw=raw.with_suffix('.prova')
        if os.environ.get('RIFAI','1')!='0':raw.write_bytes(rendi(lato,numeri))
    elif not raw.exists() or raw.stat().st_mtime<max(s.stat().st_mtime for s in SORGENTI):raw.write_bytes(rendi(lato))
    return {k-200:o.colora(q) for k,_,_,_,q in o.leggi(raw)}
# --- medaglione -------------------------------------------------------------------------------------------------------
METALLO=[R((10,12,16),(30,34,40),(56,62,70),(88,96,104),(128,136,142),(184,192,192)),R((34,14,6),(82,38,16),(134,72,34),(182,110,56),(222,156,92),(255,218,168)),
         R((26,30,42),(66,74,92),(112,122,142),(160,172,188),(206,216,224),(252,254,250)),R((56,28,4),(120,72,12),(182,122,26),(228,174,54),(250,220,114),(255,252,214))]
FONDO=[R((4,6,20),(10,16,46),(18,30,78),(34,52,112)),R((18,2,6),(48,6,14),(84,14,24),(122,30,38)),R((4,10,16),(8,24,32),(14,42,50),(28,64,70)),R((28,8,2),(72,24,6),(122,48,10),(172,82,22)),
       R((10,12,16),(28,32,38),(50,56,64),(78,86,94)),R((22,10,8),(54,26,20),(88,46,34),(122,70,52)),R((14,10,4),(38,28,10),(66,50,20),(98,76,34)),R((2,14,10),(6,36,26),(12,62,44),(28,92,66)),
       R((16,6,22),(40,16,52),(66,30,84),(96,52,116)),R((12,14,20),(34,40,52),(60,70,86),(92,104,122)),R((24,14,4),(62,38,14),(100,66,28),(138,96,48)),R((14,12,4),(42,36,8),(82,70,14),(126,108,26)),R((8,12,4),(26,34,14),(48,62,26),(76,92,42)),R((2,14,18),(6,38,44),(14,68,74),(30,102,104)),R((18,8,14),(48,24,34),(84,46,56),(126,76,82)),R((16,12,10),(42,34,30),(76,64,56),(116,100,88)),R((6,12,22),(16,32,54),(30,56,88),(54,90,126)),R((14,8,4),(40,26,14),(72,50,28),(106,78,46)),R((10,10,16),(28,30,44),(54,58,80),(88,94,122)),R((10,8,20),(26,22,48),(48,42,80),(80,72,120)),R((4,16,34),(10,38,72),(18,62,110),(40,92,148))]
def forma(m,n):
    """Distanza dal bordo in quarantottesimi, positiva dentro. Una forma per metallo."""
    y,x=(np.mgrid[:n,:n]+.5)*48/n-24;ax,ay=abs(x),abs(y)
    if m==0:return np.minimum(np.minimum(22-ax,22-ay),(38-ax-ay)*.7071)
    if m==1:return 23-np.hypot(x,y)
    if m==2:
        giu=np.clip((y-4)/19,0,1);largo=22-9.5*giu**2.2;return np.minimum(np.minimum(largo-ax,y+22.5),np.minimum((23.2-y)-ax*.30,(40-ax+y*1.0)*.7071))
    a=np.abs((np.arctan2(x,-y)+np.pi/8)%(np.pi/4)-np.pi/8);return (23.4-1.9*(a/(np.pi/8))**.8)-np.hypot(x,y)
def motivo(cap,n):
    """Il fondo del capitolo, da 0 a 1: pochi grandi gesti che si leggono anche a 48 punti."""
    y,x=(np.mgrid[:n,:n]+.5)*48/n-24;r=np.hypot(x,y);v=.62-.018*r-.004*(x+y)
    g=np.random.default_rng(520+cap)
    if cap==0:
        v-=.10*(y>6);
        for i in range(16):
            sx,sy=g.uniform(-20,20),g.uniform(-20,8);v=np.where(np.maximum(abs(x-sx),abs(y-sy))<(.55 if i%4 else .95),.98,v)
    elif cap==1:v+=.10*np.sin(x*.42+.9*np.sin(y*.11))-.06*(np.sin(x*.42+.9*np.sin(y*.11))<-.7)              # velluto a pieghe
    elif cap==2:v+=np.where(abs(x+.62*y+3)<5.5+.16*(y+24),.20,-.12)                                         # una lama di luce
    elif cap==3:
        a=np.arctan2(y-2,x);v+=np.where((a*12/np.pi/2)%1<.5,.13,-.08)*np.clip(r/9,0,1)                        # raggi
    elif cap==4:
        v+=.10*(y<-1)-.05*(y>=-1);v=np.where(abs(y+1)<.55,.14,v);v=np.where(abs(y+.0)<.5,.80,v)               # due lamiere sovrapposte
        for sx in (-17,17):
            for sy in (-7,6):v=np.where(np.hypot(x-sx,y-sy)<1.5,.95-.2*(x-sx+y-sy),v)
    elif cap==5:                                                                                            # mattoni
        fy=np.floor((y+24)/7.2);fx=(x+24+(fy%2)*6.5)/13;t=((np.floor(fx)*37+fy*91)%7)/7;v+=.16*(t-.5);v=np.where((((y+24)%7.2)<1.0)|((fx%1)<.075),.12,v)
    elif cap==6:                                                                                            # la bocca di una volta
        for q in (21,16,11):v+=.075*(np.where(y<0,r,abs(x))<q)-.03
        v=np.where(np.where(y<2,np.hypot(x,y-2),abs(x))<9.5,v-.20,v)
    elif cap==7:v+=.30*np.clip(1-np.hypot(x/15,(y+3)/17),0,1)+np.where((abs(x)>17.5),-.10,0)                  # la luce della vetrina
    elif cap==8:v+=.11*np.sin(abs(x)*.55+.35*np.sin(y*.18))+np.where(y<-15+2.2*np.cos(x*.42),.16,0)          # un sipario
    elif cap==9:                                                                                            # blocchi di prigione
        fy=np.floor((y+24)/12);fx=(x+24+(fy%2)*10)/20;t=((np.floor(fx)*53+fy*29)%5)/5;v+=.12*(t-.5);u=((y+24)%12);w=(fx%1)*20;v=np.where((u<1)|(w<1),.16,v);v=np.where(((u>=1)&(u<2.1))|((w>=1)&(w<2.1)),v+.14,v)
    elif cap==10:                                                                                           # cuoio impresso
        n1=np.sin(x*.7+2*np.sin(y*.45))*np.sin(y*.62+1.7*np.sin(x*.38));v+=.09*(n1>.35)-.07*(n1<-.45)
    elif cap==11:                                                                                           # strisce da cantiere
        t=((x+y)/9.5)%1;v=np.where(t<.5,v+.17,v-.30);v=np.where(abs(t-.5)<.045,v-.12,v)
    elif cap==12:                                                                                           # le assi di una cassa d'armi
        fy=np.floor((y+24)/8);u=(y+24)%8;v+=.10*(((fy*5)%3)/2-.5)+.035*np.sin(x*.55+fy*2.1+.8*np.sin(y*1.3));v=np.where(u<1.0,.10,v);v=np.where((u>=1.0)&(u<1.9),v+.12,v)
        for sx in (-15,15):v=np.where(np.hypot(x-sx,u-4.6)<1.0,.92,v)
    elif cap==13:                                                                                           # onde larghe sotto il pelo dell'acqua
        q=y+2.6*np.sin(x*.26);v+=.10*(y<-6)-.05*(y>8);v=np.where((np.abs((q+30)%11-5.5)<.9)&(np.sin(x*.21+np.floor((q+30)/11)*2.3)>-.35),v+.26,v)
    elif cap==14:                                                                                           # il binario che si perde nel buio
        p=np.clip((y+20)/44,0,1);t=(1/(p*.9+.10)*2.2)%1;v=np.where((t<.42)&(abs(x)<4+17*p)&(y>-18),v+.20,v-.10);v=np.where(abs(abs(x)-(1.5+13*p))<.5+1.0*p,.95,v);v=np.where(y<-18,v-.05,v)
    elif cap==15:                                                                                           # la crepa che si apre nel muro
        a=np.arctan2(y+2,x);z=r*(1+.10*np.sin(5*a+1)+.07*np.sin(11*a));v-=.05*(z>13);k=(a*7/np.pi+.9*np.sin(r*.33))%2;v=np.where((np.abs(k-1)<.10+.9/np.maximum(r,3))&(r>4),v-.34,v);v=np.where((np.abs(k-1.16)<.05+.4/np.maximum(r,3))&(r>4),v+.20,v)
    elif cap==16:                                                                                           # metallo tornito a cerchi larghi
        q=np.hypot(x+7,y+9);v+=.085*np.sin(q*.62)+.05*np.sin(np.arctan2(y+9,x+7)*4+.6);v=np.where((q%10.2)<.8,v-.16,v)
    elif cap==17:                                                                                           # il graticcio di casa: calce chiara, travi scure
        v+=.20;t=(abs(x)<2.2)|(abs(y+13)<2.2)|(abs(y-13)<2.2)|((abs(abs(x)*.62-(12-y*1.0)*.62)<1.7)&(abs(y)<13));w=np.roll(t,(max(1,n//48),max(1,n//48)),(0,1));v=np.where(t,.30,v);v=np.where(w&~t,v-.18,v)
    elif cap==18:                                                                                           # le scie di ciò che cade
        for i in range(9):
            sx=-20+5*i+g.uniform(-1,1);su,giu=g.uniform(-22,-8),g.uniform(2,20);v=np.where((abs(x-sx)<.9*np.clip((y-su)/14,.25,1))&(y>su)&(y<giu),v+.24,v)
        v=np.where(y>15+.8*np.sin(x*.5),.16,v)
    elif cap==19:                                                                                           # la voce che si allarga nella stanza buia
        q=np.hypot(x+20,y-3);v+=.16*(np.sin(q*.60)>.30)*np.clip(1.15-q/44,0,1)-.05;v=np.where(np.abs(np.sin(q*.60)-.30)<.10,v+.07,v)
    else:                                                                                                   # carta da progetto
        for q in (-12,0,12):v=np.where((abs(x-q)<.5)|(abs(y-q)<.5),v+.16,v)
        v=np.where(abs(np.hypot(x-4,y+4)-13)<.5,v+.26,v)
    return np.clip(v,0,1)
def tinta(rampa,v):return rampa[np.round(np.clip(v,0,1)*10).astype(int)]
def medaglione(m,cap,n):
    """Quadro n x n: colori, dove c'e' qualcosa, dove comincia il fondo."""
    d=forma(m,n);e=48/n;gy,gx=np.gradient(d);g=np.hypot(gx,gy)+1e-6;luce=(gx+gy*1.15)/g/1.52                 # verso l'alto a sinistra
    B=(4.0,4.2,4.4,5.0)[m];dentro=d>=B;bordo=(d>=0)&~dentro
    v=np.where(d<B*.5,.50+.36*luce,.44-.30*luce);v=np.where(abs(d-B*.5)<.62*e,.78+.18*luce,v);v=np.where(d<1.0*e,.06,v);v=np.where((d>=B-1.0*e)&(d<B),.10,v)
    y,x=(np.mgrid[:n,:n]+.5)*48/n-24
    def borchia(cx,cy,r,ramp=None):
        nonlocal rgb
        q=np.hypot(x-cx,y-cy);t=.62-.32*((x-cx)+(y-cy))/r/1.3;s=q<r;rgb[s]=tinta(METALLO[m] if ramp is None else ramp,t)[s];w=(q>=r)&(q<r+.95*max(e,.8))&(d>=0);rgb[w]=tinta(METALLO[m],np.full_like(q,.05))[w]
        return s
    rgb=np.zeros((n,n,3));rgb[bordo]=tinta(METALLO[m],v)[bordo]
    if m==0:                                                                                                # ruggine a chiazze sul ferro
        from serie042 import nuvola
        q=nuvola(7+cap,(128,128))[:n,:n];s=bordo&(q>1.05)&(d>1.0*e)&(d<B-1.0*e);rgb[s]=(rgb*.55+np.array((96,46,18))*.6)[s]
    sotto=motivo(cap,n);om=np.clip((d-B)/2.6,0,1);sotto=sotto*(.45+.55*om);rgb[dentro]=tinta(FONDO[cap],sotto)[dentro]
    pieno=d>=0
    gemma=o.RAMPE[29]
    if m==0:
        for sx in (-1,1):
            for sy in (-1,1):borchia(sx*17.6,sy*17.6,1.7)
    elif m==1:
        for a in range(4):borchia(20.8*np.sin(a*np.pi/2+np.pi/4),-20.8*np.cos(a*np.pi/2+np.pi/4),1.7)
    elif m==2:
        for cx,cy in ((-18.6,-19.0),(18.6,-19.0),(0,20.4)):pieno|=borchia(cx,cy,2.5)
    else:
        for a in range(8):
            q=a*np.pi/4;pieno|=borchia(21.2*np.sin(q),-21.2*np.cos(q),2.5 if a%2==0 else 1.6,gemma if a%2==0 else None)
    return np.clip(rgb,0,255),pieno,dentro
def icona(m,cap,q):
    """L'emblema sul medaglione, con la sua ombra; puo' uscire un poco dal bordo, non dal quadro."""
    n=q.shape[0];rgb,pieno,dentro=medaglione(m,cap,n);s=q[...,3]>0;k=max(1,n//48)
    om=np.zeros_like(s);om[2*k:,k:]=s[:-2*k,:-k];om&=~s&pieno;rgb[om]*=.42
    fuori=np.zeros_like(s)                                                                                  # dove esce dal medaglione serve un contorno
    w=np.pad(s,1)
    for dy,dx in ((0,1),(1,0),(0,-1),(-1,0)):fuori|=np.roll(w,(dy,dx),(0,1))[1:-1,1:-1]
    fuori&=~s;rgb[fuori&pieno]*=.30;alto=fuori&~pieno;rgb[alto]=(8,8,12)
    rgb[s]=q[...,:3][s];a=(pieno|s|alto)*255
    return np.dstack([rgb,a]).clip(0,255).astype('uint8')
def tutte(lato,numeri=()):
    t=tavola();e=emblemi(lato,numeri)
    for k in sorted(e):
        if k<QUANTI:yield k,t[k][0],icona(t[k][1],k//8,e[k])
        else:yield k,'nascosto',icona(0,2,e[k])
def foglio(uscita,lato,numeri=(),W=8,zoom=None):
    from PIL import Image,ImageDraw
    l=list(tutte(lato,numeri));z=zoom or max(1,192//lato);c=lato*z+8;W=min(W,len(l));s=Image.new('RGB',(W*c,-(-len(l)//W)*(c+10)),(52,54,60));d=ImageDraw.Draw(s)
    for i,(k,n,q) in enumerate(l):im=Image.fromarray(q).resize((lato*z,lato*z),Image.Resampling.NEAREST);s.paste(im,(i%W*c+4,i//W*(c+10)+12),im);d.text((i%W*c+4,i//W*(c+10)),f'{k} {n}',fill='white')
    s.save(uscita);print(s.size)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['foglio']:foglio(a[1],int(a[2]) if len(a)>2 else 48,[int(q) for q in a[3:]])
    else:
        from serie042 import Pacco
        p=Pacco()
        for lato in MISURE:
            for _,n,q in tutte(lato):p.metti(('ob.' if lato==48 else 'og.')+n,q,0,0,False)
        p.scrivi(root/'data/serie/obiettivi.pak')
