"""Pixel animation keys in WL6 coordinates. Only the renderer samples the subframes."""
from ritratti018 import (ROOT,dest,bank as old,table as base,heroes,slot,png,
    palette,X,Y,Image,ImageDraw,cv2,io,np,zipfile,nearest)
from chiostro016 import room,pack
work=ROOT/'.re/019'
work.mkdir(exist_ok=True,parents=True)
bank=dest/'gesti019.pk3'
# A chapter is a native pose. The attack order is also used in the inspection rooms.
cycles=['FGH','FGH','EFGFGFGFG','FGHI','EFGE']
react=['IJ','IJ','HI','JK','H']
labels=['Guardia','Ufficiale','Mitragliere','Mutante','Cane']
actions=[['carica','mira','fuoco'],['carica','mira','fuoco'],['carica','mira','fuoco'],
         ['carica','fuoco','mira','fuoco'],['slancio','morso','presa']]
def key(k,f):return heroes[k]+f+'0'
clips={}
for k in range(5):
    for f,act in zip(dict.fromkeys(cycles[k]),actions[k]):clips[key(k,f)]=(k,act)
    for f in react[k]:clips[key(k,f)]=(k,'urto')
table=base.copy()
for n,(k,act) in clips.items():
    kind,page,v,t=table[n]
    assert (kind,v,t)==(2,1,1)
    table[n]=(kind,page,1,6 if act in ('carica','mira') else 8)
# Pivot, muzzle or grip position on each restored pose.
grips=[(101,157),(103,150),(113,151),(129,147)]
sights=[(129,111),(116,100),(108,138),(130,145)]
muzzles=[(129,109),(116,100),(110,134),(130,134)]
heads=[[(153,94),(106,92)],[(150,86),(122,84)],[(139,71),(128,65)],[(127,110),(128,107)],[(112,158)]]
def get(z,n):
    return np.array(Image.open(io.BytesIO(z.read('textures/'+slot(base[n][1])+'.png'))))
