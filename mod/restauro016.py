"""WL6-only raster restoration. Fixed central texel, 4x4 pixel clusters, no 3D stand-ins."""
import numpy as np, cv2, math, zipfile, re, struct, io, sys, subprocess
from concurrent.futures import ProcessPoolExecutor
from PIL import Image
from originali012 import source,names,pal,raw,mapping
from turno010 import ROOT,dest,pack
from pompe008 import png,indexed
work=ROOT/'.re/016'
work.mkdir(exist_ok=True)
bank=dest/'restauro016.pk3'
walls=re.findall('"([^"]+)"',mapping.split('textures\n{')[1].split('}')[0])
objects=names[2:50]
cast='GARD OFFI SSWV MTNT DOGY HANS GRET SHAB GIFT FATF FAKE MECH HTLR BLKY PNKY CLYD INKY'.split()
walk=['BCDE','BCDE','ABCD','BCDE','ABCD']+['ABCD']*8+['AB']*4
idle=['A','A','W','A','']
enemies=[n for n in names if n[:4] in cast]
palette=np.frombuffer(pal,np.uint8).reshape(-1,3)
cv2.setNumThreads(1)
def wall(i):
    addr=struct.unpack_from('<I',raw,6+4*i)[0]
    assert struct.unpack_from('<H',raw,6+663*4+i*2)[0]==4096
    return Image.fromarray(palette[np.frombuffer(raw,np.uint8,4096,addr).reshape(64,64).T]).convert('RGBA')
