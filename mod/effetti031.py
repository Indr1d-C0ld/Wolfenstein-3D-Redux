"""Indexed wear, animated non-solid scenery and original mono machine sounds."""
from moduli030 import root,assembly,pal,tree,x,y,math,np,io,zipfile,Image
from PIL import ImageDraw
from scipy.ndimage import gaussian_filter
import wave
def damage(k,t,rgb,red=False):
    rng=np.random.default_rng(3110+k)
    patches=gaussian_filter(rng.normal(size=x.shape),1.6)
    runs=gaussian_filter(rng.normal(size=x.shape),(10,1))
    # Moisture collects on flanges and around the feet of vertical pipes.
    edge=np.maximum(0,(y-88)/42)
    if k==0:edge+=.6*np.exp(-((y-28)/6)**2)
    if k==1:edge+=.5*(np.abs(np.hypot(x-63,y-63)-52)<4)
    if k==2:edge+=.4*np.exp(-((y-99)/5)**2)
    wear=patches+1.4*runs+.26*edge
    if red:
        glow=(.74+.23*math.sin(math.tau*(t-2)/16))
        tube=(abs(y-63)<33)&((abs(x-49)<=10)|(abs(x-79)<=10))
        v=rgb[:,:,1].copy()
        rgb[tube]=v[tube,None]*np.array([1.52,.23,.09])*glow
        hot=tube&(v>197)
        rgb[hot]+=np.array([65,85,36])*glow
    metal=np.ptp(rgb,axis=2)<74
    if k in (1,2):metal&=np.hypot(x-63,y-63)>(44 if k==1 else 28)
    rust=(wear>.24)&metal
    rgb[rust]=rgb[rust]*.35+np.array([77,34,11])
    pit=(wear>.39)&metal
    rgb[pit]*=.47
    rgb[np.roll(pit,1,0)&~pit&metal]+=np.array([47,25,11])
    rgb[(runs<-.12)&(y>40)&metal]*=.69
