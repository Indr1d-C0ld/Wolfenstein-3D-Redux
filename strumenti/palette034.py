from pathlib import Path
import io,zipfile
from PIL import Image
root=Path(__file__).resolve().parents[1]
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
for key,n,size in [('clima034',58,256),('medaglie034',61,32)]:
    with zipfile.ZipFile(root/f'mod/pk3/{key}.pk3') as z:
        frames=set()
        assert len(z.namelist())==n
        for name in z.namelist():
            im=Image.open(io.BytesIO(z.read(name))).convert('RGBA')
            assert im.size==(size,size)
            pixels=im.getcolors(257)
            assert pixels and all(a==0 or (a==255 and (r,g,b) in colors) for _,(r,g,b,a) in pixels),name
            frames.add(im.tobytes())
        print(key,len(frames),'distinct frames on DAC')
        assert len(frames)==n
