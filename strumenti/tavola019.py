"""Export the real PK3 subframes for comparison, with no interpolation in the viewer."""
from pathlib import Path
import sys,json
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from gesti019 import *
from PIL import ImageFont
from pompe008 import pal
out=work/'tavola'
out.mkdir(exist_ok=True)
data=[]
with zipfile.ZipFile(bank) as z:
    for k,c in enumerate(heroes):
        seq=[]
        for f in cycles[k]+react[k]:
            n=key(k,f)
            _,p,_,count=table[n]
            label=clips[n][1]
            if k==4 and f=='H':label='caduta'
            if k==3 and f=='F':label='riarmo'
            if label=='fuoco':label='sparo e rinculo'
            if label=='carica':label='ricarica'
            if label=='urto':label='reazione'
            for j in range(count):
                path=slot(p,0,j)+'.png'
                (out/path).write_bytes(z.read('textures/'+path))
                seq.append([label,n,j,path,slot(p)+'.png'])
        data.append([labels[k],seq])
(out/'dati.js').write_text('const data='+json.dumps(data)+';')
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',14)
frames=[]
for i in range(48):
    im=Image.new('RGB',(960,320),'#141b25')
    draw=ImageDraw.Draw(im)
    for k,(label,seq) in enumerate(data):
        x=[0,170,338,524,694][k]
        w=[170,168,186,170,266][k]
        draw.rectangle((x+3,4,x+w-4,267),fill='#384758')
        state,_,_,file,_=seq[i*len(seq)//48]
        a=Image.open(out/file)
        im.paste(a,(x+w//2-128,6),a)
        for y,s,col in [(275,label.upper(),'#ffbb77'),(295,state,'#c7dce6')]:
            draw.text((x+w//2,y),s,anchor='ma',font=font,fill=col)
    frames.append(im.quantize(palette=pal,dither=Image.Dither.NONE))
frames[0].save(ROOT/'analisi/019-gesti.gif',save_all=True,append_images=frames[1:],duration=100,loop=0,optimize=False)
