"""Pixel art originale 64x64. Materiali in scala VGA, nessuna texture WL6 copiata."""
from PIL import Image,ImageDraw
from pathlib import Path
import math,random,io,hashlib
def palette():
    raw=(Path(__file__).resolve().parents[1]/'.re/run/lab/gamepal.dac').read_bytes()
    if hashlib.sha256(raw).hexdigest()!='9c6d75cf32e883cc936374b718b0d628e9cf449cecaa32c1415f2877aefe1670':
        raise ValueError('GAMEPAL inattesa')
    p=Image.new('P',(1,1));p.putpalette(bytes(c*255//63 for c in raw))
    return p
def material(kind,t=0):
    r=random.Random(995)
    im=Image.new('RGB',(64,64))
    d=ImageDraw.Draw(im)
    def rect(a,b,c,e,col):d.rectangle((a,b,c,e),fill=col)
    def line(a,b,c,e,col):d.line((a,b,c,e),fill=col)
    def bevel(x,y,w,h,body,hi='#9298a0',lo='#101020'):
        rect(x,y,x+w-1,y+h-1,body)
        line(x,y,x+w-1,y,hi);line(x,y,x,y+h-1,hi)
        line(x+w-1,y,x+w-1,y+h-1,lo);line(x,y+h-1,x+w-1,y+h-1,lo)
    def rivet(x,y):
        rect(x-1,y-1,x+1,y+1,'#181018')
        d.point((x,y),'#c08040');d.point((x,y-1),'#ffe090')
    def rail(x,y,w,h):
        bevel(x,y,w,h,'#975427','#ffc878','#311706')
        if h>w:line(x+1,y+1,x+1,y+h-2,'#d7904a')
        else:line(x+1,y+1,x+w-2,y+1,'#d7904a')
    # Ardesia con giunti sfalsati e luce sul bordo superiore
    for y in range(64):
        for x in range(64):
            u,v=(x+16*(y//16%2))%32,y%16
            n=52+r.randrange(-6,7)+((x-u+2*(y-v))%5)*3
            if u==0 or v==0:n=16
            elif v==1 or u==1:n+=28
            elif v==15 or u==31:n-=20
            if y<5 or y>57:n-=9
            im.putpixel((x,y),(n,n+5,n+15))
    if kind in ('MFLOOR','MROOF'):
        for y in (0,32):
            for x in (0,32):
                bevel(x,y,32,32,'#383840','#62626a','#13131a')
                for i in range(30):
                    for j in range(30):
                        c=(47 if kind=='MROOF' else 72)+r.randrange(-6,7)+int(3*math.sin(i*.7+j*.15))
                        im.putpixel((x+1+i,y+1+j),(c,c,c+5))
                for i in (3,28):
                    for j in (3,28):rivet(x+i,y+j)
                if kind=='MROOF':
                    bevel(x+5,y+5,22,22,'#171722','#111118','#575763')
                    for j in range(7,26,3):line(x+6,y+j,x+25,y+j,'#373747')
                else:
                    for _ in range(7):
                        a,b=x+r.randrange(5,25),y+r.randrange(5,25)
                        line(a,b,a+3,b-2,'#383942')
        return im
    for y in [0,56]:
        bevel(0,y,64,8,'#393944')
        for x in range(4,64,16):rivet(x,y+3)
        rail(0,y+5,64,3)
    if kind=='MBRICK':return im
    if kind in ('MBOX','MSECRET','MEXIT'):
        bevel(2,1,60,62,'#222432')
        for x in range(5,58,9):
            bevel(x,5,9,54,'#424554')
        for x in (1,57):rail(x,2,6,60)
        for y in (4,53):
            rail(0,y,64,7)
            for x in range(4,64,11):rivet(x,y+3)
        if kind=='MBOX':
            for j in (0,1):
                for i in range(-3,4):
                    line(7,10+i if j else 52+i,56,52+i if j else 10+i,['#ffce87','#996137','#77411a','#ac6937','#874624','#60341a','#100c10'][i+3])
            bevel(25,24,14,15,'#505264')
            rivet(32,31)
        elif kind=='MSECRET':
            d.polygon([(32,19),(44,31),(32,43),(20,31)],fill='#181820',outline='#cf8840')
            for i in (-5,0,5):line(32+i,27,32+i,35,'#38d5cf')
        else:
            bevel(10,13,44,37,'#0c1820')
            for i in range(3):
                y=18+i*9
                c=['#208848','#50e070','#c0ff98','#105030'][(t//2+i)%4]
                for h in range(4):
                    line(17,y+h+6,32,y+h,c);line(32,y+h,47,y+h+6,c)
        return im
    bevel(5,6,54,51,'#303346')
    bevel(9,9,46,45,'#0b111c','#10101c','#71717d')
    for x in (6,55):
        rail(x,6,4,50)
        for y in (8,28,47):bevel(x-1,y,6,5,'#606270')
    if kind=='MVENT':
        # Ventola retroilluminata con otto fasi di rotazione
        for radius,col in [(21,'#aa642b'),(20,'#462719'),(18,'#18131b'),(17,'#912409'),(15,'#ed5a0e'),(12,'#ffb32b')]:
            d.ellipse((32-radius,32-radius,32+radius,32+radius),fill=col)
        for k in range(6):
            a=math.pi*(k/3+t/24)
            def polar(radius,angle):
                return (round(32+radius*math.cos(a+angle)),round(32+radius*math.sin(a+angle)))
            d.polygon([polar(dist,angle) for dist,angle in [(4,0),(13,0),(17,.22),(16,.76),(6,.51)]],fill='#393340',outline='#1d1720')
            d.line([polar(5,.12),polar(13,.12),polar(15,.27)],fill='#997459')
        d.ellipse((27,27,37,37),fill='#30202a',outline='#ecad68')
        rivet(32,32)
        for y in (18,25,39,46):line(13,y,51,y,'#2a2330')
        return im
    # Due condotti in rame e camera di vetro con bolle, riflessi e manometro
    for x in (13,44):
        rail(x,10,7,43)
        for y in (13,42):
            bevel(x-1,y,9,7,'#704125','#fcbd6b')
            rivet(x+3,y+3)
    for x in range(22,42):
        for y in range(14,50):
            a=abs(x-31.5)
            v=int((1-a/11)*137+24*math.sin(y*.35-t*math.pi/4)+47)
            im.putpixel((x,y),(v//8,min(255,v+30),min(255,v+59)))
    for i in range(14):
        x=24+(i*7)%16;y=47-((3*i+t*(4 if i%2 else 8))%32)
        d.ellipse((x,y,x+2,y+2),outline='#92ffff')
    for x in (23,25,39):line(x,16,x,47,'#78efef' if x==25 else '#145477')
    for y in (9,46):rail(20,y,24,7)
    for y in (20,38):bevel(20,y,24,3,'#685442','#ffc47c')
    d.ellipse((24,23,39,38),fill='#181820',outline='#ffc675')
    d.ellipse((26,25,37,36),fill='#ead8ac')
    line(32,32,32+round(4*math.sin(t*math.pi/4)),26,'#ac1810')
    rivet(32,32)
    return im

def assets():
    pal=palette(); out={}; anim=''
    for k in ['MFLOOR','MROOF','MBRICK','MPULSE','MVENT','MBOX','MEXIT','MSECRET']:
        motion=k in ('MPULSE','MEXIT','MVENT')
        folder='flats' if k in ('MFLOOR','MROOF') else 'textures'
        if motion:anim+=f'texture {k}0\n'
        for t in range(8 if motion else 1):
            name=k+str(t) if motion else k
            if motion:anim+=f' pic {name} tics 5\n'
            buf=io.BytesIO()
            material(k,t).quantize(palette=pal,dither=Image.Dither.NONE).convert('RGB').save(buf,'PNG')
            out[f'{folder}/{name}.png']=buf.getvalue()
    out['animdefs.txt']=anim
    return out
