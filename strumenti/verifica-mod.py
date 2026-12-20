from pathlib import Path
from PIL import Image,ImageChops
from zipfile import ZipFile
from hashlib import sha256
import json
root=Path(__file__).resolve().parents[1]
run=root/'.re'
pal=(run/'run/lab/gamepal.dac').read_bytes()
assert sha256(pal).hexdigest()=='9c6d75cf32e883cc936374b718b0d628e9cf449cecaa32c1415f2877aefe1670'
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
for name in ['lanterne','italiano']:
    p=root/'mod/pk3'/(name+'.pk3')
    with ZipFile(p) as z:
        assert z.testzip() is None
        if name=='italiano':
            for n in ['HELPART']+['ENDART'+str(i) for i in range(1,7)]:
                t=z.read(n+'.txt')
                assert t.startswith(b'^P') and t.endswith(b'^E\r\n\0') and t.isascii()
        print(p.name,len(z.namelist()),'risorse',sha256(p.read_bytes()).hexdigest())
print('Stringhe italiane',len(json.loads((root/'mod/italiano.json').read_text())))
def diff(a,b,rect):
    return sum(c for c,v in ImageChops.difference(a,b).crop(rect).getcolors(1000000) if v!=(0,0,0))
for lang,title in [('it','Sala delle lanterne'),('en','Lantern Hall')]:
    images=[]
    for mode in ['base','MEL01','MEL02','MEL03']:
        f=run/(lang+'-'+mode)
        log=f.with_suffix('.log').read_text()
        assert ('italiano.pk3' in log)==(lang=='it')
        assert ('lanterne.pk3' in log)==(mode!='base')
        assert 'Frame ' in log and (mode=='base' or mode+' - '+title in log)
        im=Image.open(f.with_suffix('.bmp')).convert('RGB')
        assert im.size==(640,400)
        vals=im.getcolors(1000000)
        out=sum(n for n,v in vals if v not in colors)
        print(lang,mode,len(vals),'colori, pixel fuori palette',out)
        assert not out
        images.append(im)
    menu,base,shade,stone=images
    for a,b in [(base,shade),(shade,stone)]:
        scene=diff(a,b,(16,8,624,312))
        hud=diff(a,b,(0,320,262,400))+diff(a,b,(332,320,640,400))
        print('Pixel modificati nella scena',scene,'HUD escluso ritratto animato',hud)
        assert scene>1000 and not hud
