"""Il grafico docs/images/063-onde.png: Kar98k, due colpi e la ricarica, prima e dopo la 063.
Uso: python3 strumenti/onde063.py prima/fucile.wav dopo/fucile.wav uscita.png     (le due scene le scrive engine/build/ascolto)"""
from pathlib import Path
import struct,sys
import numpy as np
from PIL import Image
from scipy.io import wavfile
CAR=Path(__file__).resolve().parents[1]/'data/caratteri'
def carattere(n):
    b=(CAR/n).read_bytes();p=11;g={}
    for _ in range(b[9]|b[10]<<8):
        cp=struct.unpack_from('<I',b,p)[0];w,h,r=b[p+4],b[p+5],struct.unpack_from('b',b,p+6)[0];p+=7;k=(w+7)//8
        g[chr(cp)]=(w,h,r,np.unpackbits(np.frombuffer(b,np.uint8,k*h,p).reshape(h,k),axis=1)[:,:w].astype(bool));p+=k*h
    return b[6],b[7],b[8],g
def scrivi(a,f,t,x,y,c):
    spazio,fra,mono,g=f
    for q in t:
        if q in g:
            w,h,r,m=g[q];a[y+r:y+r+h,x:x+w][m]=c;x+=(mono or w)+(0 if mono else fra)
        else:x+=mono or spazio+fra
def main(prima,dopo,via):
    a=np.zeros((540,960,3),np.uint8);a[:]=(20,20,20);T,P=carattere('stampino24.fnt'),carattere('fosforo_5x7.fnt');O,C,G=(252,184,48),(200,196,176),(112,108,96)
    scrivi(a,T,'KAR98K',30,24,(252,252,252));scrivi(a,P,'due colpi e la ricarica, suonati dal gioco allo stesso volume',190,38,C)
    for k,(f,n,che,col) in enumerate(((prima,'0.62.0','un file per arma',(148,140,120)),(dopo,'0.63.0','riprese diverse, coda vera, un suono per gesto',(216,96,40)))):
        y0=78+k*222;r,x=wavfile.read(f);x=np.abs(x.astype(float)).max(1)/32768;w=900;pas=len(x)*w//w/w
        a[y0:y0+206,28:932]=(28,27,25);a[y0,28:932]=a[y0+205,28:932]=(72,66,56);a[y0:y0+206,28]=a[y0:y0+206,931]=(72,66,56);a[y0+110,30:930]=(52,48,42)
        for i in range(w):
            q=x[int(i*pas):int((i+1)*pas)+1];h=int(q.max()/.5*84);m=int(np.sqrt((q**2).mean())/.5*84);a[y0+110-h:y0+111+h,30+i]=np.array(col)*6//10;a[y0+110-m:y0+111+m,30+i]=col
        scrivi(a,P,n,40,y0+10,O);scrivi(a,P,che,90,y0+10,C)
        if k:
            for s,t in ((.16,'sparo'),(.62,'otturatore'),(1.1,'sparo'),(2.95,'si apre'),(3.36,'lastrina e colpi'),(4.18,'si chiude')):scrivi(a,P,t,30+int(s*r/pas),y0+190,G)
    for s in range(0,6):
        if s*r/pas<w:scrivi(a,P,f'{s} s',30+int(s*r/pas),516,G)
    Image.fromarray(a).quantize(256,dither=Image.Dither.NONE).save(via,optimize=True)
if __name__=='__main__':main(*sys.argv[1:4])
