"""Generate offline comparison strips from the final local PK3."""
import sys
from pathlib import Path
from PIL import ImageDraw,ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from bestiario014 import *
out=work/'tavola'
out.mkdir(exist_ok=True)
def font(n):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
def render_row(k):
    with zipfile.ZipFile(bank) as z:
        anchor(k).save(out/f'{k}-ref.png')
        for f in range(counts[k]):
            strip=Image.new('RGBA',(4096,256))
            for i,a in enumerate(angles):
                im=Image.open(io.BytesIO(z.read('sprites/'+key(k,f).replace(' ','')+a+'.png')))
                strip.paste(im,(i*256,0))
            strip.save(out/f'{k}-{f}.png',compress_level=1)
if __name__=='__main__':
    with ProcessPoolExecutor(5) as pool:list(pool.map(render_row,range(14)))
    board=Image.new('RGB',(1152,8*201+60),'#151c25')
    draw=ImageDraw.Draw(board)
    for i in range(2):
        for j,t in enumerate(['WL6','014','PROFILO']):
            draw.text((96+i*576+j*192,28),t,fill='#edb36f',font=font(18),anchor='mm')
    for k in range(14):
        x,y=k%2*576,54+k//2*222
        draw.rectangle((x+4,y,x+570,y+186),fill='#364351')
        draw.text((x+288,y+202),labels[k].upper(),fill='#f8edd9',font=font(16),anchor='mm')
        for j,i in enumerate([None,0,4]):
            im=anchor(k) if i is None else Image.open(out/f'{k}-0.png').crop((256*i,0,256*i+256,256))
            im=im.resize((182,182),0)
            board.paste(im,(x+6+j*192,y+2),im)
    board.crop((0,0,1152,1612)).save(root/'analisi/014-confronto.png')
