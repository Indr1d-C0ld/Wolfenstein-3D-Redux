"""Turntable for the two original 256x256 characters in the local sprite bank."""
from pathlib import Path
import sys,io,zipfile
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from fonderia009 import angles,dest
from officina import palette
pal=palette()
def font(n):
    return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
with zipfile.ZipFile(dest/'officina009.pk3') as z:
    frames=[]
    for n in range(96):
        angle=n//6
        im=Image.new('RGB',(800,410),'#11111e')
        d=ImageDraw.Draw(im)
        d.text((24,16),'FONDERIA   /   009',font=font(18),fill='#ffb456')
        d.text((777,16),f'VGA 256    /    VISTA  {angle+1:02} DI 16',font=font(18),fill='#9dede7',anchor='ra')
        for x,code,label,c in [(200,'F9ND','FONDITORE','#ffae52'),(600,'V9DT','VEDETTA','#62ffff')]:
            d.rectangle((x-177,57,x+177,355),'#162330',outline='#344656')
            for y in range(66,350,16):d.line((x-170,y,x+170,y),'#1c2a38')
            for u in range(x-160,x+161,16):d.line((u,64,u,346),'#1c2a38')
            d.ellipse((x-94,302,x+94,336),'#101020')
            seq='QQQQABCDEFGHIIJJKKLLMNOP' if x==200 else 'QQABCDEFGHIIJKLLMNOPABCD'
            frame=Image.open(io.BytesIO(z.read(f'sprites/{code}{seq[n%24]}{angles[angle]}.png')))
            im.paste(frame,(x-128,68),frame)
            d.text((x,382),label,font=font(19),anchor='mm',fill=c)
            for j in range(16):d.rectangle((x-95+j*12,340,x-87+j*12,343),c if j==angle else '#435061')
        frames.append(im.quantize(palette=pal,dither=Image.Dither.NONE))
frames[0].save(root/'analisi/009-nemici.gif',save_all=True,append_images=frames[1:],duration=90,loop=0,optimize=False)
