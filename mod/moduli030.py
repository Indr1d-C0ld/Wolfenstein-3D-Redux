"""Small indexed industrial assemblies over the restored WL6 brick and steel."""
from pathlib import Path
import math,io,zipfile
import numpy as np
from scipy.spatial import cKDTree
from PIL import Image
root=Path(__file__).resolve().parents[1]
pal=np.frombuffer((root/'.re/run/lab/gamepal.dac').read_bytes(),dtype=np.uint8).reshape(-1,3).astype(int)*255//63
tree=cKDTree(pal)
y,x=np.mgrid[:128,:128]
rng=np.random.default_rng(30)
grain=rng.normal(0,3,(64,64)).repeat(2,0).repeat(2,1)
def assembly(k,t,base,finish=None):
    rgb=base.astype(float)*.70
    def fill(mask,l,tone=(1,1,1)):
        v=(l+grain)[...,None]*tone
        rgb[mask]=v[mask]
    iron=(.83,.93,1);brass=(1,.73,.38);copper=(1,.50,.29)
    def ring(cx,cy,r,w,metal):
        dx=x-cx;dy=y-cy;d=np.hypot(dx,dy);u=(d-r+w)/w
        z=np.sqrt(np.clip(1-(2*u-1)**2,0,1))
        fill((u>=0)&(u<=1),42+72*z-(dx+dy)*55/r+60*(abs(u-.29)<.08),metal)
    def bolt(cx,cy):
        d=(x-cx)**2+(y-cy)**2
        fill(d<=10,19)
        fill(d<=5,120-32*(x-cx+y-cy),iron)
    def pipe(cx,r,metal):
        u=(x-cx)/r
        fill((u>.5)&(u<1.6),20)
        def tube(z,mask):
            v=46+92*np.sqrt(np.maximum(0,1-z*z))-48*z+52*(abs(z+.43)<.11)
            fill((abs(z)<=1)&mask,v,metal)
        tube(u,y>=0)
        for h in (19,103):
            tube((x-cx)/(r+4),abs(y-h)<=5)
            fill((abs(y-h)==5)&(abs(x-cx)<=r+4),105-(y-h)*15,iron)
            bolt(cx+1,h)
    def well(cx,cy,r):
        d=np.hypot(x-cx,y-cy)
        fill(np.hypot(x-cx-4,y-cy-5)<r+3,17)
        fill(d<=r,15+(y-cy)*.28)
        ring(cx,cy,r,9,iron)
        for i in range(8):
            a=math.tau*i/8
            bolt(round(cx+(r-4)*math.cos(a)),round(cy+(r-4)*math.sin(a)))
    if k==0:
        pipe(24,12,iron);pipe(62,16,copper);pipe(99,8,brass)
        well(61,62,27)
        ring(61,62,20,6,(1,.20,.14))
        for i in range(3):
            a=i*math.tau/3+.4
            u=(x-61)*math.cos(a)+(y-62)*math.sin(a)
            v=(y-62)*math.cos(a)-(x-61)*math.sin(a)
            fill((u>=0)&(u<17)&(abs(v)<2.6),158-v*37,(1,.22,.13))
        ring(61,62,7,6,brass)
    if k==1:
        well(63,63,54)
        d=np.hypot(x-63,y-63)
        theta=np.arctan2(y-63,x-63)
        q=(theta-t/6+d*.013)%(math.tau/6)
        fill((d<44)&(q<.74),50+88*q+38*np.cos(theta+1)+36*(q<.08)+15*(d>40),iron)
        ring(63,63,14,12,brass);bolt(63,63)
    if k==2:
        pipe(21,8,copper);pipe(104,9,iron)
        well(63,59,39)
        dx=x-63;dy=y-59;d=np.hypot(dx,dy)
        a=np.arctan2(dy,dx)
        heat=.82+.13*math.sin(2*t)+.05*math.sin(3*t)
        fill(d<30,(258-d*3+32*np.sin(3*a+t)*np.sin(.12*d))*heat,(1,.42,.08))
        fill(d<19,(280-3*d+25*np.cos(a*4+t))*heat,(1,.80,.24))
        fill(d<10,260*heat,(1,1,.71))
        ring(63,59,31,4,copper)
        for i in range(6):
            v=(t/math.tau+i/6)%1
            fill((x-int(61+16*math.cos(3*i+v)))**2+(y-int(76-34*v))**2<=2,255,(1,1,.87))
    if k==3:
        pipe(18,6,iron);pipe(111,6,iron)
        for cx in (49,79):
            u=(x-cx)/10
            fill((abs(u)<1.4)&(abs(y-63)<44),25)
            glow=.76+.17*math.sin(t+(cx-49)*.03)
            fill((abs(u)<=1)&(abs(y-63)<37),(268-123*u*u+25*(u<0))*glow,(.47,1,1.08))
            for h in (24,102):
                fill((abs(u)<1.5)&(abs(y-h)<7),135-45*u*u-28*u-(y-h)*4,iron)
                bolt(cx,h)
    if finish is not None:finish(k,t,rgb)
    idx=tree.query(np.clip(rgb,0,255))[1]
    return Image.fromarray(pal[idx].astype(np.uint8)).resize((256,256),0)
def generate():
    parts={}
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as z:
        for i in range(4):
            page=[32,28,0,28][i]
            src=Image.open(io.BytesIO(z.read(f'textures/R{page:03d}0000.png'))).convert('RGB')
            for j in range(1 if i==0 else 16):
                im=assembly(i,math.tau*j/16,np.asarray(src)[::2,::2])
                buf=io.BytesIO();im.save(buf,'PNG')
                parts[f'textures/R{170+i:03d}00{j:02d}.png']=buf.getvalue()
                if not j:
                    buf=io.BytesIO();im.resize((64,64),0).save(buf,'PNG')
                    parts[f'textures/IND30{i}.png']=buf.getvalue()
    with zipfile.ZipFile(root/'mod/pk3/moduli030.pk3','w') as z:
        for key,data in parts.items():z.writestr(zipfile.ZipInfo(key),data)
if __name__=='__main__':generate()
