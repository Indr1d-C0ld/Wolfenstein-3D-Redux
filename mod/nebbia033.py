"""Looping pixel clusters sampled from an advected density field on a 128² grid."""
from quadri032 import root,frame,Image,ImageDraw,io,zipfile,math,np,tree,pal,pigment
from scipy.ndimage import gaussian_filter,map_coordinates
import wave
y,x=np.mgrid[:128,:128]
rng=np.random.default_rng(3301)
def field(r):
    a=gaussian_filter(rng.normal(size=x.shape),r,mode='wrap')
    return a/a.std()
noise=field(6)*.68+field(2.4)*.36+field(.85)*.16
curl=field(8)
def flow(u,v,t):
    return map_coordinates(noise,[v+128*t,u+4*np.sin(v*.12+math.tau*t)],order=1,mode='grid-wrap')
def ramp(rgb):
    return pal[tree.query(rgb)[1]].astype('uint8')
def mist(j,kind):
    t=j/(24 if kind=='fire' else 32)
    a=math.tau*t
    h=(114-y)/109
    v=flow(x,y,t)
    w=flow(120-x,y*1.35,t)
    smoke=kind=='smoke'
    fire=kind=='fire'
    dx=x-64-12*h*np.sin(10*h-a)-7*h*curl
    # Each billow grows, rolls off axis and tears into wisps near the top.
    mass=np.zeros(x.shape)
    for n in range(10):
        f=(n/10+t)%1
        radius=(5+19*f)*(1.36 if smoke else 1)
        if fire:radius=24-15*f
        u=dx-(1 if n%2 else -1)*radius*.56*np.sin(f*9+n)
        z=y-114+f*(86 if fire else 105)
        b=np.maximum(0,1-(u/radius)**2-(z/(radius*.92))**2)
        mass+=b*np.minimum(1,f*12+.33)*(1-f**3)
    den=mass*.58+.32*v+.17*w-.16
    den-=np.maximum(0,np.abs(dx)-(8+30*h if not fire else 29-19*h))*.15
    den-=np.maximum(0,h-.68)*2.6
    den+=np.maximum(0,1-(dx/4)**2)*np.maximum(0,1-h*3.4)
    if fire:den+=.6-1.1*h
    gy,gx=np.gradient(gaussian_filter(den,1.3))
    light=np.clip(.39+.22*den+1.6*gy+1.1*gx+.11*w,0,1)
    if fire:
        colors=[[79,22,10],[131,30,7],[176,43,9],[222,64,5],[255,110,12],[255,170,24],[255,220,89],[255,244,171],[255,255,234]]
        light=np.clip(.22+.39*den-.26*h+.12*v,0,1)
    else:
        levels=[30,40,52,61,72,84,95,110,125] if smoke else [80,102,124,145,162,183,203,225,249]
        colors=[[q,q+2,q+6] for q in levels]
    rgb=ramp(np.array(colors))[(light*8.98).astype(int)]
    out=np.zeros((128,128,4),dtype='uint8')
    mask=(den>.04)&(y<=115)&(y>2)
    out[mask,:3]=rgb[mask];out[mask,3]=255
    im=Image.fromarray(out)
    if fire:
        d=ImageDraw.Draw(im)
        for k in range(19):
            f=(t+k/19)%1;u=int(64+math.sin(47*k)*45*f);v=int(111-f*93)
            d.rectangle((u,v,u+1,v+2),fill=pigment((255,204-145*f,38)))
    return im
def sprite(i,j,brick):
    if i==188:
        return frame(8,j,brick,mist(j*2,'steam').resize((60,60),0))
    if i==198:
        im=frame(6,0,brick).resize((128,128),0)
        d=ImageDraw.Draw(im)
        for r in range(10,0,-1):
            f=(1-r/15)*(1 if j in (0,1,2,5,6) else .3)
            d.ellipse((64-r,43-r,64+r,43+r),fill=pigment((min(255,450*f),205*f*f,82*f*f)))
    elif i==201:
        with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as src:
            im=Image.open(io.BytesIO(src.read(f'textures/R15500{j%16:02d}.png'))).convert('RGBA')
        im.alpha_composite(mist(j,'steam').resize((144,144),0),(80,9))
        return im
    elif i in (199,200):
        if i==199:im=frame(10,0,brick).resize((128,128),0)
        else:
            im=Image.new('RGBA',(128,128));d=ImageDraw.Draw(im)
            for k in range(19):
                v=int(82+64*math.cos((k-7)/6))
                d.rectangle((55+k,114,55+k,124),fill=pigment((v,v,v)))
            for r,c in [(4,52),(3,143),(2,26)]:
                d.ellipse((52,114-r,76,114+r),fill=pigment((c,c,c)))
        im.alpha_composite(mist(j,'steam'))
    else:
        im=Image.new('RGBA',(128,128))
        pool=np.hypot((x-64)/46,(y-118)/7)+.12*noise
        pixels=np.asarray(im).copy()
        idx=np.clip(((pool+.10*np.sin(x*.17+j*math.tau/16)+.12*noise)*6).astype(int),0,6)
        colors=[[20,19,23],[29,24,34],[34,30,46],[55,38,53],[45,62,81],[105,76,43],[45,32,28]]
        if i!=194:colors=[[q]*3 for q in [13,17,21,24,29,33,38]]
        pixels[pool<1,:3]=ramp(np.array(colors))[idx[pool<1]];pixels[pool<1,3]=255
        im=Image.fromarray(pixels)
        if i in (195,196):im.alpha_composite(mist(j,'fire' if i==195 else 'smoke'))
    return im.resize((256,256),0)
def burst():
    t=np.arange(22050)/22050
    n=rng.normal(size=t.size)
    a=(.7*np.sin(math.tau*(99-53*t)*t)+gaussian_filter(n,4)*2.1)*np.exp(-6*t)+.47*n*np.exp(-25*t)
    out=io.BytesIO()
    with wave.open(out,'wb') as w:
        w.setparams((1,2,22050,0,'NONE','NONE'))
        w.writeframes((np.tanh(a)*23000).astype('<i2').tobytes())
    return out.getvalue()
def generate():
    dst=root/'mod/pk3/nebbia033.pk3'
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as src,zipfile.ZipFile(dst.with_suffix('.tmp'),'w') as z:
        def add(key,data):z.writestr(zipfile.ZipInfo(key),data,compress_type=zipfile.ZIP_DEFLATED)
        brick=np.asarray(Image.open(io.BytesIO(src.read('textures/R0320000.png'))).convert('RGB'))[::2,::2]
        for i,count in [(188,16),*enumerate([16,24,32,1,16,32,32,32],194)]:
            for j in range(count):
                out=io.BytesIO();sprite(i,j,brick).save(out,'PNG')
                add(f'textures/R{i}00{j:02d}.png',out.getvalue())
        add('sounds/BURST33.wav',burst())
        add('sndinfo.txt',b'works/burst BURST33\n')
    dst.with_suffix('.tmp').replace(dst)
if __name__=='__main__':generate()
