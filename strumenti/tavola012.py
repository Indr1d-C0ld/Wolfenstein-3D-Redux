"""Generate an offline, local comparison of source, remade and extended sprites."""
from pathlib import Path
import base64,sys,zipfile,io,json
from PIL import Image
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'mod'))
import originali012 as retro
import uniformi011 as modern
sheets=[]
def uri(im):
    stream=io.BytesIO()
    im.save(stream,'PNG',optimize=True)
    return 'data:image/png;base64,'+base64.b64encode(stream.getvalue()).decode()
with zipfile.ZipFile(retro.bank) as z,zipfile.ZipFile(modern.bank) as hi:
    assert z.testzip() is None and len(z.namelist())==432
    pal=set(zip(*[iter(retro.pal)]*3))
    for k in range(3):
        original=Image.new('RGBA',(8*64,5*64))
        classic=Image.new('RGBA',(16*64,9*64))
        remake=Image.new('RGBA',(16*256,9*256))
        for j in range(9):
            seen=set()
            for i,angle in enumerate(retro.angles):
                frame=chr(65+j)
                image=Image.open(io.BytesIO(z.read(f'sprites/{retro.codes[k]}{frame}{angle}.png')))
                seen.add(image.tobytes())
                assert all(c[3]==0 or c[:3] in pal for _,c in image.getcolors(4096))
                classic.paste(image,(i*64,j*64))
                second=Image.open(io.BytesIO(hi.read(f'sprites/{modern.codes[k]}{frame}{angle}.png')))
                remake.paste(second,(i*256,j*256))
                if i%2==0 and (j==0 or j%2):
                    row=(j+1)//2
                    ref=retro.source(retro.originals[k]+retro.letters[k][row]+str(i//2+1))
                    assert image.tobytes()==ref.tobytes()
                    original.paste(ref,(i//2*64,row*64))
            assert len(seen)==16
        sheets.append([uri(im) for im in (original,remake,classic)])
html=(root/'strumenti/tavola012.html').read_text().replace('/*SPRITES*/',json.dumps(sheets))
(root/'analisi/012-confronto.html').write_text(html)
print('120 pose base identiche ai pixel estratti, 312 intermedie, 16 viste per fase')
