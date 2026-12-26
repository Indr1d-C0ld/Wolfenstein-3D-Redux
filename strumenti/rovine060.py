"""Le rovine: com'e' fatto dentro un muro, l'orlo dei varchi, i calcinacci, gli arredi rovesciati e la nafta (data/serie/rovine.pak, distribuibile).

  rovine060.py                         rende cio' che manca e scrive il pacchetto
  rovine060.py superfici uscita.png    foglio di superfici e orli
  rovine060.py foglio uscita.png       foglio degli arredi, da quattro lati"""
from pathlib import Path
import math,os,subprocess,sys,tempfile
import numpy as np
from PIL import Image
import serie042 as s
from serie042 import X,Y,campo,nuvola
import scalo057 as sc
import effetti050 as ef
o=sc.o
qui=Path(__file__).resolve().parent
LUCE=np.array((-.55,-.83))                                  # da sinistra e dall'alto, come nelle altre superfici

def sassi(seme,passo,scarto,tinte,fondo,stacco=1.6,vuoti=0.):
    """Pezzi irregolari incastrati: ognuno ha la sua faccia inclinata, uno spigolo in luce e l'ombra sotto."""
    r=np.random.default_rng(seme);n=128//passo;p=np.array([(i*passo+passo*.5*(j%2)+r.uniform(-scarto,scarto),j*passo+r.uniform(-scarto,scarto)) for j in range(n) for i in range(n)])
    dx=(X[...,None]-p[:,0]+64)%128-64;dy=(Y[...,None]-p[:,1]+64)%128-64;d=np.abs(dx)**1.25+np.abs(dy)**1.25;k=d.argmin(2);q=np.sort(d,2);b=(q[...,1]-q[...,0])/passo**.25
    sx=np.take_along_axis(dx,k[...,None],2)[...,0];sy=np.take_along_axis(dy,k[...,None],2)[...,0]
    a=r.uniform(0,math.tau,len(p));f=(np.cos(a)*.6+LUCE[0]*.8)[k]*sx+(np.sin(a)*.6+LUCE[1]*.8)[k]*sy
    v=1+r.uniform(-.20,.20,len(p))[k]+np.round(f/passo*3)/3*.55;t=np.array(tinte,float)[r.integers(0,len(tinte),len(p))][k];im=t*v[...,None]
    im[(b<stacco*2.2)&(sx+sy<0)]*=1.18;im[(b<stacco*2.2)&(sx+sy>0)]*=.62
    m=(b<stacco)|(r.random(len(p))<vuoti)[k];im[m]=np.array(fondo)*(1+.18*campo(seme+1,8)[m])[:,None];return im
