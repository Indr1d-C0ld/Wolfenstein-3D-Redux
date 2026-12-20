"""First person WL6 plates and palette-locked animation cells."""
from gesti019 import ROOT,dest,table,palette,bank as previous,room,pack
from restauro016 import source,detail,repeat,pin,X,Y,png
from ritratti018 import nearest,Image,ImageDraw,np,cv2,io,zipfile
import math,struct
work=ROOT/'.re/020'
work.mkdir(exist_ok=True,parents=True)
bank=dest/'armi020.pk3'
codes=['KNIF','PISG','MCHG','CHGG']
labels=['Coltello','Pistola','Mitra','Mitragliatrice']
def name(k,f,j):return f'W20{k}{f}{j:02}'
def indexed(img):
    a=np.array(img)
    mask=a[:,:,3]>0
    cols,ids=np.unique(a[mask,:3],axis=0,return_inverse=True)
    a[mask,:3]=palette[nearest(cols)][ids.reshape(-1)]
    a[~mask]=0
    return Image.fromarray(a)
def plate(k,f):
    ref=source(codes[k]+f+'0')
    src=repeat(np.asarray(ref))
    im=detail(ref,'object',0)
    d=ImageDraw.Draw(im)
    r,g,b,alpha=src.astype(int).transpose(2,0,1)
    flesh=(r>g+18)&(g>b+12)&(g>65)&(b>28)
    steel=(np.abs(r-b)<16)&(alpha>0)
    blue=(g>r+22)&(b>r+22)
    def line(c,*pts):d.line(pts,fill=c)
    def rivet(x,y):
        d.ellipse((x-2,y-2,x+2,y+2),fill='#242424',outline='#929292')
        line('#cdcdcd',(x-1,y),(x+1,y-1))
    # Skin follows the overlapping knuckles, thenar pad and thumb crease.
    for y,x in zip(*np.where(flesh)):
        if not flesh[y-2,x]:d.point((x,y),'#ffd7a6')
        if not flesh[y,x-1]:d.point((x,y),'#b56539')
    if k==1:
        x=130 if f in 'ABC' else 128
        y=int(np.where(flesh)[0].min())+16
        for i in range(3):
            u=x-20+i*3;v=y+2+i*5
            line('#ad5c33',(u,v-4),(u+4,v),(u+14,v+2),(u+24,v+1))
            line('#ffe1ac',(u+2,v-5),(u+6,v-2),(u+13,v))
        line('#874326',(x+18,y-6),(x+16,y+1),(x+8,y+5),(x+4,y+11))
        line('#ffd397',(x+17,y-5),(x+15,y),(x+6,y+4))
        for s in (-1,1):
            line('#383838',(x+s*14,y+13),(x+s*24,y+17),(x+s*29,y+24))
            line('#d6d6d6',(x+s*15,y+15),(x+s*22,y+18))
    if k==0:
        l,t,_,_=im.getbbox()
        guard=[259,242,226,194,226][ord(f)-65]
        line('#ffffff',(l+2,t+3),(l+6,guard-6),(l+10,guard-3))
        line('#646464',(l+4,t+6),(l+15,guard-5))
        line('#dadada',(l+7,t+9),(l+19,guard-4))
        if f!='A':
            x=int(np.where(flesh)[1].min())
            y=int(np.where(flesh)[0].min())
            for i in range(3):
                line('#a8512b',(x+3+i*5,y+5+i*6),(x+10+i*5,y+7+i*6),(x+18+i*5,y+5+i*6))
                line('#ffdaa1',(x+4+i*5,y+4+i*6),(x+12+i*5,y+5+i*6))
            line('#565656',(x+23,y+24),(x+36,y+17),(x+43,y+18))
            line('#e0e0e0',(x+24,y+25),(x+36,y+19))
            rivet(x+36,y+24)
    hands=np.array(im)
    im=detail(ref,'object',0)
    d=ImageDraw.Draw(im)
    # Centre lines, rear sights and separate cooling ribs in perspective.
    if k in (1,2):
        x=130 if k==1 and f not in 'D' else 128
        rows=np.where(steel[:,x])[0]
        top=int(rows[0])
        if k==1:
            y=top+21
            for s in (-1,1):
                line('#d6d6d6',(x+s*4,top+6),(x+s*7,y-1),(x+s*11,y+2))
                line('#202020',(x+s*8,y),(x+s*13,y+15))
                for i in range(4):line('#353535',(x+s*9,y+6+i*3),(x+s*13,y+5+i*3))
                rivet(x+s*7,y+16)
            d.rectangle((x-6,y-2,x+6,y+2),fill='#272727')
            for u in (-5,4):d.rectangle((x+u,y-2,x+u+1,y),fill='#efefda')
            line('#ffffff',(x,top+5),(x,top+9))
        else:
            for i in range(6):
                y=top+12+i*7
                w=4+i*2
                for s in (-1,1):
                    line('#353535',(x+s*3,y),(x+s*w,y+2),(x+s*(w+1),y+5))
                    line('#c5c5c5',(x+s*3,y-1),(x+s*w,y+1))
            line('#ebebeb',(x-1,top+5),(x-2,top+25))
            for s in (-1,1):rivet(x+s*14,top+45)
    if k==3:
        top=int(np.where(blue)[0].min())
        x=130
        for i in range(-4,5):
            u=x+i*6;v=top+14+abs(i)*2
            line('#003f43',(u,v),(x+i*16,260))
            line('#4fcece' if i>0 else '#cdffff',(u+1,v+2),(x+i*16+1,260))
            if i%2==0:rivet(u,v-1)
        for i in range(2):
            h=top+32+i*21
            line('#003637',(x-49,h+10),(x-22,h+2),(x+19,h+2),(x+49,h+10))
            line('#72dfde',(x-49,h+11),(x-22,h+3),(x+19,h+3),(x+49,h+11))
    a=np.array(im)
    glove=flesh|((Y>228)&(abs(X-128)>16)&steel) if k==1 else (alpha>0) if k==0 else flesh
    a[glove]=hands[glove]
    a[alpha==0]=0
    a[pin]=src[pin]
    return indexed(Image.fromarray(a))
