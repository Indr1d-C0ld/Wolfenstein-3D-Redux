from pathlib import Path
import sys,zipfile,io
from PIL import Image
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
from originali012 import source
dst=root/'analisi'
out=Image.new('RGB',(960,520))
for i,name in enumerate(('luce','blackout','ricarica','armadietto')):
    im=Image.open(dst/f'040-{name}.png')
    out.paste(im.crop((240,194,720,454)),(480*(i%2),260*(i//2)))
out.save(dst/'040-dettaglio.png')
out=Image.new('RGB',(960,720),(54,57,62))
for row,(k,key) in enumerate(enumerate(['KNIF','PISG','MCHG','CHGG'])):
    orig=source(key+'B0').resize((256,256),0)
    for col,name in enumerate((None,'pixel022','presa040')):
        if name:
            with zipfile.ZipFile(root/f'mod/pk3/{name}.pk3') as z:
                im=Image.open(io.BytesIO(z.read(f'textures/W20{k}B00.png'))).convert('RGBA')
        else:im=orig
        im=im.crop((48,166,208,256)).resize((320,180),0)
        out.paste(im,(col*320,row*180),im)
out.save(dst/'040-confronto.png')
