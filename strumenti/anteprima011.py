"""Rotating plate from the actual PK3. Deliberately slower than live play."""
import sys,zipfile,io
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from uniformi011 import bank,codes,angles
from officina import palette
pal=palette()
def font(n):
    return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
with zipfile.ZipFile(bank) as z:
    frames=[]
    for n in range(128):
        im=Image.new('RGB',(888,410),'#10141c')
        d=ImageDraw.Draw(im)
        angle=(n//8)%16
        d.text((24,16),'OFFICINA   /   011',font=font(18),fill='#ffc27a')
        d.text((864,16),f'UNIFORMI    /    VISTA  {angle+1:02} DI 16',font=font(18),fill='#dfdfdf',anchor='ra')
        for k,code in enumerate(codes):
            x=158+286*k
            d.rectangle((x-135,55,x+135,391),'#29313a',outline='#485360')
            for j in range(12):
                y=74+22*j
                d.line((x-128,y,x-117 if j%3 else x-108,y),'#777a79')
                d.line((x+128,y,x+117 if j%3 else x+108,y),'#777a79')
            d.ellipse((x-57,309,x+57,325),'#141622')
            seq=['AAAABCDEFGHIBCDEFGHIJKLMNOPPAAAA','AAAAAAABCDEFGHIIJKLMNOPPAAAAAAAA','AAAABCDEFGHIBCDEFGHIJKLMNOPMNOPA'][k]
            pose=seq[n%len(seq)]
            im2=Image.open(io.BytesIO(z.read(f'sprites/{code}{pose}{angles[angle]}.png')))
            im.paste(im2,(x-128,63),im2)
            d.text((x,359),['GUARDIA','UFFICIALE','MITRAGLIERE'][k],font=font(18),fill=['#ffbb77','#e6e6e6','#8cbbff'][k],anchor='mm')
            for j in range(16):
                d.rectangle((x-95+j*12,378,x-87+j*12,381),'#ffa349' if j==angle else '#536071')
        frames.append(im.quantize(palette=pal,dither=Image.Dither.NONE))
frames[0].save(root/'analisi/011-uniformi.gif',save_all=True,append_images=frames[1:],duration=90,loop=0,optimize=False)
