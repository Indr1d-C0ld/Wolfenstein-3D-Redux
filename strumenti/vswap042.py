"""Legge i fotogrammi originali 64 x 64 dal VSWAP.WL6 posseduto. I dati restano in locale: qui c'e' solo il lettore."""
from pathlib import Path
import struct
import numpy as np
root=Path(__file__).resolve().parents[1]
FILE=root/'pre_assets/Wolf3D/WOLF3D/WOLF3D/VSWAP.WL6'
class Vswap:
    def __init__(s,f=FILE):
        s.raw=Path(f).read_bytes();s.totale,s.primo,s.fine=struct.unpack_from('<3H',s.raw)
    def figura(s,n):
        """Figura n come matrice 64 x 64 di indici della palette; -1 dove e' vuota."""
        o=struct.unpack_from('<I',s.raw,6+(s.primo+n)*4)[0];q=struct.unpack_from('<H',s.raw,6+s.totale*4+(s.primo+n)*2)[0]
        p=s.raw[o:o+q];u=lambda a:struct.unpack_from('<H',p,a)[0];l,r=u(0),u(2);a=np.full((64,64),-1,int)
        for x in range(l,r+1):
            k=u(4+2*(x-l))
            while u(k):
                for y in range(u(k+4)//2,u(k)//2):a[y,x]=p[(u(k+2)+y)&65535]
                k+=6
        return a
# figure della versione 1.4: la guardia comincia dopo le 50 figure di demo, morte e arredi
GUARDIA=dict(fermo=[50+i for i in range(8)],passo=[[58+8*k+i for i in range(8)] for k in range(4)],dolore=[90,94],cade=[91,92,93,95],mira=[96,97],fuoco=98)
ARMI={'coltello':416,'pistola':421,'mitra':426,'catena':431}
