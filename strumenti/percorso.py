from zipfile import ZipFile
from struct import pack_into
import sys
n=int(sys.argv[1])
with ZipFile('mod/pk3/F38E9BF4-it.pk3') as z, ZipFile('.re/test-tunnel%d.pk3'%n,'w') as out:
 for f in z.namelist():
  data=z.read(f)
  if f.endswith('.wad'):
   a=[50]*4096;b=[0]*4096
   for x,t in enumerate([108,108,108,90,109,109,109,92,110,110,110,94,111,111,111,54]):
    a[2048+5+x]=t
   for x,t in [(0,20),(1,524),(2,550),(5,43 if n>0 else 0),(9,44 if n>1 else 0)]:
    b[2048+5+x]=t
   data=bytearray(data);pack_into('<8192H',data,46,*a,*b)
  out.writestr(f,data)
