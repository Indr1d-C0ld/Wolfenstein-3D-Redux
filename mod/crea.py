from pathlib import Path
import grafica,testi
import struct, zipfile, json
from collections import deque
root=Path(__file__).resolve().parent
def pack(name,files):
    with zipfile.ZipFile(root/'pk3'/(name+'.pk3'),'w') as z:
        for path,data in files.items():
            z.writestr(zipfile.ZipInfo(path),data,compress_type=zipfile.ZIP_DEFLATED)
def wad(tag,p):
    return struct.pack('<4sII',b'PWAD',2,12+len(p))+p+struct.pack('<II8sII8s',12,0,tag.encode(),12,len(p),b'PLANES')
# Sala delle lanterne. Vista da ovest, corridoi simmetrici, uscita ad est.
grid=[
'#######################',
'#..p..#........#......#',
'#..k..#..L..L..#..t...#',
'#.....L........#......#',
'###.###..##.##.###.####',
'#.....L........#......#',
'#...b....#..#..#..a...#',
'#.....L........#......#',
'#..>...c....c..D......E',
'#.....L........#......#',
'#...b....#..#..#..a...#',
'#.....L........#......#',
'###.###..##.##.###.####',
'#.....L........#......#',
'#..m..#..L..L..#..g...#',
'#..p..#........#......#',
'#######################']
tiles=[1]*4096
things=[0]*4096
objects=dict(p=31,k=43,L=26,t=54,b=58,a=39,c=27,m=49,g=53)
objects['>']=20
for y,row in enumerate(grid):
    assert len(row)==23,row
    for x,s in enumerate(row):
        i=(y+23)*64+x+20
        wall=35 if x in (9,10,12) else (9 if x in (6,15) else 1)
        tiles[i]={'#':wall,'E':21,'D':92}.get(s,107 if x<15 else 108)
        things[i]=objects.get(s,0)
def reach(key):
    q=deque([(3,8)]); seen=set()
    while q:
        x,y=q.popleft()
        if (x,y) in seen or grid[y][x] in '#EpLba'+('' if key else 'D'): continue
        seen.add((x,y))
        q.extend([(x+1,y),(x-1,y),(x,y+1),(x,y-1)])
    return seen
assert (3,2) in reach(False) and (21,8) not in reach(False) and (21,8) in reach(True)
planes=struct.pack('<6sIHH16sHH12288H',b'WDC3.1',1,3,16,b'Lantern Hall',64,64,*tiles,*things,*([0]*4096))
files={'flats/MELSTONE.png':grafica.stone(),'language.txt':'[enu]\nMEL_TITLE = "Lantern Hall";\n'}
info=''
for tag,light,vis in [('MEL01',256,8),('MEL02',162,12),('MEL03',162,12)]:
    files['maps/'+tag+'.wad']=wad(tag,planes)
    info+=f'''map "{tag}" lookup "MEL_TITLE"
{{
next = "EndTitle"
floornumber = 1
defaultfloor = "{"MELSTONE" if tag=="MEL03" else "#717171"}"
defaultceiling = "#383838"
music = "GETTHEM"
par = 60
defaultlighting = {light}
defaultvisibility = {vis}.0
}}
'''
files['mapinfo.txt']=info
pack('lanterne',files)
it=root/'italiano.json'
if it.exists():
    strings=json.loads(it.read_text())
    pack('italiano',{**testi.testi,**grafica.italiano(),'language.txt':'[enu]\n'+''.join(f'{k} = {json.dumps(v)};\n' for k,v in strings.items())})
