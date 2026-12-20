from ambiente023 import *
from chiostro016 import room,pack,struct
table=table.copy()
variants=['COLD24','HOT24','DRY24','FULL24','AMMO24','BARE24','STEAM24','BENCH24','IVY24']
for i,key in enumerate(variants):table[key]=(1,160+i,1,16 if i in (1,3,4,6,7,8) else 1)
def assets():
    with zipfile.ZipFile(bank) as z:
        def get(p,j=0):
            return Image.open(io.BytesIO(z.read('textures/'+slot(p,0,j)+'.png'))).convert('RGBA')
        def place(im,p,x,y,w,j=0):
            a=get(p,j);a=a.crop(a.getbbox());h=round(a.height*w/a.width)
            im.alpha_composite(a.resize((w,h),0),(x-w//2,y-h))
        def pigment(rgb):
            return tuple(map(int,palette[nearest(np.array([rgb]))[0]]))+(255,)
        def fleck(im,x,y,r,color):
            x=int(x);y=int(y)
            for i in range(-r,r+1):
                for l in range(-r,r+1):
                    if i*i+l*l<=r*r and 0<=x+i<256 and 0<=y+l<256:im.putpixel((x+i,y+l),color)
        for key in variants:
            _,p,_,count=table[key]
            for j in range(count):
                t=j*math.tau/16
                if p in (160,161,166):
                    a=np.array(get(155,j));r,g,b=a[:,:,:3].astype(float).transpose(2,0,1)
                    if p==160:
                        hot=(r>b+15)&(Y>170)
                        a[hot,:3]=pigment((36,36,36))[:3]
                    else:
                        glow=np.maximum(0,1-np.hypot(X-126,(Y-193)*1.3)/68)*(1+.2*math.sin(t*2))
                        rgb=np.stack([r+glow*123,g+glow*45,b-glow*17],2).clip(0,255)
                        mask=(glow>0)&(a[:,:,3]>0)
                        a[mask,:3]=palette[nearest(rgb[mask])]
                    im=Image.fromarray(a)
                    for i in range(9 if p!=160 else 0):
                        f=(j+5*i)%16/16
                        x=118+(i%4)*6+math.sin(t+i)*f*12
                        if p==161:
                            fleck(im,x,195-f*78,2 if f<.5 else 1,pigment((255,204-145*f,38)))
                        elif p==166:
                            fleck(im,153+7*math.sin(t+i*.43)+f*14,139-f*89,2+int(f*4),pigment((100+80*f,105+80*f,110+80*f)))
                elif p in (162,163):
                    im=get(147 if p==162 else 146,j)
                    if p==163:
                        for i in range(6):
                            f=(j+i*3)%16/16
                            fleck(im,126+(i-2.5)*f*18,177-4*f*(1-f)*(46+9*(i%3)),2,pigment((68,137,231)))
                        fleck(im,126,180,4,pigment((130,205,255)))
                elif p in (164,165,167):
                    im=get(123)
                    if p==167:
                        place(im,134,113,155,73)
                        place(im,113,175,153,35,j)
                    else:
                        place(im,137,128,152,100,j)
                        if p==164:
                            for x in (93,123,153):place(im,136,x,168,26,j)
                else:
                    im=get(157,j)
                    for i in range(3):
                        f=(j+i*5)%16/16
                        fleck(im,[51,123,197][i],int(37+210*f),2,pigment((58,118,157)))
                yield 'textures/'+slot(p,0,j)+'.png',png(im)
def level24(lang):
    old,g=room(0,lang);tag='VGA024AA'
    wad=g.pop('maps/'+old+'.wad').replace(old.encode(),tag.encode())
    g['maps/'+tag+'.wad']=wad
    g['mapinfo.txt']=g['mapinfo.txt'].replace(old,tag).replace('Chiostro 016','Le tre officine').replace('Cloister 016','Three Workshops').replace('#717171','#606060')
    tiles=[1]*4096;actors=[0]*4096;lux=[0]*4096
    def tile(x,y,t):tiles[x+64*y]=t
    def obj(x,y,n):
        i=x+y*64
        assert tiles[i]==108 and not actors[i],(x,y,n)
        actors[i]=n
        if n in (26,27,37,803):lux[i]=2
    for center,base,accent in [(22,8,24),(32,17,37),(42,12,43)]:
        for x in range(center-5,center+6):
            for y in range(26,39):
                t=108
                if y in (26,38) or abs(x-center)==5:t=base
                if y==26 and abs(x-center)==2:t=accent
                if x in (27,37) and 34<=y<=36:t=108
                tile(x,y,t)
    for x in range(31,38):
        for y in range(21,26):tile(x,y,108)
    tile(38,23,21);tile(34,26,95)
    for x in (27,37):
        for y in (33,37):tile(x,y,35)
    for x in (31,32,33):tile(x,29,17)
    tile(31,29,38);tile(33,29,37)
    tile(44,26,12);tile(20,26,9)
    for x in (19,25):tile(x,29,24)
    for x in (39,45):tile(x,29,12)
    props=[
    (32,35,19),(32,30,800),(30,30,24),(31,31,38),(33,31,58),(30,32,58),(29,30,58),(29,31,58),(36,30,803),(36,31,24),
    (29,33,26),(35,33,26),(28,27,38),(30,27,67),(36,27,58),(36,28,58),
    (30,37,36),(29,37,46),(35,37,68),(36,37,24),
    (22,30,801),(22,32,23),(21,30,34),(23,30,35),(22,27,33),(21,27,46),(23,27,35),(18,28,34),(25,27,31),
    (20,29,805),(24,29,805),(19,31,31),(25,31,34),(20,32,30),(24,32,30),
    (20,33,37),(24,33,37),(18,37,46),(19,37,48),(25,37,60),(21,37,23),
    (42,30,802),(40,30,69),(44,30,69),(40,32,39),(44,32,39),(42,28,27),(41,30,58),(43,30,46),
    (39,27,45),(40,27,45),(44,27,45),(45,27,45),(42,27,62),(38,32,58),
    (46,33,804),(40,37,804),(43,37,36),(44,37,46),(45,37,47),(42,34,27),
    (34,23,54),(32,22,39),(36,22,39),(34,22,27),(31,25,55),(37,25,53)]
    for item in props:obj(*item)
    struct.pack_into('<8192H',wad,46,*tiles,*actors)
    g['melux.bin']=tag.encode()+bytes(lux)
    names=['Kiln24','Pump24','Supply24','Steam24','Bench24','Ivy24']
    g['xlat/forge.txt']='include "$base"\nthings {\n'+''.join('{%d, %s, 0, 0, 0}\n'%(800+i,n) for i,n in enumerate(names))+'}\n'
    g['decorate.txt']=''.join('actor %s : %s\n{\n}\n'%(n,base) for n,base in zip(names,['Stove','Well','Stove','Stove','Stove','Vines']))
    return g
if __name__=='__main__':
    pack(dest/'materiali024.pk3',dict(assets()))
    for lang in ('it','en'):pack(dest/f'stanze024-{lang}.pk3',level24(lang))
