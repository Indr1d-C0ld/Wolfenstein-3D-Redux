"""Spari e meccanica delle armi da registrazioni vere, CC0. Mono, 32 kHz, 16 bit, in data/suoni.
Fonti (da mettere in .re/063/scaricati, non stanno nel repo):
  spari/aperta/Prepared SFX Library/   https://opengameart.org/content/the-free-firearm-sound-library
  clic/equipment_clicks3.wav           https://opengameart.org/content/equipment-clicks-iii
  medievali/aperta1/Crossbow *.wav, medievali/aperta1b/English Longbow Draw.wav
                                       https://opengameart.org/content/medieval-sound-effects-weapon-textures (1 di 2)
Uso: python3 strumenti/spari063.py [misura]

Una ripresa da vicino ha quasi tutta l'energia in dieci millesimi: da sola e' uno schiocco. Qui ogni colpo unisce lo
schiocco vicino e la coda ripresa piu' lontano della stessa arma, poi si comprime. Le riprese diverse di uno sparo si
chiamano nome~1, nome~2...; quelle da lontano nome.lontano."""
from pathlib import Path
import sys,wave
import numpy as np
from scipy.io import wavfile
from scipy.signal import butter,istft,resample_poly,sosfilt,stft
root=Path(__file__).resolve().parents[1];fuori=root/'data/suoni';qui=root/'.re/063/scaricati';F=32000
LIB=qui/'spari/aperta/Prepared SFX Library'
aperti={}
def leggi(p):
    if p not in aperti:
        f,x=wavfile.read(p);x=x.astype(float)/(np.iinfo(x.dtype).max if x.dtype.kind=='i' else 1.)
        x=x[:,None] if x.ndim==1 else x;g=np.gcd(F,f);aperti[p]=resample_poly(x,F//g,f//g,axis=0)
    return aperti[p]
def taglio(cart,file,quando,canale,dur,prima=.002):
    """Un colpo: l'attacco si cerca attorno al tempo dato, cosi' tutte le riprese partono allineate."""
    x=leggi(LIB/cart/file)[:,canale];a=int((quando-.03)*F);b=int((quando+.05)*F);z=np.abs(x[max(0,a):b])
    k=max(0,a)+int(np.argmax(z>.35*z.max()));s=max(0,k-int(prima*F));y=x[s:s+int(dur*F)].copy()
    return np.pad(y,(0,int(dur*F)-len(y)))
def filtro(x,a=None,b=None,o=2):
    if a:x=sosfilt(butter(o,a/(F/2),'high',output='sos'),x)
    if b:x=sosfilt(butter(o,b/(F/2),output='sos'),x)
    return x
def comprimi(x,quota,rapporto,rilascio=.05):
    """Abbassa solo cio' che supera la quota: lo schiocco scende, la coda resta."""
    e=np.abs(x);k=np.exp(-1/(rilascio*F));g=np.empty_like(x);v=0.
    for i,q in enumerate(e):v=q if q>v else v*k;g[i]=(v/quota)**(1/rapporto-1) if v>quota else 1.
    return x*g
def sfuma(x,da,fine=None):
    n=len(x);fine=n if fine is None else int(fine*F);a=int(da*F);w=np.ones(n);w[a:fine]=.5+.5*np.cos(np.pi*np.arange(fine-a)/(fine-a));w[fine:]=0;return x*w
def norma(x):return x/max(1e-9,np.abs(x).max())
def salva(n,x,picco):
    x=norma(x)*picco;k=min(320,len(x)//8);x[-k:]*=np.linspace(1,0,k);x[:16]*=np.linspace(0,1,16)
    with wave.open(str(fuori/f'{n}.wav'),'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(F);w.writeframes((x*32767).astype('<i2').tobytes())
def colpo(vicino,coda,dur,corpo=.8,peso=.5,spinta=1.6,basso=38,calo=.075):
    """vicino e coda: (cartella, file, istante, canale). corpo: quanto vale la coda; peso: quanto pesano i bassi del colpo stesso.
    All'aperto i bassi scappano: qui si riprendono dalla stessa registrazione, sotto i 170 Hz, e si allungano."""
    a=filtro(norma(taglio(*vicino,dur)),basso);b=filtro(norma(taglio(*coda,dur)),basso)
    giu=filtro(norma(comprimi(norma(filtro(a,None,170,3)+.8*filtro(b,None,170,3)),.10,4.,.09)),basso)
    a=norma(comprimi(a,.06,5.,.045));b=norma(comprimi(b,.08,3.5,.080))
    q=np.arange(len(a))/F;x=a+corpo*b*np.minimum(1,.25+q/.012)+peso*giu*np.exp(-q*9)
    x=np.tanh(spinta*norma(x));q0=norma(taglio(*vicino,dur));n=int(.006*F);x[:n]=np.clip(x[:n]+.35*q0[:n],-1.1,1.1)       # lo schiocco resta davanti
    return sfuma(scende(x,.022,calo,.30),dur*.35)
def scende(x,fermo,lento,fondo):
    """Un tetto che cala dopo lo sparo: un'eco non puo' rialzarsi e sembrare un secondo colpo."""
    e=np.abs(x);k=np.exp(-1/(.020*F));v=0.;g=np.empty_like(x);q=np.maximum(0,np.arange(len(x))/F-fermo);t=np.maximum(fondo*np.exp(-q/(lento*2.5)),np.exp(-q/lento))*e.max()
    for i,a in enumerate(e):v=a if a>v else v*k;g[i]=min(1.,t[i]/v) if v>0 else 1.
    return x*np.convolve(g,np.ones(33)/33,'same')
def lontano(coda,dur,taglia=2600):
    x=comprimi(filtro(norma(taglio(*coda,dur)),60,taglia),.10,3.,.09);return sfuma(scende(norma(x),.05,.16,.45),dur*.4)
# arma: (riprese da vicino, riprese di coda). L e R sono due microfoni, quindi due colori dello stesso colpo.
PPQ=('Walther PPQ','X_39P.wav');PPQm=('Walther PPQ','X_31P.wav');M45=('Carl Gustav M45','G_31P.wav');M45m=('Carl Gustav M45','G_20P.wav')
S17=('1917','B_24P.wav');AK=('AK-47','C_28P.wav');AKm=('AK-47','C_31P.wav');MOS=('Mosin Nagant','M_21P.wav');MOSm=('Mosin Nagant','M_26P.wav')
CD=('CD','H_21P.wav');M12=('Model 12','K_22P.wav');M12m=('Model 12','K_17P.wav');PPS=('PPSh','P_30P.wav');A1=('1911','A_42P.wav');A1m=('1911','A_34P.wav')
def riprese(nome,elenco,picco=.92):
    for i,x in enumerate(elenco):salva(nome+(f'~{i}' if i else ''),x,picco)
def spari():
    riprese('sparo_pistola',[colpo((*PPQ,t,c),(*PPQm,m,d),.85,.75,.55) for t,c,m,d in ((1.41,0,1.08,0),(6.44,1,5.24,0),(10.66,0,1.08,0),(1.41,1,5.24,0))])
    riprese('sparo',[colpo((*M45,t,c),(*M45m,m,d),.70,.75,.60,1.9) for t,c,m,d in ((.31,0,.35,0),(3.50,1,2.26,0),(6.73,0,5.27,0),(.31,1,2.26,0),(3.50,0,.35,0))],.88)
    riprese('sparo_fucile',[colpo((*S17,t,c),(*MOSm,m,d),1.6,.95,.90,2.4,calo=.13) for t,c,m,d in ((1.31,0,1.14,0),(6.73,1,6.10,0),(1.31,1,10.74,0),(6.73,0,1.14,0))],.95)
    riprese('sparo_rotante',[colpo((*AK,t,c),(*AKm,m,d),.60,.70,.65,2.0) for t,c,m,d in ((.61,0,4.40,1),(3.26,1,4.40,1),(6.02,0,.34,1),(9.16,1,.34,1),(.61,1,.34,1))],.86)
    # due canne quasi insieme: due fucili diversi, a tredici millesimi
    def doppia(a,b,m):
        x=colpo((*CD,*a),(*M12m,*m),1.7,1.,1.1,2.8,calo=.15);y=colpo((*M12,*b),(*M12m,*m),1.7,.7,.7,2.2,calo=.15);k=int(.013*F);x[k:]+=.8*y[:-k];return scende(np.tanh(2.4*norma(x)),.045,.17,.30)
    riprese('sparo_doppietta',[doppia((.46,0),(.84,1),(.91,0)),doppia((3.08,1),(7.45,0),(7.06,0)),doppia((.46,1),(7.45,1),(7.06,0))],.97)
    # silenziato: un colpo vero a cui si toglie lo schiocco, e il carrello che si sente
    def muto(t,c,k):
        q=np.arange(int(.36*F))/F;x=filtro(comprimi(norma(filtro(taglio(*PPQ,t,c,.36),70,2400,3)),.05,6.,.04),70,2400)
        x=np.tanh(2.2*norma(norma(x)*np.exp(-q*16)));s=scatto(k,.9)*.30;d=int(.018*F);n=min(len(s),len(x)-d);x[d:d+n]+=s[:n];return x
    riprese('smorzato',[muto(1.41,0,5.10),muto(6.44,1,7.99),muto(10.66,1,8.63)],.62)
    # la vampata del razzo resta sintetica (python3 strumenti/suoni042.py arsenale la scrive), ma la partenza e' un calibro 12 scurito
    f,v=wavfile.read(qui/'razzo-prima.wav');v=norma(v.astype(float));b=filtro(colpo((*CD,.46,0),(*M12m,.91,0),len(v)/F,.8,.8),None,1100)
    salva('sparo_razzo',np.tanh(1.2*(v*.55+norma(b))),.82)
    # chi ti spara: ognuno con la sua arma, vicino e lontano
    for nome,va,ma,ts,ms,dur in (('nemico_pistola',A1,A1m,((.94,0),(5.0,1),(.94,1)),((1.54,0),(6.66,0),(1.54,0)),.95),('nemico_mitra',PPS,M45m,((.97,0),(4.39,1),(8.24,0),(11.42,1)),((.35,0),(2.26,0),(5.27,0),(.35,0)),.70),
                                 ('nemico_fucile',MOS,MOSm,((1.03,0),(5.02,1),(9.15,0)),((1.14,0),(6.10,0),(10.74,0)),1.3)):
        riprese(nome,[colpo((*va,*t),(*ma,*m),dur,1.0,.5,1.7) for t,m in zip(ts,ms)],.90)
        riprese(nome+'.lontano',[lontano((*ma,*m),dur+.35) for m in dict.fromkeys(ms)],.80)
    x=colpo((*MOS,1.03,0),(*MOSm,1.14,0),1.3,1.,.2,1.5);salva('sparo_nemico',x,.90)
    for n,ma,ms in (('sparo_rotante',AKm,((.34,1),(4.40,1))),('sparo_pistola',PPQm,((1.08,0),(5.24,0))),('sparo_fucile',MOSm,((1.14,0),(6.10,0)))):riprese(n+'.lontano',[lontano((*ma,*m),1.2) for m in ms],.80)
# ---- la meccanica: scatti veri, di cui uno su un fucile a otturatore; piu' lenti suonano piu' pesanti
def scatto(da,tono=1.,dur=None,sotto=60):
    f=44100;x=wavfile.read(qui/'clic/equipment_clicks3.wav')[1].astype(float)/32768;a=int((da-.004)*f);fine=GRUPPI[da] if dur is None else da+dur
    y=x[a:int(fine*f)];n=int(len(y)*F/f/tono);y=np.interp(np.linspace(0,len(y)-1,n),np.arange(len(y)),filtro_44(y,min(15000,15000*tono+2000)));y=filtro(y,sotto)
    k=min(200,n//6);y[-k:]*=np.linspace(1,0,k);return norma(y)
def filtro_44(x,b):return sosfilt(butter(4,min(b,21000)/22050,output='sos'),x)
GRUPPI={.19:.45,.86:1.08,1.46:1.71,2.16:2.37,3.26:3.46,3.61:3.90,5.10:5.18,6.40:6.59,7.99:8.07,8.63:8.77,9.63:9.76,11.39:11.64,12.17:12.29,14.67:14.95,18.07:18.24,18.85:19.23,20.89:21.09,21.32:21.56,22.03:22.25}
def insieme(*p):
    n=max(int(q*F)+len(x) for x,q,_ in p);b=np.zeros(n)
    for x,q,v in p:k=int(q*F);b[k:k+len(x)]+=x*v
    return b
LUNGHI=('mec_corda','mec_dardo','mec_tira','mec_spingi','mec_indietro','mec_valvola','mec_apri','mec_lastrina')      # scorrono: gli altri sono un colpo secco
def pieno(n,x):
    x=np.tanh(1.3*norma(comprimi(norma(x),.35,2.,.02)))
    if n in LUNGHI:return x
    k=max(0,int(np.argmax(np.abs(x)>.5*np.abs(x).max()))-160);return np.concatenate([x[:k],scende(x[k:],.012,.030,.22)])
def balestra(file,da,dur,tono=1.,sopra=70,sotto=None):
    """Una voce della raccolta medievale, a 192 kHz: tono minore di 1 la rende piu' lunga e piu' grave."""
    p=qui/'medievali'/file;f,x=wavfile.read(p) if p not in aperti else aperti[p];aperti[p]=(f,x);y=x[int((da-.004)*f):int((da+dur)*f)].astype(float)
    y=resample_poly(y/max(1,np.abs(y).max()),F,int(f*tono));y=filtro(y,sopra,sotto);k=min(400,len(y)//5);y[-k:]*=np.linspace(1,0,k);return norma(y)
def zitta(file,da,dur,tono,quiete,sopra,sotto,forte=2.2):
    """Come balestra(), senza il fruscio del microfono: il suo profilo viene da un silenzio della stessa registrazione."""
    f,y=wavfile.read(qui/'medievali'/file);y=y.astype(float)/np.iinfo(y.dtype).max
    taglia=lambda a,d:filtro(resample_poly(y[int(a*f):int((a+d)*f)],F,int(f*tono)),sopra,sotto)
    x=taglia(da,dur);X=stft(x,F,nperseg=512)[2];R=np.sqrt((np.abs(stft(taglia(*quiete),F,nperseg=512)[2])**2).mean(1))[:,None]
    X=X*np.maximum(.04,1-forte*R/np.maximum(np.abs(X),1e-12));x=istft(X,F,nperseg=512)[1];return sfuma(norma(x),len(x)/F*.55)
def tiri():
    """Il tiro: la corda che scatta e' vera; sotto, la stessa ripresa rallentata, cioe' il legno e l'arco che si fermano."""
    v=[]
    for q in (.335,.845,1.425,1.935,2.50,2.98):
        a=balestra('aperta1/Crossbow Shoot.wav',q,.42);b=balestra('aperta1/Crossbow Shoot.wav',q,.42,.42,45,900);n=int(.55*F);x=np.zeros(n);x[:min(n,len(a))]+=comprimi(a,.25,2.2,.03)[:n];x[:min(n,len(b))]+=.75*b[:n]
        v.append(sfuma(scende(np.tanh(1.5*norma(x)),.030,.075,.25),.2))
    riprese('corda',v,.62)
MECCANICA={
 'mec_corda':lambda:(zitta('aperta1b/English Longbow Draw.wav',14.15,.50,.9,(.2,1.2),120,7000),.34),                # la corda che si tende
 'mec_noce':lambda:(insieme((balestra('aperta1/Crossbow Set Nut Against Sear.wav',.935,.16,.62),0,1.),(balestra('aperta1/Crossbow Lever Trigger.wav',2.355,.12,.7),.012,.7)),.56),
 'mec_dardo':lambda:(zitta('aperta1/Crossbow Place Bolt.wav',1.235,.42,.85,(.7,.45),70,9000),.42),
 'mec_sgancio':lambda:(insieme((scatto(3.26,.80),0,1.),(scatto(5.10,.7),.03,.5)),.50),             # via il caricatore
 'mec_innesto':lambda:(insieme((scatto(18.07,.52),0,1.),(scatto(20.89,.60),.012,.7),(scatto(9.63,.8),.05,.35)),.62), # dentro, con il colpo di mano
 'mec_indietro':lambda:(insieme((scatto(3.61,.72),0,1.)),.55),'mec_avanti':lambda:(insieme((scatto(18.07,.70),0,1.),(scatto(11.39,.72),.02,.6)),.62),
 'mec_alza':lambda:(scatto(.19,.85,.12),.42),'mec_tira':lambda:(scatto(3.61,.78),.52),'mec_spingi':lambda:(scatto(14.67,.74),.54),'mec_abbassa':lambda:(insieme((scatto(18.07,.80),0,1.),(scatto(7.99,.8),.01,.4)),.48),
 'mec_cartuccia':lambda:(insieme((scatto(8.63,.62),0,1.),(scatto(12.17,.7),.02,.6)),.46),'mec_lastrina':lambda:(insieme((scatto(12.17,.85),0,.8),(scatto(2.16,.9),.02,1.)),.46),
 'mec_apri':lambda:(insieme((scatto(.86,.60),0,1.),(scatto(20.89,.55),.04,.8)),.58),'mec_chiudi':lambda:(insieme((scatto(18.07,.48),0,1.),(scatto(.86,.62),.006,.8)),.66),
 'mec_valvola':lambda:(insieme((scatto(18.85,.62),0,1.)),.46),
 'vuoto':lambda:(insieme((scatto(7.99,.78),0,1.),(scatto(5.10,1.),.004,.4)),.42)}
def meccanica():
    for n,f in MECCANICA.items():x,p=f();salva(n,pieno(n,x),p)
    m={n:pieno(n,f()[0])*f()[1] for n,f in MECCANICA.items()}
    # per le mod: gli stessi gesti in un file solo, come suonavano prima
    salva('ricarica',np.pad(insieme((m['mec_sgancio'],.12,1.),(m['mec_innesto'],.66,1.),(m['mec_indietro'],.92,1.),(m['mec_avanti'],1.10,1.)),(0,1600)),.6)
    salva('otturatore',insieme((m['mec_alza'],.16,1.),(m['mec_tira'],.27,1.),(m['mec_spingi'],.43,1.),(m['mec_abbassa'],.58,1.)),.5)
def misura():
    for p in sorted(list(fuori.glob('*sparo*'))+list(fuori.glob('nemico_*'))+list(fuori.glob('mec_*'))+[fuori/n for n in ('smorzato.wav','vuoto.wav')]+list(fuori.glob('corda*'))):
        if p.suffix!='.wav':continue
        x=wavfile.read(p)[1]/32768.;n=int(.15*F);e=np.cumsum(x**2);q=np.abs(np.fft.rfft(x))**2;f=np.fft.rfftfreq(len(x),1/F)
        print(f'{p.stem:26s} {len(x)/F:4.2f}s picco {np.abs(x).max():.2f} forza {np.sqrt((x[:n]**2).mean()):.3f} t90 {1000*np.searchsorted(e,.9*e[-1])/F:4.0f}ms <200Hz {100*q[f<200].sum()/q.sum():3.0f}% 2-8k {100*q[(f>2000)&(f<8000)].sum()/q.sum():3.0f}% attacco {1000*np.argmax(np.abs(x)>.3*np.abs(x).max())/F:.1f}ms')
CREDITI="""Spari registrati dal vero, da "The Free Firearm Sound Library" (Prepared SFX Library),
licenza CC0 (pubblico dominio): https://opengameart.org/content/the-free-firearm-sound-library
Registrazioni di Ben Jaszczak, Brian Nelson, Kevin Heras e Matthew Nanney.

Meccanica delle armi da "equipment clicks III", licenza CC0:
https://opengameart.org/content/equipment-clicks-iii

Balestra da "Medieval sound effects - Weapon Textures", Still North Media, licenza CC0:
https://opengameart.org/content/medieval-sound-effects-weapon-textures

Montati e compressi con strumenti/spari063.py (mono, 32 kHz). Nella raccolta non ci sono P38, MP40 ne' K98:
  sparo_pistola      Walther PPQ 9 mm              smorzato       lo stesso colpo, filtrato
  sparo              Carl Gustav M45 9 mm          sparo_fucile   M1917 .30-06, otturatore
  sparo_rotante      AK-47 7.62x39                 sparo_doppietta Charles Daly e Winchester Model 12, calibro 12
  nemico_pistola     Colt 1911 .45                 nemico_mitra   PPSh 7.62x25
  nemico_fucile, sparo_nemico   Mosin-Nagant 7.62x54R (anche la coda di sparo_fucile)
  sparo_razzo        calibro 12 scurito, con la vampata sintetizzata da strumenti/suoni042.py
  corda, mec_corda, mec_noce, mec_dardo   balestra vera; la corda che si tende e' di un arco lungo
Il dardo che si pianta (pianta) e il lanciafiamme (getto) sono sintetizzati.
"""
if __name__=='__main__':
    if sys.argv[1:2]!=['misura']:
        spari();tiri();meccanica();(fuori/'CREDITI-SPARI.txt').write_text(CREDITI,encoding='utf-8')
    misura()
