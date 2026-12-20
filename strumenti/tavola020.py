"""QA of recovered samples, VGA ramps and combat resources. Export the local viewer."""
from pathlib import Path
import sys,json
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'mod'))
from armi020 import *
from PIL import ImageFont
from pompe008 import pal
out=work/'tavola'
out.mkdir(exist_ok=True)
data=[]
legal=set(map(tuple,palette))
frames={}
with zipfile.ZipFile(bank) as z:
    assert len(z.namelist())==154
    for k,c in enumerate(codes):
        seq=[]
        for f in ('ABCDE' if not k else 'ABCDER'):
            ref=c+('A' if f=='R' else f)+'0'
            orig=source(ref)
            orig.resize((256,256),0).save(out/(ref+'.png'))
            count={'A':1,'R':18}.get(f,6)
            for j in range(count):
                fn=name(k,f,j)+'.png'
                buf=z.read('textures/'+fn)
                (out/fn).write_bytes(buf)
                im=Image.open(io.BytesIO(buf))
                assert im.size==(256,256) and im.mode=='RGBA'
                assert all(a[3] in (0,255) and (not a[3] or a[:3] in legal) for _,a in im.getcolors(65536))
                if not j and f!='R':
                    assert np.array_equal(np.asarray(im)[2::4,2::4],np.asarray(orig)),ref
                    assert np.array_equal(np.asarray(im)[:,:,3],repeat(np.asarray(orig)[:,:,3])),ref
                frames[k,f,j]=im
                action='riposo' if f=='A' else 'ricarica' if f=='R' else 'affondo' if not k else 'sparo'
                seq.append([action,ref,j,fn,ref+'.png'])
        if k:
            assert all(np.array_equal(frames[k,'R',j],frames[k,'A',0]) for j in (0,17))
        data.append([labels[k],seq])
print(len(frames),'fotogrammi VGA, 20 pose WL6 recuperate')
(out/'dati.js').write_text('const data='+json.dumps(data)+';')
font=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf',15)
def tile(k,f,j):
    a=frames[k,f,j].crop((12,102,244,256)).resize((464,308),0)
    bg=Image.new('RGB',(464,308),'#354559')
    bg.paste(a,(0,0),a)
    return bg
anim=[]
for i in range(46):
    img=Image.new('RGB',(952,706),'#111b27')
    d=ImageDraw.Draw(img)
    for k in range(4):
        x=8+472*(k%2);y=350*(k//2)
        d.text((x+1,y+11),labels[k].upper(),font=font,fill='#ffc17c')
        f,j='A',0
        if 3<=i<27:f,j='BCDE'[(i-3)//6],(i-3)%6
        if k and i>=28:f,j='R',i-28
        label='RIPOSO' if f=='A' else 'RICARICA' if f=='R' else 'AFFONDO' if not k else 'SPARO'
        d.text((x+462,y+11),label,font=font,fill='#c0d8e6',anchor='ra')
        img.paste(tile(k,f,j),(x,y+35))
    anim.append(img.quantize(palette=pal,dither=Image.Dither.NONE))
anim[0].save(ROOT/'analisi/020-armi.gif',save_all=True,append_images=anim[1:],duration=[65]*28+[100]*18,loop=0,optimize=False)