def scheggiato(seme):return campo(seme,8)*.5+campo(seme+1,4)*.35
def breccia(seme=901):
    """Mattone spezzato: i corsi continuano, ma ogni testa e' rotta a una profondita' diversa e la malta si sbriciola."""
    r=np.random.default_rng(seme);x=(X+16*((Y//16)%2))%128;i,j,u,w=x//32,Y//16,x%32,Y%16;g=scheggiato(seme+1)
    prof=r.choice((0,1,2,3),(8,4),p=(.30,.34,.24,.12))[j,i];t=np.array(((168,92,64),(140,72,50),(104,54,40),(34,22,20)),float)[prof];im=t*(1+r.normal(0,.07,(8,4)))[j,i][...,None]
    taglio=(r.uniform(-.7,.7,(8,4)))[j,i]*(u-16)+(w-8)+g*3;verso=r.choice((-1,1),(8,4))[j,i];m=(taglio*verso>r.uniform(1,5,(8,4))[j,i])&(prof<3);im[m]*=.62;orlo=(abs(taglio*verso-3)<1)&(prof<3);im[orlo]*=1.25
    im[(w==1)&(prof<3)]*=1.22;im[(w>=14)]*=.60;im[(u>=30)]*=.66
    malta=((u+np.round(g*1.5)<2)|(w+np.round(g)<1.6));im[malta]=np.array((150,138,120))*(1+.16*campo(seme+5,4)[malta])[:,None];im[malta&(g<-.35)]=(62,50,44)
    return s.sporca(im,seme+7,.08,0,basso=.12)
def breccia_pietra(seme=911):
    im=sassi(seme,21,5.,((142,136,126),(120,116,110),(160,150,134),(98,94,92)),(58,52,48),1.8,.04);return s.sporca(im,seme+7,.08,0,basso=.12)
def breccia_legno(seme=921):
    """Assi spaccate di traverso: fibre chiare tirate fuori, fessure nere fra un'asse e l'altra."""
    r=np.random.default_rng(seme);j,w=Y//21,Y%21;v=r.normal(0,1,(128,))[Y]*.05+.10*np.round(np.sin(Y*1.9+1.4*campo(seme+1,32)))+.05*campo(seme+2,8);im=np.array((140,92,52))*(1+r.uniform(-.16,.14,7)[j]+v)[...,None]
    for k in range(34):                                     # le schegge: fusi chiari con l'ombra sotto
        x0,y0,l=int(r.integers(0,128)),int(r.integers(1,126)),int(r.integers(12,40))
        for q in range(l):
            h=1+int(2.4*math.sin(math.pi*q/l));x=(x0+q)%128;y=(y0+q//11)%128;im[np.arange(y,y+h)%128,x]=np.array((212,164,104))*(.86+.26*(q<l*.3));im[(y+h)%128,x]*=.45
    im[w==0]*=1.25;im[(w>=19)|(j>=6)&(w>1)]=(26,16,12);return s.sporca(im,seme+7,.08,0,basso=.12)
def calcinacci(seme=931):
    """Polvere e cocci: pezzi grandi radi, pezzetti fitti, polvere chiara dove si e' posata."""
    a=sassi(seme,8,2.6,((132,122,108),(112,102,92),(142,80,58),(152,144,130),(120,66,50)),(66,58,52),1.1,.22)
    r=np.random.default_rng(seme+3)
    for _ in range(15):
        cx,cy,rr,g=r.uniform(0,128),r.uniform(0,128),r.uniform(5,11),r.uniform(0,math.tau);dx=(X-cx+64)%128-64;dy=(Y-cy+64)%128-64;u=dx*math.cos(g)+dy*math.sin(g);v=-dx*math.sin(g)+dy*math.cos(g);d=np.maximum(abs(u)/1.35,abs(v)*1.15)+.25*abs(u+v)+campo(seme+9,8)*.5
        t=np.array(((158,88,62),(150,142,128),(128,120,110))[int(r.integers(0,3))],float);a[(np.hypot(dx-2,dy-3)<rr*1.05)]*=.52;m=d<rr;a[m]=t;a[m&(d>rr-1.7)&(dx+dy<0)]*=1.35;a[m&(d>rr-1.7)&(dx+dy>0)]*=.55;a[m&(u>rr*.35)&(d<=rr-1.7)]*=.80
    p=nuvola(seme+5)>.75;a[p]=a[p]*.45+np.array((148,138,122))*.55;return a
ORLO=(128,120)
def orlo(quale,seme):
    """Cio' che resta attorno a un varco, visto di fronte: il vuoto al centro, i pezzi rimasti attaccati ai lati e in alto, qualcuno a terra."""
    r=np.random.default_rng(seme);W,H=ORLO;x,y=X[:H],Y[:H];tex={'mattone':sc.fuliggine(seme+3,3)*1.12,'pietra':sassi(seme+3,24,4.,((150,144,134),(128,124,118),(110,106,102)),(56,52,50),1.6),'legno':breccia_legno(seme+3)}[quale][:H]
    if quale=='mattone':                                    # a corsi: ogni fila si ferma a un mattone diverso
        sx=(r.integers(1,4,9)*8+r.integers(-2,3,9))[y//16]+4*((y//16)%2);dx=(r.integers(1,4,9)*8+r.integers(-2,3,9))[y//16]+4*((y//16+1)%2);su=np.where(((x+16)//32)%2==0,r.choice((10,15,16),5)[(x+16)//32],r.choice((6,8,15),5)[(x+16)//32]);g=np.round(campo(seme+5,4)[:H]*.9)
    elif quale=='pietra':
        a=campo(seme+5,16);sx=17+7*a[:H,:1]+3*campo(seme+6,8)[:H,:1];dx=17+7*a[:H,64:65]+3*campo(seme+6,8)[:H,64:65];su=12+5*a[:1,:]+3*campo(seme+7,8)[:1,:];g=np.round(campo(seme+8,8)[:H]*1.4)
    else:                                                   # assi: denti lunghi e stretti
        sx=r.integers(6,30,H//5+1)[y//5]*(1-.35*((y%5)/5));dx=r.integers(6,30,H//5+1)[y//5]*(1-.35*((y%5)/5));su=r.integers(4,17,33)[x//4];g=0
    pieno=(x<sx+g)|(127-x<dx+g)|(y<su+g);angolo=(np.minimum(x,127-x)<30)&(y<30)&(np.minimum(x,127-x)+y<30+3*campo(seme+9,8)[:H]);pieno|=angolo
    base=np.zeros((H,W),bool)
    for k in range(15):                                     # pezzi ai piedi, piu' alti verso le spallette
        cx=int(r.choice((r.integers(0,34),r.integers(94,128))));rr=int(r.integers(4,10));q=abs(x-cx)*.8+abs(y-H+rr*.4)*1.25+campo(seme+20+k,8)[:H];base|=q<rr
    pieno|=base;im=np.zeros((H,W,4));im[...,:3]=tex;im[...,3]=255*pieno
    v=~pieno
    def presso(dy,dx_):return pieno&np.roll(np.roll(v,dy,0),dx_,1)
    interno=pieno.copy();interno[0]=interno[:,0]=interno[:,-1]=False
    for n,(kl,ks) in enumerate(((1.45,.42),(1.22,.62),(1.0,.80))):
        m=n+1;l=(presso(m,0)|presso(0,m))&interno;b=(presso(-m,0)|presso(0,-m))&interno;im[l&~b,:3]*=kl;im[b&~l,:3]*=ks
    return im
SUP={'breccia':breccia,'breccia_pietra':breccia_pietra,'breccia_legno':breccia_legno,'calcinacci':calcinacci};SEMI={'breccia':901,'breccia_pietra':911,'breccia_legno':921,'calcinacci':931}
def superfici():
    v={n:f() for n,f in SUP.items()}
    for k in (1,2):v.update({f'{n}.v{k}':f(SEMI[n]+100*k) for n,f in SUP.items()})
    return v
def orli():return {f'orlo.{q}':orlo(q,951+10*i) for i,q in enumerate(('mattone','pietra','legno'))}
NAFTA=ef.rampa((8,6,8),(20,16,20),(38,32,36),(66,56,58),(112,96,92),(186,170,156))
NOMI={540:'ribaltato',541:'panca_giu',542:'anta'};RAW=qui.parent/'engine/build/rovine060.raw'
def rendi(uscita,vista=None):
    amb=dict(os.environ)
    if vista is not None:amb['UNA_VISTA']=str(vista)
    with tempfile.TemporaryDirectory() as d:
        e=Path(d)/'b';subprocess.run(['g++','-std=c++20','-O3','-march=native','-ffast-math','-w','-o',e,qui/'rovine060.cpp','-pthread'],check=True);subprocess.run([e,uscita,str(max(2,(os.cpu_count() or 4)//3))],check=True,env=amb)
def arredi(p):
    if not RAW.exists() or RAW.stat().st_mtime<max((qui/n).stat().st_mtime for n in ('rovine060.hpp','rovine060.cpp')):rendi(RAW)
    for k,v,x,y,q in o.leggi(RAW):
        q=sc.colora(k,q);ys,xs=np.where(q[...,3]>0);a,b=xs.min(),ys.min();p.metti(f'oggetto.{NOMI[k]}.{v}',q[b:ys.max()+1,a:xs.max()+1],x-a,y-b)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[:1]==['superfici']:
        v=superfici();f=Image.new('RGB',(5*262,4*262),(20,60,66))
        for i,n in enumerate(SUP):
            for q in (0,1):
                for z in (0,1):f.paste(Image.fromarray(np.clip(v[n],0,255).astype('uint8')),(i*262+q*128,z*128))
        for i,(n,im) in enumerate(orli().items()):m=Image.fromarray(np.clip(im,0,255).astype('uint8')).resize((384,360),0);f.paste(m,(i*400,270),m)
        f.save(a[1])
    elif a[:1]==['foglio']:
        f=Image.new('RGB',(4*290,3*290),(70,80,95))
        with tempfile.TemporaryDirectory() as d:
            for c,v in enumerate((0,2,5,8)):
                rendi(Path(d)/'o.raw',v)
                for i,(k,_,x,y,q) in enumerate(o.leggi(Path(d)/'o.raw')):im=Image.fromarray(sc.colora(k,q)).crop((x-144,y-200,x+144,y+80));f.paste(im,(c*290,i*290),im)
        f.save(a[1])
    else:
        p=s.Pacco()
        for n,im in superfici().items():p.metti(n,im)
        for n,im in orli().items():p.metti(n,im)
        for k,im in enumerate(ef.liquido(47,NAFTA)):p.metti(f'urto.nafta.{k}',im,32,32)
        arredi(p);p.scrivi(s.root/'data/serie/rovine.pak')
