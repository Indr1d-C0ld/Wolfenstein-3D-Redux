"""Refettorio: a sealed treasury and a walkable side chapel, native WL6 pickups."""
from chiostro016 import room,pack,dest,struct
def make(lang):
    old,g=room(0,lang)
    tag='VGA023AA'
    wad=g.pop('maps/'+old+'.wad').replace(old.encode(),tag.encode())
    g['maps/'+tag+'.wad']=wad
    g['mapinfo.txt']=g['mapinfo.txt'].replace(old,tag).replace('Chiostro 016','Refettorio 023').replace('Cloister 016','Refectory 023').replace('#717171','#696969').replace('#383838','#383838').replace('150','149')
    tiles=[1]*4096;actors=[0]*4096;lux=[0]*4096
    def tile(x,y,t):tiles[x+64*y]=t
    def prop(x,y,n):
        i=x+64*y
        assert tiles[i]==108 and not actors[i],(x,y,n)
        actors[i]=n
        if n in (27,26,68,37):lux[i]=1
    for y in range(22,40):
        for x in range(23,42):
            tile(x,y,108)
    for x in range(23,42):
        tile(x,21,33 if x%3==2 else 1)
        tile(x,40,12 if x%4 else 17)
        tile(x,29,93 if x==32 else 33 if x in (30,34) else 12 if x in (27,29,35,37) else 1)
    for y in range(22,40):
        for x in (22,42):tile(x,y,33 if y in (24,27,34,37) else 17 if y<29 else 12)
    for side in (-1,1):
        for dx,y,n in [(1,30,39),(3,31,31),(4,30,68),(5,30,58),(6,30,58),(6,33,25),
                        (2,34,25),(3,37,25),(6,37,25),(2,32,30),(5,35,30),(1,38,27),
                        (7,32,38),(7,38,36),(8,36,35),(8,34,33),(7,35,26),
                        (2,27,30),(5,27,39),(7,26,31),(4,24,27),(2,22,35),
                        (6,22,69),(5,23,36),(1,23,53),(2,25,55),(8,23,40)]:
            prop(32+side*dx,y,n)
        for y in (32,36):tile(32+side*4,y,1)
        for y in (24,26):tile(32+side*6,y,42)
    for x,y,n in [(32,37,19),(31,33,43),(33,33,49),(32,33,27),(32,31,23),
                  (32,27,27),(32,25,54),(32,23,59),(32,24,23),(32,22,37),
                  (24,38,48),(25,33,46),(40,32,24),(26,35,68),(38,35,68),
                  (29,38,45),(35,38,45),(30,24,70),(34,24,70)]:prop(x,y,n)
    struct.pack_into('<8192H',wad,46,*tiles,*actors)
    g['melux.bin']=tag.encode()+bytes(lux)
    return g
if __name__=='__main__':
    for lang in ('it','en'):pack(dest/f'refettorio023-{lang}.pk3',make(lang))
