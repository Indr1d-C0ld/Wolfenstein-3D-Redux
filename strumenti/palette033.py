from pathlib import Path
import io,zipfile
from PIL import Image
root=Path(__file__).resolve().parents[1]
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
with zipfile.ZipFile(root/'mod/pk3/nebbia033.pk3') as z:
    names=[k for k in z.namelist() if k.endswith('.png')]
    assert len(names)==201
    for name in names:
        im=Image.open(io.BytesIO(z.read(name))).convert('RGBA')
        assert im.size==(256,256)
        pixels=im.getcolors(257)
        assert pixels and all(a==0 or (a==255 and (r,g,b) in colors) for _,(r,g,b,a) in pixels),name
    for i,count in [(188,16),*enumerate([16,24,32,1,16,32,32,32],194)]:
        frames={z.read(f'textures/R{i}00{j:02d}.png') for j in range(count)}
        print(i,len(frames),'unique frames')
        if i!=198:assert len(frames)==count
print('OK 201 PNG in DAC')