def move(im,dx,dy):
    # The arms continue below the bottom of the viewport.
    out=Image.new('RGBA',im.size)
    out.paste(im,(dx,dy))
    if dy<0:out.paste(im.crop((0,255,256,256)).resize((256,-dy),0),(dx,256+dy))
    return out
def shot(k,f,j,base):
    if not j:return base[f]
    # The original five frames hold the action timing. Extra cells move along the strike or kick.
    i=ord(f)-66
    points=[(0,0),(-8,-6),(-10,-5),(7,5),(10,7)] if not k else [(0,0),(0,-3),(1,-9),(-1,4),(0,7)]
    a,b=points[i:i+2]
    strength=[1,1,.65,.45][k]
    dx,dy=[round((u+(v-u)*j/6)*strength) for u,v in zip(a,b)]
    out=move(base[f],dx,dy)
    if k and (f=='C' or (k==3 and f=='D')):
        d=ImageDraw.Draw(out)
        x,y=[(0,0),(130,153),(128,155),(130,159)][k]
        y+=dy
        rays=[0,12,16,10,7,3][j]*[0,1,2,3][k]
        for s in (-1,1):
            for m in (1,2):
                u=x+s*(rays+m*3)
                v=y-round(rays*(.4 if m==1 else .9))
                d.line([(round(.38*x+.62*u),round(.38*y+.62*v)),(u,v)],fill='#ff9933')
                d.point((u+s*3,v-3),'#ffffbe')
        return indexed(out)
    return out
