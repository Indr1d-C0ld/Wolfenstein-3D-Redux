from pathlib import Path
from PIL import Image
import zipfile,io,wave
root=Path(__file__).resolve().parents[1]
pal=(root/'.re/run/lab/gamepal.dac').read_bytes()
colors=set(zip(*[iter(v*255//63 for v in pal)]*3))
with zipfile.ZipFile(root/'mod/pk3/materiali036.pk3') as z:
    names=[k for k in z.namelist() if k.endswith('.png')]
    assert len(names)==42
    for name in names:
        im=Image.open(io.BytesIO(z.read(name))).convert('RGBA')
        assert im.size==((256,256) if name.startswith("textures/R") else (64,64))
        pixels=im.getcolors(257)
        assert pixels and all(a==0 or (a==255 and (r,g,b) in colors) for _,(r,g,b,a) in pixels),name
    for i,n in [(227,16),(231,16)]:
        frames={z.read(f'textures/R{i}00{j:02d}.png') for j in range(n)}
        print(i,len(frames),'distinct frames')
    for i in range(3):
        with wave.open(io.BytesIO(z.read(f'sounds/CUT36{i}.wav'))) as w:
            assert w.getnchannels()==1 and w.getframerate()==22050 and w.getnframes()>10000
    print('OK 40 RGBA 256x256 and 2 fallback 64x64 on DAC and 3 PCM')
