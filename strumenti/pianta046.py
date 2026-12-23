"""Disegna la pianta di una mappa: sale colorate per mestiere, porte e serrature, arredi, nemici, chiavi, segreti.

Uso: python3 strumenti/pianta046.py mappa.map uscita.png [punti per cella]
Legge soltanto il file .map, quindi va bene anche per le mappe scritte a mano.
"""
import math,sys
from PIL import Image,ImageDraw,ImageFont
TINTE={'corridoio':(58,56,60),'ingresso':(96,110,128),'montacarichi':(60,120,74),'refettorio':(124,92,52),'cucina':(134,76,52),'studio':(112,74,44),'caserma':(92,98,62),'celle':(60,76,122),'laboratorio':(70,112,120),
       'infermeria':(128,134,138),'armeria':(104,66,66),'magazzino':(112,98,68),'caldaia':(126,58,34),'cripta':(78,72,88),'cortile':(62,92,66),'tesoreria':(140,120,48),'cabina':(82,92,110)}
SERRE={'oro':(255,206,64),'argento':(206,220,232),'magnete':(232,72,56)}
FERMI='fusto tavola piantana colonna alberello lavabo spighe giara tavolo armatura branda botte pozzo pozzo_secco stendardo stufa lance vaso barile'.split()
TESORI='croce calice scrigno corona'.split();APPESI='lume lampada lampadario pentole gabbia gabbia_ossa appeso'.split()
def leggi(f):
    m={'celle':{},'sale':[],'oggetti':[],'nemici':[],'luci':[],'pianta':[],'titolo':''};dentro=False
    for r in open(f,encoding='utf-8').read().splitlines():
        if dentro:
            if r=='fine':dentro=False
            else:m['pianta'].append(r)
            continue
        t=r.split()
        if not t or t[0].startswith(';'):continue
        if t[0]=='cella':m['celle'][t[1]]=dict((q.split('=')+[''])[:2] for q in t[2:])
        elif t[0]=='sala':m['sale'].append((t[1],*map(int,t[2:6])))
        elif t[0]=='oggetto':m['oggetti'].append((t[1],*map(float,t[2:])))
        elif t[0] in('nemico','rinforzo_di'):m['nemici'].append((t[0]!='nemico',t[1],*map(float,t[2:])))
        elif t[0] in('guardia','rinforzo'):m['nemici'].append((t[0]!='guardia','guardia',*map(float,t[1:])))
        elif t[0]=='partenza':m['partenza']=tuple(map(float,t[1:4]))
        elif t[0]=='titolo':m['titolo']=r.split(' ',1)[1]
        elif t[0]=='pianta':dentro=True
    k=len(next(iter(m['celle'])));m['griglia']=[[m['celle'][r[i:i+k]] for i in range(0,len(r),k)] for r in m['pianta']];return m
