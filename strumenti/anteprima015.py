"""Uniform-rate preview from the actual bank, with slowed time for inspection."""
from tavola015 import *
from officina import palette
p=palette()
frames=[]
for n in range(96):
    im=Image.new('RGB',(888,388),'#101721')
    d=ImageDraw.Draw(im)
    d.text((24,16),'OFFICINA    /    015',font=font(18),fill='#ffc27a')
    angle=(n//6)%16
    d.text((864,16),f'BESTIARIO    /    VISTA  {angle+1:02} DI 16',font=font(18),fill='#dfdfdf',anchor='ra')
    for j,k in enumerate([14,2,0]):
        x=158+286*j
        d.rectangle((x-135,55,x+135,370),'#30394a',outline='#495465')
        for h in range(10):
            y=76+25*h
            d.line((x-128,y,x-116,y),'#667588')
        d.ellipse((x-61,311,x+61,324),'#141622')
        obj=Image.open(strip(k,15,n%24)).crop((angle*256,0,angle*256+256,256))
        im.paste(obj,(x-128,63),obj)
        d.text((x,346),labels[k].upper(),font=font(18),fill='#f6d5aa',anchor='mm')
    frames.append(im.quantize(palette=p,dither=Image.Dither.NONE))
frames[0].save(root/'analisi/015-passo.gif',save_all=True,append_images=frames[1:],duration=70,loop=0,optimize=False)
