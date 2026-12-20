"""Generate offline synchronized comparison strips from the playable banks."""
import sys
from pathlib import Path
from PIL import ImageDraw,ImageFont,ImageChops,ImageStat
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from bestiario015 import *
import bestiario014 as old
import remaster013 as soldiers
out=work/'tavola'
out.mkdir(parents=True,exist_ok=True)
def font(n):return ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',n)
def read(z,slot,i):
    return Image.open(io.BytesIO(z.read('sprites/'+slot.replace(' ','')+angles[i]+'.png')))
def previous(k,f):
    if k<14:return old.key(k,f)
    letter='BaCbDcEdFeGfHgIhJKLMNOYPZSTUVWX'[f]
    return (soldiers.extra if letter.islower() else soldiers.codes)[k-14]+letter.upper()
def strip(k,version,n):
    return out/f'{k}-{version}-{n}.png'
def render_row(k):
    anchor(k).save(out/f'{k}-ref.png')
    ghost=10<=k<14
    stats=[]
    for version in [14,15]:
        total=counts[k] if version==15 else old.counts[k] if k<14 else 31
        nwalk=(16 if version==15 else 8) if ghost else (24 if version==15 else 16)
        frames=[]
        with zipfile.ZipFile(bank if version==15 else old.bank if k<14 else soldiers.bank) as z:
            for f in range(total):
                row=Image.new('RGBA',(4096,256))
                slot=key(k,f) if version==15 else previous(k,f)
                for i in range(16):row.paste(read(z,slot,i),(256*i,0))
                row.save(strip(k,version,f),compress_level=1)
                if f<nwalk:frames.append(row.getchannel('A'))
        delta=[]
        for i,frame in enumerate(frames):
            prev=frames[i-1]
            dif=ImageChops.difference(frame,prev).histogram()[255]
            delta.append(200*dif/(frame.histogram()[255]+prev.histogram()[255]))
        stats.extend([sum(delta)/len(delta),max(delta)])
    return labels[k],stats
def board():
    sheet=Image.new('RGB',(1152,9*220+58),'#151c25')
    draw=ImageDraw.Draw(sheet)
    for i in range(2):
        for j,t in enumerate(['WL6','014','015']):
            draw.text((96+i*576+j*192,28),t,fill='#edb36f',font=font(18),anchor='mm')
    for pos,k in enumerate([14,15,16,*range(14)]):
        x,y=pos%2*576,54+pos//2*220
        draw.rectangle((x+4,y,x+570,y+186),fill='#364351')
        draw.text((x+288,y+202),labels[k].upper(),fill='#f8edd9',font=font(16),anchor='mm')
        for j in range(3):
            im=anchor(k) if j==0 else Image.open(strip(k,13+j,0)).crop((0,0,256,256))
            im=im.resize((182,182),0)
            sheet.paste(im,(x+6+j*192,y+2),im)
    sheet.save(root/'analisi/015-confronto.png')
if __name__=='__main__':
    with ProcessPoolExecutor(5) as pool:records=list(pool.map(render_row,range(17)))
    board()
    print('Variazione sagoma (%) | 014 media e massimo | 015 media e massimo')
    for label,values in records:print(label,*[round(x,2) for x in values])
    print('Medie per modello',*[round(sum(row[1][i] for row in records)/17,2) for i in range(4)])
