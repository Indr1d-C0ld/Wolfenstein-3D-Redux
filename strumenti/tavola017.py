"""Generate the comparison from the local game archives."""
from pathlib import Path
import sys
from PIL import ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from incisione017 import work, bank, old, Image, zipfile, slot, table
from restauro016 import source
out=work/'tavola'
out.mkdir(parents=True,exist_ok=True)
with zipfile.ZipFile(bank) as z:
    for kind,page,v,t in table.values():
        if kind!=2:continue
        for i in range(v):
            for f in range(t):
                name=slot(page,i,f)+'.png'
                (out/name).write_bytes(z.read('textures/'+name))
prev=root/'.re/016/tavola'
assert (prev/'dati.js').exists(),'Eseguire prima strumenti/tavola016.py'
panel=Image.new('RGB',(888,636),'#10171e')
draw=ImageDraw.Draw(panel)
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',17)
for j,title in enumerate(['WL6 · ORIGINALE','016 · RESTAURO','017 · DETTAGLIO']):
    x=18+290*j
    draw.text((x,15),title,font=font,fill='#ffbd78' if j==2 else '#d3dee6')
    for r,(n,top) in enumerate([('GARDA1',54),('OFFIA1',45),('SSWVW1',26)]):
        name=slot(table[n][1])+'.png'
        img=source(n).resize((256,256),0) if not j else Image.open((prev if j==1 else out)/name)
        img=img.crop((60,top,196,top+92)).resize((272,184),0)
        y=48+192*r
        draw.rectangle((x,y,x+271,y+183),fill='#384758')
        panel.paste(img,(x,y),img)
panel.save(root/'analisi/017-confronto.png')
