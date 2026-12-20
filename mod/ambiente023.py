"""Palette-native environmental restoration and looping material animation."""
from restauro016 import ROOT,dest,wall,source,slot,repeat,Image,np,cv2,io,zipfile,png,X,Y,ProcessPoolExecutor
from gesti019 import table as oldtable,bank as previous,palette
from ritratti018 import nearest
import math
work=ROOT/'.re/023'
work.mkdir(exist_ok=True,parents=True)
bank=dest/'ambiente023.pk3'
wood='TCHR TABL BARL BUNK BASK RACK'.split()
moving='PLNT BPNT VINE FLAG POT1 POT2 CAG1 CAG2'.split()
gleam='MEDI CLIP MGUN CGUN CROS CHAL JEWL CRWN GKEY SKEY ONUP ARMR VASE SINK DRUM RACK'.split()
fire='CHAN STOV TCHR FLMP GLMP'.split()
water='WEL1 WATR'.split()
animated=set(moving+gleam+fire+water)
def phases(n,kind,p,t):
    if kind==2:return t
    if kind:return 16 if n[:4] in animated else 1
    return 16 if p//2 in (15,20,21,23,25,32,42,49,51,52) else 1
table={n:(k,p,v,phases(n,k,p,t)) for n,(k,p,v,t) in oldtable.items()}
# Preserve distinct metal, earth, wood, glass and fabric ramps.
def material(n,p):
    c=n[:4]
    if p>=110:
        if c in wood:return 'oak'
        if c in ('COLU','WEL1','WEL2','VASE','SINK'):return 'stone'
        if c in ('ARMR','STOV','DRUM','MGUN','CGUN','CAG1','CAG2','POT1','POT2'):return 'alloy'
        return 'cloth'
    if p//2 in (9,10,11,22):return 'oak'
    if p//2 in (12,13,14,20,21,36,49,50,51,52):return 'alloy'
    if p//2 in (32,15,42):return 'glass'
    return 'stone'
