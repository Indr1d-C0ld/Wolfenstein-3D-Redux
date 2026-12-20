"""Articulated hands, magazine seats and WL6 grip modelling, in native VGA."""
import io,zipfile
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter,maximum_filter
from scipy.spatial import cKDTree
import mani039 as m
from mani039 import pal,folder,counts,curve
from functools import partial
class Hand(m.Rig):
    fine=True
    def raster(self):
        z=self.depth
        mask=self.mat!=0
        # Smooth normals within the silhouette, never resample colour or alpha.
        field=gaussian_filter(np.where(mask,z,0),.94)/np.maximum(.001,gaussian_filter(mask.astype(float),.94))
        gy,gx=np.gradient(field)
        light=(.69+.38*gx+.58*gy)/np.sqrt(1+gx*gx+gy*gy)
        shade=np.clip(3+7.35*light-.67*np.clip(maximum_filter(z,5)-z-.6,0,7),0,11).astype(int)
        for i,r in enumerate((m.skin,m.sleeve,m.cloth,m.skin[2:]+[193,193]),1):
            area=self.mat==i
            self.colors[area]=np.take(r,shade[area])
        return self.colors

tree=cKDTree(pal[1:].astype(float))
def indices(im):
    a=np.asarray(im)
    out=np.zeros(a.shape[:2],np.uint16)
    mask=a[:,:,3]>0
    out[mask]=tree.query(a[mask,:3])[1]+1
    # Reserve zero for transparency. Retain true black separately in PNG output.
    out[mask & (a[:,:,:3].max(axis=2)==0)]=256
    return out

def grip(a,k):
    # Anchor to the upper thumb web, tracking the gun across recoil poses.
    skin=(a>=192)&(a<=218)
    yy,xx=np.nonzero(skin)
    if len(xx)<50 or k>1:return a
    x0=int(np.median(xx[yy<yy.min()+6]))
    y,x=np.mgrid[:256,:256];x-=x0;y-=yy.min()
    def pad(u,v,w,h,tilt):
        d=((x-u)/w)**2+((y-v-tilt*(x-u))/h)**2
        return np.maximum(0,1-d)**1.5
    if k==1:
        z=7*pad(12,21,19,10,.23)+4*pad(4,10,7,5,.65)+5*pad(27,30,13,11,-.46)
        for i in range(3):z+=3*pad(1-i,23+7*i,8,4,.52)
    else:
        z=6*pad(10,11,13,9,.25)+5*pad(22,17,11,12,.2)
        for i in range(3):z+=4*pad(i*5,10+i*5,5,4,-.54)
    gy,gx=np.gradient(z)
    a[skin]=np.clip(a[skin].astype(float)+2-2*gx[skin]-3*gy[skin]-.45*z[skin],192,219).round()
    return a

def reload(k,j,base):
    if j in (0,23):return base['A']
    t=j/23
    up=round(curve(t,(0,0),(.38,17),(.68,0),(1,0)))
    seat=round(curve(t,(0,0),(.56,0),(.68,7),(.85,0)))
    lift=curve(t,(0,0),(.44,71),(.61,84),(.68,76),(1,0))
    src=base['B' if 3<=j<=19 else 'A']
    y,x=np.mgrid[:256,:256]
    a=src[np.clip(y+up-seat,0,255),np.maximum(0,x-up-seat)].copy()
    u=round(54+lift*[0,.96,.8,.67][k]);v=267-round(lift)+[0,3,-2,4][k]
    if t<.69:
        # Rounded steel magazine lip or individual linked brass rounds.
        if k<3:
            w=7 if k==1 else 9
            a[v:v+42,u-w:u+w]=np.interp(np.arange(-w,w),[-w,-w+2,0,w-2,w],[31,22,27,29,31])
            a[v+38:v+42,u-w-1:u+w+1]=30
            if t<.54:
                for n,col in enumerate((61,64,59)):a[v-3+n:v-2+n,u-w+1:u+w-1]=col
        else:
            for n in range(7):
                b=u-n*6;h=v+n*n//2
                a[h:h+21,b:b+6]=[218,60,64,61,59,217]
                a[h+11:h+15,b:b+6]=[31,25,23,26,29,31]
    rig=Hand()
    def bone(p,q,r,e,mat=1):
        rig.segment((u+p[0],v+p[1]-96,p[2]),(u+q[0],v+q[1]-96,q[2]),r,e,mat)
    release=curve(t,(0,0),(.63,0),(.83,1))
    bone((-53,95,-1),(-17,41,0),23,15,2)
    bone((-23,48,0),(-19,41,0),16,16,3)
    bone((-17,36,0),(-16,18,0),14,11)
    for i in range(4):
        h=12+7*i
        bone((-16,h,2),(-5,h-2,4),5,4.35)
        bone((-5,h-2,4),(7-i+7*release,h-1-i*release,2),4.3,3.5-i*.19)
    bone((-22,26,4),(-16,13,7),8,6)
    bone((-16,13,7),(-2-9*release,9-5*release,8),6,4.3)
    bone((-6-9*release,10-5*release,11),(-3-9*release,9-5*release,11),2,1.7,4)
    hand=rig.raster()[:,:256]
    np.copyto(a[96:],hand,where=hand!=0)
    return a

def plates():
    with zipfile.ZipFile(folder/'pixel022.pk3') as z:
        for k in range(4):
            base={}
            for f in 'ABCDE':
                for j in range(1 if f=='A' else 6):
                    name=f'textures/W20{k}{f}{j:02}.png'
                    a=grip(indices(Image.open(io.BytesIO(z.read(name))).convert('RGBA')),k)
                    if j==0:base[f]=a
                    yield name,a
            if k:
                for j in range(24):yield f'textures/W20{k}R{j:02}.png',reload(k,j,base)
def frames(knife):
    knife=np.where(knife==256,233,knife).astype(np.uint8)
    for i,n in enumerate(counts,1):
        yield f'hand039{i}.bin',b''.join(m.render(i,j,Hand,partial(m.blade,knife=knife)).tobytes() for j in range(n))
def build():
    dst=folder/'presa040.pk3'
    with zipfile.ZipFile(dst.with_suffix('.tmp'),'w') as z:
        def write(key,data):z.writestr(zipfile.ZipInfo(key),data,compress_type=zipfile.ZIP_DEFLATED)
        for key,a in plates():
            if key.endswith('W200D04.png'):knife=a
            data=io.BytesIO()
            Image.fromarray(np.dstack((pal[a%256],(a!=0).astype('uint8')*255))).save(data,'PNG')
            write(key,data.getvalue())
        for key,data in frames(knife):write(key,data)
    dst.with_suffix('.tmp').replace(dst)
if __name__=='__main__':build()
