"""Il fuoco dell'arsenale: vampe delle armi nuove, getto del lanciafiamme, fiamme a terra e addosso, razzo acceso. Uso: fuoco054.py foglio uscita.png"""
import math,sys
import numpy as np
from effetti050 import FUOCO,POLVERE,TAU,Lobi,lampo,pulisci,raggi,rampa,rumore,tinge,vampa,vuota
RAZZO=rampa((70,6,14),(150,14,20),(222,40,34),(255,96,76),(255,176,150),(255,232,218),(255,255,255))
def ciclico(seme,h,w,passo):
    """Rumore che si ripete in altezza: scorrendo di un giro intero il ciclo si chiude senza salti."""
    r=np.random.default_rng(seme);n=h//passo;g=r.standard_normal((n,w//passo+3));y,x=np.mgrid[:h,:w]/passo;i,j=y.astype(int),x.astype(int);u,v=y-i,x-j;u,v=u*u*(3-2*u),v*v*(3-2*v)
    return (g[i%n,j]*(1-u)+g[(i+1)%n,j]*u)*(1-v)+(g[i%n,j+1]*(1-u)+g[(i+1)%n,j+1]*u)*v
def fiamma(seme,w=64,h=96,k=10,punte=4,alta=.92):
    """Fiamme a terra: lingue che nascono dalla base, si piegano e si staccano. Il cuore e' giallo, le punte rosse, sotto resta la brace."""
    r=np.random.default_rng(seme);a=ciclico(seme+1,h,w,16);b=ciclico(seme+2,h,w,8);onda=ciclico(seme+3,h,w,24);y,x=np.mgrid[:h,:w]+.5;s=(h-y)/h
    cx=np.linspace(.22,.78,punte)*w+r.uniform(-3,3,punte);alto=alta*r.uniform(.55,1.,punte);alto[r.integers(punte)]=alta;fase=r.uniform(0,TAU,punte)
    for j in range(k):
        t=j/k;giu=int(round(t*h));q=np.roll(a,-giu,0)*.5+np.roll(b,-giu,0)*.26;storto=np.roll(onda,-giu,0)*8*s;f=np.full((h,w),-1.)
        for c,l,p in zip(cx,alto,fase):
            l=l*(.86+.14*math.sin(TAU*t+p));u=s/l;largo=w*.155*np.clip(1-u,0,1)**.55*(1+.45*np.clip(u*3,0,1));f=np.maximum(f,1.15-np.abs(x-c-storto)/np.maximum(largo,.4)-u*.62)
        base=1.05-np.abs(x-w/2)/(w*.42)-s*7.;f=np.maximum(f,base)+q*.62*np.clip(s*3,0,1);m=pulisci(f>.12,3);im=vuota(h,w);tinge(im,m,FUOCO,np.clip(f*.78+.06-.34*s,0.02,1),9);yield im
def getto(seme,istante,lato=208):
    """La lingua che esce dall'ugello, vista da dietro: palle di fuoco che si accavallano verso il centro dello schermo."""
    r=np.random.default_rng(seme);im=vuota(lato,lato);y,x=np.mgrid[:lato,:lato]+.5;f=np.full((lato,lato),-1.);n=22;t=istante/4
    for q in range(n):
        u=((q+r.uniform(0,.6))/n+t/4)%1.;d=u**.72;cx=lato/2+(r.uniform(-1,1)*26-6)*d;cy=lato*.86-d*lato*.56+r.uniform(-9,9)*d;g=(9+34*d)*r.uniform(.75,1.15)*(1 if u<.8 else 1-(u-.8)*2.4)
        z=1-((x-cx)**2+(y-cy)**2)/g**2;f=np.maximum(f,z*(1.22-.55*u)+.05)
    f+=rumore(r,f.shape,13)*.13+rumore(r,f.shape,6)*.08;m=pulisci(f>.16,4);tinge(im,m,FUOCO,f*.92,9);return im
