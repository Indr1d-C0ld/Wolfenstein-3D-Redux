"""Small test museum using only the local WL6 tile and object set."""
from restauro016 import *
from uniformi011 import level
groups=[[],[0,1,2],[3,4],[5,6,7,8,9],[10,11,12,13,14,15,16]]
def room(j,lang='it',live=None):
    old,g=level(lang,'mostra')
    tag=f'R16LAB0{j}'
    wad=g[f'maps/{old}.wad'].replace(old.encode(),tag.encode())
    title=(['Chiostro','Soldati','Laboratorio','Comandanti','Segreti'] if lang=='it' else ['Cloister','Soldiers','Laboratory','Commanders','Secrets'])[j]
    info=g['mapinfo.txt'].replace(old,tag).replace('Uniformi 011',title+' 016').replace('Uniforms 011',title+' 016').replace('MFLOOR','#717171').replace('MROOF','#383838')
    tiles=[1]*4096;actors=[0]*4096
    def cell(x,y):return y*64+x
    def obj(x,y,id_):
        assert not actors[cell(x,y)] and tiles[cell(x,y)]==108,(x,y,id_)
        actors[cell(x,y)]=id_
    for y in range(22,40):
        for x in range(20,45):
            t=108
            if y in (22,39):t=[1,2,27,1,37][x%5]
            if x in (20,44):t=[8,9,5,7,41,12][y%6]
            tiles[cell(x,y)]=t
    for side in (-1,1):
        for y in (25,29,33,37):
            x=32+8*side
            tiles[cell(x,y)]=[17,23,27,33][(y-25)//4]
            obj(x+side,y,27)
            obj(x-side,y,31 if y%3 else 39)
        for i,id_ in enumerate([25,24,58,68,31,34,59,39,26,36,32,28]):
            obj(32+11*side,24+i,id_)
        for y in (25,29,35,38):obj(32+6*side,y,27)
        obj(32+4*side,24,39)
        obj(32+4*side,26,26)
    for x,t in enumerate([12,42,33,23,1,8,24,26,43,33,12],27):tiles[cell(x,22)]=t
    obj(32,35,19)
    xlat='include "$base"\nthings {\n'
    dec=''
    if live is not None:
        obj(32,31,live)
    elif not j:
        # Recessed fountain and two lit side niches.
        for x,t in enumerate([1,24,33,43,33,26,1],29):tiles[cell(x,29)]=t
        for side in (-1,1):
            for y in (30,32):obj(32+3*side,y,30)
            obj(32+2*side,31,26)
            obj(32+side,30,31)
            obj(32+4*side,33,68)
            obj(32+3*side,34,39)
        obj(32,31,59);obj(32,32,23);obj(32,30,27)
    else:
        ids=groups[j]
        for q,k in enumerate(ids):
            who='Study'+cast[k];start=740+16*q
            xlat+=f'{{{start}, {who}, 16, 0, 0}}\n'
            cycle=walk[k]
            dec+=f'actor {who} : Actor\n{{\n States\n {{\n Spawn:\n  {cast[k]} {cycle} 10\n  Loop\n }}\n}}\n'
            obj(32+2*q-len(ids)+1,32 if j<3 else 29 if j==3 else 27,start+12)
    struct.pack_into('<8192H',wad,46,*tiles,*actors)
    return tag,{f'maps/{tag}.wad':wad,'mapinfo.txt':info,'xlat/forge.txt':xlat+'}\n','decorate.txt':dec or '// WL6\n','melux.bin':tag.encode()+bytes(1 if n==27 else 0 for n in actors)}
if __name__=='__main__':
    for lang in ('it','en'):
        for j in range(5):
            tag,g=room(j,lang);pack(dest/f'{tag}-{lang}.pk3',g)
