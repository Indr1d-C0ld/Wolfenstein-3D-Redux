"""Risorse originali per il renderer ECWolf. Nessuna lettura dei dati WL6."""
from PIL import Image,ImageDraw,ImageFont
import io,random

def png(im):
    stream=io.BytesIO()
    im.save(stream,'PNG')
    return stream.getvalue()

def font(size):
    return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',size)

def scritta(im,text,x,y,size,ink):
    f=font(size)
    d=ImageDraw.Draw(im)
    d.fontmode='1'
    d.text((x+1,y+1),text,font=f,anchor='mm',fill='#000038')
    d.text((x,y),text,font=f,anchor='mm',fill=ink)

def italiano():
    assets={}
    for name,title in [('M_OPTION','OPZIONI'),('M_CONTRL','COMANDI'),('M_CUSTOM','CONFIGURA'),('M_LOADGM','CARICA PARTITA'),('M_SAVEGM','SALVA PARTITA'),('M_HOWTGH','DIFFICOLTA\''),('GETPSYCH','PREPARATI!'),('PAUSED','PAUSA')]:
        w,h=(224,48) if name=='GETPSYCH' else (152,22)
        im=Image.new('RGBA',(w,h))
        d=ImageDraw.Draw(im)
        d.rectangle((0,0,w-1,h-1),fill='#181820',outline='#909098')
        d.line((2,h-3,w-3,h-3),fill='#ac1818')
        scritta(im,title,w//2,h//2-1,26 if h==48 else 15,'#fcfcfc')
        assets['graphics/'+name+'.png']=png(im)
    bar=Image.new('RGB',(196,11),'#380000')
    scritta(bar,'FRECCE scegli   INVIO apri   ESC indietro',98,5,7,'#fcfcac')
    assets['graphics/M_MCONTL.png']=png(bar)
    im=Image.new('RGB',(320,40),'#000088')
    d=ImageDraw.Draw(im)
    for x,end,label in [(9,42,'PIANO'),(42,99,'PUNTI'),(99,133,'VITE'),(133,165,''),(165,204,'SALUTE'),(204,240,'COLPI'),(240,249,''),(249,311,'')]:
        d.rectangle((x,4,end-1,36),outline='#5454fc')
        d.line((x,35,x,4,end-1,4),fill='#a8a8fc')
        if label: scritta(im,label,(x+end)//2,10,9,'#d4d4fc')
    assets['graphics/STBACK.png']=png(im)
    return assets

def stone():
    rng=random.Random(63)
    im=Image.new('RGB',(64,64))
    for y in range(64):
        for x in range(64):
            u,v=x%32,y%32
            c=84+rng.randrange(-5,6)+(x//32-y//32)*4
            if u==0 or v==0: c=40
            elif u==1 or v==1: c=106
            elif u==31 or v==31: c=66
            if (u in (4,27) and v in (4,27)): c=124
            im.putpixel((x,y),(c,c,c+4))
    return png(im)