def lingua(seme,k=8,lato=48):
    """Un ciuffo di fuoco nel mondo: nasce giallo, si apre a brandelli, arrossa e se ne va in fumo."""
    r=np.random.default_rng(seme);y,x=np.mgrid[:lato,:lato]+.5;n1,n2,n3=rumore(r,(lato*2,lato),10),rumore(r,(lato*2,lato),5),rumore(r,(lato*2,lato),14);q=r.uniform(0,TAU,3)
    for j in range(k):
        t=(j+.8)/k;im=vuota(lato,lato);giu=int(t*lato*.7);a,b,c=(n[giu:giu+lato] for n in (n1,n2,n3));u=x+c*4.*t+a*1.6;f=np.full((lato,lato),-2.)
        for i in range(3):
            cx=lato/2+math.cos(q[i])*7*t;cy=lato*.66-(9+5*i)*t+math.sin(q[i])*3;g=(4.5+10.5*min(1,t*1.9))*(1-.10*i);f=np.maximum(f,1-np.hypot((u-cx)/g,(y-cy)/(g*1.22)))
        f=f+(a*.20+b*.13)*min(1,.35+t*1.4)-max(0,t-.42)*.95;m=pulisci(f>.06,3);calore=.80-t*.70+f*.34;tinge(im,m&(calore>.16),FUOCO,calore,8);tinge(im,m&(calore<=.16),POLVERE['fumo'],.30+f,5);yield im
def razzo(k=4,lato=48):
    for j in range(k):
        im=vuota(lato,lato);c=lato/2;raggi(im,c,c,.25+.1*j,90+j,15,lato*.48,RAZZO,2.);lampo(im,c,c,lato*(.30,.26,.32,.27)[j],RAZZO,(9,7,10,8)[j],70+j);yield im
def innesco(k=6,w=16,h=26):
    """La fiammella che aspetta sotto l'ugello."""
    for j in range(k):
        y,x=np.mgrid[:h,:w]+.5;s=(h-y)/h;u=TAU*j/k;c=w/2+math.sin(u)*2.2*s**1.5*2;l=.80+.12*math.sin(u*2+1);f=1-np.abs(x-c)/np.maximum(4.6*np.clip(1-s/l,0,1)**.7*np.clip(s*6,.35,1),.3)-s*.35;im=vuota(h,w);tinge(im,f>0,FUOCO,.45+f*.6,7);yield im
def tutto():
    o={};su=-TAU/4;r=np.random.default_rng(54)
    for v in range(3):
        g=r.uniform(-.1,.1);p=[(su-.13+g,104,24),(su+.13+g,104,24),(su-.62,84,19),(su+.62,84,19),(su-1.35+g,92,17),(su+1.35+g,92,17),(su-2.2,46,14),(su+2.2,46,14)]
        for i in range(2):o[f'vampa.doppietta.{v}.{i}']=(vampa([(a,l*(1 if not i else 1.15),w*(1 if not i else .8)) for a,l,w in p],42*(1 if not i else .8),256,500+v,i,1.2),128,128,True)
        p=[(su+g,58,17),(su-.8+g,40,12),(su+.8+g,40,12),(su-1.8,26,10),(su+1.8,26,10)]
        for i in range(2):o[f'vampa.segnale.{v}.{i}']=(vampa([(a,l*(1 if not i else 1.15),w*(1 if not i else .8)) for a,l,w in p],25*(1 if not i else .8),144,540+v,i,1.1),72,72,True)
        for i in range(4):o[f'getto.{v}.{i}']=(getto(560+v*7,i),104,179,True)
        for i,im in enumerate(fiamma(600+v*11,alta=(.95,.80,.88)[v],punte=(4,5,3)[v])):o[f'fuoco.{v}.{i}']=(im,32,94,True)
        for i,im in enumerate(lingua(640+v)):o[f'lingua.{v}.{i}']=(im,24,28,True)
    for i,im in enumerate(razzo()):o[f'razzo.{i}']=(im,24,24,True)
    for i,im in enumerate(innesco()):o[f'innesco.{i}']=(im,8,25,True)
    return o
