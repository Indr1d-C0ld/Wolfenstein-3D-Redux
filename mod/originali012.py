"""Reconstruct local VSWAP sprites, retaining source pixels at the original angles."""
import re,io,struct,zipfile,string
from PIL import Image,PngImagePlugin
from turno010 import ROOT,dest,pack,level as base,roles
from uniformi011 import level as showcase,angles,codes as modern,actor
work=ROOT/'.re/012'
bank=dest/'originali012.pk3'
codes=('PGRD','POFF','PSSW')
originals=('GARD','OFFI','SSWV')
letters=('ABCDE','ABCDE','WABCD')
raw=(ROOT/'pre_assets/Wolf3D/WOLF3D/WOLF3D/VSWAP.WL6').read_bytes()
pal=bytes(c*255//63 for c in (ROOT/'.re/run/lab/gamepal.dac').read_bytes())
mapping=(ROOT/'.re/ecwolf010/wadsrc/static/wl6map.txt').read_text()
names=re.findall('"([^"]+)"',mapping.split('sprites\n{')[1].split('}')[0])
def source(name):
    total,start,stop=struct.unpack_from('<3H',raw)
    idx=start+names.index(name)
    assert start<=idx<stop
    offset=struct.unpack_from('<I',raw,6+idx*4)[0]
    size=struct.unpack_from('<H',raw,6+total*4+idx*2)[0]
    assert offset and size
    page=raw[offset:offset+size]
    def u(at):return struct.unpack_from('<H',page,at)[0]
    left,right=struct.unpack_from('<HH',page)
    assert 0<=left<=right<64
    im=Image.new('RGBA',(64,64))
    for x in range(left,right+1):
        p=u(4+2*(x-left))
        while u(p):
            lo,hi=u(p+4)//2,u(p)//2
            assert 0<=lo<hi<=64
            for y in range(lo,hi):
                c=page[(u(p+2)+y)&65535]*3
                im.putpixel((x,y),tuple(pal[c:c+3])+(255,))
            p+=6
    return im

def midway(a,b):
    # Horizontal correspondence on the two outlines. A single donor for each
    # contiguous region prevents double eyes, broken belts and duplicate weapons.
    out=Image.new('RGBA',a.size)
    A,B=a.load(),b.load()
    def bounds(frame,y):
        xs=[x for x in range(64) if frame[x,y][3]]
        if xs:return xs[0],xs[-1]
    aa=[bounds(A,y) for y in range(64)]
    bb=[bounds(B,y) for y in range(64)]
    for y,(p,q) in enumerate(zip(aa,bb)):
        if not (p and q):continue
        lo=(p[0]+q[0]+1)//2;hi=(p[-1]+q[-1]+1)//2
        for x in range(lo,hi+1):
            t=(x-lo)/max(1,hi-lo)
            u=round(p[0]+(p[-1]-p[0])*t);v=round(q[0]+(q[-1]-q[0])*t)
            ca,cb=A[u,y],B[v,y]
            if y<29 or y>=46:color=ca
            else:color=cb
            out.putpixel((x,y),color)
    return out

def encode(im):
    meta=PngImagePlugin.PngInfo()
    meta.add(b'grAb',struct.pack('>ii',32,64))
    buf=io.BytesIO()
    im.save(buf,'PNG',pnginfo=meta)
    return buf.getvalue()

def sprites():
    files={}
    for code,src,poses in zip(codes,originals,letters):
        table={}
        for i,pose in enumerate(poses):
            row=max(0,2*i-1)
            for k in range(8):table[row,k*2]=source(src+pose+str(k+1))
            for k in range(1,16,2):table[row,k]=midway(table[row,k-1],table[row,(k+1)%16])
        for row in (2,4,6,8):
            for k in range(16):table[row,k]=midway(table[row-1,k],table[1 if row==8 else row+1,k])
        for (row,k),im in table.items():
            files[f'sprites/{code}{chr(65+row)}{angles[k]}.png']=encode(im)
    pack(bank,files)

def level(lang,mode):
    if mode=='mostra':
        old,f=showcase(lang,mode)
        s=f['decorate.txt'].replace('Scale 0.25','Scale 1.0')
        for src,code in zip(modern,codes):
            s=s.replace(f'  {src} JKLM 5\n  {src} N 2 bright\n  {src} OP 5\n','').replace(src+' ',code+' ')
        # Leave model class names consistent with the XLAT table.
        for src,code in zip(modern,codes):s=s.replace('Model'+code,'Model'+src)
        f['decorate.txt']=s
    else:
        old,f=base(lang,mode=='cortile')
        for code,role in zip(codes,roles):
            movement=actor(code,role).split(' Spawn:')[1].split(' Missile:')[0]
            # Inherited Pain jumps to the parent's See sequence. Bind it
            # locally so movement remains extended after a non-fatal hit.
            hurt='HI' if role[2]=='WolfensteinSS' else 'IJ'
            movement+=f''' Pain:
  {role[3]} {hurt[0]} 5 A_JumpIf(health & 1, 1)
  Goto See
  {role[3]} {hurt[1]} 5
  Goto See
'''
            key='actor '+role[1]+' : '+role[2]+'\n{\n States\n {\n'
            assert key in f['decorate.txt']
            f['decorate.txt']=f['decorate.txt'].replace(key,key+' Spawn:'+movement)
    tag=old[:4]+'012A'
    f['maps/'+tag+'.wad']=f.pop('maps/'+old+'.wad').replace(old.encode(),tag.encode())
    f['mapinfo.txt']=f['mapinfo.txt'].replace(old,tag).replace(' 010',' 012').replace(' 011',' 012')
    f['melux.bin']=tag.encode()+f['melux.bin'][8:]
    f['melchior.json']=f['melchior.json'].replace(old,tag)
    return tag,f
if __name__=='__main__':
    work.mkdir(exist_ok=True)
    sprites()
    for lang in ('it','en'):
        for mode in ('mostra','cortile','azione'):
            tag,files=level(lang,mode)
            pack(dest/f'{tag}-{lang}.pk3',files)
