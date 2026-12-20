"""Restoration by connected colour masses. No drawn hardware or texture overlay."""
from armi020 import (source,codes,labels,repeat,Image,np,cv2,nearest,zipfile,io,
    name,png,dest,palette,bank as before,move,reload,ROOT)
work=ROOT/'.re/022'
work.mkdir(exist_ok=True,parents=True)
bank=dest/'pixel022.pk3'
def restore(ref):
    a=repeat(np.array(ref))
    mask=a[:,:,3]>0
    rgb=a[:,:,:3].astype('float32')
    # Establish the corner directions at the scale of the source texels.
    # A corner can borrow an adjacent colour only where both neighbours agree.
    y,x=np.indices(mask.shape)
    shaped=rgb.copy()
    for sx in (-1,1):
        for sy in (-1,1):
            h=np.roll(rgb,sx*4,1);v=np.roll(rgb,sy*4,0)
            diff=np.max(abs(h-v),axis=2)
            dist=(x%4 if sx==1 else 3-x%4)+(y%4 if sy==1 else 3-y%4)
            opposite=np.roll(rgb,-sx*4,1)
            lower=np.roll(rgb,-sy*4,0)
            corner=(diff<34)&(np.max(abs(h-opposite),axis=2)>28)&(np.max(abs(v-lower),axis=2)>28)&(dist<2)&np.roll(mask,4*sx,1)&np.roll(mask,sy*4,0)
            shaped[corner]=(.5*h+.5*v)[corner]
    # Form small facets around existing highlights and transitions using the
    # original material ramps. Work in two-pixel clusters, no periodic grain.
    def blur(a,s):return cv2.GaussianBlur(a,(0,0),s,borderType=cv2.BORDER_REPLICATE)
    m=mask.astype('float32')
    def avg(a,s):return blur(a*m[:,:,None],s)/np.maximum(.001,blur(m,s))[:,:,None]
    short=avg(shaped,.84)
    broad=avg(shaped,4.6)
    strength=np.clip(1.-np.max(abs(short-shaped),axis=2)/85,.04,.48)
    tone=shaped+(short-shaped)*strength[:,:,None]
    lum=np.sum((short-broad)*[.27,.6,.13],axis=2)
    relief=np.clip(lum*.27,-13,15)
    depth=cv2.distanceTransform(m.astype('uint8'),cv2.DIST_L2,5)
    field=blur(np.minimum(depth,9),2.3)
    relief+=np.clip(cv2.Sobel(field,-1,1,0)*1.6+cv2.Sobel(field,-1,0,1)*1.35,-15,13)
    # Shade along the colour of the underlying material.
    tone+=relief[:,:,None]*np.minimum(1,(tone+10)/83)
    # Restrict the shading to discrete steps within the original ramps.
    # Retain sharp edges at the transition between bright steel and shadow.
    faceted=np.rint((tone-shaped)/14)*14
    tone=shaped+faceted
    tone=np.clip(tone,0,255)
    # Every block retains one reference sample. Merge isolated colour specks
    # with a neighbour of the same ramp rather than placing a fixed pin grid.
    out=a.copy()
    out[mask,:3]=palette[nearest(tone[mask])]
    for y0,x0 in zip(*np.where(mask[::4,::4])):
        yy,xx=y0*4,x0*4
        cell=out[yy:yy+4,xx:xx+4,:3]
        c=a[yy,xx,:3]
        if not (cell==c).all(2).any():
            d=np.sum(abs(cell.astype(int)-c),axis=2)
            iy,ix=np.unravel_index((d[:-1,:-1]+d[:-1,1:]+d[1:,:-1]+d[1:,1:]).argmin(),(3,3))
            cell[iy:iy+2,ix:ix+2]=c
    return Image.fromarray(out)
def reload_clusters(k,j,base):
    # Consolidate the supporting hand and its sleeve into two-pixel masses.
    # The weapon comes from the same restored plate as the firing sequence.
    im=reload(k,j,base)
    if j in (0,17):return im
    up=[0,2,5,9,13,16,18,18,17,14,9,4,0,0,0,0,0,0][j]
    lock=([0]*10+[1,4,8,6,3,1,0,0])[j]
    weapon=move(base['B' if 2<=j<=14 else 'A'],up+lock,-up+lock)
    rgba=np.array(im)
    m=np.any(rgba!=np.asarray(weapon),axis=2)&(rgba[:,:,3]>0)
    # Average only the surrounding painted material, excluding empty texels.
    def local(field):return cv2.GaussianBlur(field,(5,5),.95)
    weight=m.astype('float32')
    rgb=rgba[:,:,:3].astype('float32')
    mass=local(rgb*weight[:,:,None])/np.maximum(.001,local(weight))[:,:,None]
    tone=.24*rgb+.76*mass
    # Deepen the underside while keeping the upper knuckle highlights.
    tone+=np.clip((local(weight)-np.roll(local(weight),1,0))*38,-13,15)[:,:,None]
    rgba[m,:3]=palette[nearest(tone[m])]
    return Image.fromarray(rgba)
def build():
    tmp=bank.with_suffix('.tmp')
    with zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED) as z:
        for k,c in enumerate(codes):
            base={f:restore(source(c+f+'0')) for f in 'ABCDE'}
            for f in 'ABCDE':
                for j in range(1 if f=='A' else 6):
                    a=base[f]
                    if j:
                        i=ord(f)-66
                        poses=[(0,0),(-8,-6),(-10,-5),(7,5),(10,7)] if not k else [(0,0),(0,-3),(1,-9),(-1,4),(0,7)]
                        dx,dy=[round((u+(v-u)*j/6)*[1,1,.65,.45][k]) for u,v in zip(poses[i],poses[i+1])]
                        a=move(a,dx,dy)
                    z.writestr('textures/'+name(k,f,j)+'.png',png(a))
            if k:
                for j in range(18):
                    a=reload_clusters(k,j,base)
                    z.writestr('textures/'+name(k,'R',j)+'.png',png(a))
    tmp.replace(bank)
if __name__=='__main__':build()