def reload(k,j,base):
    # A hand-drawn supporting hand brings a magazine (or linked feed) up from below.
    up=[0,2,5,9,13,16,18,18,17,14,9,4,0,0,0,0,0,0][j]
    lift=[0,0,8,18,34,48,61,67,72,76,80,82,73,58,39,20,7,0][j]
    lock=[0]*10+[1,4,8,6,3,1,0,0]
    if j in (0,17):return base['A']
    dx=up+lock[j]
    out=move(base['B' if 2<=j<=14 else 'A'],dx,-up+lock[j])
    d=ImageDraw.Draw(out)
    def poly(c,*pts):d.polygon(pts,fill=c)
    def line(c,*pts):d.line(pts,fill=c)
    def box(c,x,y,w,h):d.rectangle((x,y,x+w-1,y+h-1),fill=c)
    x=round(54+lift*[0,.96,.8,.67][k])
    y=267-lift+[0,3,-2,4][k]
    if k==3:
        # Brass links feed into the left of the turquoise housing.
        for q in range(7):
            u=x-6*q;v=y+q*q//2
            box('#392613',u-1,v-1,7,23)
            box('#ae5922',u,v,5,20)
            box('#ffd374',u+1,v+2,2,15)
            box('#f3b559',u,v+18,5,2)
            box('#353535',u-1,v+11,6,4)
        box('#006161',x+3,y+1,17,23)
        box('#52caca',x+4,y+2,13,2)
        box('#003534',x+4,y+17,15,4)
    else:
        w=13 if k==1 else 18
        box('#242424',x-w//2-1,y-1,w+2,43)
        box('#575757',x-w//2,y,w,40)
        box('#bcbcbc',x-w//2,y,2,40)
        for q in range(4,w-2,4):box('#323232',x-w//2+q,y+3,2,34)
        box('#222222',x-w//2-2,y+39,w+5,4)
        if j<10:
            box('#975823',x-w//2+1,y-3,w-2,4)
            box('#ffd880',x-w//2+2,y-3,w-4,2)
    y+=18
    # Forearm, cuff, thenar pad and curled fingers. The thumb overlaps the feed.
    poly('#333333',(x-64,y+87),(x-28,y+14),(x+1,y+30),(x-17,y+85))
    poly('#848484',(x-61,y+86),(x-28,y+16),(x-2,y+29),(x-24,y+88))
    poly('#bcbcbc',(x-57,y+85),(x-27,y+17),(x-20,y+19),(x-45,y+78))
    for q in (0,3):line('#353535',(x-34,y+26+q),(x-17,y+34+q),(x-6,y+34+q))
    poly('#814326',(x-28,y+15),(x-24,y-6),(x-11,y-13),(x+7,y-7),(x+9,y+19),(x-7,y+30),(x-21,y+25))
    poly('#dc854f',(x-26,y+15),(x-22,y-5),(x-12,y-11),(x+7,y+16),(x-8,y+28),(x-18,y+25))
    for q in range(4):
        u=x-8-q;v=y-7+q*7
        poly('#8c4726',(u,v+1),(u+16,v-1),(u+19,v+4),(u+15,v+7),(u,v+8))
        poly('#f09b63',(u,v),(u+14,v-2),(u+17,v+1),(u+15,v+4),(u,v+6))
        line('#ffd49c',(u+3,v),(u+13,v-1),(u+15,v))
        line('#c57742',(u+6,v+2),(u+7,v+4))
    poly('#ad5931',(x-24,y+6),(x-15,y-9),(x-1,y-5),(x+3,y),(x-11,y+2),(x-18,y+14))
    poly('#ffb575',(x-23,y+4),(x-15,y-10),(x-2,y-6),(x+1,y-2),(x-12,y),(x-18,y+10))
    line('#ffe0b0',(x-19,y-4),(x-15,y-8),(x-5,y-5))
    return indexed(out)
def build():
    tmp=bank.with_suffix('.tmp')
    with zipfile.ZipFile(tmp,'w',zipfile.ZIP_DEFLATED) as z:
        for k in range(4):
            base={f:plate(k,f) for f in 'ABCDE'}
            for f in 'ABCDE':
                for j in range(1 if f=='A' else 6):
                    z.writestr('textures/'+name(k,f,j)+'.png',png(shot(k,f,j,base)))
            if k:
                for j in range(18):z.writestr('textures/'+name(k,'R',j)+'.png',png(reload(k,j,base)))
    tmp.replace(bank)
    for lang in ('it','en'):
        tag,g=room(0,lang)
        wad=g['maps/'+tag+'.wad']
        for x,y,num in [(31,34,50),(33,34,51),(32,34,49),(31,33,49),(33,33,49),(32,33,49)]:
            pos=8238+2*(y*64+x)
            assert struct.unpack_from('<H',wad,pos)[0]==0
            struct.pack_into('<H',wad,pos,num)
        g['mapinfo.txt']=g['mapinfo.txt'].replace(' 016',' 020')
        pack(dest/f'armi020-{lang}.pk3',g)
if __name__=='__main__':build()
