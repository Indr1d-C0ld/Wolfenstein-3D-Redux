"""Publish local comparison assets from the game bank, without bundling WL6 in the sources."""
from pathlib import Path
import sys,json
from PIL import ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from restauro016 import *
out=work/'tavola'
out.mkdir(exist_ok=True)
labels=['Guardia','Ufficiale','Mitragliere','Mutante','Cane','Hans','Gretel','Schabbs','Giftmacher','Fettgesicht','Sosia','Corazza','Fase finale','Blinky','Pinky','Clyde','Inky']
with zipfile.ZipFile(bank) as z:
    for name in z.namelist():
        (out/Path(name).name).write_bytes(z.read(name))
records=[]
for k,code in enumerate(cast):
    poses=[code+c+('1' if k<5 else '0') for c in walk[k]]
    records.append(['Movimento',labels[k],poses])
    for n,(kind,id_,v,t) in table.items():
        if n.startswith(code) and n not in poses:
            records.append(['Pose singole',labels[k]+' · '+n,[n]])
for n,(kind,id_,v,t) in table.items():
    if kind!=2:records.append(['Oggetti' if kind else 'Pareti e porte',n+(' · animazione' if t>1 else ''),[n]])
    for i in range(0,v,4):
        ref=wall(id_) if not kind else source(n if v==1 else n[:5]+str(1+i//4))
        ref.save(out/f'base{id_}-{i}.png')
(out/'dati.js').write_text('const data='+json.dumps(table)+', entries='+json.dumps(records)+';')
def font(n):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
def get(n,v=0,t=0):return Image.open(out/(slot(table[n][1],v,t)+'.png'))
def panel():
    im=Image.new('RGB',(888,358),'#131a23')
    d=ImageDraw.Draw(im)
    for j,title in enumerate(['WL6 ×4','016 · RESTAURO','016 · ROTAZIONE']):
        x=24+j*286
        d.text((x,19),title,font=font(17),fill='#f2be78')
        d.rectangle((x,56,x+267,324),fill='#364454')
    return im
frames=[]
for i in range(96):
    im=panel();d=ImageDraw.Draw(im)
    n='GARD'+walk[0][i%24//6]+'1'
    yaw=i//3
    for j,sprite in enumerate([source(n).resize((256,256),0),get(n,0,i%6),get(n,yaw,i%6)]):
        im.paste(sprite,(30+286*j,62),sprite)
    d.text((24,332),'GUARDIA    /    PASSO',font=font(13),fill='#cfdae0')
    d.text((863,332),f'{yaw*11.25:g}°',font=font(13),fill='#cfdae0',anchor='ra')
    frames.append(im.quantize(palette=__import__('pompe008').pal,dither=Image.Dither.NONE))
frames[0].save(root/'analisi/016-guardia.gif',save_all=True,append_images=frames[1:],duration=80,loop=0,optimize=False)
Image.open(work/'prova0-06.bmp').save(root/'analisi/016-chiostro.png')
