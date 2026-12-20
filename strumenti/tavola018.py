from pathlib import Path
import sys
from PIL import ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from ritratti018 import *
from restauro016 import walk
from pompe008 import pal
out=work/'tavola'
out.mkdir(exist_ok=True)
with zipfile.ZipFile(bank) as z:
    for n,(_,page,v,t) in table.items():
        if n[:4] not in heroes:continue
        for i in range(v):
            for f in range(t):
                name=slot(page,i,f)+'.png'
                (out/name).write_bytes(z.read('textures/'+name))
def frame(n,i=0,t=0):
    return Image.open(out/(slot(table[n][1],i,t)+'.png'))
def font(n):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
names=['GUARDIA','UFFICIALE','MITRAGLIERE','MUTANTE','CANE']
frames=[]
for i in range(64):
    img=Image.new('RGB',(960,318),'#141b25')
    draw=ImageDraw.Draw(img)
    for k,c in enumerate(heroes):
        x=[0,170,338,524,694][k]
        w=[170,168,186,170,266][k]
        draw.rectangle((x+3,4,x+w-4,267),fill='#384758')
        draw.text((x+w//2,283),names[k],anchor='ma',font=font(15),fill='#ffbb77')
        phase=(i*3//4)%24
        a=frame(c+walk[k][phase//6]+'1',i,phase%6)
        img.paste(a,(x+w//2-128,6),a)
    frames.append(img.quantize(palette=pal,dither=Image.Dither.NONE))
frames[0].save(root/'analisi/018-rotazioni.gif',save_all=True,append_images=frames[1:],duration=90,loop=0,optimize=False)
panel=Image.new('RGB',(1000,454),'#10171e')
draw=ImageDraw.Draw(panel)
for j,n in enumerate(['GARDA1','OFFIA1','SSWVW1','MTNTA1','DOGYA1']):
    x=j*200
    draw.text((x+100,13),names[j],anchor='ma',font=font(16),fill='#ffbe77')
    for row,a in enumerate((Image.open(root/'.re/017/tavola'/(slot(table[n][1])+'.png')),frame(n))):
        y=40+row*205
        top=a.getbbox()[1]
        a=a.crop((80,top,176,top+96)).resize((192,192),0)
        draw.rectangle((x+4,y,x+195,y+191),fill='#384758')
        panel.paste(a,(x+4,y),a)
        draw.text((x+9,y+6),['017','018'][row],font=font(13),fill='#ffeecc')
panel.save(root/'analisi/018-confronto.png')
