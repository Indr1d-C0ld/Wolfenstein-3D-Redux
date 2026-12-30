"""Suoni della stanza campione: spari CC0 gia' scelti per Ironward, il resto sintetizzato qui. Mono, 32 kHz, 16 bit.
Uso: python3 strumenti/suoni042.py [nuovi | incarichi | obiettivi | riposo | arsenale | cisterne | scalo | rovine]"""
from pathlib import Path
import shutil,wave
import numpy as np
from scipy.signal import butter,sosfilt
root=Path(__file__).resolve().parents[1];fuori=root/'data/suoni';iron=root/'.re/042/ironward/client/audio/weapons';F=32000
def r(s):return np.random.default_rng(s)
def t(d):return np.arange(int(F*d))/F
def bianco(d,s):return r(s).standard_normal(int(F*d))
def filtro(x,a,b=None,o=2):
    if b is None:return sosfilt(butter(o,a/(F/2),output='sos'),x)
    if a is None:return sosfilt(butter(o,b/(F/2),'high',output='sos'),x)
    return sosfilt(butter(o,[a/(F/2),b/(F/2)],'band',output='sos'),x)
def cade(d,k,att=.001):q=t(d);return np.minimum(1,q/att)*np.exp(-q*k)
def tono(f,d,k,fase=0):return np.sin(2*np.pi*f*t(d)+fase)*cade(d,k)
def metti(base,x,quando,v=1.):
    i=int(quando*F);n=min(len(x),len(base)-i);base[i:i+n]+=x[:n]*v;return base
