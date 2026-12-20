"""Palette-native service mats, spray foam, puddles and spreading flames."""
from nebbia033 import root,zipfile,io,Image,ImageDraw,pigment,np,x,y,math,noise,mist,ramp
def paint(i,j):
    t=j*math.tau/16
    shape=np.maximum(abs((x-64)/55),abs((y-116)/10))+.09*noise
    water=i in (203,204)
    if water:shape=np.hypot((x-64)/61,(y-116)/11)+.16*noise
    phase=np.sin(.12*x+.75*y+t+.7*noise)
    if water:
        l=.23+.17*phase+.20*noise+.23*(shape>.7)+.21*np.cos(y*.55+t)
        colors=[[16,23,30],[20,36,50],[29,46,74],[41,62,81],[55,88,103],[87,118,128],[164,186,188]]
    elif i==205:
        l=.50+.24*noise+.09*np.sin(x*.81+y*1.1)
        colors=[[44,48,52],[61,72,81],[80,96,101],[133,141,148],[166,177,177],[194,199,203],[229,235,237]]
    else:
        l=.39+.14*noise+.17*(shape>.78)-.18*(shape>.92)+.08*((x+y)%3==0)
        colors=[[27,19,13],[47,34,25],[74,47,30],[91,61,39],[119,87,52],[143,111,71],[167,137,89]]
    a=np.zeros((128,128,4),dtype='uint8')
    mask=shape<1
    a[mask,:3]=ramp(np.array(colors))[(l[mask]*7).astype(int).clip(0,6)];a[mask,3]=255
    im=Image.fromarray(a)
    if i==204:
        d=ImageDraw.Draw(im)
        for k in range(3):
            pts=[(u,int(115+5*math.sin(3*t+k+u*.14)-abs(11*math.sin(u*1.4+t*k)))) for u in range(13,116,6)]
            for w,c in [(3,(31,108,233)),(1,(201,244,255))]:d.line(pts,fill=pigment(c),width=w)
    if i==206:
        for u,offset in [(2,0),(46,8)]:
            im.alpha_composite(mist((j+offset)%24,'fire').resize((80,87),0),(u,38))
    return im.resize((256,256),0)
def package(name,entries):
    dst=root/('mod/pk3/'+name+'.pk3')
    with zipfile.ZipFile(dst.with_suffix('.tmp'),'w') as z:
        for key,im in entries:
            buf=io.BytesIO();im.save(buf,'PNG')
            z.writestr(zipfile.ZipInfo('textures/'+key+'.png'),buf.getvalue(),compress_type=zipfile.ZIP_DEFLATED)
    dst.with_suffix('.tmp').replace(dst)
if __name__=='__main__':
    package('clima034',((f'R{i}00{j:02d}',paint(i,j)) for i,n in enumerate([1,16,16,1,24],202) for j in range(n)))
