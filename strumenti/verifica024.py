from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from stanze024 import *
legal=set(map(tuple,palette))
sheet=Image.new('RGB',(768,768),'#36434b')
with zipfile.ZipFile(dest/'materiali024.pk3') as z:
    assert len(z.namelist())==99
    for i,name in enumerate(variants):
        _,p,_,count=table[name]
        frames=set()
        for j in range(count):
            buf=z.read('textures/'+slot(p,0,j)+'.png')
            frames.add(buf)
            im=Image.open(io.BytesIO(buf))
            assert im.size==(256,256) and im.mode=='RGBA'
            assert all(c[3] in (0,255) and (not c[3] or c[:3] in legal) for _,c in im.getcolors(65536))
            if j==count//2:sheet.paste(im,(i%3*256,i//3*256),im)
        print(name,len(frames))
        assert count==1 or len(frames)>1
for lang in ('it','en'):
    with zipfile.ZipFile(dest/f'stanze024-{lang}.pk3') as z:
        payload=z.read('maps/VGA024AA.wad')
        if lang=='it':reference=payload
        assert payload==reference
sheet.save(ROOT/'analisi/024-materiali.png')
