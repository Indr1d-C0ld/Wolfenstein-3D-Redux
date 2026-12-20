"""Reproject local WL6 pigments and dimensions on articulated views."""
import subprocess, string, re
from concurrent.futures import ProcessPoolExecutor
from functools import lru_cache
from PIL import Image,ImageFilter
import numpy as np
from originali012 import source,originals,letters
from pompe008 import indexed,png
from uniformi011 import ROOT,dest,pack,angles,level as base,codes as previous
work=ROOT/'.re/013'
bank=dest/'remaster013.pk3'
codes=('RGRD','ROFF','RSSW')
extra=('WGRD','WOFF','WSSW')
poses=string.ascii_uppercase

@lru_cache(None)
def guide(k,p,i):
    a=source(originals[k]+letters[k][p]+str(i%8+1))
    return a.crop(a.getbbox())

@lru_cache(None)
def model(k,f,i):
    with (work/'models.rgb').open('rb') as stream:
        n=256*256*3
        stream.seek(((k*34+f)*16+i)*n)
        im=Image.frombytes('RGB',(256,256),stream.read(n))
    im.putalpha(im.convert('L').point(lambda n:255 if n else 0))
    return im.crop(im.getbbox())

def frame(k,f,i):
    body=model(k,f,i)
    idle=model(k,0,i)
    step=(f-26)*2+1 if f>=26 else (f-1)*2 if 1<=f<=8 else None
    samples=[]
    for j in ([i//2,i//2+1] if i%2 else [i//2]):
        if step is None:samples.append((guide(k,0,j),1))
        else:
            t=step%4/4
            samples.append((guide(k,1+step//4,j),1-t))
            if t:samples.append((guide(k,1+(step//4+1)%4,j),t))
    def mean(attr):
        return 4*sum(getattr(a,attr)*w for a,w in samples)/sum(w for a,w in samples)
    h=mean('height')*body.height/idle.height
    w=mean('width')*body.width/idle.width
    if step is not None:
        w=.73*mean('width')+.27*body.width*h/body.height
        h=.8*mean('height')+.2*h
    if f>=9 and f<26:
        w=.35*w+.65*body.width*h/body.height
    scale=min(1,252/max(w,h))
    size=round(w*scale),round(h*scale)
    im=body.resize(size,Image.Resampling.LANCZOS)
    mask=im.getchannel('A').point(lambda x:255 if x>=128 else 0)
    if f<18 or f>=24:
        # Match horizontal spans per scanline before transferring diffuse pigment.
        # Premultiply alpha across adjacent views to avoid black seams.
        y,x=np.indices(mask.size[::-1])
        def limits(m):
            return m.argmax(1)[:,None],m.shape[1]-1-m[:,::-1].argmax(1)[:,None]
        left,right=limits(np.asarray(mask))
        u=np.clip((x-left)/np.maximum(1,right-left),0,1)
        mix=np.zeros((*x.shape,4),dtype='float32')
        for ref,weight in samples:
            a=np.asarray(ref.resize(size,Image.Resampling.NEAREST))
            l,r=limits(a[:,:,3])
            mix+=weight*a[y,np.rint(l+u*(r-l)).astype(int)]
        pigment=Image.fromarray(np.uint8(mix/sum(w for a,w in samples))).convert('RGBa').filter(ImageFilter.GaussianBlur(2)).convert('RGBA')
        rgb=np.asarray(im,dtype='float32')[:,:,:3]
        donor=np.asarray(pigment,dtype='float32')
        low=np.asarray(im.convert('RGB').filter(ImageFilter.GaussianBlur(3)),dtype='float32')
        strength=np.where(y<size[1]*.21,.18,.41) if f<9 or f>=26 else .16
        rgb+=(donor[:,:,:3]-low)*(strength*donor[:,:,3]/255)[:,:,None]
        im=Image.fromarray(np.uint8(rgb.clip(0,255)))
    out=Image.new('RGBA',(256,256))
    tile=indexed(im.convert('RGB'))
    tile.putalpha(mask)
    out.paste(tile,(128-size[0]//2,256-size[1]))
    return out

def batch(n):
    k,f=divmod(n,34)
    key=codes[k]+poses[f] if f<26 else extra[k]+poses[f-26]
    return {f'sprites/{key}{a}.png':png(frame(k,f,i),True) for i,a in enumerate(angles)}

def sprites():
    subprocess.run(['g++','-std=c++17','-O3',ROOT/'mod/soldati013.cpp','-o',work/'render'],check=True)
    with (work/'models.rgb').open('wb') as out:subprocess.run([work/'render'],stdout=out,check=True)
    data={}
    with ProcessPoolExecutor(5) as pool:
        for group in pool.map(batch,range(102)):data.update(group)
    pack(bank,data)

def level(lang,mode,case='',view=None):
    old,f=base(lang,mode,case,view)
    tag=old.replace('011','013')
    f[f'maps/{tag}.wad']=f.pop(f'maps/{old}.wad').replace(old.encode(),tag.encode())
    f['melux.bin']=tag.encode()+f['melux.bin'][8:]
    for key in ('mapinfo.txt','melchior.json'):f[key]=f[key].replace(old,tag).replace(' 011',' 013')
    lines=[]
    for line in f['decorate.txt'].splitlines():
        fields=line.split()
        if not fields or fields[0] not in previous:
            lines.append(line);continue
        k=previous.index(fields[0])
        main,aux=codes[k],extra[k]
        letters_,duration=fields[1:3]
        suffix=''.join(' '+x for x in fields[3:])
        if set(letters_)<=set('BCDEFGHI'):
            for letter in letters_:
                mid=poses[ord(letter)-ord('B')]
                if not suffix and len(letters_)==1:
                    lines.append(f'  {aux} {mid} {duration}')
                else:
                    t=int(float(duration))*.5
                    lines.extend([f'  {main} {letter} {float(duration)-t:g}{suffix}',f'  {aux} {mid} {t:g}{suffix}'])
        elif letters_=='OP':lines.append(f'  {main} OYPZ 2.5')
        elif letters_=='P':
            lines.extend([f'  {main} Y 1{suffix}',f'  {main} P 1' if suffix else f'  {main} PZ 2'])
        else:lines.append(line.replace(fields[0],main,1))
    f['decorate.txt']='\n'.join(lines)+'\n'
    return tag,f

def maps():
    for lang in ('it','en'):
        for mode in ('mostra','cortile','azione'):
            tag,f=level(lang,mode)
            pack(dest/f'{tag}-{lang}.pk3',f)

if __name__=='__main__':
    work.mkdir(parents=True,exist_ok=True)
    maps()
    sprites()
