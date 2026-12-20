"""Palette-native switchgear, recessed in WL6 brick and steel."""
from effetti031 import root,pigment,Image,ImageDraw,io,zipfile,math,damage,assembly,np,tree,pal
def frame(i,j,brick,plume=None):
    t=j*math.tau/16
    if i<10:
        rgb=brick.astype(float)*.78
        damage(0,0,rgb)
        im=Image.fromarray(pal[tree.query(rgb.clip(0,255))[1]].astype('uint8')).convert('RGBA')
    else:im=Image.new('RGBA',(128,128))
    d=ImageDraw.Draw(im)
    iron=(.83,.92,1);brass=(1,.66,.29);red=(1,.18,.07);jade=(.21,1,.62)
    def c(v,m=iron):return pigment([v*k for k in m])
    def box(a,b,x,y,v,m=iron):d.rectangle((a,b,x,y),fill=c(v,m))
    def oval(x,y,r,h,v,m=iron):d.ellipse((x-r,y-h,x+r,y+h),fill=c(v,m))
    def rivet(x,y):
        oval(x,y,3,3,22);oval(x,y-1,2,2,99);oval(x-1,y-2,1,1,191)
    def housing(l,r,top,bot):
        box(l+4,top+5,r+5,bot+6,21)
        box(l,top,r,bot,47)
        box(l,top,r-3,bot-4,164)
        box(l+2,top+2,r-3,bot-4,84)
        box(l+8,top+9,r-10,bot-10,27)
        for u in (l+5,r-7):
            for v in (top+6,bot-8):rivet(u,v)
    def pipe(x,w,m):
        for a in range(-w,w+1):
            box(x+a,0,x+a,127,45+122*max(0,1-abs(a/w+.32)),m)
    def arc(x,y):
        for n in range(13):
            f=(j+5*n)%16/16
            u=int(x+27*f*math.sin(13*n));v=int(y+18*f*math.cos(7*n)+16*f*f)
            box(u,v,u+1,v+2,250,(1,1-.6*f,.1))
    if i<4:
        for x in (43,62,81):pipe(x,5,iron)
        housing(26,102,18,108)
        for n,x in enumerate((44,63,82)):
            for h in (39,79):
                box(x-6,h-4,x+6,h+4,137,brass);rivet(x,h)
            if i==3 or (i==2 and n==2):
                box(x-3,44,x+3,50,73);box(x-3,70,x+3,74,63)
                for k in range(15):oval(x+(k*13)%11-5,53+(k*7)%16,2,2,41+(k%4)*8,brass)
            else:
                box(x-4,44,x+4,74,78);box(x-3,44,x+2,74,175);box(x-2,44,x-1,74,233)
                for h in [44,70]:box(x-4,h,x+4,h+4,170,brass)
            oval(x,91,5,4,36)
            oval(x,90,4,3,230 if i==0 else 76 if i==1 else 185,jade if i==0 else red)
        if i==2:arc(82,53)
    elif i<7:
        pipe(63,7,iron);housing(32,96,23,105)
        y=41 if i==5 else 82
        for x in (49,78):
            box(x-3,min(63,y),x+3,max(63,y),177,brass)
            oval(x,63,6,6,82);rivet(x,63)
        for a in range(-6,7):box(41,y+a,86,y+a,50+176*max(0,1-abs(a/6+.3)),red if i!=6 else iron)
        oval(63,61,6,5,238 if i==4 else 160+72*math.sin(t) if i==5 else 45,jade if i==4 else red)
    elif i<10:
        pipe(63,19,iron)
        for y in (20,106):
            box(38,y-4,88,y+5,88);box(38,y-4,88,y-2,149)
            for x in (43,60,79):rivet(x,y)
        for r,v in [(34,37),(32,133),(30,214),(28,152)]:
            oval(63,63,r,r,v,red if i!=9 else brass)
        oval(63,63,25,25,29)
        for n in range(5):
            a=math.tau*n/5+(.57 if i==8 else 0)
            d.line((63,63,int(63+28*math.cos(a)),int(63+28*math.sin(a))),fill=c(177,red if i!=9 else brass),width=5)
        oval(63,63,9,9,144,brass);rivet(63,63)
        if i==8 and plume is not None:im.alpha_composite(plume,(34,8))
        elif i==8:
            for n in range(10):
                f=(n/10+j/16)%1
                oval(int(67+7*math.sin(9*n+f)),int(53-40*f),3,3,172-66*f)
    else:
        oval(64,120,45,7,31);oval(64,118,43,6,104);oval(64,118,39,5,22)
        for u in range(30,99,7):
            box(u,115,u+3,121,86);box(u,115,u+1,120,147)
        if i==11 or i==13:
            for u in (30,98):oval(u,119,4,2,196+53*math.sin(t),red)
            arc(63,96 if i==13 else 112)
        if i==12:
            for n in range(48):
                f=(n/48+j/16)%1
                u=64+14*math.sin(12*n+f*4)*(1+f)
                r=2+int(f*4)
                oval(int(u),int(114-76*f),r,r,153+55*math.sin(n))
    return im.resize((256,256),0)
def generate():
    with zipfile.ZipFile(root/'mod/pk3/ambiente023.pk3') as src,zipfile.ZipFile(root/'mod/pk3/quadri032.pk3','w') as z:
        def save(key,im):
            out=io.BytesIO();im.save(out,'PNG')
            z.writestr(zipfile.ZipInfo('textures/'+key+'.png'),out.getvalue(),compress_type=zipfile.ZIP_DEFLATED)
        base=np.asarray(Image.open(io.BytesIO(src.read('textures/R0320000.png'))).convert('RGB'))[::2,::2]
        for i in range(14):
            for j in range(16 if i in (2,5,8,11,12,13) else 1):
                im=frame(i,j,base);save(f'R{180+i}00{j:02d}',im)
                if i in (0,4,7) and not j:save({0:'PWR32',4:'SW32',7:'VAL32'}[i],im.resize((64,64),0))
if __name__=='__main__':generate()
