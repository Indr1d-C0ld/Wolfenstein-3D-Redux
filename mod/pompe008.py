"""Sala pompe. Variante isolata dell'ingresso di Officina 42."""
import io,math,random,struct,subprocess,zipfile,json
from PIL import Image,ImageDraw,PngImagePlugin
from converti import ROOT,resources,officina
work=ROOT/'.re/008'
pal=officina.palette()
def indexed(im):
    return im.quantize(palette=pal,dither=Image.Dither.NONE).convert('RGB')
def png(im,sprite=False):
    meta=PngImagePlugin.PngInfo()
    if sprite:meta.add(b'grAb',struct.pack('>ii',im.width//2,im.height-1))
    out=io.BytesIO()
    im.save(out,'PNG',pnginfo=meta)
    return out.getvalue()

def panel(k,t):
    rng=random.Random(301+k)
    im=Image.new('RGB',(64,64))
    d=ImageDraw.Draw(im)
    rect=d.rectangle
    line=d.line
    for y in range(64):
        for x in range(64):
            v=rng.randint(19,38)+int(12*math.sin(y*.17))
            im.putpixel((x,y),(v,v+10,v+15))
    def bolt(x,y):
        rect((x-1,y-1,x+1,y+1),'#141420')
        line((x-1,y-1,x,y-1),'#acd1de')
        d.point((x,y),'#907060')
    def plate(x,y,w,h,c='#374959'):
        rect((x,y,x+w,y+h),c,'#121522')
        line((x+1,y+h-1,x+1,y+1,x+w-1,y+1),'#869391')
    def pipe(x,y,w,h,vert=False,copper=True):
        colors=['#16121a','#763223','#b45828','#ffb54d','#ffe287','#e67f30','#a2461a','#702616','#361517','#170e18'] if copper else ['#101624','#485671','#709697','#bcd9cd','#669293','#2e696e','#245560','#163c41','#0d272c','#10141b']
        for n in range(h):
            a=colors[round(n*9/(h-1))]
            if vert:line((x+n,y,x+n,y+w),a)
            else:line((x,y+n,x+w,y+n),a)
    for x in [0,32]:
        plate(x,0,31,63)
        for y in (4,59):
            for u in (x+4,x+28):bolt(u,y)
    for y in (8,44):pipe(0,y,63,8,False,y==8)
    for y in (0,53):pipe(0,y,63,7,False,False)
    if k==0:
        for i in range(3):
            x=6+20*i
            pipe(x,0,64,12,True,i==1)
            for y in (5,40):
                plate(x-2,y,15,7)
                for u in (x,x+10):bolt(u,y+4)
    if k==1:
        plate(4,4,54,49,'#183035')
        for x in [10,38]:
            rect((x,8,x+15,46),'#10141c')
            for j in range(10):
                yy=42-3*j
                rect((x+3,yy,x+12,yy+1),'#5cffff' if j<6+2*math.sin(t*math.pi/4+x) else '#23464e')
            for y in (10,47):bolt(x+7,y)
        for y in range(14,44,4):line((28,y,34,y),'#baa579')
    if k==2:
        plate(4,3,56,52,'#17202b')
        for j in range(8):
            y=10+5*j
            line((8,y,55,y),'#667676')
            line((8,y+1,55,y+1),'#383943')
            line((8,y+2,55,y+2),'#101320')
        for x in (11,50):pipe(x,5,47,5,True)
    if k==3:
        plate(2,7,59,45,'#0e454b')
        for x,rows in [(10,['11110','10001','10001','11110','10000','10000','10000']),(36,['00100','01100','00100','00100','00100','00100','11111'])]:
            for j,row in enumerate(rows):
                for i,c in enumerate(row):
                    if c=='1':rect((x+i*4,15+j*4,x+i*4+3,18+j*4),'#ffe7ae')
        for i in range(10):rect((i*6+3,46,i*6+5,48),'#ea8631')
    if k==4:
        for x in (3,47):pipe(x,0,63,14,True,False)
        pipe(19,0,63,26,True)
        d.ellipse((13,13,51,51),'#171c27','#efd694')
        for j in range(6):
            a=j*math.pi/3
            line((32,32,32+15*math.cos(a),32+15*math.sin(a)),'#cc3119',3)
        d.ellipse((17,17,47,47),outline='#eb451b',width=3)
        d.ellipse((27,27,37,37),'#fab84b','#17121c')
    rect((0,56,63,62),'#181623')
    for x in range(-8,72,16):d.polygon([(x,61),(x+5,57),(x+11,57),(x+6,61)],'#efa52b')
    for x in (2,61):bolt(x,59)
    if k==1:
        for x in (4,55):
            pipe(x,0,55,6,True)
            for y in (10,42):plate(x-1,y,7,5)
    for _ in range(90):
        x,y=rng.randrange(64),rng.randrange(64)
        if k!=1:d.point((x,y),tuple(n*2//3 for n in im.getpixel((x,y))))
    return indexed(im)

def render():
    work.mkdir(parents=True,exist_ok=True)
    subprocess.run(['g++','-std=c++17','-O3',ROOT/'mod/sculture008.cpp','-o',work/'sculture'],check=True)
    raw=subprocess.check_output([work/'sculture'])
    strip=Image.frombytes('RGB',(128,128*192),raw)
    mask=strip.convert('L').point(lambda n:255 if n else 0)
    strip=indexed(strip)
    strip.putalpha(mask)
    return [strip.crop((0,i*128,128,(i+1)*128)) for i in range(192)]

def build(lang,frames,size):
    tag='PUMP008'+('A' if size==128 else 'B')
    m=json.loads((ROOT/'005-generatore/esempi/42/mappa.json').read_text())
    f=resources(m,True,lang,tag)
    title='Sala pompe' if lang=='it' else 'Pump Room'
    f['mapinfo.txt']=f['mapinfo.txt'].replace('Officina 42' if lang=='it' else 'Foundry 42',title+' 008')
    p='maps/'+tag+'.wad'
    wad=bytearray(f[p]);lux=bytearray(f['melux.bin'])
    xlat=f['xlat/forge.txt']
    walls=''
    for k in range(5):
        name='PXW'+str(k)
        for t in range(8 if k==1 else 1):
            f[f'textures/{name}{t}.png']=png(panel(k,t))
        if k==1:f['animdefs.txt']+='texture PXW10\n'+''.join(f' pic PXW1{i} tics 4\n' for i in range(8))
        walls+=f'tile {55+k} {{'+''.join(f'texture{d} = "{name}0";' for d in ['east','west','south','north'])+'}\n'
    for y in range(5,14):
        for x in range(48,61):
            i=y*64+x
            off=46+i*2
            if struct.unpack_from('<H',wad,off)[0] in (50,51,52):
                k=([0,2,4,0,1,2,0,0,3,4,2,0,4][x-48] if y in (5,13) else [0,2,1,4,0,2,3,1,0][y-5])
                struct.pack_into('<H',wad,off,55+k)
    for x,y,num in [(54,11,601),(53,12,611),(55,11,0)]:
        i=y*64+x
        assert struct.unpack_from('<H',wad,46+8192+i*2)[0]==(27 if num==0 else 0)
        struct.pack_into('<H',wad,46+8192+i*2,num)
    for x,y in [(54,11),(53,12),(49,7),(59,8)]:
        lux[8+y*64+x]=2
    f[p]=wad
    f['melux.bin']=lux
    f['xlat/forge.txt']=xlat.replace('tiles {\n','tiles {\n'+walls).rstrip()[:-1]+'{600, PumpUnit, 4, 0, 0}\n{610, DrillUnit, 4, 0, 0}\n}\n'
    for actor,code,start,poses in [('PumpUnit','PMPX',0,'ABCDEFGH'),('DrillUnit','DRLX',64,'ABCDEFGHIJKLMNOP')]:
        for i,letter in enumerate(poses):
            for j in range(8):
                im=frames[start+i*8+j]
                if size==64:im=im.resize((64,64),Image.Resampling.NEAREST)
                f[f'sprites/{code}{letter}{j+1}.png']=png(im,True)
        seq=f'{code} {poses} 4' if not start else 'DRLX ABCDEFGH 4\n DRLX IJK 5\n DRLX L 2\n DRLX MNOP 5'
        f['decorate.txt']+=f'actor {actor} : Actor\n{{\n Scale {64/size}\n States\n {{\n Spawn:\n {seq}\n Loop\n }}\n}}\n'
    out=ROOT/f'mod/pk3/{tag}-{lang}.pk3'
    with zipfile.ZipFile(work/out.name,'w') as z:
        for name,data in sorted(f.items()):z.writestr(zipfile.ZipInfo(name),data,compress_type=zipfile.ZIP_DEFLATED)
    (work/out.name).replace(out)
if __name__=='__main__':
    frames=render()
    for lang in ('it','en'):
        for size in (128,64):build(lang,frames,size)