def slot(slot,yaw=0,phase=0):return f'R{slot:03}{yaw:02}{phase:02}'
def tex(z,name,image):z.writestr('textures/'+name+'.png',png(image))
def lookup():
    # kind, base page, number of directions, number of in-between phases
    rows={}
    for i,w in enumerate(walls):rows[w]=(0,i,1,8 if i//2 in (15,23,25,32,42) else 1)
    for i,o in enumerate(objects):
        rows[o]=(1,110+i,1,8 if o[:4] in 'WATR FLMP CHAN GLMP GKEY SKEY CROS CHAL JEWL CRWN WEL1 STOV ARMR VASE'.split() else 1)
    for i,n in enumerate(enemies):
        k=cast.index(n[:4])
        if n[-1]!='0':
            if n[-1]!='1':continue
            yaw=32
        else:yaw=1
        phases=6 if n[4] in walk[k] else 1
        rows[n]=(2,200+i,yaw,phases)
    return rows
table=lookup()
Y,X=np.indices((256,256))
pin=(Y%4==2)&(X%4==2)
def repeat(a):return a.repeat(4,0).repeat(4,1)
def detail(ref,kind,seed):
    # Contrast follows actual pixel boundaries. Never average across a contour.
    a=np.asarray(ref);base=repeat(a);rgb=base[:,:,:3].astype('float32')
    gray=cv2.cvtColor(a,cv2.COLOR_RGBA2GRAY).astype('float32')
    L=repeat(gray)
    delta=np.zeros_like(L)
    for axis,shift,edge in ((0,1,Y%4==0),(1,1,X%4==0),(0,-1,Y%4==3),(1,-1,X%4==3)):
        contrast=gray-np.roll(gray,shift,axis)
        if kind!='wall':
            contrast=np.where(np.roll(a[:,:,3],shift,axis)==0,45,contrast)
        delta+=edge*np.clip(repeat(contrast)*.4,-20,20)*(1 if shift==1 else -.82)
    if kind=='wall':
        rng=np.random.default_rng(seed//2+16000)
        grain=rng.normal(size=L.shape)
        coarse=cv2.GaussianBlur(grain,(9,9),1.6)
        if seed//2 in (9,10,11,22,28,29,30,31,46):
            grain=np.sin(X*1.35+np.sin(Y/25+X/18)*2+coarse)*1.6
        elif seed>=98 or seed//2 in (12,13,14,20,21,32,42):
            grain=np.sin(Y*.72+X*.43)*.45+grain*.25
        delta+=np.clip(grain*4+coarse*28,-16,16)
    else:
        # Crisp diagonal corners inside the original opacity mask.
        left=np.roll(a,1,axis=1);right=np.roll(a,-1,axis=1)
        for side,sel in [(left,X%4==0),(right,X%4==3)]:
            for d,ys in [(1,Y%4==0),(-1,Y%4==3)]:
                same=(side==np.roll(a,d,axis=0)).all(axis=2)&(side[:,:,3]>0)
                hit=sel&ys&repeat(same)
                rgb[hit]=repeat(side)[hit,:3]
        delta+=(np.where((X+Y)%4==0,4,0)-np.where((X+Y)%4==2,3,0))
    if kind=='enemy':
        # Recessed seams and highlights track native high-contrast boundaries.
        for axis in (0,1):
            prev=np.roll(L,1,axis)
            diff=L-prev
            delta+=np.where(abs(diff)>33,np.clip(diff*.38,-24,24),0)
        # Eye glints are attached to the original blue/red pupil pixels.
        r,g,b=a[:,:,:3].astype(int).transpose(2,0,1)
        flesh=(r>150)&(g>65)&(b<g)&(r>g+18)
        eyes=((b>110)&(r<60)|(r>160)&(g<32))&(np.indices(r.shape)[0]<29)
        eyes&=cv2.dilate(flesh.astype(np.uint8),np.ones((3,3),np.uint8))>0
        for y,x in zip(*np.where(eyes)):
            rgb[4*y+1,4*x+1]=[218,218,218]
            rgb[4*y+3,4*x+1:4*x+4]=[18,12,10]
    if kind!='wall':
        # Long runs of the same colour: bevel one side and shade the opposite
        # edge of the material, without adding an outline around every texel.
        for axis in (0,1):
            c=L-np.roll(L,4,axis)
            corner=np.where(c>12,1.,np.where(c<-12,-1.,0.))
            delta+=corner*np.where((Y if axis==0 else X)%4==1,8,0)
        edge=repeat(cv2.distanceTransform(a[:,:,3],cv2.DIST_L2,3))
        delta-=np.where((edge<1.35)&((Y%4==3)|(X%4==3)),15,0)
        if kind=='enemy':
            # Small creases on fabric; these follow the palette bands, not the screen.
            cloth=(L>24)&(L<135)&(Y>112)&(edge>1.3)
            delta+=cloth*np.where(((X+2*Y)%23==1)&(X%13<7),-16,0)
    return finish(rgb,delta,base)
def finish(rgb,delta,base):
    # Preserve hue in the saturated VGA ramps. Retain the exact source at each pin.
    delta=np.clip(delta,-28,28)
    mod=rgb+delta[:,:,None]*np.minimum(1,(rgb+12)/72)
    result=np.asarray(indexed(Image.fromarray(np.uint8(mod.clip(0,255))))).copy()
    result[pin]=base[pin,:3]
    result[base[:,:,3]==0]=0
    return Image.fromarray(np.dstack((result,base[:,:,3])))
def animate(ref,im,n,t):
    rgb=np.asarray(im)[:,:,:3].astype('float32')
    a=2*math.pi*t/8
    pulse=math.sin(a)+.32*math.sin(3*a+.3)
    if n.startswith(('WATR','WEL1')):
        d=23*np.sin(np.hypot((X-121)*.45,(Y-209)*2)*.7-a)*(rgb[:,:,2]>rgb[:,:,0])
    elif n.startswith(('STOV','GLMP','CHAN','FLMP')):
        d=27*pulse*(rgb.max(2)>104)*(rgb.max(2)-rgb.min(2)>34)
    elif n.startswith(('GSTSLME','GSTLSLM')):
        d=21*np.cos(Y*.21+X*.028-a)*(rgb[:,:,1]-rgb[:,:,2]>24)
    elif n=='SKY2':
        d=34*np.cos(.17*X+.09*Y+a)*(rgb.max(2)>55)
    elif n.startswith(('SKY','GLASS','GRYMAPS')):
        d=19*np.cos(X*.046+Y*.018-a)*(rgb.max(2)-rgb.min(2)>24)
    else:
        d=36*np.maximum(0,np.cos((X+Y*.4)*.042-a))**10*(rgb.max(2)>65)
        d+=10*np.cos(a+X*.09)*(rgb.max(2)>65)
    return finish(rgb,d,repeat(np.asarray(ref)))

def blend_pair(a,b,count):
    # Inverse motion fields in both directions. Sample real palette entries only.
    A=np.asarray(a);B=np.asarray(b)
    def flow_input(m):
        return cv2.resize((cv2.cvtColor(m,cv2.COLOR_RGBA2GRAY)*.5+m[:,:,3]*.5).astype('uint8'),(128,128))
    def flow(x,y):
        return cv2.calcOpticalFlowFarneback(x,y,None,.5,3,17,5,5,1.1,0)
    x,y=flow_input(A),flow_input(B)
    ab,ba=flow(x,y),flow(y,x)
    size=a.width
    yy,xx=np.indices((size,size),dtype='float32')
    def warp(m,v,t):
        u=cv2.resize(v,(size,size))*float(size/128*t)
        u=np.rint(u/2)*2
        return cv2.remap(m,xx-u[:,:,0],yy-u[:,:,1],cv2.INTER_NEAREST)
    yield a
    for j in range(1,count):
        t=j/count
        p,q=warp(A,ab,t),warp(B,ba,1-t)
        # Reconcile the two warped drawings before indexing. Keep the nearest
        # material when contrast is too high (metal against cloth, eye against skin).
        rgb=cv2.addWeighted(p[:,:,:3],1-t,q[:,:,:3],t,0)
        near=p if t<=.5 else q
        abrupt=np.max(cv2.absdiff(p,q),axis=2)>46
        rgb[abrupt]=near[abrupt,:3]
        mask=cv2.medianBlur(near[:,:,3],3)
        mask[near[:,:,3]==0]=0
        rgb[mask==0]=0
        # Small colour clusters give the in-betweens the same pixel cadence.
        # No antialiasing. Keep the two-pixel smallest moving detail.
        rgb[mask==0]=0
        tile=indexed(Image.fromarray(rgb))
        tile.putalpha(Image.fromarray(mask))
        yield tile
def build_enemy(k):
    code=cast[k]
    with zipfile.ZipFile(work/f'{code}.zip','w') as z:
        def save(n,i,t,im):tex(z,slot(table[n][1],i,t),im)
        def orig(n):return detail(source(n),'enemy',0)
        for n in enemies:
            if n.startswith(code) and n[5]=='0' and n[4] not in walk[k]:
                save(n,0,0,orig(n))
        def ring(letter):
            if k>=5:return [orig(code+letter+'0')]
            anchors=[orig(code+letter+str(i)) for i in range(1,9)]
            return [im for j in range(8) for im in blend_pair(anchors[j],anchors[(j+1)%8],4)]
        if k<4:
            for i,im in enumerate(ring(idle[k])):save(code+idle[k]+'1',i,0,im)
        cycle=[ring(c) for c in walk[k]]
        for j,c in enumerate(walk[k]):
            for i,a in enumerate(cycle[j]):
                for t,im in enumerate(blend_pair(a,cycle[(j+1)%len(cycle)][i],6)):
                    save(code+c+('1' if k<5 else '0'),i,t,im)
    print(code,flush=True)
def build_world():
    with zipfile.ZipFile(work/'world.zip','w') as z:
        for name,(kind,id_,_,count) in table.items():
            if kind==2:continue
            ref=wall(id_) if not kind else source(name)
            image=detail(ref,'object' if kind else 'wall',id_)
            for t in range(count):
                tex(z,slot(id_,0,t),image if not t else animate(ref,image,name,t))
def assemble():
    with zipfile.ZipFile(bank.with_suffix('.tmp'),'w',compression=zipfile.ZIP_DEFLATED,compresslevel=2) as z:
        for item in ['world',*cast]:
            with zipfile.ZipFile(work/f'{item}.zip') as src:
                for n in src.namelist():z.writestr(n,src.read(n))
    bank.with_suffix('.tmp').replace(bank)
if __name__=='__main__':
    with ProcessPoolExecutor(6) as pool:
        world=pool.submit(build_world)
        list(pool.map(build_enemy,range(len(cast))))
        world.result()
    assemble()