def disegna(m,q=16,nomi=True):
    g=m['griglia'];h,w=len(g),len(g[0]);im=Image.new('RGB',(w*q,h*q),(18,17,20));d=ImageDraw.Draw(im);f=ImageFont.load_default(max(9,q*2//3))
    di={}
    for nome,x,y,a,b in m['sale']:
        for j in range(y,y+b):
            for i in range(x,x+a):di[i,j]=nome
    aperto=lambda x,y:0<=x<w and 0<=y<h and 'muro' not in g[y][x]
    for y in range(h):
        for x in range(w):
            c=g[y][x];r=(x*q,y*q,x*q+q-1,y*q+q-1)
            if 'muro' in c:
                if any(aperto(x+i,y+j) for i in(-1,0,1) for j in(-1,0,1)):d.rectangle(r,fill=(150,146,138))
                for k,i,j in(('uscita',0,0),('leva',0,0),('quadro',0,0)):
                    if c.get('uso')==k:d.rectangle(r,fill={'uscita':(70,220,96),'leva':(255,150,40),'quadro':(80,200,240)}[k])
                continue
            t=TINTE.get(di.get((x,y)),(70,68,70));z=float(c.get('f',0))
            if c.get('uso')=='segreto':d.rectangle(r,fill=(214,60,214));continue
            if c.get('pav')=='cassa':t=(150,112,58)if z>.6 else(128,96,52)
            elif z:t=tuple(int(v*(1+z*.45))for v in t)
            d.rectangle(r,fill=t)
            if 's1' in c:d.rectangle((r[0]+1,r[1]+1,r[2]-1,r[3]-1),outline=(180,176,150))
            if 'volta' in c:d.line((r[0]+q//2,r[1],r[0]+q//2,r[3])if c['volta']=='y'else(r[0],r[1]+q//2,r[2],r[1]+q//2),fill=tuple(int(v*1.14)for v in t))
            if 'tondo' in c:d.ellipse((r[0]+1,r[1]+1,r[2]-1,r[3]-1),fill=(208,202,190))
            if 'porta' in c or c.get('uso')=='saracinesca':
                k=SERRE.get(c.get('serra'),(176,112,58))if 'porta' in c else(255,150,40);p=q//5
                d.rectangle((r[0]+2*p,r[1],r[2]-2*p,r[3])if c.get('porta')=='x'or('porta' not in c and aperto(x-1,y))else(r[0],r[1]+2*p,r[2],r[3]-2*p),fill=k)
    for o in m['oggetti']:
        n,x,y=o[0],o[1]*q,o[2]*q;e=q*.2
        if n in('chiave_oro','chiave_argento'):d.rectangle((x-q*.45,y-q*.45,x+q*.45,y+q*.45),fill=SERRE['oro'if n[7]=='o'else'argento'],outline=(0,0,0))
        elif n in TESORI:d.polygon([(x,y-e*1.6),(x+e*1.6,y),(x,y+e*1.6),(x-e*1.6,y)],fill=(255,224,70))
        elif n=='vita':d.ellipse((x-e*1.4,y-e*1.4,x+e*1.4,y+e*1.4),fill=(90,170,255))
        elif n in('cura','pasto','medicina'):d.rectangle((x-e,y-e,x+e,y+e),fill=(236,238,240));d.line((x-e,y,x+e,y),fill=(220,40,40));d.line((x,y-e,x,y+e),fill=(220,40,40))
        elif n in('caricatore','munizioni','mitra'):d.rectangle((x-e*.7,y-e,x+e*.7,y+e),fill=(110,220,120))
        elif n in APPESI:d.point((x,y),fill=(255,244,190));d.ellipse((x-e*.6,y-e*.6,x+e*.6,y+e*.6),outline=(255,236,160))
        elif n in FERMI:d.ellipse((x-e*1.3,y-e*1.3,x+e*1.3,y+e*1.3),fill=(38,30,26),outline=(196,180,150))
        else:d.ellipse((x-e*.8,y-e*.8,x+e*.8,y+e*.8),fill=(30,26,26))
    for r,t,*v in m['nemici']:
        x,y,a=v[0]*q,v[1]*q,math.radians(v[3]);k={'guardia':(196,128,60),'ss':(70,110,230),'ufficiale':(240,240,240),'mutante':(120,220,150)}[t]
        if len(v)>4:
            p=[(v[i]*q,v[i+1]*q)for i in range(4,len(v),3)];d.line(p+[p[0]],fill=(230,120,120))
        d.polygon([(x+math.cos(a+s)*q*l,y+math.sin(a+s)*q*l)for s,l in((0,.55),(2.5,.42),(-2.5,.42))],fill=k,outline=(120,0,0)if not r else(255,150,40))
    x,y,a=m['partenza'];x*=q;y*=q;a=math.radians(a);d.ellipse((x-q*.4,y-q*.4,x+q*.4,y+q*.4),fill=(70,220,96));d.line((x,y,x+math.cos(a)*q,y+math.sin(a)*q),fill=(70,220,96),width=2)
    if nomi:
        for n,x,y,a,b in m['sale']:
            if n=='corridoio':continue
            c=((x+a/2)*q,(y+b/2)*q);b0=d.textbbox(c,n,font=f,anchor='mm');d.rectangle((b0[0]-1,b0[1]-1,b0[2]+1,b0[3]+1),fill=(12,12,14));d.text(c,n,font=f,anchor='mm',fill=(240,236,224))
    return im
if __name__=='__main__':disegna(leggi(sys.argv[1]),int(sys.argv[3])if len(sys.argv)>3 else 16).save(sys.argv[2])
