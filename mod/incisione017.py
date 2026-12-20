"""Detail pass over the 016 bank. Every source sample and alpha bit is immutable."""
from restauro016 import (ROOT, dest, bank as old, table, cast, palette, pin, X,Y,
                         np, cv2, Image, io, zipfile, slot, png, ProcessPoolExecutor)
from PIL import ImageDraw
from scipy.spatial import cKDTree
work=ROOT/'.re/017'
bank=dest/'incisione017.pk3'
# Quantize the new accents into the game's colour ramps.
lut=palette[cKDTree(palette.astype(float)).query(np.indices((32,32,32)).reshape(3,-1).T*8+3)[1]]
def color(a):
    r,g,b=(a.clip(0,255).astype(np.int32)>>3).transpose(2,0,1)
    return lut[(r<<10)+(g<<5)+b]
def material_edges(mask,size=2):
    # Light from upper left. Both sides of the seam stay inside the material.
    return (mask.astype(np.float32)*(np.roll(mask,(size,size),(0,1)).astype(np.float32)*-1+
                                    np.roll(mask,(-size,-size),(0,1))))
def embellish(im,code,yaw):
    src=np.asarray(im)
    active=src[:,:,3]>0
    l,top,r,b=im.getbbox()
    k=cast.index(code[:4])
    yy=Y-top;h=b-top
    rgb=src[:,:,:3].astype('float32')
    R,G,B=rgb.transpose(2,0,1)
    L=R*.3+G*.58+B*.12
    metal=(np.ptp(rgb,axis=2)<19)&active
    blue=(B>G*1.6+10)&(B>R*1.4)&active
    brown=(R>G*1.19)&(G>B*1.15)&(G>22)&active
    skin=brown&(R>=165)&(G>78)&(B>35)
    leather=(L<44)&active
    green=(G>R*1.5+8)&(G>B*1.3)&active
    teal=(G>R*1.5+8)&(B>R*1.5+8)&active
    # Distance-to-edge relief and creases derived from the actual pose, including intermediates.
    dist=cv2.distanceTransform(active.astype('uint8'),cv2.DIST_L2,3)
    volume=cv2.GaussianBlur(dist,(13,13),3)
    light=np.clip(-cv2.Sobel(volume,-1,1,0)*-.32+cv2.Sobel(volume,-1,0,1)*.92,-6,6)
    broad=cv2.GaussianBlur(L,(11,11),2.3)
    fine=cv2.GaussianBlur(L,(5,5),.85)
    detail=np.clip(fine-broad,-24,24)*.46+light*1.75
    detail+=material_edges(metal|teal)*14+material_edges(blue|brown|green)*9
    detail-=np.where(dist<=1.05,19,0)
    # Highlight non-neutral materials without shifting hue.
    gain=(rgb+18)/np.maximum(38,np.max(rgb,axis=2))[:,:,None]
    surface=rgb+detail[:,:,None]*gain
    canvas=Image.fromarray(np.uint8(surface.clip(0,255)))
    d=ImageDraw.Draw(canvas)
    def line(points,c,width=1):d.line([(int(x),int(y)) for x,y in points],fill=c,width=width)
    def dot(x,y,c):d.point((int(x),int(y)),fill=c)
    def rivet(x,y,gold=False):
        line([(x-1,y),(x+1,y)],'#392a21',3)
        line([(x-1,y-1),(x+1,y-1)],'#ffa937' if gold else '#b5bcc1')
        dot(x,y-1,'#fff6d8')
    def runs(row):
        e=np.diff(np.r_[False,row,False].astype(int))
        return zip(np.flatnonzero(e==1),np.flatnonzero(e==-1))
    # Contours of garments and hardware are picked out in contrasting thread.
    if k<13:
        for y in range(top+2,b-2,2):
            for left,end in runs(active[y] & (metal[y]|teal[y]) & (L[y]>46)):
                if end-left<8:continue
                if yy[y,0]>h*.3 and yy[y,0]<h*.84:
                    dot(left+1,y,'#b3c4cd' if metal[y,left] else '#34c4c6')
                    dot(end-2,y,'#333643' if metal[y,left] else '#005555')
    moving=code[4] in ('ABCDEW' if k<5 else 'ABCD') and h>110
    front=min(yaw,32-yaw)
    center=round((l+r)/2)
    if k<4 and moving:
        # Locate the head separately from the swaying arms and legs.
        line_y=top+int(.09*h)
        xs=np.where(active[line_y] & (abs(X[line_y]-128)<36))[0]
        if len(xs)>6:center=round((xs[0]+xs[-1])/2)
        gray=k in (1,3)
        dark=['#4e2916','#48484b','#030641','#032c00'][k]
        bright=['#e59e61','#efefef','#334abc','#358430'][k]
        uniform=[brown,metal,blue,green][k]
        # Epaulettes, cuff piping, welt seams, boot caps and folds at the knee.
        for sign in (-1,1):
            for v in range(top+int(h*.27),top+int(h*.53)):
                xx=np.flatnonzero(uniform[v] & (sign*(X[v]-center)>18))
                if len(xx)<5:continue
                edge=xx[-1] if sign>0 else xx[0]
                x=edge-sign*3
                if uniform[v,x]:
                    dot(x,v,dark)
                    if (v-top)%5<3:dot(x-sign,v,bright)
            for v in [top+int(.29*h),top+int(.5*h)]:
                xs=np.where(uniform[v]&(sign*(X[v]-center)>20))[0]
                if len(xs)>7:
                    x=xs[-1] if sign>0 else xs[0]
                    line([(x-sign*2,v),(x-sign*8,v-1)],bright)
                    line([(x-sign*2,v+1),(x-sign*8,v)],dark)
                    if v<top+h*.4:rivet(x-sign*6,v-3,k==1)
        for v in [top+int(h*.67),top+int(h*.74)]:
            for x1,x2 in runs(uniform[v]):
                if x2-x1<13:continue
                x=x1+3;w=min(13,x2-x1-4)
                line([(x,v-2),(x+w//2,v),(x+w,v+1)],dark)
                line([(x+2,v-3),(x+w//2,v-1)],bright)
        for v in range(top+int(h*.78),b-3):
            for x1,x2 in runs((leather[v]|blue[v])&(L[v]<60)):
                if x2-x1<10:continue
                if (b-v)%8<5:dot(x1+3,v,'#484859' if k!=0 else '#21217a')
                if v==b-5:line([(x1+2,v),(x2-3,v)],'#383846')
        # Pocket flap and buckle highlights on unoccluded front-facing tunics only.
        if front<=3 and code[4] in ('A' if k!=2 else 'W'):
            x=center+round(h*.085)-round(np.sin(yaw*np.pi/16)*14);y=top+round(h*.345)
            if np.mean(uniform[y-4:y+6,x-7:x+7])>.63:
                line([(x-7,y),(x,y+3),(x+7,y)],dark,2)
                line([(x-6,y-1),(x,y+1),(x+6,y-1)],bright)
                rivet(x,y+3,k==1)
                for side in (-1,1):
                    line([(x+side*7,y+2),(x+side*6,y+9),(x,y+11)],dark)
        if k==0:
            for y in range(top+4,top+18):
                for x1,x2 in runs(metal[y] & (L[y]>23)):
                    if x2-x1>12:
                        dot(x1+2,y,'#b4b4b4')
                        if y==top+16:rivet(x1+5,y)
    # Specular edges on cyan steel and barrels, in local contiguous runs.
    if k in (2,5,6,8,9,11,12) and h>105:
        mat=(teal|metal)&(L>33)&(yy>h*.31)&(yy<h*.74)
        for y in range(top+4,b-4):
            for x1,x2 in runs(mat[y]&~mat[y-1]):
                if x2-x1<12:continue
                line([(x1+2,y),(x2-2,y)],'#8b939c' if metal[y,x1] else '#48d3d3')
                if x2-x1>27:
                    for x in range(x1+6,x2-5,10):
                        if mat[y+3,x]:rivet(x,y+3)
    # Face details are anchored to actual eye pairs; never paint a face on a back view.
    if k<13 and k!=4 and h>=125 and front<=3:
        head=yy<min(55,h*.29)
        eyes=((blue&(B>96)) if k!=3 else ((R>170)&(G<45)))&head
        _,_,stats,points=cv2.connectedComponentsWithStats(eyes.astype('uint8'))
        candidates=[(round(x),round(y)) for (x,y),(_,_,w,ht,area) in zip(points[1:],stats[1:]) if 4<=area<=65 and w<=11 and ht<=9 and abs(x-center)<29]
        pairs=[(x,y,u,v) for x,y in candidates for u,v in candidates if abs(v-y)<4 and 8<=u-x<=25]
        if pairs:
            x,y,u,v=min(pairs,key=lambda q:abs((q[0]+q[2])/2-center))
            mid=(x+u)//2
            region=(abs(X-mid)<16)&(abs(Y-y)<10)
            if (skin&region).sum()>55 or k==3:
                for px,py,side in [(x,y,-1),(u,v,1)]:
                    line([(px-3,py),(px+3,py)],'#f1e0cf')
                    line([(px,py-1),(px,py+1)],'#930000' if k==3 else '#121949',2)
                    dot(px-1,py-1,'#ffffff')
                    line([(px+side*4,py-3),(px,py-3),(px-side*2,py-2)],'#412415' if k!=3 else '#212121',2)
                    line([(px+side*3,py+2),(px,py+3)],'#9e532f' if k!=3 else '#595959')
                if k!=3:
                    line([(mid+1,y+1),(mid+2,y+5),(mid,y+6)],'#ad643d')
                    line([(mid,y+2),(mid-1,y+4)],'#ffe1a0')
                    line([(mid-4,y+9),(mid+3,y+9)],'#783920')
                    line([(mid-2,y+10),(mid+1,y+10)],'#ffbf81')
    if k==4 and h>80:
        # Guard hairs follow the slope of the fur, with warm tips above dark roots.
        for y in range(top+6,b-4,5):
            for x1,x2 in runs(brown[y]):
                for x in range(x1+2,x2-2,6):
                    dxy=1 if x>128 else -1
                    if brown[y+2,x+dxy]:
                        line([(x,y),(x+dxy,y+2)],'#723b1d')
                        dot(x+1,y,'#de9356')
    if k>=13:
        # Keep the flat ghost colours. Tiny glints follow their moving pupils.
        _,_,stats,points=cv2.connectedComponentsWithStats((active&(L<25)).astype('uint8'))
        for (x,y),(_,_,w,ht,area) in zip(points[1:],stats[1:]):
            if 35<area<660 and abs(y-100)<44:
                d.rectangle((int(x)-3,int(y)-4,int(x),int(y)-2),fill='#ffffff')
    out=src.copy()
    refined=color(np.asarray(canvas))
    change=active & ~pin
    out[change,:3]=refined[change]
    return Image.fromarray(out)
def batch(code):
    with zipfile.ZipFile(old) as z,zipfile.ZipFile(work/(code+'.zip'),'w') as dst:
        for n,(kind,id_,v,t) in table.items():
            if kind!=2 or n[:4]!=code:continue
            for i in range(v):
                for f in range(t):
                    path='textures/'+slot(id_,i,f)+'.png'
                    im=Image.open(io.BytesIO(z.read(path)))
                    dst.writestr(path,png(embellish(im,n,i)))
    print(code,flush=True)
def build():
    work.mkdir(exist_ok=True,parents=True)
    with ProcessPoolExecutor(6) as pool:list(pool.map(batch,cast))
    temp=bank.with_suffix('.tmp')
    with zipfile.ZipFile(temp,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=2) as z:
        with zipfile.ZipFile(old) as src:
            for n,(kind,id_,v,t) in table.items():
                if kind==2:continue
                for j in range(t):
                    path='textures/'+slot(id_,0,j)+'.png'
                    z.writestr(path,src.read(path))
        for code in cast:
            with zipfile.ZipFile(work/(code+'.zip')) as src:
                for path in src.namelist():z.writestr(path,src.read(path))
    temp.replace(bank)
if __name__=='__main__':build()