# questi li monta spari063.py da registrazioni vere: qui non si riscrivono. La vampata del razzo gli serve da ingrediente
VERI={'sparo','sparo_nemico','sparo_pistola','sparo_fucile','sparo_rotante','sparo_doppietta','smorzato','corda','ricarica','otturatore','vuoto'}
def salva(n,x,picco=.8):
    if n in VERI:return
    fuori=root/'.re/063/scaricati' if n=='sparo_razzo' else globals()['fuori']
    if n=='sparo_razzo':fuori.mkdir(parents=True,exist_ok=True);n='razzo-prima'
    x=x/max(1e-9,np.abs(x).max())*picco;k=min(200,len(x)//8);x[-k:]*=np.linspace(1,0,k)
    with wave.open(str(fuori/f'{n}.wav'),'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(F);w.writeframes((x*32767).astype('<i2').tobytes())
def anello(n,x,picco=.7,giunta=.5):
    """Taglia un suono continuo in modo che la fine si raccordi all'inizio."""
    k=int(giunta*F);u=np.linspace(0,1,k);y=x[k:].copy();y[-k:]=y[-k:]*np.sqrt(1-u)+x[:k]*np.sqrt(u);y=y/np.abs(y).max()*picco
    with wave.open(str(fuori/f'{n}.wav'),'wb') as w:w.setnchannels(1);w.setsampwidth(2);w.setframerate(F);w.writeframes((y*32767).astype('<i2').tobytes())
def metallo(fs,d,k,s):
    g=r(s);return sum(tono(f*g.uniform(.99,1.01),d,k*g.uniform(.7,1.5),g.uniform(0,6))*g.uniform(.4,1) for f in fs)
def scatto(f,s,d=.05):return filtro(bianco(d,s),f*.6,f*1.5)*cade(d,110)+.6*metallo([f,f*1.71,f*2.63],d,90,s)
def passo(s,ferro):
    d=.24;x=filtro(bianco(d,s),420)*cade(d,34)*1.3+filtro(bianco(d,s+1),900,2600)*cade(d,60)*.35
    x=metti(x,filtro(bianco(.1,s+2),500,1800)*cade(.1,55)*.4,.05)
    if ferro:x=x*.8+metallo([310,523,871,1190,1733],d,24,s)*.20
    return x
def main():
    fuori.mkdir(parents=True,exist_ok=True)
    salva('vuoto',scatto(2300,1,.07),.4)
    x=np.zeros(int(F*1.2))                                 # i tempi seguono il gesto disegnato: sgancio, innesto, colpo di mano, carrello
    metti(x,scatto(1500,2),.10,.7);metti(x,filtro(bianco(.18,3),700,2400)*cade(.18,16,.05),.14,.25);metti(x,filtro(bianco(.2,4),500,1900)*cade(.2,14,.08),.62,.25)
    metti(x,scatto(900,5,.09),.86,1.);metti(x,filtro(bianco(.08,6),260)*cade(.08,45),.87,1.3);metti(x,scatto(1900,7),1.00,.6);metti(x,scatto(1300,8),1.09,.9);salva('ricarica',x,.6)
    for i in range(3):salva(f'passo{i}',passo(20+i*7,False),.5);salva(f'passo_metallo{i}',passo(60+i*7,True),.55);salva(f'passo_nemico{i}',filtro(passo(90+i*7,False),1500),.55)
    salva('atterra',filtro(bianco(.3,110),260)*cade(.3,18)*1.5+filtro(bianco(.3,111),700,2200)*cade(.3,30)*.3,.6)
    for i in range(3):
        d=.22;salva(f'colpo_muro{i}',filtro(bianco(d,120+i),900,5200)*cade(d,42)+filtro(bianco(d,130+i),300)*cade(d,60)+.25*filtro(bianco(d,140+i)*(r(i).random(int(F*d))>.985),2500,7000)*cade(d,12),.55)
        g=r(150+i);f=g.uniform(1700,2900);d=.5;q=t(d);rim=np.sin(2*np.pi*(f*q-f*.45*q*q))*cade(d,9)*.35
        salva(f'colpo_metallo{i}',metallo([740*g.uniform(.9,1.1),1630,2470,3890],d,26,160+i)+filtro(bianco(d,170+i),2200,6500)*cade(d,80)+(rim if i else 0),.55)
    salva('colpo_carne',filtro(bianco(.16,180),500)*cade(.16,38)*1.4+filtro(bianco(.16,181),900,2600)*cade(.16,70)*.5,.6)
    d=.95;q=t(d);v=np.sin(2*np.pi*34*q);f=2850+120*v;x=np.sin(2*np.pi*np.cumsum(f)/F)*(.62+.38*v)+.25*filtro(bianco(d,190),2300,3600)
    e=np.minimum(1,q/.02)*((q<.28)|((q>.36)&(q<.92)));salva('fischietto',filtro(x*np.convolve(e,np.ones(300)/300,'same'),1200,6000),.5)
    def voce(s,d,f0,f1,form,raschio):
        q=t(d);f=f0+(f1-f0)*(q/d)**.7+6*np.sin(2*np.pi*21*q);ph=np.cumsum(f)/F;src=2*(ph%1)-1+raschio*bianco(d,s)
        return sum(filtro(src,c*.86,c*1.16)*g for c,g in form)*np.minimum(1,q/.012)*np.clip((d-q)/(d*.45),0,1)
    salva('dolore_nemico',voce(200,.32,176,118,((640,1.),(1150,.8),(2500,.25)),.5),.6);salva('dolore',voce(201,.30,150,104,((560,1.),(980,.7),(2350,.2)),.55),.55)
    salva('morte_nemico',voce(202,.75,190,78,((690,1.),(1120,.8),(2450,.22)),.6),.62);salva('morte',voce(203,1.1,150,58,((600,1.),(1000,.7),(2300,.2)),.6),.62)
    x=np.zeros(int(F*.3));metti(x,scatto(1700,210),0,.7);metti(x,tono(880,.18,18),.03,.25);metti(x,tono(1320,.2,16),.09,.25);salva('raccogli',x,.45)
    x=np.zeros(int(F*.6));metti(x,scatto(620,220,.14),.0,.9);metti(x,filtro(bianco(.25,221),300,1300)*cade(.25,12,.06),.04,.4);metti(x,metallo([190,410,760,1240],.4,14,222),.2,.9);salva('leva',x,.75)
    x=np.zeros(int(F*.7));metti(x,scatto(980,230,.09),0,1.);q=t(.5);metti(x,np.sign(np.sin(2*np.pi*50*q))*filtro(bianco(.5,231),1200,5000)*np.exp(-q*9),.04,.35);metti(x,np.sin(2*np.pi*(150*q-120*q*q))*np.exp(-q*6),.05,.5);salva('quadro',x,.6)
    d=3.;q=t(d);x=filtro(bianco(d,240),180)*1.6+.35*sum(np.sin(2*np.pi*f*q+3*np.sin(2*np.pi*4*q)) for f in (58,87,117));
    for i in range(26):metti(x,metallo([330,690,1180],.12,40,250+i),.1+i*.107,.5)
    x*=np.minimum(1,q/.15);x=metti(x,metallo([95,170,310,520],.6,9,280)+filtro(bianco(.6,281),200)*cade(.6,12)*2,2.38,1.6);salva('saracinesca',x,.75)
    d=1.9;x=filtro(bianco(d,290),1400)*cade(d,5.5)*1.2+filtro(bianco(d,291),130)*cade(d,3.)*3.2+filtro(bianco(d,292),2500,8000)*cade(d,14)*.5+np.sin(2*np.pi*(74*t(d)-16*t(d)**2))*cade(d,4)*1.3
    x+=filtro(bianco(d,293)*(r(294).random(int(F*d))>.996),900,4200)*cade(d,2.2)*3;salva('scoppio',np.tanh(x*1.5),.9)
    for i in range(2):salva(f'bossolo{i}',metti(metallo([3100+i*240,4870,6630],.35,26,300+i),metallo([3350,5210],.15,45,310+i),.11,.5),.3)
    salva('scatto',scatto(1100,320),.3);x=np.zeros(int(F*1.6))
    for i,f in enumerate((294,370,440,587)):metti(x,sum(tono(f*k,1.1,4)*g for k,g in ((1,1),(2,.4),(3,.2))),i*.13,.5)
    salva('vittoria',x,.5)
    # porte: il battente che scorre nella guida, la chiusura, la serratura che non cede; chiave, tesoro, parete segreta
    d=.72;x=filtro(bianco(d,360),240,900)*np.minimum(1,t(d)/.08)*np.clip((d-t(d))/.12,0,1)*.7+filtro(bianco(d,361),140)*.8*np.clip((d-t(d))/.2,0,1);metti(x,scatto(760,362,.09),0,.9);metti(x,metallo([140,236,390,620],.16,22,363),.55,1.1);salva('porta',x,.55)
    d=.80;x=filtro(bianco(d,364),220,820)*np.minimum(1,t(d)/.1)*np.clip((d-t(d))/.2,0,1)*.6;metti(x,metallo([96,180,330,560],.18,20,365)+filtro(bianco(.18,366),240)*cade(.18,24)*1.6,.60,1.3);salva('porta_chiude',x,.55)
    x=np.zeros(int(F*.34));metti(x,scatto(540,367,.08),0,1.);metti(x,scatto(470,368,.08),.12,1.);metti(x,filtro(bianco(.12,369),300)*cade(.12,40),.13,1.2);salva('chiusa',x,.55)
    x=np.zeros(int(F*.7));
    for i,f in enumerate((1980,2640,3300)):metti(x,tono(f,.4,11)+.4*tono(f*1.52,.4,16),i*.075,.5)
    salva('chiave',x,.4);x=np.zeros(int(F*.9))
    for i,f in enumerate((784,988,1175,1568)):metti(x,tono(f,.5,8)+.35*tono(f*2,.5,12)+.15*tono(f*3,.5,16),i*.07,.5)
    salva('tesoro',x,.42)
    d=1.7;q=t(d);x=filtro(bianco(d,370),160)*2.2+filtro(bianco(d,371),260,1100)*.5*(1+.6*np.sin(2*np.pi*9*q));x*=np.minimum(1,q/.1)*np.clip((d-q)/.3,0,1);metti(x,filtro(bianco(.3,372),180)*cade(.3,14),1.36,3.);salva('segreto',x,.65)
    # armi e bottino: colpo smorzato, otturatore, cambio, cassa, pezzo che si aggancia, siero, tasche piene
    d=.30;salva('smorzato',filtro(bianco(d,400),260,1500)*cade(d,34)+filtro(bianco(d,401),170)*cade(d,40)*2.2+.5*metti(np.zeros(int(F*d)),scatto(1600,402),.045,.6),.5)
    x=np.zeros(int(F*.95));metti(x,scatto(1500,403,.07),.24,.9);metti(x,filtro(bianco(.16,404),700,3000)*cade(.16,14,.03),.31,.35);metti(x,scatto(820,405,.09),.44,1.);metti(x,filtro(bianco(.15,406),700,3000)*cade(.15,14,.03),.55,.3);metti(x,scatto(980,407,.09),.68,1.);metti(x,scatto(1750,408,.06),.77,.8);salva('otturatore',x,.5)
    x=np.zeros(int(F*.42));metti(x,filtro(bianco(.2,410),350,1500)*cade(.2,16,.05),0,.5);metti(x,scatto(1250,411,.08),.17,.8);metti(x,filtro(bianco(.1,412),300)*cade(.1,40),.18,1.);salva('impugna',x,.42)
    d=1.05;x=np.zeros(int(F*d));metti(x,scatto(900,413,.09),0,1.);metti(x,scatto(1010,414,.09),.10,1.);q=t(.55);f=210+90*q/.55+16*np.sin(2*np.pi*13*q);metti(x,filtro(np.sign(np.sin(2*np.pi*np.cumsum(f)/F))*(.5+.5*r(415).random(len(q))),260,1500)*np.minimum(1,q/.06)*np.clip((.55-q)/.15,0,1),.20,.35);metti(x,filtro(bianco(.24,416),260)*cade(.24,22)*1.7+metallo([170,300,520],.24,22,417)*.5,.74,1.);salva('cassa',x,.6)
    x=np.zeros(int(F*.5));metti(x,filtro(bianco(.14,418),900,3600)*cade(.14,20,.04),0,.35);metti(x,scatto(1700,419,.07),.14,.9);metti(x,scatto(1150,420,.09),.27,1.1);metti(x,metallo([1480,2210,3370],.2,24,421),.28,.35);salva('monta',x,.5)
    d=1.1;x=np.zeros(int(F*d));metti(x,filtro(bianco(.22,422),2600,8000)*cade(.22,18,.02),0,.35)
    for i,k in enumerate((.16,.30,.56,.70)):metti(x,filtro(bianco(.18,423+i),110)*cade(.18,26)*2.+tono(58,.18,20),k,1. if i%2==0 else .7)
    metti(x,np.sin(2*np.pi*(320*t(.8)+240*t(.8)**2))*np.minimum(1,t(.8)/.3)*np.clip((.8-t(.8))/.3,0,1),.2,.12);salva('siero',x,.55)
    x=np.zeros(int(F*.3));metti(x,filtro(bianco(.16,428),420)*cade(.16,34),0,1.);metti(x,scatto(420,429,.08),.09,.6);salva('piene',x,.45)
    # la rarita' si sente: una nota in piu' per livello, e piu' coda; l'unica ha sotto una campana
    for k in range(5):
        note=((523,),(523,784),(523,784,1047),(523,784,1047,1319),(392,523,784,1047,1568))[k];d=.5+.28*k;x=np.zeros(int(F*d))
        for i,f in enumerate(note):metti(x,tono(f,d-i*.085,9-1.2*k)+.35*tono(f*2.01,d-i*.085,12-1.2*k)+.12*tono(f*3.98,d-i*.085,18-2*k),i*.085,.5)
        if k>2:metti(x,metallo([196,392,523,705],d,3.2,440+k),0,.28)
        salva(f'raro{k}',x,.36+.02*k)
    # scontro ravvicinato, granate, cane e ordini (048)
    d=.26;q=t(d);x=filtro(bianco(d,500),1400,6500)*np.exp(-((q-.10)/.045)**2);salva('coltello',x+.35*metti(np.zeros(int(F*d)),scatto(3100,501,.05),.0),.38)
    d=.42;x=filtro(bianco(d,502),380)*cade(d,26)*1.6+filtro(bianco(d,503),1100,3400)*cade(d,40)*.7;metti(x,filtro(bianco(.2,504)*(r(505).random(int(F*.2))>.6),500,1700)*cade(.2,18,.03),.09,.45);salva('lama',x,.5)
    d=.62;x=np.zeros(int(F*d));metti(x,scatto(2100,506,.06),.02,.8);metti(x,filtro(bianco(.10,507),2500,7000)*cade(.10,26,.02),.10,.4);q=t(.30);metti(x,filtro(bianco(.30,508),420,1900)*np.exp(-((q-.12)/.06)**2),.24,.9);salva('lancio',x,.42)
    d=.30;salva('rimbalzo',metallo([420,690,1130,1980],d,30,509)*.7+filtro(bianco(d,510),340)*cade(d,44)*1.4+.5*metti(np.zeros(int(F*d)),metallo([510,880,1510],.18,38,511),.085),.5)
    def gola(s,d,f0,f1,form,raschio,colpo=.008,coda=.5):    # la gola del cane: impulsi rochi, bocca che si apre e si richiude
        q=t(d);f=f0+(f1-f0)*np.sin(np.pi*np.clip(q/d,0,1)**.7);f*=1+.05*filtro(bianco(d,s+1),60);ph=np.cumsum(f)/F;src=np.tanh(3*(2*(ph%1)-1))+raschio*bianco(d,s);apre=np.sin(np.pi*np.clip(q/d,0,1)**.55)
        return sum(filtro(src,c*.80,c*1.22)*g*(.35+.65*apre) for c,g in form)*np.minimum(1,q/colpo)*np.clip((d-q)/(d*coda),0,1)
    x=np.zeros(int(F*.62))
    for i,k in enumerate((0,.30)):metti(x,gola(520+i*3,.19,210,390,((620,1.),(1250,.9),(2300,.45)),.75),k,1. if i==0 else .85)
    salva('abbaio',x,.7);d=.95;q=t(d);salva('ringhio',gola(530,d,72,96,((430,1.),(900,.7),(1900,.35)),.9,.12,.35)*(.62+.38*np.sin(2*np.pi*23*q)),.5)
    x=np.zeros(int(F*.52));metti(x,gola(534,.30,120,230,((560,1.),(1300,.8),(2500,.4)),1.),0,.8);metti(x,scatto(1500,536,.06),.10,.8);metti(x,filtro(bianco(.2,537),420)*cade(.2,30)*1.4,.11,1.);salva('morso',x,.62)
    d=.55;q=t(d);f=760-330*(q/d)+70*np.sin(2*np.pi*9*q);x=np.sin(2*np.pi*np.cumsum(f)/F)+.45*np.sin(4*np.pi*np.cumsum(f)/F)+.12*bianco(d,540);salva('guaito',filtro(x,500,2600)*np.minimum(1,q/.015)*np.clip((d-q)/(d*.6),0,1),.45)
    # ordini gridati e nessuna parola: due sillabe secche per l'ufficiale, un grido solo per chi avvista la granata
    x=np.zeros(int(F*.62));metti(x,voce(545,.17,190,215,((700,1.),(1250,.85),(2600,.3)),.4),0,.9);metti(x,voce(546,.36,235,170,((560,1.),(1750,.7),(2650,.3)),.45),.20,1.);salva('ordine',x,.6)
    x=np.zeros(int(F*.60));metti(x,voce(547,.12,210,240,((520,1.),(980,.8),(2400,.25)),.5),0,.7);metti(x,voce(548,.42,265,185,((760,1.),(1250,.9),(2650,.35)),.55),.13,1.);salva('grido',x,.62)
    x=np.zeros(int(F*.36));metti(x,scatto(1550,550,.07),0,.9);metti(x,metallo([1760,2640,3520],.30,12,551),.03,.55);salva('perfetta',x,.45)
    x=np.zeros(int(F*.34));metti(x,scatto(640,552,.09),0,1.);metti(x,scatto(560,553,.08),.09,.8);metti(x,filtro(bianco(.14,554),260)*cade(.14,34),.09,1.);salva('inceppata',x,.5)
    d=.20;q=t(d);salva('sfiora',filtro(bianco(d,555),1800,7500)*np.exp(-((q-.035)/.018)**2)+.35*np.sin(2*np.pi*(3400*q-6200*q*q))*np.exp(-((q-.05)/.03)**2)*(q>.01),.42)
    d=.85;q=t(d);x=filtro(bianco(d,556),220,900)*(.55+.45*np.sin(2*np.pi*2.4*q-1.2))**2;salva('trascina',x*np.minimum(1,q/.08)*np.clip((d-q)/.2,0,1),.34)
    # ambienti continui
    d=6.5;q=t(d);lento=1+.35*np.interp(q,np.linspace(0,d,40),r(330).uniform(-1,1,40));anello('forno',(filtro(bianco(d,331),150)*3+filtro(bianco(d,332),260,900)*.35)*lento+filtro(bianco(d,333)*(r(334).random(int(F*d))>.9993),700,3600)*5,.6)
    anello('pioggia',filtro(bianco(d,340),1800,7000)*.5+filtro(bianco(d,341)*(r(342).random(int(F*d))>.997),1200,5200)*3+filtro(bianco(d,343),400)*.25,.45)
    anello('ventola',filtro(bianco(d,350),220,760)*(1+.5*np.sin(2*np.pi*11*q))+.25*np.sin(2*np.pi*50*q)+.12*np.sin(2*np.pi*100*q),.4)
    n=sorted(fuori.glob('*.wav'));print(len(n),'suoni,',sum(f.stat().st_size for f in n)//1024,'KiB')
def nuovi():
    """Tappa 6: i gesti di chi comanda e la voce dei materiali colpiti."""
    # le canne del Castellano che prendono giri, la fiala che si apre, il martello che si pianta, chi dorme che si sveglia
    d=1.1;q=t(d);f=60+520*np.clip(q/.9,0,1)**1.6;x=np.sin(2*np.pi*np.cumsum(f)/F)*.5+.35*np.sin(2*np.pi*np.cumsum(f*2.02)/F)+.18*np.sign(np.sin(2*np.pi*np.cumsum(f*.5)/F))*filtro(bianco(d,501),900,4200);x*=np.minimum(1,q/.12)*np.clip((d-q)/.10,0,1);salva('giri',filtro(x,140,4800),.55)
    d=.95;x=metti(np.zeros(int(F*d)),metallo([2850,4120,5630,7010],.35,18,510)+filtro(bianco(.35,511),3200,9000)*cade(.35,34),0,.8);q=t(.85);metti(x,filtro(bianco(.85,512),1800,6500)*np.exp(-q*4.2)*np.minimum(1,q/.04),.07,.75);metti(x,filtro(bianco(.85,513)*(r(514).random(int(F*.85))>.992),500,1600)*np.exp(-q*2.5)*2.2,.10,.8);salva('fiala',x,.6)
    d=1.25;x=filtro(bianco(d,520),110)*cade(d,6)*3.4+filtro(bianco(d,521),900)*cade(d,13)*1.2+metallo([112,187,263,418,655],d,7,522)*.7+np.sin(2*np.pi*(62*t(d)-13*t(d)**2))*cade(d,5)*1.2;metti(x,filtro(bianco(.7,523)*(r(524).random(int(F*.7))>.99),700,3600)*cade(.7,5)*2.5,.12,.8);salva('schianto',np.tanh(x*1.4),.85)
    d=.8;q=t(d);f=92+70*np.sin(np.pi*np.clip(q/d,0,1))**2;src=2*((np.cumsum(f)/F)%1)-1+.9*bianco(d,530);x=(filtro(src,380,620)+.7*filtro(src,850,1250)+.2*filtro(src,2200,2900))*np.sin(np.pi*np.clip(q/d,0,1))**.7*(.75+.25*np.sin(2*np.pi*27*q));salva('sveglia',x,.55)
    # legno, vetro, coccio, acqua, un arredo che crolla, un filo scoperto, un tubo che sfiata
    for i in range(3):
        g=r(540+i);d=.24;f0=g.uniform(190,300);x=sum(tono(f0*k,d,34*k**.5)*v for k,v in ((1,1.),(2.3,.6),(3.9,.35)))+filtro(bianco(d,543+i),700,3400)*cade(d,60)*.9;n=int(F*d);metti(x,filtro(bianco(.16,547+i)*(g.random(int(F*.16))>.975),1200,4200)*cade(.16,18)*2.4,.03,.8);salva(f'colpo_legno{i}',x,.55)
    for i in range(2):
        g=r(560+i);d=.85;x=filtro(bianco(d,562+i),2600,11000)*cade(d,26)*.9
        for k in range(16):metti(x,metallo([g.uniform(2300,6800),g.uniform(3800,9200)],.22,g.uniform(22,55),570+i*20+k),.02+g.exponential(.13)%.55,g.uniform(.15,.55))
        salva(f'vetro{i}',x,.5)
    for i in range(2):
        g=r(610+i);d=.6;x=filtro(bianco(d,612+i),600,3000)*cade(d,38)*1.1+metallo([g.uniform(620,900),g.uniform(1300,1800),2650],d,30,614+i)*.7
        for k in range(9):metti(x,metallo([g.uniform(900,2400),g.uniform(2000,3900)],.14,g.uniform(40,75),620+i*20+k),.03+g.exponential(.10)%.38,g.uniform(.2,.6))
        salva(f'coccio{i}',x,.55)
    for i in range(2):
        g=r(660+i);d=.42;x=filtro(bianco(d,662+i),500,2600)*cade(d,15,.006)
        for k in range(7):q=t(.07);f=g.uniform(500,900);metti(x,np.sin(2*np.pi*(f*q+f*4.*q*q))*cade(.07,45),.05+g.uniform(0,.26),g.uniform(.15,.4))
        salva(f'spruzzo{i}',x,.45)
    d=.95;x=filtro(bianco(d,680),240)*cade(d,14)*2.+filtro(bianco(d,681),500,2600)*cade(d,20);g=r(682)
    for k in range(9):f0=g.uniform(150,420);metti(x,sum(tono(f0*m,.2,30*m**.5)*v for m,v in ((1,1.),(2.4,.5),(3.7,.3)))+filtro(bianco(.2,683+k),900,3800)*cade(.2,70)*.6,g.uniform(.03,.6),g.uniform(.3,.9))
    salva('crollo',x,.7)
    d=.7;q=t(d);g=r(700);e=np.repeat(g.random(int(d*90)+1)>.5,int(F/90)+1)[:len(q)].astype(float);x=np.sign(np.sin(2*np.pi*100*q))*filtro(bianco(d,701),1500,7500)*np.convolve(e,np.ones(60)/60,'same')*np.exp(-q*3.);salva('sfrigola',x,.4)
    d=1.3;q=t(d);x=filtro(bianco(d,710),1700,7000)*np.minimum(1,q/.015)*np.exp(-q*1.9)+.35*filtro(bianco(d,711),420,900)*np.exp(-q*3.5);salva('sfiato',x,.42)
def incarichi():
    """Tappa 7: ciò che si sente prima di vederlo (radio, motore, vasche, chi bussa) e i gesti degli incarichi."""
    # la radio trasmette: tasto in codice, con la nota che ondeggia e il fruscio sotto. Lettere a caso, non parole
    d=1.75;x=.10*filtro(bianco(d,800),500,2600)*(1+.5*np.sin(2*np.pi*1.7*t(d)));p=.05
    for c in '.-..  --.  -.-  ..-.':
        if c==' ':p+=.075;continue
        l=.055 if c=='.' else .155;q=t(l);metti(x,np.sin(2*np.pi*740*q+.5*np.sin(2*np.pi*31*q))*np.minimum(1,np.minimum(q,l-q)/.005),p,.62);p+=l+.045
    salva('morse',filtro(x,300,3000)*np.minimum(1,t(d)/.05),.42)
    # il gruppo elettrogeno: quattro scoppi sordi per volta, si raccorda con quello dopo (56 tic, cioe' 0,8 s)
    d=.95;x=np.zeros(int(F*d))
    for i in range(8):metti(x,filtro(bianco(.14,810+i%4),150)*cade(.14,34)*2.6+filtro(bianco(.14,814+i%4),300,1100)*cade(.14,46)*.55+metallo([210,480],.14,52,818)*.25,i*.1,1. if i%2==0 else .78)
    x+=.16*filtro(bianco(d,820),900,2600)*(1+.6*np.sin(2*np.pi*10*t(d)))*np.minimum(1,t(d)/.05)*np.clip((d-t(d))/.15,0,1);salva('motore',x,.5)
    # la vasca: bolle grosse che salgono e scoppiano, ognuna una nota che sale
    d=1.5;x=.05*filtro(bianco(d,830),200,700);g=r(831)
    for i in range(11):
        l=g.uniform(.06,.15);q=t(l);f=g.uniform(150,420);metti(x,np.sin(2*np.pi*(f*q+f*g.uniform(2.,4.5)*q*q))*np.sin(np.pi*q/l)**.6,g.uniform(0,1.3),g.uniform(.3,.9))
    salva('gorgoglio',filtro(x,1600),.5)
    # chi bussa: tre colpi, una pausa, due; col tacco contro il legno, e la stanza intorno
    d=1.75;x=np.zeros(int(F*d))
    for k,v in ((0,1.),(.24,.85),(.48,.95),(.98,.8),(1.20,1.)):metti(x,filtro(bianco(.2,840),190)*cade(.2,24)*2.6+filtro(bianco(.2,841),400,1300)*cade(.2,60)*.8+tono(118,.2,26)*.9,k+.02,v)
    x+=.28*np.concatenate([np.zeros(int(.055*F)),x])[:len(x)]+.16*np.concatenate([np.zeros(int(.11*F)),x])[:len(x)];salva('bussa',x,.62)
    # l'orologio della carica: un battito secco e un bip
    d=.2;x=metti(np.zeros(int(F*d)),scatto(3100,850,.05),0,.55);q=t(.09);metti(x,np.sign(np.sin(2*np.pi*1960*q))*np.minimum(1,np.minimum(q,.09-q)/.004),.035,.35);salva('innesco',filtro(x,700,7000),.5)
    # il disco del forziere: una corsa di scatti fitti, poi il dente che cade
    d=.26;x=np.zeros(int(F*d));g=r(860)
    for i in range(6):metti(x,scatto(2500+g.uniform(-250,250),861+i,.03),.005+i*.024,.35)
    metti(x,scatto(1150,870,.07),.17,.9);salva('scasso',x,.42)
    # fatto: due note di corno, piene. Mancato: le stesse, che scendono e si spengono
    def corno(f,d,a):q=t(d);return sum(np.sin(2*np.pi*f*n*q+.3*np.sin(2*np.pi*5*q)*(q>.2))*g for n,g in ((1,1.),(2,.62),(3,.40),(4,.22),(5,.12)))*np.minimum(1,q/a)*np.clip((d-q)/(d*.55),0,1)
    x=np.zeros(int(F*1.45));metti(x,corno(294,.30,.03),0,.7);metti(x,corno(294,.16,.02),.26,.7);metti(x,corno(440,1.0,.04)+.6*corno(370,1.0,.05)+.5*corno(220,1.0,.05),.42,.62);metti(x,filtro(bianco(.3,880),140)*cade(.3,12)*2,.42,.6);salva('incarico',filtro(x,3400),.55)
    x=np.zeros(int(F*1.3));metti(x,corno(294,.34,.03)+.5*corno(233,.34,.03),0,.7);metti(x,corno(208,.9,.05)+.7*corno(147,.9,.06)+.4*corno(156,.9,.06),.34,.7);salva('mancato',filtro(x,2200),.52)
def obiettivi():
    """Tappa 7: il punzone che batte la medaglia, poi la campanella. L'oro ha una nota in piu' e una coda piu' lunga."""
    for nome,note,d in (('obiettivo',(659,988),1.0),('obiettivo_oro',(659,880,1319),1.5)):
        x=np.zeros(int(F*d));metti(x,filtro(bianco(.16,720),320)*cade(.16,38)*1.5+scatto(1250,721,.16),0,.75);metti(x,scatto(2600,722,.05),.055,.35)
        for i,f in enumerate(note):k=.11+i*.10;e=d-k;metti(x,tono(f,e,4.6 if i==len(note)-1 else 7.5)+.42*tono(f*2.76,e,11)+.16*tono(f*5.40,e,19)+.10*tono(f*1.004,e,5),k,.55)
        salva(nome,x,.42)
def riposo():
    """La sosta sulla mappa della notte: la schiena che trova il muro, un respiro lungo, e l'orologio in tasca che cammina."""
    d=2.65;x=np.zeros(int(F*d))
    q=t(.55);stoffa=filtro(bianco(.55,740),380,2100)*(.55+.45*np.sin(2*np.pi*5.5*q-1.1))**2;metti(x,stoffa*np.minimum(1,q/.05)*np.clip((.55-q)/.25,0,1),0,.34)
    metti(x,filtro(bianco(.22,741),190)*cade(.22,24,.004)*1.7+filtro(bianco(.22,742),500,1500)*cade(.22,48)*.3,.40,.9)
    # l'aria passa prima dal naso, poi esce dalla bocca: piu' lunga, piu' bassa, e si spegne da sola
    def fiato(d,s,form,sale):q=t(d);return sum(filtro(bianco(d,s+i),c*.78,c*1.28)*g for i,(c,g) in enumerate(form))*np.sin(np.pi*np.clip(q/d,0,1)**sale)**1.5
    metti(x,fiato(.62,743,((1500,1.),(2700,.6)),1.25),.62,.26);metti(x,fiato(1.25,746,((520,1.),(1150,.75),(2300,.3)),.55),1.30,.62)
    for i in range(9):metti(x,scatto(3400 if i%2 else 2900,750+i,.035),.72+i*.225,.19*(1-.07*i))
    salva('riposo',x,.60)
def arsenale():
    """Tappa 8. La doppietta: due botti quasi insieme, larghi e scuri, e la valle che risponde. La corda della balestra. Il razzo che parte, il getto, il dardo che si pianta, il fuoco che prende, il lampo."""
    def insieme(*p):b=np.zeros(max(map(len,p)));[metti(b,q,0) for q in p];return b
    d=1.5;x=np.zeros(int(F*d))
    for k,v,s in ((0,1.,900),(.013,.85,910)):metti(x,insieme(filtro(bianco(.5,s),30,900)*cade(.5,15,.0006)*3.4,filtro(bianco(.3,s+1),900,5200)*cade(.3,46,.0004)*1.1,tono(61,.45,13)*1.5,tono(97,.3,20)*.9),k,v)
    metti(x,filtro(bianco(1.4,920),60,480)*cade(1.4,4.2,.05)*.75,.05);x=np.tanh(x*1.5);salva('sparo_doppietta',x,.95)
    d=.42;x=np.zeros(int(F*d));q=t(.4);metti(x,sum(np.sin(2*np.pi*f*q*(1-.10*np.minimum(1,q*9)))*g for f,g in ((92,1.),(184,.6),(277,.35),(431,.18)))*cade(.4,17,.002),0,1.);metti(x,filtro(bianco(.05,930),700,3600)*cade(.05,90),0,1.3);metti(x,scatto(820,931,.09),.004,.8);metti(x,filtro(bianco(.2,932),1500,4200)*np.sin(np.pi*np.clip(t(.2)/.2,0,1))**2*.22,.03);salva('corda',x,.62)
    d=1.1;x=np.zeros(int(F*d));metti(x,insieme(filtro(bianco(.25,940),40,620)*cade(.25,24,.001)*3,tono(118,.2,24)),0,1.);q=t(1.0);metti(x,filtro(bianco(1.0,941),900,4200)*np.minimum(1,q/.03)*np.exp(-q*3.4)*(.75+.25*np.sin(2*np.pi*31*q)),.02,.9);metti(x,np.sin(2*np.pi*(1500*q-430*q*q))*np.exp(-q*4.2)*.12,.03);salva('sparo_razzo',np.tanh(x*1.2),.8)
    # il getto: un soffio che ribolle. Dura poco e si ripete, quindi comincia e finisce piano
    d=.34;q=t(d);x=filtro(bianco(d,950),70,900)*2.2+filtro(bianco(d,951),900,2600)*.7;x*=(.72+.28*np.sin(2*np.pi*23*q+1.7*np.sin(2*np.pi*7*q)))*np.sin(np.pi*np.clip(q/d,0,1))**.7;salva('getto',x,.55)
    d=.30;x=np.zeros(int(F*d));metti(x,filtro(bianco(.05,960),260,1500)*cade(.05,80),0,2.4);metti(x,insieme(tono(172,.12,46),.4*tono(338,.09,60)),0,1.);q=t(.26);metti(x,np.sin(2*np.pi*46*q)*np.sin(2*np.pi*390*q)*cade(.26,15)*.42,.012);salva('pianta',x,.55)
    d=.95;q=t(d);x=filtro(bianco(d,970),60,700)*np.minimum(1,q/.09)*np.exp(-np.maximum(0,q-.12)*4.6)*2.4
    g=r(971)
    for i in range(16):metti(x,scatto(g.uniform(1300,3300),972+i,.03),g.uniform(.12,.82),g.uniform(.12,.42))
    salva('incendio',x,.55)
    d=1.0;q=t(d);x=filtro(bianco(d,990),2200,8000)*np.minimum(1,q/.004)*np.exp(-q*4.2)*(.65+.35*filtro(bianco(d,991),40))+filtro(bianco(d,992),90,420)*cade(d,14)*1.8+.18*np.sin(2*np.pi*3150*q)*np.exp(-q*3.0);salva('abbaglio',x,.62)
def cisterne():
    """Tappa 10. Un passo nell'acqua, tre volte diverso; la scarica che corre sul pelo; le pompe che prendono giri e si fermano nel fruscio."""
    for i in range(3):
        g=r(1100+i*20);d=.46;x=filtro(bianco(d,1101+i*20),260,1500)*cade(d,13,.02)*1.5+filtro(bianco(d,1102+i*20),1800,6200)*cade(d,22,.012)*.35
        for k in range(6):l=.08;q=t(l);f=g.uniform(260,620);metti(x,np.sin(2*np.pi*(f*q+f*3.4*q*q))*cade(l,36),.07+g.uniform(0,.26),g.uniform(.12,.34))
        salva(f'guazzo{i}',x,.42)
    d=1.15;q=t(d);g=r(1170);e=np.repeat(g.random(int(d*140)+1)>.42,int(F/140)+1)[:len(q)].astype(float)
    x=np.sign(np.sin(2*np.pi*50*q))*filtro(bianco(d,1171),700,6500)*np.convolve(e,np.ones(40)/40,'same')*np.exp(-q*2.6)*1.5+np.tanh(4*np.sin(2*np.pi*100*q))*.35*np.exp(-q*3.4)
    metti(x,filtro(bianco(.3,1172),90,900)*cade(.3,16,.001)*3,0,1.);salva('scossa',np.tanh(x*1.3),.72)
    d=2.4;q=t(d);sale=np.clip(q/1.1,0,1)**1.4;ph=np.cumsum(14+34*sale)/F
    x=(np.sin(2*np.pi*ph*2)+.6*np.sin(2*np.pi*ph*4.02)+.3*np.sin(2*np.pi*ph*9))*.5+filtro(bianco(d,1180),120,700)*(.6+.4*np.sin(2*np.pi*ph))*sale*1.3+filtro(bianco(d,1181),800,2600)*.22*sale
    salva('idrovora',x*np.minimum(1,q/.05)*np.clip((d-q)/.9,0,1),.55)
def scalo():
    """Tappa 11. La campana che avvisa, il treno che passa (sbuffi, ruote sui giunti, ferro), il fischio a vapore quando esce dalla galleria."""
    d=2.0;x=np.zeros(int(F*d))
    for k,v in ((0,1.),(.42,.9),(.84,1.)):
        n=d-k-.02;c=sum(tono(f,n,z,.3*i)*a for i,(f,z,a) in enumerate(((392,2.6,.5),(784,3.4,1.),(941,4.0,.55),(1176,4.8,.6),(1568,6.5,.35),(2093,9.,.22),(3140,15.,.12))));metti(x,c+.5*filtro(bianco(n,1201),2500,6000)*cade(n,120),k,v)
    salva('campana',x,.6)
    d=.72;q=t(d);x=filtro(bianco(d,1210),30,160)*2.6*np.minimum(1,q/.03);x+=.35*np.sin(2*np.pi*46*q+1.5*np.sin(2*np.pi*7*q))
    for k in (0,.29):metti(x,filtro(bianco(.26,1211+int(k*10)),350,2600)*cade(.26,13,.012)*1.5,k,1.)               # due sbuffi
    for k in (.10,.17,.42,.49):metti(x,(metallo([180,410,770,1330],.16,42,1215)+filtro(bianco(.16,1216),200,1400)*cade(.16,50))*1.0,k,.9)       # ta-tan sui giunti
    salva('treno',np.tanh(x*np.minimum(1,(d-q)/.12)*.8),.74)
    d=1.5;q=t(d);s_=np.clip(q/.09,0,1);f=1+.035*(s_-1)-.03*np.clip((q-1.15)/.35,0,1);ph=np.cumsum(f)/F;e=np.minimum(1,q/.06)*np.clip((d-q)/.32,0,1)
    x=sum(np.sin(2*np.pi*h*ph+.25*np.sin(2*np.pi*5.5*q))*a for h,a in ((523,1.),(659,.85),(784,.75),(1046,.35),(1568,.2)))*.4+filtro(bianco(d,1230),1500,6500)*.45
    salva('fischio',x*e,.6)
def rovine():
    """Tappa 14. Un muro che viene giu' (schianto, pietre che rotolano, polvere), la lamiera che si piega, un mobile che cade."""
    d=2.1;x=np.zeros(int(F*d));g=r(1300)
    metti(x,filtro(bianco(.9,1301),120)*cade(.9,6)*3.2+filtro(bianco(.9,1302),200,1100)*cade(.9,9)*1.3,0)
    for i in range(34):                                     # pietre: prima fitte e grosse, poi rade e piccole
        k=.04+1.55*g.random()**1.7;f=g.uniform(220,520)*(1+.9*k);c=filtro(bianco(.13,1310+i),f,f*3.2)*cade(.13,40+22*k)+.5*tono(f*.7,.13,55);metti(x,c,k,g.uniform(.5,1.2)*(1.25-.55*k))
    metti(x,filtro(bianco(1.9,1350),1400,5200)*np.minimum(1,t(1.9)/.12)*np.exp(-t(1.9)*2.1)*.32,.1);salva('frana',np.tanh(x*.55),.78)
    d=.95;q=t(d);p=np.cumsum(1+.05*np.sin(2*np.pi*9*q)*np.exp(-q*5))/F;x=sum(np.sin(2*np.pi*h*p+i)*np.exp(-q*z)*a for i,(h,z,a) in enumerate(((143,5,.9),(231,6,1.),(387,8,.8),(612,10,.6),(975,14,.45),(1540,20,.3))))
    x+=filtro(bianco(d,1360),500,3800)*cade(d,30)*1.1+filtro(bianco(d,1361),160)*cade(d,20)*1.8;metti(x,metallo([260,520,1130],.4,16,1362)*.5,.17);salva('lamiera',x,.66)
    d=.55;x=filtro(bianco(d,1370),170)*cade(d,17)*3.+filtro(bianco(d,1371),350,1300)*cade(d,38)*.9+tono(96,d,16)*.8;metti(x,filtro(bianco(.2,1372),260,1000)*cade(.2,40),.11,.8);metti(x,filtro(bianco(.15,1373),300,1200)*cade(.15,50),.20,.45);salva('tonfo',x,.66)
def vita():
    """Tappa 18. Voci senza parole: sillabe con le vocali del tedesco parlato piano, il brusio di chi sta lontano; russare, tossire, posate, cerino, pagina."""
    VOCALI=((700,1150,2500),(420,1900,2550),(300,2150,2900),(480,850,2450),(340,760,2300),(510,1500,2450),(430,1350,2200))
    def parla(s,sillabe,f0=112.,scuro=1.):
        g=r(s);pezzi=[(g.uniform(.10,.19),VOCALI[g.integers(7)],g.uniform(.65,1.),g.random()<.22) for _ in range(sillabe)];pausa=[g.uniform(.01,.04)+(.12 if g.random()<.14 else 0) for _ in pezzi]
        d=sum(p[0] for p in pezzi)+sum(pausa)+.12;x=np.zeros(int(F*d));k=.02
        for j,((l,(a,b,c),v,sibila),p) in enumerate(zip(pezzi,pausa)):
            q=t(l);scende=1.07-.20*(k/d)+.05*np.sin(j*1.9+s);f=f0*scende*(1+.05*np.sin(np.pi*q/l))*(1+.008*np.sin(2*np.pi*31*q));ph=np.cumsum(f)/F
            src=(2*(ph%1)-1)*.9+.10*bianco(l,s+j)[:len(ph)];w=1+.10*np.clip(1-q/.045,0,1)
            y=filtro(src,a*.80,a*1.22)*1.+filtro(src,b*.87,b*1.14)*.55*scuro+filtro(src,c*.90,c*1.10)*.20*scuro+filtro(src,f0*.7,f0*1.6)*.35
            metti(x,y*np.minimum(1,q/.018)*np.clip((l-q)/.045,0,1)*w,k,v)
            if sibila:h=.07;metti(x,filtro(bianco(h,s+90+j),2600,6200)*np.sin(np.pi*t(h)/h)**1.5,max(0,k-.05),.16*scuro)
            else:metti(x,filtro(bianco(.025,s+60+j),500,2600)*cade(.025,130),max(0,k-.008),.22)
            k+=l+p
        return x
    for i in range(6):salva(f'voce{i}',parla(1800+i*40,6+i%4,scuro=1.),.5)
    for i in range(3):salva(f'brusio{i}',filtro(parla(2100+i*50,9+i*2,scuro=.5),950),.42)
    for i in range(2):                                      # l'aria che entra raschiando sul palato, la pausa, quella che esce
        d=2.6;x=np.zeros(int(F*d));e=1.15;q=t(e);p=np.cumsum((31+5*i)*(1+.35*q/e))/F;gratta=(.5+.5*np.sign(np.sin(2*np.pi*p)))*np.exp(-6*(p%1))
        metti(x,(filtro(bianco(e,2300+i),240,900)*gratta*2.6+filtro(bianco(e,2302+i),900,2400)*gratta*.5)*np.sin(np.pi*q/e)**.8,.05,1.);q=t(1.05);metti(x,filtro(bianco(1.05,2304+i),380,1500)*np.sin(np.pi*(q/1.05)**.6)**1.4*.22,1.42,1.);salva(f'russa{i}',x,.42)
    for i in range(2):                                      # due colpi, il secondo piu' debole
        x=np.zeros(int(F*.95))
        for k,v in ((.02,1.),(.40+.05*i,.7)):
            h=.30;q=t(h);ph=np.cumsum(190-190*q)/F;src=bianco(h,2320+i)*.8+(2*(ph%1)-1)*.7;metti(x,(filtro(src,480,820)+filtro(src,1050,1500)*.7+filtro(src,2200,3000)*.25)*np.minimum(1,q/.006)*np.exp(-q*13),k,v);metti(x,filtro(bianco(.02,2330+i),300,3000)*cade(.02,150),k,.9*v)
        salva(f'tosse{i}',x,.5)
    d=.85;x=np.zeros(int(F*d));g=r(2340)                    # il cucchiaio che raschia la gavetta e la tocca due volte
    metti(x,metallo([1240,2310,3570,5120],.32,17,2341),.02,.7);q=t(.26);metti(x,filtro(bianco(.26,2342),1900,5200)*np.sin(np.pi*q/.26)**1.3*(.7+.3*np.sin(2*np.pi*38*q)),.22,.16);metti(x,metallo([1310,2390,3720],.26,22,2343),.52,.45);salva('posate',x,.36)
    d=1.05;x=np.zeros(int(F*d));q=t(.17);metti(x,filtro(bianco(.17,2350),1700,6800)*(q/.17)**.7*np.minimum(1,(.17-q)/.01),0,.45);q=t(.8);metti(x,filtro(bianco(.8,2351),700,5200)*np.minimum(1,q/.012)*np.exp(-q*5.5)*(.6+.4*np.abs(filtro(bianco(.8,2352),30))*6),.165,.9);salva('cerino',x,.42)
    d=.62;x=np.zeros(int(F*d));q=t(.42);metti(x,filtro(bianco(.42,2360),1300,6400)*np.sin(np.pi*(q/.42)**.7)**1.6*(.55+.45*np.sin(2*np.pi*17*q+2*np.sin(2*np.pi*5*q))),0,.6);metti(x,filtro(bianco(.09,2361),500,2600)*cade(.09,48),.40,.8);salva('pagina',x,.32)
if __name__=='__main__':
    import sys
    if sys.argv[1:2]==['vita']:vita();sys.exit()
    if sys.argv[1:2]==['rovine']:rovine();sys.exit()
    if sys.argv[1:2]==['arsenale']:arsenale();sys.exit()
    if sys.argv[1:2]==['cisterne']:cisterne();sys.exit()
    if sys.argv[1:2]==['scalo']:scalo();sys.exit()
    if sys.argv[1:2]==['obiettivi']:obiettivi()
    elif sys.argv[1:2]==['riposo']:riposo()
    elif sys.argv[1:2]==['incarichi']:incarichi()
    else:
        if sys.argv[1:2]!=['nuovi']:main()
        nuovi();incarichi();obiettivi();riposo();arsenale();cisterne();scalo();rovine();vita()