def render(src,n,j,z):
    if j==0:return src
    k,act=clips[n]
    f=n[4]
    t=j/(table[n][3]-1)
    result=src.copy()
    # Displace clusters inside the fixed alpha stencil, preserving pixels at the edges.
    def shift(cx,cy,w,h,dx,dy):
        weight=np.clip(1.45-((X-cx)/w)**2-((Y-cy)/h)**2,0,1)
        yy=np.clip(Y-np.rint(dy*weight).astype(int),0,255)
        xx=np.clip(X-np.rint(dx*weight).astype(int),0,255)
        other=result[yy,xx]
        take=(other[:,:,3]!=0)&(weight>0)
        result[take]=other[take]
    kick=[0, .7,1,.85,.58,.32,.13,0][j]
    lift=[0,2,5,8,11,14][min(j,5)]
    if act=='carica':
        x,y=grips[k]
        shift(x,y,32,20,2,-lift*.45)
    elif act=='mira':
        x,y=sights[k]
        shift(x,y,30,18,[0,3,2,1,0,0][j], [0,5,3,2,1,0][j])
        shift(x,y-17,20,12,0,t*2)
    elif act=='fuoco':
        x,y=muzzles[k]
        # Replace the muzzle flash with the corresponding unlit weapon underneath.
        ready=get(z,key(k,'GGFH'[k]))
        radius=[0,12,7,3,0,0,0,0][j]
        area=((X-x)**2+(Y-y)**2<39**2)&(ready[:,:,3]>0)
        # Some flash tips protrude beyond the unlit pose. Keep their contour in shadow.
        tips=((X-x)**2+(Y-y)**2<42**2)&(ready[:,:,3]==0)&(src[:,:,0]>95)&(src[:,:,1]<56)
        result[tips,:3]=palette[nearest(np.array([[48,32,28]]))[0]]
        if k==3:area&=(Y>113)&(Y<159)&(abs(X-x)<22)
        result[area]=ready[area]
        shift(x,y,32,23,(-2 if k==2 else 1)*kick,-[9,7,6,5][k]*kick)
        shift(x,y+24,46,16,0,-3*kick)
        y-=round([9,7,6,5][k]*kick)
    elif act=='urto':
        x,y=heads[k][react[k].index(f)]
        side=1 if f==react[k][0] else -1
        shift(127,y+46,59,45,side*6*kick,4*kick)
        shift(x,y,27,22,side*7*kick,-4*kick if k<3 else 5*kick)
        shift(130,181,50,24,-side*3*kick,2*kick)
    else:
        x,y={'slancio':(126,128),'morso':(111,116),'presa':(98,115)}[act]
        shift(x,y,25,24,-4*t,-5*kick)
        shift(x,y+9,16,12,0,(7 if act=='morso' else -5)*kick)
        shift(127,174,37,35,-4*t,-6*kick)
    im=Image.fromarray(result[:,:,:3])
    d=ImageDraw.Draw(im)
    def line(c,*pts):d.line(pts,fill=c)
    def box(c,x,y,w,h):d.rectangle((x,y,x+w-1,y+h-1),fill=c)
    def fist(x,y):
        dark,mid,tip=(('#222222','#777777','#bababa') if k==3 else
                      ('#562611','#b66a36','#ffc287'))
        box(dark,x-6,y-5,13,12)
        for q in range(3):
            box(mid,x-5,y-4+q*3,10-q,2)
            box(tip,x-4,y-4+q*3,4,1)
        line(tip,(x+4,y-5),(x,y-1),(x-3,y-1))
    if act=='carica':
        # The magazine and support hand move together into the low weapon.
        x+=[4,5,0,0][k]
        y-=round(lift*.45)
        drop=[0,5,11,8,3,0][j]
        w=[7,7,10,8][k]
        bottom=y+drop+9
        # Foreshortened wrist and cuff behind the magazine.
        if k!=3:
            ax,ay=[(88,155),(92,145),(135,151)][k]
            ex,ey=x+4,bottom+3
            for width,c in [(13,'#161616'),(10,['#9c552c','#929292','#000072'][k]),(4,['#d38a4c','#dadada','#1616aa'][k])]:
                d.line([(ax,ay),(ax,ey-4),(ex,ey)],fill=c,width=width,joint='curve')
            d.line([(ex-7 if k!=2 else ex+7,ey-6),(ex-8 if k!=2 else ex+8,ey+4)],fill='#353535',width=3)
        box('#191919',x-w//2-1,bottom-13,w+2,15)
        box('#545454',x-w//2,bottom-12,w,12)
        for q in range(2,w,3):box('#252525',x-w//2+q,bottom-11,1,10)
        if drop>6:box('#ffc064',x-w//2+1,bottom-13,w-2,2)
        box('#949494',x-w//2,bottom,w,1)
        if k!=3:fist(x+4,bottom+3)
        else:
            box('#252525',x-6,bottom,13,4)
            box('#acacac',x-5,bottom,11,1)
        line('#f4f4f4',(x-4,y-4),(x+6,y-5))
    if act=='mira':
        x+=[0,3,2,1,0,0][j];y+=[0,5,3,2,1,0][j]
        d.ellipse((x-5,y-5,x+5,y+5),fill='#242424',outline='#929292')
        d.ellipse((x-3,y-3,x+3,y+3),fill='#0a0a0a')
        box('#eeeeee',x-3+j,y-5,2,1)
        box('#252525',x-1,y-7,3,2)
        if k!=3:fist(x+6,y+10)
    if act=='fuoco':
        if radius:
            for r,c in [(radius,'#eb2900'),(radius*.62,'#ffb700'),(radius*.32,'#fffac9')]:
                d.polygon([(x+int(r*s),y+int(r*v)) for s,v in [(0,-1),(.26,-.32),(1,0),(.28,.28),(0,1),(-.32,.25),(-1,0),(-.25,-.28)]],fill=c)
        else:
            box('#111111',x-3,y-2,6,5)
            line('#bcbcbc',(x-4,y-2),(x-2,y-4),(x+2,y-4))
            box('#f0f0f0',x-3,y-4,2,1)
            if k!=3:fist(x+5,y+10)
    # Quantize only painted accents, retaining every untouched texel exactly.
    a=np.asarray(im)
    edit=(result[:,:,3]>0)&np.any(a!=result[:,:,:3],axis=2)
    result[edit,:3]=palette[nearest(a[edit])]
    result[src[:,:,3]==0]=0
    return result
def build():
    tmp=bank.with_suffix('.tmp')
    with zipfile.ZipFile(old) as z,zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED,compresslevel=2) as dst:
        for path in z.namelist():dst.writestr(path,z.read(path))
        for n in clips:
            a=get(z,n)
            for j in range(1,table[n][3]):
                frame=render(a,n,j,z)
                dst.writestr('textures/'+slot(table[n][1],0,j)+'.png',png(Image.fromarray(frame)))
    tmp.replace(bank)
    for lang in ('it','en'):
        for index in (1,2):
            tag,g=room(index,lang)
            for k in ([0,1,2] if index==1 else [3,4]):
                c=heroes[k]
                from restauro016 import walk
                seq='\n  '.join(c+' '+f+' 18' for f in cycles[k]+react[k])
                g['decorate.txt']=g['decorate.txt'].replace(c+' '+walk[k]+' 10',seq)
            g['mapinfo.txt']=g['mapinfo.txt'].replace(' 016',' 019')
            pack(dest/f'gesti019-{index}-{lang}.pk3',g)
if __name__=='__main__':build()
