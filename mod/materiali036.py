"""Indexed masonry fractures, riveted steel, fuse and debris for Officina 036."""
from materiali035 import root,zipfile,io,Image,ImageDraw,pigment,np,math,noise,ramp,wave,Random,gaussian_filter

def page(i,j,base):
    door=i in (228,229,230,231,233)
    rng=Random(360+door)
    rust=(1,.54,.27)
    steel=(.68,.88,1)
    stone=(1,.86,.69)
    m=steel if door else stone
    def col(v,t=m):return pigment(tuple(v*k for k in t))
    # Dust settles in the mortar, leaving the shape of the WL6 courses intact.
    rgb=np.asarray(base)[:,:,:3].astype(float)
    tint=np.clip(.14+.08*noise,0,.32)[:,:,None]
    im=Image.fromarray(ramp(rgb*(1-tint)+tint*[80,61,46])).convert('RGBA')
    if i>=232:im=Image.new('RGBA',(128,128))
    elif door:
        y,x=np.mgrid[:128,:128]
        l=90+noise*17-abs(x-64)*.42-y*.2+np.random.default_rng(36).normal(0,5,x.shape)
        rgb=l[:,:,None]*steel
        mask=noise+y*.006+abs(x-64)*.008>1.78
        rgb[mask]=l[mask,None]*rust
        im=Image.fromarray(ramp(rgb)).convert('RGBA')
    d=ImageDraw.Draw(im)
    def plate(x,y,w,h,t=m,v=94):
        d.rectangle((x-1,y-1,x+w+1,y+h+2),col(19))
        d.rectangle((x,y,x+w,y+h),col(v*.55,t))
        d.rectangle((x,y,x+w-1,y+h-1),col(v+64,t))
        d.rectangle((x+1,y+1,x+w-1,y+h-1),col(v,t))
    def chip(x,y,r,v,t=m):
        h=max(1,r//2)
        d.polygon([(x-r,y),(x-r//2,y-h),(x+1,y-h-1),(x+r,y),(x+r-2,y+h),(x-r+1,y+h)],col(v*.45,t))
        d.polygon([(x-r,y),(x-r//2,y-h),(x+1,y-h-1),(x+r,y),(x,y+1)],col(v,t))
        d.point((x-r//2,y-h),col(v+58,t))
    if i>=232:
        for k in range(120):
            x=rng.randint(10,118)
            y=int(rng.gauss(116,2.7))
            chip(x,y,rng.randint(1,9),rng.randint(49,153),rust if k%5==0 else m)
    elif door:
        for x in (0,117):
            plate(x,0,10,127,steel,59)
            for y in range(6,128,19):chip(x+5,y,2,122)
        for y in (16,95):
            plate(3,y,26,10,steel,88)
            for k in range(3):plate(9,y-2+5*k,6,4,steel,119)
            for x in (21,26):chip(x,y+5,2,145)
        plate(90,47,19,36,steel,53)
        for y in (50,79):
            for x in (93,106):chip(x,y,2,132)
        plate(96,57,7,17,steel,92)
        brass=(1,.72,.37)
        for u,v,r in ((100,62,7),(100,61,6),(100,61,4)):
            d.ellipse((u-r,v-r,u+r,v+r),col(19 if r==7 else 113 if r==6 else 53,brass))
        d.polygon([(71,65),(74,60),(97,58),(103,60),(102,65),(85,66),(74,69)],col(23))
        d.polygon([(72,64),(75,61),(97,59),(101,60),(100,63),(86,64),(74,67)],col(120,brass))
        d.polygon([(72,64),(75,61),(97,59),(90,61),(76,63)],col(209,brass))
        for x,y in [(74,63),(75,64),(83,62),(93,61),(94,60),(97,60)]:d.point((x,y),col(240,brass))
        d.ellipse((97,69,101,73),col(22))
        d.rectangle((98,72,100,75),col(22))
        for k in range(420):
            x=rng.randint(1,126);y=rng.randint(0,127)
            if noise[y,x]>.63:chip(x,y,1,rng.randint(63,135),rust)
    if i<232:
        level=(i-224)%4
        if level==3:level=0
        cx,cy=(95,64) if door else (62,54)
        for k in range(4+level*3 if not door or level else 0):
            a=k*2.4+.22
            x,y=cx,cy
            for n in range(rng.randint(8,20) if not door else rng.randint(4,10)):
                b=a+rng.uniform(-1.06,1.06)
                x+=round(3.1*math.cos(b));y+=round(3.1*math.sin(b))
                r=max(1,int((4+level*2)*(1-n/13)))
                if rng.random()<.54:chip(x,y+2,r+1,rng.randint(91,169),rust if door else m)
                chip(x,y,r,36)
                d.ellipse((x-r//2,y-r//2,x+r//2,y+r//2),col(9))
        if level:
            for k in range(85*level):
                x=int(rng.gauss(cx,7*level));y=int(rng.gauss(cy,8*level))
                if 8<x<120:chip(x,y,rng.randint(1,4),rng.choice((24,57,120)),rust if door else m)
            for k in range(64):
                x=int(rng.gauss(cx,3*level));y=int(rng.gauss(cy,4*level))
                d.ellipse((x-4,y-3,x+4,y+3),col(10))
        if i in (227,231):
            plate(48,52,31,23,steel,49)
            for x in (50,57,64,71):plate(x,51,6,25,rust,137)
            plate(55,58,18,11,steel,61)
            d.arc((60,44,74,63),180,352,col(192,rust),2)
            for u in (50,57,64,71):
                for v in (52,71):
                    chip(u+3,v+2,2,140,rust)
                    d.point((u+2,v+3),col(182,rust))
            for u in (57,71):
                for v in (60,67):chip(u,v,1,128)
            red=(1,.11,.025)
            light=math.exp(-.4*(j%8-2)**2)*(1 if j<8 else .79)
            d.ellipse((59,59,69,68),col(16))
            d.ellipse((60,60,68,67),col(52+104*light,red))
            d.ellipse((61,60,67,65),col(93+160*light,red))
            d.ellipse((62,61,65,63),col(121+132*light,(1,.22+.71*light,.09+.4*light)))
            d.point((62,62),col(241,(1,.77,.48)))
    return im.resize((256,256),0)

def audio(k):
    sr=22050;t=np.arange(sr)/sr;n=np.random.default_rng(36).normal(size=sr)
    if k==2:a=np.sin(2*math.pi*890*t)*np.exp(-46*t)
    else:
        a=gaussian_filter(n,4 if not k else 1)*np.exp(-(5+24*k)*t)
        for f,delay in enumerate((.019,.051,.11,.21,.33,.51)):
            a+=gaussian_filter(n,1+f%3)*np.exp(-58*abs(t-delay))/(f+1)
            if k and f==1:break
    b=io.BytesIO()
    with wave.open(b,'wb') as w:
        w.setparams((1,2,sr,0,'NONE','NONE'))
        w.writeframes((a/abs(a).max()*29000).astype('<i2').tobytes())
    return b.getvalue()

def generate():
    dst=root/'mod/pk3/materiali036.pk3'
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as src,zipfile.ZipFile(dst.with_suffix('.tmp'),'w') as z:
        def add(key,data):z.writestr(zipfile.ZipInfo(key),data,compress_type=zipfile.ZIP_DEFLATED)
        base=Image.open(io.BytesIO(src.read('textures/R0320000.png'))).convert('RGBA').resize((128,128),0)
        for i in range(224,234):
            for j in range(16 if i in (227,231) else 1):
                im=page(i,j,base)
                out=io.BytesIO();im.save(out,'PNG')
                add(f'textures/R{i}00{j:02d}.png',out.getvalue())
                if i in (224,228):
                    out=io.BytesIO();im.resize((64,64),0).save(out,'PNG')
                    add('textures/'+('WALL36' if i==224 else 'DOOR36')+'.png',out.getvalue())
        info=''
        for k,key in enumerate(('stone','latch','beep')):
            add(f'sounds/CUT36{k}.wav',audio(k));info+=f'breach/{key} CUT36{k}\n'
        add('sndinfo.txt',info.encode())
    dst.with_suffix('.tmp').replace(dst)
if __name__=='__main__':generate()
