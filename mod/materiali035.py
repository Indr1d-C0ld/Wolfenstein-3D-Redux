"""Officina 035. Indexed sprite pages and short original material sounds."""
from nebbia033 import root,zipfile,io,Image,ImageDraw,pigment,np,x,y,math,noise,mist,ramp,wave,gaussian_filter
from functools import lru_cache
from random import Random
pigment=lru_cache(None)(pigment)
def tile(page,j,drum):
    if page>=221:
        # Fragments follow a ballistic arc before the resting debris takes over.
        base=(210,212,220)[page-221]
        im=tile(base,0,drum).resize((128,128),0)
        d=ImageDraw.Draw(im);rng=Random(3500+page)
        m=[(1,.62,.29),(.56,.93,1),(.48,.78,.74)][page-221]
        for k in range(38):
            f=min(1.,(j+1)/rng.randint(9,15))
            u=64+rng.randint(-38,38)*(1-f)+rng.randint(-56,56)*f
            v=115-rng.randint(9,92 if page!=221 else 43)*(1-f)-rng.randint(40,108)*f*(1-f)
            a=k+f*rng.uniform(-6,6)
            l=rng.randint(4,12)*(1-.36*f)
            if f>=1:continue
            u,v=int(u),int(v)
            tip=(int(u+l*math.cos(a)),int(v+l*math.sin(a)))
            d.polygon([(u,v),tip,(u+3,v+2)],fill=pigment(tuple(136*c for c in m)))
            d.line([(u,v),tip],fill=pigment(tuple(225*c for c in m)))
        return im.resize((256,256),0)
    rng=Random(page if page in (210,212,217,220) else 35)
    im=Image.new('RGBA',(128,128))
    d=ImageDraw.Draw(im)
    iron=(.89,.94,1);wood=(1,.60,.28);brass=(1,.72,.26);glass=(.54,.9,1);paint=(.42,.78,.71)
    def c(v,m=iron):return pigment(tuple(round(k*v) for k in m))
    def box(a,b,u,v,t,m=iron):d.rectangle((a,b,u,v),fill=c(t,m))
    def poly(pts,t,m=iron):d.polygon(pts,fill=c(t,m))
    def line(pts,t,m=iron,w=1):d.line(pts,fill=c(t,m),width=w)
    def dot(u,v,r,t,m=iron):d.ellipse((u-r,v-r,u+r,v+r),fill=c(t,m))
    def bolt(u,v):
        dot(u,v,2,26);dot(u,v-1,1,118);box(u-1,v-2,u,v-2,207)
    def panel(a,b,u,v,base,m=iron):
        box(a,b,u,v,26);box(a+1,b+1,u-2,v-2,base,m)
        box(a+1,b+1,u-2,b+1,base+52,m);box(a+1,b+2,a+1,v-2,base+29,m)
        box(u-2,b+2,u-2,v-2,base*.56,m)
    def plank(a,b,u,v,base):
        panel(a,b,u,v,base,wood)
        for n in range(25):
            k=rng.randrange(a+2,u-3);l=rng.randrange(b+2,v-2)
            line([(k,l),(min(u-3,k+rng.randrange(2,16)),l)],base+rng.randrange(-28,17),wood)
        k=rng.randint(a+8,u-9);l=(b+v)//2
        d.ellipse((k-4,l-1,k+3,l+1),fill=c(base-30,wood));box(k-2,l,k+1,l,base-50,wood)
    d.ellipse((12,115,123,126),fill=c(20))
    if page in (207,208,209):
        if page==208:
            plank(22,28,101,41,134);plank(22,41,101,54,121)
            for u in (27,88):panel(u,27,u+8,58,87)
            box(20,57,105,82,24)
            for u in (35,45,55,72,82):
                dot(u,60,4,178,brass);box(u-4,61,u+4,75,136,brass);box(u-2,61,u-1,73,230,brass)
        else:
            poly([(17,71),(27,55),(99,55),(110,71)],162,wood)
            for l in (57,62,68):line([(26,l),(99,l)],96,wood)
        for n in range(4):plank(17,70+n*13,110,83+n*13,130+n%2*17)
        if page==209:
            poly([(34,74),(57,80),(63,75),(75,88),(96,91),(76,95),(83,107),(61,103),(45,110),(50,98),(32,93),(49,88)],35,wood)
            for a,b in [(32,93),(48,98),(75,86),(44,104)]:line([(a,b),(a+15,b+1),(a+5,b+3)],190,wood)
        for u in (21,94):
            panel(u,68,u+11,123,105)
            for v in (74,93,117):bolt(u+5,v)
        panel(56,70,70,85,136,brass);box(61,74,65,80,31)
        if page==207:panel(58,77,68,89,187,brass);dot(63,82,2,32)
    elif page==211:
        for u in (15,104):
            panel(u,13,u+9,122,103,paint)
            for v in (19,64,116):bolt(u+4,v)
        for v in (11,112):panel(15,v,113,v+9,106,paint)
        for u in (25,98):
            box(u,21,u+4,111,91,glass);box(u+1,22,u+1,110,199,glass)
        poly([(30,22),(55,22),(30,50)],124,glass)
        poly([(97,83),(97,111),(66,111)],93,glass)
        line([(32,49),(56,23)],191,glass,2)
        line([(67,109),(95,81)],163,glass,2)
        for a,b in ((36,40),(89,92)):
            val=136+96*math.sin(math.tau*j/16)
            dot(a,b,2,val,glass);box(a,b-4,a,b+4,val,glass)
        line([(27,65),(44,59),(50,64),(56,49)],160,glass)
        line([(44,59),(39,50)],193,glass)
    elif page in (213,214,215):
        a=np.array(drum)
        mask=(a[:,:,1]>a[:,:,0])&(a[:,:,3]>0)
        v=a[:,:,1].astype(float)
        rust=(noise>.48)&mask
        rgb=np.stack([v*.88,v*.19,v*.09],2)
        rgb[rust]=rgb[rust]*.48+[42,24,16]
        a[mask,:3]=ramp(rgb[mask])
        im.alpha_composite(Image.fromarray(a))
        panel(54,63,70,68,112);bolt(59,66)
        if page!=213:
            dot(64,88,5,45,wood);dot(65,87,3,21)
            line([(65,89),(65,97),(62,101),(62,108)],32)
            dot(62,107+(j%8)*2,2,119,brass)
            d.ellipse((43,119,81,124),fill=c(60,wood))
        if page==215:
            for n in range(16):
                t=(n/16+j/8)%1
                dot(64+int(23*t*math.sin(n*8)),87-int(31*t)+n%4,1,255-t*81,brass)
    elif page in (218,219):
        panel(24,18,104,121,104,paint)
        for u in (29,65):
            panel(u,23,u+34,114,127,paint)
            for l in (32,38,44):
                box(u+6,l,u+26,l+2,46,paint);box(u+6,l+3,u+26,l+3,164,paint)
            for v in (28,109):bolt(u+4,v)
            panel(u+22,58,u+29,76,108);bolt(u+25,66)
            for n in range(31):
                l=rng.randrange(92,112);k=rng.randrange(u+3,u+31)
                box(k,l,k+1,l+1,78+rng.randrange(32),wood)
        if page==219:
            for u,v in [(47,73),(72,50),(88,93)]:
                dot(u,v,8,157,paint);dot(u-1,v-1,7,64,paint);dot(u-3,v-2,5,35);dot(u-4,v-3,3,20)
    else:
        for n in range(62):
            u=rng.randrange(13,111);v=rng.randrange(108,124)
            w=rng.randrange(3,14);h=rng.randrange(2,10)
            m={210:wood,212:glass,217:iron,220:paint}.get(page,iron)
            l=rng.randrange(52,192)
            poly([(u,v),(u+w,v-1),(u+w//2,v-h)],l,m)
            line([(u,v),(u+w//2,v-h)],min(l+67,249),m)
        if page==216:im.alpha_composite(mist(j,'fire'))
    return im.resize((256,256),0)
def sound(k):
    rng=np.random.default_rng(350+k);sr=22050;t=np.arange(int(sr*.65))/sr
    n=rng.normal(size=len(t))
    def tone(f):return np.sin(math.tau*f*t)
    a=gaussian_filter(n,2)*np.exp(-30*t)+.60*tone([110,77,221,158,142][k])*np.exp(-32*t)
    if k==2:
        for f in [1093,2015,3433,4331,5020,6240,7684]:
            start=rng.uniform(0,.19)
            a+=.29*tone(f)*np.exp(-15*abs(t-start))
        a+=n*.63*np.exp(-10*t)
    elif k==3:a+=(tone(721)+.37*tone(1260))*.42*np.exp(-8*t)
    elif k in (1,4):
        for delay in (.027,.081,.132):a+=gaussian_filter(n,1)*np.exp(-70*abs(t-delay))
        if k==4:a+=tone(300+150*t)*np.sin(math.pi*t/.65)*np.exp(-5*t)
    out=io.BytesIO()
    with wave.open(out,'wb') as w:
        w.setparams((1,2,sr,0,'NONE','NONE'));w.writeframes((np.tanh(a)*22700).astype('<i2').tobytes())
    return out.getvalue()
def generate():
    dst=root/'mod/pk3/rottami035.pk3'
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as src,zipfile.ZipFile(dst.with_suffix('.tmp'),'w') as z:
        def add(key,data):z.writestr(zipfile.ZipInfo(key),data,compress_type=zipfile.ZIP_DEFLATED)
        drum=Image.open(io.BytesIO(src.read('textures/R1110000.png'))).convert('RGBA').resize((128,128),0)
        for i in range(207,224):
            for j in range({211:16,214:16,215:8,216:24,221:14,222:14,223:14}.get(i,1)):
                out=io.BytesIO();tile(i,j,drum).save(out,'PNG')
                add(f'textures/R{i}00{j:02d}.png',out.getvalue())
        info=''
        for k,key in enumerate(('knock','wood','glass','metal','open')):
            add(f'sounds/BR35{k}.wav',sound(k));info+=f'debris/{key} BR35{k}\n'
        add('sndinfo.txt',info.encode())
    dst.with_suffix('.tmp').replace(dst)
if __name__=='__main__':generate()
