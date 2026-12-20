from pathlib import Path
from PIL import Image,ImageChops
from hashlib import sha256
root=Path(__file__).resolve().parents[1]/'.re'
p=(root/'run/lab/gamepal.dac').read_bytes()
assert sha256(p).hexdigest()=='9c6d75cf32e883cc936374b718b0d628e9cf449cecaa32c1415f2877aefe1670'
pal=set(zip(*[iter(v*255//63 for v in p)]*3))
def frame(name):
    im=Image.open(root/name).convert('RGB')
    assert im.size==(640,400)
    assert all(c in pal for _,c in im.getcolors(100000))
    return im
def delta(a,b,rect):
    return sum(n for n,v in ImageChops.difference(a,b).crop(rect).getcolors(1000000) if v!=(0,0,0))
for a,b in [('web004A.png','web004R.png'),('web004A.png','web004B.png'),('web004B.png','web004O.png'),('web004A.png','web004D.png'),('LAB004A.bmp','LAB004B.bmp')]:
    x,y=frame(a),frame(b)
    scene=delta(x,y,(0,0,640,320))
    hud=delta(x,y,(0,320,640,400))
    if a.startswith('LAB'):hud-=delta(x,y,(262,320,332,400))
    print(a,b,'scena',scene,'HUD',hud)
    assert hud==0 and (scene==0 if b.endswith('R.png') else scene>0)
for i in [42,43]:frame('web'+str(i)+'.png')
print('9 immagini RGB 640x400 in palette')
