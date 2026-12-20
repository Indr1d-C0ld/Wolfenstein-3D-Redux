"""Anteprima degli sprite originali. Stessi PNG usati da ECWolf."""
from pathlib import Path
import zipfile,io,sys
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from officina import palette
pal=palette()
def font(n):
    return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
with zipfile.ZipFile(root/'mod/pk3/PUMP008A-it.pk3') as z:
    sprites={p.split('/')[-1][:-4]:Image.open(io.BytesIO(z.read(p))).convert('RGBA') for p in z.namelist() if p.startswith('sprites/')}
frames=[]
for i in range(64):
    im=Image.new('RGB',(800,418),'#11111e')
    d=ImageDraw.Draw(im)
    d.text((24,16),'OFFICINA   /   008',font=font(18),fill='#ffb456')
    d.text((777,16),'SALA POMPE     •     VGA 256',font=font(18),fill='#9dede7',anchor='ra')
    angle=(i//8+1)
    for x,code,pose,label in [(200,'PMPX',i%8,'POMPA  01'),(600,'DRLX',i%16,'UNITÀ  DI  PROVA')]:
        d.rectangle((x-177,57,x+177,365),'#162330',outline='#344656')
        for y in range(70,357,16):d.line((x-170,y,x+170,y),'#1c2a38')
        for u in range(x-160,x+161,16):d.line((u,64,u,356),'#1c2a38')
        d.ellipse((x-103,309,x+103,343),'#101020')
        frame=sprites[code+chr(65+pose)+str(angle)].resize((256,256),Image.Resampling.NEAREST)
        im.paste(frame,(x-128,73),frame)
        d.text((x,389),label,font=font(16),anchor='mm',fill='#dbdfdd')
        for j in range(8):d.rectangle((x-63+j*16,348,x-51+j*16,351),'#ffa349' if j==angle-1 else '#435061')
    frames.append(im.quantize(palette=pal,dither=Image.Dither.NONE))
frames[0].save(root/'analisi/008-sprite.gif',save_all=True,append_images=frames[1:],duration=110,loop=0,optimize=False)
