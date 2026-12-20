"""Scena fotografica 004, indipendente dalle regole di progressione 005."""
import json,struct,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
m=json.loads((root/'004-vga/data/mappa.json').read_text())
def offset(p):return p['x']+64*p['y']
cells=''.join(m['tiles'])
assert len(cells)==4096 and m['spawn']==dict(x=5,y=5,dir='E')
a=[{'#':1,'.':108,'D':92,'S':90,'X':3}[c] for c in cells]
for p in m['extensions']['controlWall']:a[offset(p)]=2
b=[0]*4096
b[offset(m['spawn'])]=20
b[offset(m['key'])]=43
for o in m['entities']:
    if o['type']=='light':b[offset(o)]=27
planes=struct.pack('<6sIHH16sHH12288H',b'WDC3.1',1,3,16,b'VGA004',64,64,*a,*b,*([0]*4096))
files={}
info=''
for tag,level in [('LAB004A',256),('LAB004B',162)]:
    files['maps/'+tag+'.wad']=struct.pack('<4sII',b'PWAD',2,12+len(planes))+planes+struct.pack('<II8sII8s',12,0,tag.encode(),12,len(planes),b'PLANES')
    info+=f'''map "{tag}" "Laboratorio 004"
{{
 defaultfloor = "#717171"
 defaultceiling = "#383838"
 defaultlighting = {level}
 defaultvisibility = 12.0
 music = "GETTHEM"
 floornumber = 1
 next = "EndTitle"
}}
'''
files['mapinfo.txt']=info
with zipfile.ZipFile(root/'mod/pk3/lab004.pk3','w') as z:
    for name,data in files.items():z.writestr(zipfile.ZipInfo(name),data,compress_type=zipfile.ZIP_DEFLATED)
