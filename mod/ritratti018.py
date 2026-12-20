"""Five character passes and a closed ring of 64 indexed views for ECWolf."""
from incisione017 import (ROOT,dest,bank as old,table as base,cast,slot,png,
    palette,pin,X,Y,Image,ImageDraw,cv2,io,np,zipfile,ProcessPoolExecutor,color)
work=ROOT/'.re/018'
work.mkdir(exist_ok=True,parents=True)
bank=dest/'ritratti018.pk3'
heroes=cast[:5]
table={n:(k,p,2*v if v==32 else v,t) for n,(k,p,v,t) in base.items()}
def paint(src,n,i):
    k=heroes.index(n[:4])
    a=np.asarray(src)
    l,top,r,b=src.getbbox()
    h=b-top
    rgb=a[:,:,:3].astype(np.int16)
    R,G,B=rgb.transpose(2,0,1)
    mask=a[:,:,3]>0
    gray=(np.ptp(rgb,axis=2)<19)&mask
    skin=(R>142)&(G>69)&(R>G+31)&(G>B+22)&(B>28)&mask
    out=src.convert('RGB')
    d=ImageDraw.Draw(out)
    def line(c,*pts):d.line(pts,fill=c)
    def dot(c,x,y):d.point((x,y),fill=c)
    def parts(m):
        _,_,stats,points=cv2.connectedComponentsWithStats(m.astype('uint8'))
        for (x,y,w,z,s),(u,v) in zip(stats[1:],points[1:]):
            yield int(x),int(y),int(w),int(z),int(s),round(u),round(v)
    angle=min(i,32-i)
    sign=-1 if i<=16 else 1
    # Splitting the relief by material keeps midtones on the native ramps.
    shade=['#612c17','#6b3424','#703115','#424242','#392014'][k]
    light=['#ffbf7d','#ffd39c','#ffce8b','#e2e2e2','#c27c43'][k]
    if k<4 and h>=125:
        # Locate irises on the actual face (exclude the blue cap and muzzle flashes).
        eyes=((B>104)&(R<85)&(G<90)) if k!=3 else ((R>125)&(G<52)&(B<52))
        face=skin if k!=3 else gray&(G>85)
        candidates=[]
        for x,y,w,z,s,u,v in parts(eyes&mask&(Y<top+59)):
            if not (1<=s<=56 and w<=10 and z<=8):continue
            if face[v+2:v+9,max(0,u-5):u+6].sum()<16:continue
            candidates.append((u,v))
        if angle<=9 and 0<len(candidates)<=2:
            for u,v in candidates:
                side=(-1 if u<np.mean([p[0] for p in candidates]) else 1) if len(candidates)==2 else -sign
                # Low helmet shadow, straight officer brow, heavier gunner brow, sunken mutant orbit.
                brow=[-3,-4,-3,-4][k]
                line(shade,(u-3,v+1),(u+3,v+1))
                line('#fee6bf' if k!=3 else '#adadad',(u-3,v),(u+3,v))
                line('#14142f' if k!=3 else '#970000',(u,v-1),(u,v+1))
                dot('#fff6de' if k!=3 else '#ff6250',u-1,v-1)
                line('#32190c' if k!=3 else '#151515',(u+4*side,v+brow),(u+side,v+brow),(u-2*side,v-2))
                line(shade,(u+4*side,v+2),(u+2*side,v+3))
                line(light,(u+4*side,v+4),(u+2*side,v+4))
                if k==2:line('#99531c',(u-2,v-3),(u+3,v-4))
                if k==3:line('#333333',(u+4*side,v+3),(u+5*side,v+6))
            if len(candidates)==2:
                (x,y),(u,v)=sorted(candidates)
                if 8<=u-x<=24 and abs(y-v)<=3:
                    m=(x+u)//2
                    line(light,(m-1,y+1),(m-2,y+5),(m,y+5))
                    line(shade,(m+1,y+2),(m+2,y+6),(m,y+7))
                    if k==0:
                        line('#632c18',(m-5,y+10),(m+3,y+10),(m+5,y+11))
                        for dx in (-9,-6,-3,3,6,9):dot('#a55b36',m+dx,y+14-abs(dx)//4)
                    elif k==1:
                        line('#78301f',(m-5,y+10),(m+2,y+10),(m+5,y+9))
                        line(light,(m-3,y+11),(m+2,y+11))
                    elif k==2:
                        line('#723319',(m-6,y+11),(m-3,y+10),(m+5,y+10))
                        line(light,(m-3,y+14),(m+3,y+14))
                    else:
                        line('#191919',(m-6,y+9),(m+6,y+9))
                        for dx in range(-4,6,2):line('#d2d2d2',(m+dx,y+10),(m+dx,y+11))
        # Hands, knuckles and thumb joint. Avoid the belt and face.
        hand=skin if k!=3 else (gray&(G>104))
        for x,y,w,z,s,u,v in parts(hand&(Y>top+43)&(Y<top+h*.7)):
            if not (6<=w<=26 and 7<=z<=24 and s>=38 and s>w*z*.34):continue
            if k==0 and (z>16 or (abs(u-128)<21 and n[4]=="A") or v>top+h*.58):continue
            if k==3 and abs(u-128)<18:continue
            for j in range(3):
                yy=y+3+j*3
                if yy>=y+z-1:break
                for xx in range(x+2,x+w-1):
                    if hand[yy,xx] and hand[yy-1,xx]:
                        dot(shade,xx,yy)
                        if xx<x+w//2+1:dot(light,xx,yy-1)
            if w>=10:
                xx=x+w-3 if u<128 else x+2
                line(shade,(xx,y+2),(u,y+5),(u,y+7))
                line(light,(xx,y+1),(u,y+4))
        # Barrel, sight, magazine ribs and blade highlights follow metal islands.
        steel=gray&(G>36)&(Y>top+42)&(Y<top+h*.67)
        for x,y,w,z,s,u,v in parts(steel):
            if k==3 and z>18 and 4<=w<13 and s>w*z*.68 and G[y:y+z,x:x+w].mean()>118:
                line('#f8f8f8',(x+1,y+2),(x+1,y+z-3))
                line('#666666',(x+w-2,y+2),(x+w-2,y+z-3))
            if k==2 and 7<=w<=18 and 10<=z<=24:
                for xx in range(x+2,x+w-1,3):
                    for yy in range(y+2,y+z-1):
                        if steel[yy,xx]:dot('#202020',xx,yy)
            if k not in (2,3) or w<19 or z>31 or s<48:continue
            row=y+np.argmax(steel[y:y+z,x:x+w].sum(axis=1))
            for xx in range(x+2,x+w-2):
                if steel[row,xx]:
                    dot('#b9b9b9',xx,row)
                    if xx%5<2 and steel[row+2,xx]:dot('#151515',xx,row+2)
            line('#333333',(x+3,row-2),(x+5,row-2))
            dot('#eeeeee',x+4,row-3)
    if k==4 and h>80:
        # Directional tufts on the saddle and ruff, individual amber eyes and wet nose.
        fur=(R>G+19)&(G>B+12)&mask
        for y in range(top+7,b-5,6):
            for x in range(l+3+(y%5),r-4,7):
                dx=2 if x>128 else -2
                if fur[y,x] and fur[y+3,x+dx]:
                    line('#613517',(x,y),(x+dx,y+3))
                    line('#c8864e',(x+1,y),(x+dx+1,y+2))
        if angle<3 and n[4] in 'ABCD':
            # The shadow extends to the right of the dog. Anchor on the ears.
            xs=np.flatnonzero(mask[top:top+8].any(axis=0))
            cx=round((xs[0]+xs[-1])/2)
            cx=int(cx)+sign*angle*3
            cy=top+(20 if n[4] in 'BD' else 24)
            for u in (cx-10,cx+10):
                line('#1a1008',(u-3,cy),(u+3,cy))
                line('#d68a2d',(u-2,cy+1),(u+2,cy+1))
                dot('#170800',u,cy+1)
                dot('#ffe497',u-1,cy)
                line('#754328',(u-3,cy-3),(u+2,cy-3))
            line('#797979',(cx-3,cy+5),(cx+2,cy+5))
            for s in (-1,1):
                line('#151515',(cx+s*3,cy+7),(cx+s*2,cy+8))
                for dx in (5,8,11):dot('#282828',cx+s*dx,cy+12-dx%3)
    # Native pistol poses. The guard aims low, the officer sights at eye level.
    if n in ('GARDG0','OFFIG0'):
        x,y=(129,top+39) if k==0 else (116,top+32)
        d.ellipse((x-5,y-5,x+5,y+5),fill='#242424',outline='#aaaaaa')
        d.ellipse((x-3,y-3,x+3,y+3),fill='#070707')
        line('#f3f3f3',(x-3,y-4),(x,y-5))
        line('#333333',(x-1,y-6),(x+1,y-6))
        for s in (-1,1):
            for j in range(3):
                u=x+s*(7+j)
                v=y+7+3*j
                if skin[v,u]:line(shade,(u,v),(u+4*s,v+1))
    new=np.asarray(out)
    edit=mask&~pin&np.any(new!=rgb,axis=2)
    result=a.copy()
    result[edit,:3]=palette[nearest(new[edit])]
    return result
from scipy.spatial import cKDTree
tree=cKDTree(palette)
def nearest(col):return tree.query(col)[1]

def midpoint(a,b):
    # Register neighbouring directions both ways. The midpoint mask is computed
    # from the signed distance to the two transported contours, never alpha-blended.
    def plane(m):
        return cv2.resize(cv2.addWeighted(cv2.cvtColor(m,cv2.COLOR_RGBA2GRAY),.64,m[:,:,3],.36,0),(128,128))
    def half(m,p,q):
        flow=cv2.calcOpticalFlowFarneback(p,q,None,.5,3,13,3,5,1.1,0)
        flow=cv2.resize(flow,(256,256))
        return cv2.remap(m,grid-flow,None,cv2.INTER_NEAREST)
    def sdf(m):
        ink=m[:,:,3]
        return cv2.distanceTransform(ink,1,3)-cv2.distanceTransform(255-ink,1,3)
    p,q=plane(a),plane(b)
    x,y=half(a,p,q),half(b,q,p)
    dx,dy=sdf(x),sdf(y)
    inside=dx+dy>=0
    out=np.where((dy>dx)[:,:,None],y,x)
    similar=(cv2.absdiff(x,y).max(axis=2)<69)&inside
    out[similar,:3]=color(cv2.addWeighted(x[:,:,:3],.5,y[:,:,:3],.5,0))[similar]
    out[~inside]=0
    return out
grid=np.stack([X,Y],axis=-1).astype('float32')
def batch(n):
    _,page,views,count=base[n]
    with zipfile.ZipFile(old) as z,zipfile.ZipFile(work/(n+'.zip'),'w') as dst:
        for t in range(count):
            def name(i):return 'textures/'+slot(page,i,t)+'.png'
            frames=[paint(Image.open(io.BytesIO(z.read(name(i)))),n,i) for i in range(views)]
            for i,a in enumerate(frames):
                dst.writestr(name(2*i),png(Image.fromarray(a)))
                if views>1:dst.writestr(name(2*i+1),png(Image.fromarray(midpoint(a,frames[(i+1)%views]))))
    print(n,flush=True)
def build():
    targets=[n for n in table if n[:4] in heroes]
    with ProcessPoolExecutor(12) as pool:list(pool.map(batch,targets))
    temp=bank.with_suffix('.tmp')
    with zipfile.ZipFile(temp,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=2) as dst,zipfile.ZipFile(old) as src:
        for n,(_,page,v,t) in table.items():
            if n in targets:
                with zipfile.ZipFile(work/(n+'.zip')) as z:
                    for path in z.namelist():dst.writestr(path,z.read(path))
            else:
                for i in range(v):
                    for j in range(t):
                        path='textures/'+slot(page,i,j)+'.png'
                        dst.writestr(path,src.read(path))
    temp.replace(bank)
if __name__=='__main__':build()
