from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from pixel022 import *
from PIL import ImageDraw,ImageFont
out=Image.new('RGB',(960,628),'#141b25')
d=ImageDraw.Draw(out)
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',16)
with zipfile.ZipFile(before) as a,zipfile.ZipFile(bank) as b:
    legal=set(map(tuple,palette))
    assert len(b.namelist())==154 and set(a.namelist())==set(b.namelist())
    for fname in b.namelist():
        im=Image.open(io.BytesIO(b.read(fname)))
        assert im.size==(256,256) and im.mode=='RGBA'
        assert all(c[3] in (0,255) and (not c[3] or c[:3] in legal) for _,c in im.getcolors(65536))
    for k,c in enumerate(codes):
        for f in 'ABCDE':
            fname='textures/'+name(k,f,0)+'.png'
            ref=repeat(np.array(source(c+f+'0')))
            new=np.asarray(Image.open(io.BytesIO(b.read(fname))))
            assert np.array_equal(new[:,:,3],ref[:,:,3])
            assert (new==ref).all(2).reshape(64,4,64,4).any(axis=(1,3)).all()
    for j,title in enumerate(['WL6 · ORIGINALE','020–021','022 · PIXEL ART']):
        x=10+j*316
        d.text((x+1,13),title,fill='#ffbd78' if j==2 else '#d3dee6',font=font)
        for i,k in enumerate([3,1,2,0]):
            f='B' if k else 'D'
            fn='textures/'+name(k,f,0)+'.png'
            im=source(codes[k]+f+'0').resize((256,256),0) if not j else Image.open(io.BytesIO((a if j==1 else b).read(fn)))
            y=44+145*i
            top=[186,156,182,156][i]
            h=68
            cx=128 if k else 158
            im=im.crop((cx-76,top,cx+76,top+h)).resize((304,136),0)
            d.rectangle((x,y,x+303,y+135),fill='#384758')
            out.paste(im,(x,y),im)
out.save(ROOT/'analisi/022-confronto.png')
# The 020 viewer has timings for all original poses and reconstructed cells.
viewer=work/'tavola'
viewer.mkdir(exist_ok=True)
original=ROOT/'.re/020/tavola'
(viewer/'dati.js').write_bytes((original/'dati.js').read_bytes())
for p in original.glob('*.png'):
    (viewer/p.name).write_bytes(p.read_bytes())
with zipfile.ZipFile(bank) as z:
    for fn in z.namelist():
        (viewer/('new-'+Path(fn).name)).write_bytes(z.read(fn))