def pigment(c):return tuple(pal[tree.query(c)[1]])+(255,)
def sprite(kind,j):
    im=Image.new('RGBA',(128,128));d=ImageDraw.Draw(im)
    def dot(u,v,w,h,c):
        u,v=int(u),int(v)
        if not w or not h:
            d.rectangle((u-w,v-h,u+w,v+h),fill=pigment(c));return
        d.ellipse((u-w,v-h,u+w,v+h),fill=pigment(c))
    def box(x0,y0,x1,y1,c):d.rectangle((x0,y0,x1,y1),fill=pigment(c))
    def ferrule(u,v,w,h):
        for i in range(-w,w+1):
            a=abs(i/w+.3)
            l=int(42+118*max(0,1-a)+29*(a<.18))
            box(u+i,v,u+i,v+h,(l,l,l+5))
        box(u-w,v+h,u+w,v+h,(35,30,30))
    if kind==174:
        dot(65,125,16,2,(22,20,20))
        ferrule(64,114,7,10);ferrule(64,113,10,3)
        dot(64,113,10,2,(141,129,111));dot(64,113,7,1,(27,26,25))
        # Expanding vortices split as they rise. Dissolve in irregular pixel clusters.
        for n in range(13):
            f=(j/32+n/13)%1
            r=2+f*10
            u=64+16*f*math.sin(5*f+n*2.7)+8*f*f
            v=113-73*f
            rng=np.random.default_rng(310+n)
            for i in range(14):
                dx,dy=rng.uniform(-1,1,2)
                if rng.random()<f*f or dx*dx+dy*dy>1:continue
                l=171-43*dy-48*f+14*math.sin(5*i)
                a=max(1,int((1-f*f)*r*.48))
                dot(u+dx*r,v+dy*r,a,a,(l-15,l,l+13))
    elif kind in (175,178):
        for u,h in ((60,21),(67,32)):
            for v in range(h):
                a=u+int(2*math.sin(.22*v+u))
                box(a,v,a+2,v,(46,38,33));box(a,v,a,v,(122,91,67))
            dot(a+1,h,1,2,(204,107,48))
        if kind==175:
            for n in range(26):
                age=(j-(0 if n<15 else 19)-n%4)%32
                if age>12:continue
                u=67+math.cos(n*4.2)*age*2.2
                v=32+age*(math.sin(n*2.1)*2.8-1)+.46*age**2
                if age<2:dot(67,32,4-age,3-age,(255,183,44))
                c=(255,max(30,249-19*age),max(0,169-age*34))
                box(int(u),int(v),int(u)+1,int(v)+1+age//6,c)
    else:
        ferrule(64,0,5,12);ferrule(64,11,7,3)
        dot(64,14,7,2,(74,74,72));dot(64,14,5,1,(16,16,18))
        for u,v,w in [(64,123,24),(49,121,11),(80,124,14)]:
            dot(u,v,w,3,(29,45,56));dot(u-1,v-1,w-3,2,(41,81,94))
        if kind==176:
            for f in [j%8/16,(j%8+8)/16]:
                v=16+106*f*f
                dot(64,v,2,2+int(f*4),(95,184,207));dot(63,v,0,1,(209,240,255))
            r=j%8
            if r<6:
                for s in (-1,1):
                    dot(64+s*r*2,121,3,0,(114,191,202))
                    dot(64+s*r,121-2*r+.36*r*r,1,1,(129,201,232))
    return im.resize((256,256),0)
def sound(kind):
    sr=22050
    t=np.arange(int(sr*[1.32,.42,.49,1.52][kind]))/sr
    rng=np.random.default_rng(311+kind)
    n=rng.normal(size=t.size)
    def sin(f):return np.sin(math.tau*t*f)
    if kind==0:
        a=(gaussian_filter(n,1)-gaussian_filter(n,4))*np.exp(-2.7*t)*(1+.17*sin(8))
    if kind==1:
        a=(n*.37+sin(1080)*.15)*sum(np.exp(-abs(t-q)*200) for q in [.015,.048,.097,.153,.283])
    if kind==2:
        a=sin(590+820*t)*np.exp(-31*t)+.18*gaussian_filter(n,2)*np.exp(-13*t)
    if kind==3:
        a=(sin(53)+.43*sin(106)+.31*sin(159)+.52*gaussian_filter(n,5))*(.63+.2*sin(6.6))
        a+=.36*sin(300)*np.exp(-40*(t%.38))
    a*=np.minimum(1,t*120)*np.minimum(1,(t[-1]-t)*15)
    out=io.BytesIO()
    with wave.open(out,'wb') as w:
        w.setparams((1,2,sr,0,'NONE','NONE'))
        w.writeframes((a/np.max(abs(a))*[9600,9400,9200,5200][kind]).astype('<i2').tobytes())
    return out.getvalue()
def generate():
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as src,zipfile.ZipFile(root/'mod/pk3/fabbric031.pk3','w',zipfile.ZIP_DEFLATED) as z:
        def add(key,blob):z.writestr(zipfile.ZipInfo(key),blob,compress_type=zipfile.ZIP_DEFLATED)
        for k,count in enumerate([1,16,16,16,32,32,16,16,1,1]):
            page=170+k
            for j in range(count):
                if k<4 or k==7:
                    m=3 if k==7 else k
                    base=[32,28,0,28][m]
                    original=Image.open(io.BytesIO(src.read(f'textures/R{base:03d}0000.png'))).convert('RGB')
                    im=assembly(m,math.tau*j/16,np.asarray(original)[::2,::2],lambda i,t,rgb:damage(i,j,rgb,k==7))
                else:im=sprite(page,j)
                buf=io.BytesIO();im.save(buf,'PNG')
                add(f'textures/R{page}00{j:02d}.png',buf.getvalue())
        info=''
        for i,s in enumerate(['steam','arc','drop','rotor']):
            add(f'sounds/ENV31{i}.wav',sound(i))
            info+=f'works/{s} ENV31{i}\n'
        add('sndinfo.txt',info)
if __name__=='__main__':generate()