def finiture():
    """Le finiture come tabelle di colori: tinta.0 quelli di serie, tinta.k quelli che li sostituiscono, nello stesso ordine."""
    import arma043 as a
    from guardia043 import rampa as R
    LEGNO,ACCIAIO,CANNA,BACH,OTT,FELD,TURCH=8,1,6,2,5,10,9
    vesti=[{},
     # brunita: acciaio nero-blu con i riflessi freddi, noce scura
     {ACCIAIO:R((5,7,16),(13,20,42),(24,38,76),(42,64,116),(80,108,164),(140,170,214),(226,240,252)),CANNA:R((4,5,12),(9,13,28),(18,26,52),(34,48,88),(66,88,134),(132,158,198)),LEGNO:R((18,9,8),(42,20,14),(70,36,22),(102,56,34),(142,86,54),(200,146,96)),TURCH:R((6,10,24),(14,28,66),(26,54,112),(52,92,164),(112,156,214),(224,240,252))},
     # nichelata: chiara come un cucchiaio, con l'impugnatura quasi rossa
     {ACCIAIO:R((34,36,42),(82,86,94),(130,136,142),(174,180,184),(212,216,218),(240,242,240),(255,255,252)),CANNA:R((24,26,32),(60,64,72),(102,108,116),(148,154,160),(194,200,202),(244,248,246)),LEGNO:R((36,8,6),(82,24,14),(126,44,24),(166,70,38),(204,110,66),(244,180,124)),BACH:R((30,6,6),(70,16,12),(112,30,20),(152,54,34),(194,94,60),(242,176,126)),TURCH:R((30,32,38),(76,80,88),(126,132,138),(176,182,186),(218,222,222),(252,254,252))},
     # da trincea: vernice ocra e verde data a mano, legno slavato
     {ACCIAIO:R((20,20,12),(48,48,28),(80,78,46),(112,108,64),(146,138,88),(186,176,124),(224,214,170)),CANNA:R((14,14,9),(32,32,20),(54,53,32),(80,77,47),(108,102,66),(160,150,106)),LEGNO:R((26,20,14),(58,46,32),(90,74,52),(122,102,74),(154,132,98),(200,178,140)),OTT:R((40,28,12),(84,62,28),(126,98,48),(162,130,72),(208,182,124)),FELD:R((22,20,12),(52,48,26),(84,78,42),(116,106,60),(150,138,86),(204,190,136)),TURCH:R((16,18,10),(40,44,24),(68,72,40),(98,100,58),(136,136,86),(206,200,150))},
     # da parata: nero lucido e oro, legno d'ebano rosso. E' anche la veste delle armi uniche
     {ACCIAIO:R((6,6,9),(16,16,21),(30,29,36),(50,48,56),(104,88,62),(216,172,88),(255,240,190)),CANNA:R((52,28,6),(112,68,16),(172,114,32),(220,164,66),(246,212,124),(255,248,214)),LEGNO:R((22,4,6),(54,10,12),(92,20,18),(130,38,28),(172,72,48),(228,142,96)),BACH:R((10,8,10),(26,20,24),(44,34,38),(66,52,54),(100,84,80),(170,150,134)),FELD:R((30,6,8),(70,14,16),(112,26,24),(150,44,36),(190,86,62),(240,176,128)),TURCH:R((52,28,6),(112,68,16),(172,114,32),(220,164,66),(246,212,124),(255,248,214))}]
    o={}
    for k,v in enumerate(vesti):
        r=np.concatenate([np.asarray(v.get(i,a.RAMPE[i])) for i in (ACCIAIO,CANNA,LEGNO,BACH,OTT,FELD,TURCH)]).astype('uint8');o[f'tinta.{k}']=(np.concatenate([r,np.full((len(r),1),255,'uint8')],1)[None],0,0,False)
    return o
def metti(pacco):
    for n,(im,ax,ay,b) in finiture().items():pacco.metti(n,im,ax,ay,b)
    for n,(im,ax,ay,b) in tutto().items():pacco.metti(n,im,ax,ay,b)
if __name__=='__main__':
    from PIL import Image
    gruppi={}
    for n,v in tutto().items():gruppi.setdefault(n.split('.')[0]+('.'+n.split('.')[1] if n.startswith('vampa') else ''),[]).append(v[0])
    righe=[]
    for g in gruppi.values():
        h=max(i.shape[0] for i in g);riga=np.full((h+4,1880,3),(66,60,58),'uint8');x=2
        for i in g:
            if x+i.shape[1]>1880:righe.append(riga);riga=np.full((h+4,1880,3),(66,60,58),'uint8');x=2
            s=i[...,3]>0;z=riga[2:2+i.shape[0],x:x+i.shape[1]];z[s]=i[s][:,:3];x+=i.shape[1]+4
        righe.append(riga)
    Image.fromarray(np.vstack(righe)).save(sys.argv[2])
