"""Small articulated hand rigs baked into ECWolf's original VGA index space."""
from pathlib import Path
import math,io,zipfile
import numpy as np
from PIL import Image,ImageDraw
from scipy.ndimage import maximum_filter
from scipy.spatial import cKDTree
root=Path(__file__).resolve().parents[1]
folder=root/'mod/pk3'
dac=np.frombuffer((root/'.re/run/lab/gamepal.dac').read_bytes(),dtype=np.uint8).reshape(256,3)
pal=(dac.astype(int)*255//63).astype('uint8')
counts=(18,16,20,18,12,16,10,16)
with zipfile.ZipFile(folder/'pixel022.pk3') as z:
    knife=np.array(Image.open(io.BytesIO(z.read('textures/W200D04.png'))).convert('RGBA'))
ks=cKDTree(pal[1:].astype(float)).query(knife[:,:,:3])[1]+1
knife=np.where(knife[:,:,3],ks,0).astype('uint8')
skin=[222,218,215,212,210,207,204,202,200,198,195,193]
sleeve=[233,31,29,28,26,25,24,23,22,21,19,18]
cloth=[233,31,30,29,28,27,26,25,24,23,22,21]
def smooth(t):
    t=min(1.,max(0.,t))
    return t*t*(3-2*t)
def curve(t,*keys):
    for (a,x),(b,y) in zip(keys,keys[1:]):
        if t<=b:return x+(y-x)*smooth((t-a)/(b-a))
    return keys[-1][1]
class Rig:
    def __init__(self):
        self.depth=np.full((160,320),-1000.)
        self.mat=np.zeros((160,320),np.uint8)
        self.colors=np.zeros((160,320),np.uint8)
    def segment(self,p,q,r,end,mat):
        # Tapered capsule with an orthographic depth buffer. Forearm and
        # phalanges pivot independently, including flexion away from camera.
        p,q=map(np.asarray,(p,q))
        d=q-p
        m=int(max(r,end)+2)
        x0,y0=np.maximum(0,np.minimum(p[:2],q[:2]).astype(int)-m)
        x1,y1=np.minimum([320,160],np.maximum(p[:2],q[:2]).astype(int)+m)
        if x1<=x0 or y1<=y0:return
        y,x=np.mgrid[y0:y1,x0:x1]
        a=x-p[0];b=y-p[1]
        dot=a*d[0]+b*d[1]
        span=d[0]**2+d[1]**2
        t=np.clip(dot/max(.01,span),0,1)
        radius=r+(end-r)*t
        h=np.sqrt(np.maximum(0,radius**2-(a-d[0]*t)**2-(b-d[1]*t)**2))
        t=np.clip(t+h*d[2]/math.sqrt(max(.01,span*(span+d[2]**2))),0,1)
        h2=(r+(end-r)*t)**2-(a-d[0]*t)**2-(b-d[1]*t)**2
        z=p[2]+t*d[2]+np.sqrt(np.maximum(0,h2))
        tile=self.depth[y0:y1,x0:x1]
        mask=(h2>=0)&(z>tile)
        tile[mask]=z[mask];self.mat[y0:y1,x0:x1][mask]=mat
    def hand(self,x,y,side,roll,curl,spread=1,pinch=0,size=1):
        fine=getattr(self,"fine",False)
        a=math.radians(roll);c=math.cos(a);s=math.sin(a)
        def pt(u,v,z):
            return (x+size*(side*u*c-v*s),y+size*(side*u*s+v*c),z*size)
        def seg(p,q,r,e,m=1):self.segment(pt(*p),pt(*q),r*size,e*size,m)
        seg((0,8,0),(6,108,15),11,23,2)
        seg((0,9,0),(1,15,1),12.5,13,2)
        seg((0,5,0),(0,10,0),12.5,12,3)
        seg((0,6,0),(0,-14,0),9,10.6)
        seg((-6,-8,0),(7,-17,0),7,6)
        seg((-6,1,1),(-7,-15,3),4.6,6)
        fingers=[(-9,20),(-3,22),(3.4,20),(9.3,16)]
        if fine:
            fingers=[(-9.2,21),(-2.8,23.5),(3.55,21.6),(9.2,16.3)]
            seg((-5,0,1),(-10,-10,2),5.2,5.9)
            seg((6,-2,0),(8,-12,1),4.5,5)
            seg((-2,4,0),(0,-11,2),8,8.2)
            seg((-1,13,0),(5,47,5),12.8,15.3,2)
        for k,(u,l) in enumerate(fingers):
            v=-19+(0,-1,.3,3)[k]
            r=(3.6,3.55,3.35,2.95)[k]
            seg((u*.57,-5,2),(u,v,3),r*1.35,r*1.08)
            if fine:
                r*=.94
                seg((u*.54,-6,5),(u,v+1,4+curl),2.6,r+.35)
            p=(u,v,3)
            bend=(curl*(.9+.08*k)) if k else curl*(1-.86*pinch)
            for j,fraction in enumerate((.47,.30,.23)):
                length=l*fraction
                theta=(.8,1.81,2.65)[j]*bend+.08
                drift=spread*(u/10)*(.29+.04*j)-pinch*(.35 if k==0 else .03)
                q=(p[0]+length*drift*math.cos(theta),p[1]-length*math.cos(theta),p[2]-length*math.sin(theta))
                seg(p,q,r*(1-.12*j),r*(.91-.12*j))
                if fine and j<2:
                    seg(q,q,r*(.99-j*.11),r)
                if j==2 and theta<1:
                    seg((p[0],p[1],p[2]+r*(.78 if fine else .49)),(q[0],q[1]+1,q[2]+r*(.73 if fine else .5)),r*.42,r*.42,4)
                p=q
        seg((-5,-6,0),(-13,-12,-1),6.2,5.1)
        tip=(-22+11*curl+pinch*(-4),-25+5*curl-5*pinch,-4-6*curl+11*pinch)
        joint=(-19+4*curl,-17-4*pinch,-1-3*curl+6*pinch)
        seg((-13,-12,-1),joint,5,4.2)
        seg(joint,tip,4.3,3.65)
        if fine:
            seg((-7,-6,1),joint,5.8,3.85)
            nail=tuple(.46*i+.54*j for i,j in zip(joint,tip))
            seg((*nail[:2],nail[2]+3),(*tip[:2],tip[2]+2.7),1.85,1.35,4)
    def fabric(self,y,stretch):
        # Shoulder folds radiate from two changing grip points.
        v,u=np.mgrid[:160,:320];u=u-160
        t=v-y
        top=8*np.exp(-((u+2)/26)**2)-3*np.exp(-((u-34)/6)**2)
        mask=(t>=top)&(abs(u)<40+t*.43)
        seam=t-top
        z=-19+.13*t+2.8*np.exp(-((seam-2)/2.8)**2)
        for cx,slope,width,height in [(-32,.51,5,4),(-26,-.37,3,2.4),(-14,.23,8,2.5),(29,-.73,5,4.1),(37,.24,4,3.8),(21,-.34,2,2)]:
            z+=height*np.exp(-((u-cx-slope*t*stretch)/width)**2)
        z+=1.8*np.cos((seam+u*.14)*.37)*np.exp(-abs(seam)*.12)
        self.depth[mask]=z[mask];self.mat[mask]=3
    def raster(self):
        z=self.depth
        gy,gx=np.gradient(z)
        lit=(.74+.41*gx+.54*gy)/np.sqrt(1+gx*gx+gy*gy)
        shade=np.clip((lit*.67+.27)*11-.48*np.clip(maximum_filter(z,5)-z-1,0,6),0,11).astype(int)
        dst=self.colors
        for i,r in enumerate((skin,sleeve,cloth,[skin[min(11,k+2)] for k in range(12)]),1):
            mask=self.mat==i
            dst[mask]=np.take(r,shade[mask])
        return dst
def coin(frame,x,y,r,t):
    im=Image.fromarray(frame);d=ImageDraw.Draw(im)
    x,y=round(x),round(y)
    w=max(1,round(r*(1 if t<.44 else .27+.73*abs(math.cos((t-.44)*28)))))
    h=round(r)
    for dx,dy,k in [(1,1,219),(0,0,61),(-1,-1,64),(0,0,163)]:
        n=1 if k==163 and w>=3 else 0
        d.ellipse((x-w+dx+n,y-h+dy+n,x+w+dx-n,y+h+dy-n),fill=k)
    if w>=4:
        d.ellipse((x-w+2,y-h+2,x+w-2,y+h-2),fill=58)
        d.polygon([(x-2,y+2),(x-2,y-2),(x,y-4),(x+2,y-2),(x+1,y+1),(x+3,y+3),(x-2,y+3)],fill=163)
        d.point((x-1,y-2),fill=65)
    return np.array(im)
def blade(out,x,y,knife=knife):
    # Retain the supplied WL6 hand, sleeve and blade as a complete pose.
    yy,xx=np.nonzero(knife)
    yy=yy+round(y)-223;xx=xx+round(x)-150
    inside=(yy>=0)&(yy<160)&(xx>=0)&(xx<320)
    out[yy[inside],xx[inside]]=knife[knife!=0][inside]
    return out
def render(kind,j,rigtype=Rig,drawblade=blade):
    t=j/(counts[kind-1]-1)
    rig=rigtype()
    if kind in (1,8):
        f=curve(t,(0,0),(.45,1),(.62,1),(1,0))
        v=curve(t,(0,0),(.48,.4),(.67,1),(1,0))
        x=234-42*f-(27*v if kind==8 else 8*v)
        y=221-80*f-(11*v if kind==8 else 0)
        if kind==8:rig.hand(100+15*f,202-51*f,-1,29,.57+.4*v)
        return drawblade(rig.raster(),x,y)
    if kind in (2,3):
        f=curve(t,(0,0),(.38,1),(.62,.95),(1,0))
        grip=curve(t,(0,.38),(.31,.07),(.55,.88),(.7,.57),(1,.18))
        rig.hand(216-25*f,207-89*f,1,-29+13*grip,grip,.68)
        if kind==3:
            h=curve(t,(0,1),(.52,.92),(1,0))
            rig.fabric(197-67*h+10*f,1)
            rig.hand(100+13*f,201-66*h,-1,24,.92-.74*f,.76)
        return rig.raster()
    if kind==4:
        f=curve(t,(0,0),(.25,.87),(.4,.8),(.55,1),(1,0))
        release=smooth((t-.35)/.2)
        x=232-30*f-12*release;y=208-75*f-8*release
        rig.hand(x,y,1,-22,.91-.72*release,.7,.98*(1-release))
        out=rig.raster()
        if t<=.79:
            fly=min(1,max(0,(t-.36)/.42))
            return coin(out,x-27-11*fly,y-26-41*math.sin(fly*math.pi)+20*fly,8-6*fly,t)
        return out
    if kind==6:
        t=j/counts[kind-1];wave=math.sin(t*math.tau)
        f=1;rise=3*wave;shift=4*math.cos(t*math.tau)
    else:
        f=smooth(t if kind==5 else 1-t)
        rise=shift=0
    rig.fabric(188-61*f+rise,1+shift*.035)
    for s in (-1,1):
        rig.hand(160+s*(76-28*f)+shift,194-50*f+s*rise,s,-s*(36-12*f),.22+.8*f,.65)
    return rig.raster()
def panels(j):
    # Project both hinged fronts of the existing 035 cabinet into its sprite.
    from materiali035 import tile
    im=tile(218,0,None)
    if not j:return im
    rgb=np.array(im)
    dst=rgb.copy()
    dst[46:230,58:200]=[*pal[233],255]
    dst[50:223,64:194]=[*pal[31],255]
    dst[52:225,128:133]=[*pal[29],255]
    angle=j*math.pi/20
    for base,direction in [(58,1),(199,-1)]:
        for i in range(70):
            fac=1/(1-.18*math.sin(angle)*i/70)
            x=base+direction*round(i*math.cos(angle)*fac)
            h=round(92*fac)
            yy=np.arange(138-h,138+h)
            if i==69:
                dst[yy,x+direction]=[*pal[30],255]
            dst[yy,x]=rgb[np.clip(np.round((yy-138)/fac+138).astype(int),46,229),base+i*direction]
    return Image.fromarray(dst)
def build():
    dst=folder/'mani039.pk3'
    with zipfile.ZipFile(dst.with_suffix('.tmp'),'w') as z:
        for j in range(10):
            data=io.BytesIO();panels(j).save(data,'PNG')
            z.writestr(zipfile.ZipInfo(f'textures/R{740+j}0000.png'),data.getvalue(),compress_type=zipfile.ZIP_DEFLATED)
        for i,n in enumerate(counts,1):
            frames=[render(i,j).tobytes() for j in range(n)]
            z.writestr(zipfile.ZipInfo(f'hand039{i}.bin'),b''.join(frames),compress_type=zipfile.ZIP_DEFLATED)
            print(i,n,len(set(frames)),flush=True)
    dst.with_suffix('.tmp').replace(dst)
if __name__=='__main__':build()