def field(seed,w,h):
    # Periodic multiscale clusters with two-pixel minimum grain.
    r=np.random.default_rng(seed).standard_normal((h,w)).astype('float32')
    a=cv2.resize(np.pad(r,1,mode='wrap'),(128+256//w,128+256//h),interpolation=cv2.INTER_CUBIC)
    return repeat2(a[128//h:128//h+128,128//w:128//w+128])
def repeat2(a):return a.repeat(2,0).repeat(2,1)
def surface(n,p,ref):
    src=repeat(np.asarray(ref))
    mask=src[:,:,3]>0
    rgb=src[:,:,:3].astype('float32')
    L=cv2.cvtColor(rgb,cv2.COLOR_RGB2GRAY)
    mat=material(n,p)
    seed=23000+(p//2 if p<110 else p)*13
    # Cut small corners into existing pixel clusters. No synthetic outlines.
    cut=rgb.copy()
    for sx in (-1,1):
        for sy in (-1,1):
            h=np.roll(rgb,sx*4,1);v=np.roll(rgb,sy*4,0)
            dist=(X%4 if sx==1 else 3-X%4)+(Y%4 if sy==1 else 3-Y%4)
            pick=(dist<2)&(np.max(abs(h-v),axis=2)<19)&(np.abs(L-np.roll(L,-4*sx,1))<22)
            pick&=np.roll(mask,4*sx,1)&np.roll(mask,4*sy,0)
            cut[pick]=h[pick]
    a=field(seed,8,8)
    b=field(seed+1,32,32)
    c=field(seed+2,64,64)
    # Relief follows genuine changes in value and the silhouette of the object.
    broad=cv2.GaussianBlur(L,(11,11),2.6)
    bevel=np.clip((np.roll(broad,-2,0)-np.roll(broad,2,0))*.37+(np.roll(broad,-2,1)-np.roll(broad,2,1))*.24,-18,18)
    edge=np.clip((L-broad)*.38,-17,17)
    if mat=='stone':
        pits=b*.72+c*.42+a*.31
        shade=bevel+edge+np.round((a*6+b*5+c*3)/7)*7
        shade+=np.where(pits<-1.35,-20,np.where(np.roll(pits,2,0)<-1.35,12,0))
        shade+=np.where((a>1.3)&(c>.35),10,0)
    elif mat=='oak':
        grain=field(seed+3,64,8)
        knots=field(seed+4,16,8)
        grain=grain[Y,(X+np.rint(a*2+knots*2).astype(int))%256]
        if n[:4] in ('TCHR','TABL','BUNK'):grain=grain.T
        shade=bevel+edge+6*np.rint((a*4+grain*10+b*3)/6)
        shade-=np.where((knots<-.9)&(grain<-.5),12,0)
    elif mat=='alloy':
        patina=(a+.45*b+.23*c)
        shade=bevel+edge+np.rint(patina*.8)*7
        shade+=np.where((b>1.4)&(c>.6),20,0)
        shade-=np.where((patina<-.95)&(c<-.6),16,0)
    elif mat=='glass':shade=bevel+edge+6*np.rint(.55*a+.85*b+.25*c)
    else:shade=bevel+edge+np.rint(b*.6+a*.5)*7
    if p>=110:
        dist=cv2.distanceTransform(mask.astype('uint8'),cv2.DIST_L2,5)
        shade+=np.where(dist<=1.1,-13,0)
    # Restrict highlights on shadows and retain concentrated chroma.
    shaded=cut+np.clip(shade,-35,32)[:,:,None]*np.minimum(1,(cut+6)/85)
    out=src.copy()
    out[mask,:3]=palette[nearest(shaded[mask].clip(0,255))]
    # A two by two core on the least changed side retains each source colour.
    missing=~(out==src).all(axis=2).reshape(64,4,64,4).any(axis=(1,3))
    diff=np.abs(out.astype('int16')-src).sum(axis=2)
    cost=(diff[:-1,:-1]+diff[1:,:-1]+diff[:-1,1:]+diff[1:,1:])
    yy,xx=np.where(missing)
    choices=np.stack([cost[yy*4+i,xx*4+j] for i in range(3) for j in range(3)])
    pos=choices.argmin(axis=0)
    for i in range(2):
        for j in range(2):
            y=yy*4+pos//3+i;x=xx*4+pos%3+j
            out[y,x]=src[y,x]
    return out
def animate(n,p,base,t):
    if t%16==0:return base
    c=n[:4];frame=base.copy()
    x=X.astype('float32');y=Y.astype('float32')
    a=math.tau*(t%16)/16
    rgb=base[:,:,:3].astype('float32');r,g,b=rgb.transpose(2,0,1)
    lum=rgb.max(2)
    part=(base[:,:,3]>0)
    if c in moving:
        if c in ('PLNT','BPNT'):
            amp=np.clip((170-y)/120,0,1)*4
        elif c=='FLAG':amp=np.clip((y-28)/135,0,1)*3*(y<191)
        else:amp=np.clip(y/120,0,1)*3*(y<224)
        dx=amp*(np.sin(a+y*.018)-np.sin(y*.018))
        xx=np.clip(X-np.rint(dx).astype(int),0,255)
        frame=base[Y,xx]
        if c in ('POT1','POT2'):
            lit=(frame[:,:,3]>0)&(frame[:,:,0]>55)
            level=frame[:,:,:3].astype('float32')
            level+=np.round(18*np.sin(a+x*.033))[:,:,None]
            frame[lit,:3]=palette[nearest(level[lit].clip(0,255))]
        return frame
    if c in water:
        depth=(b>r+18)&(b>g+15)
        radius=np.hypot((x-118)*.36,(y-(242 if c=='WATR' else 178))*2.35)
        waves=np.cos(radius*.51-a*2)+.55*np.sin(x*.15+y*.37+a)
        light=(waves*36+np.where(waves>1.16,75,0))*depth
        # The highlight breaks into short crests on the existing water.
        crest=(waves>1.31)&depth
        frame[crest,:3]=palette[nearest(np.array([[106,161,248]]))[0]]
    elif c in fire:
        flame=np.sin(a*2+x*.085)+.46*np.cos(3*a-y*.15)+.25*np.sin(a+x*.22)
        area=(lum>80)&(np.ptp(rgb,axis=2)>28)
        if c=='TCHR':area=(y<157)&(r>110)&(x>112)&(x<166)
        if c=='STOV':area=(r>85)&(r>g+25)
        if c in ('FLMP','GLMP'):flame=.33*np.sin(a)+.21*np.cos(a*2+x*.045)
        light=area*flame*38
        if c=='STOV':
            light+=np.where((y>175)&(y<211)&(x>88)&(x<162),9*np.sin(a*2),0)
            # Four tongues of fire move independently behind the iron grate.
            for j in range(4):
                cx=104+16*j
                reach=197-9-5*np.sin(a*2+j*1.65)-2*np.sin(a*3+j)
                hot=(y>=reach)&(y<201)&(abs(x-cx-1.6*np.sin(a*2+y*.36))<(y-reach)*.22+1)&area
                rgb[hot]=[255,170,34]
                rgb[hot&(y>194)]=[255,246,123]
    elif p<110 and p//2 in (23,25):
        light=(26*np.cos(y*.14+np.sin(x*.12)-a*2)+11*np.cos(a+y*.065))*(g>b+18)
    elif p<110 and p//2 in (15,32,42):
        light=(.65*np.cos(x*.033-y*.027-a)+.42*np.sin(a*2+x*.021))*29*(lum>52)
    elif p<110 and p//2 in (20,21):
        indicator=((r>g+20)|(g>b+24))
        light=indicator*38*np.sin(a)+(lum>62)*19*np.maximum(0,np.cos(a+x*.019-y*.013))**6
    else:
        theta=(x+y*.47)*.023-a
        glow=np.maximum(np.cos(theta),0)**12
        light=(glow*66+9*np.sin(a+x*.034))*(lum>63)
        if c=='MEDI':light*=((r>g+40)|(lum>151))
        if p<110:light*=.58
    gain=np.minimum(1,(rgb+26)/95)
    colors=(rgb+gain*np.rint(light/5)[:,:,None]*5).clip(0,255).astype('uint8')
    changed=part&(abs(light)>2.49)
    if c in water:changed&=~crest
    if changed.any():
        unique,ids=np.unique(colors[changed],axis=0,return_inverse=True)
        frame[changed,:3]=palette[nearest(unique)][ids.reshape(-1)]
    return frame
def make(n):
    k,p,v,count=table[n]
    ref=wall(p) if not k else source(n)
    base=surface(n,p,ref)
    return [(slot(p,0,j),png(Image.fromarray(animate(n,p,base,j)))) for j in range(count)]
def build():
    tmp=bank.with_suffix('.tmp')
    with zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as z,ProcessPoolExecutor(8) as pool:
        for batch in pool.map(make,[n for n in table if table[n][0]!=2]):
            for key,buf in batch:z.writestr('textures/'+key+'.png',buf)
        with zipfile.ZipFile(previous) as old:
            for path in old.namelist():
                if int(path[10:13])>=200:z.writestr(path,old.read(path))
    tmp.replace(bank)
if __name__=='__main__':build()
