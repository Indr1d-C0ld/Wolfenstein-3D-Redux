"""Officina 015. Single independent campaign bank, locomotion sampled at 24 phases."""
import re
from bestiario014 import (Path,sys,subprocess,math,io,zipfile,string,struct,Image,ImageFilter,
    pack,ROOT,dest,angles,source,hall,raw,native,originals,groups as base_groups,
    codes as base_codes,labels as base_labels)
from pompe008 import indexed,png
from concurrent.futures import ProcessPoolExecutor
from functools import lru_cache
work=ROOT/'.re/015'
bank=dest/'bestiario015.pk3'
codes=base_codes+['GARD','OFFI','SSWV']
labels=base_labels+['Guardia','Ufficiale','Mitragliere']
groups=base_groups+[[14,15,16]]
counts=[48,51]+[48]*8+[16]*4+[51]*3
def key(k,f):
    assert 0<=f<counts[k]
    return 'V'+str(k).zfill(2)+'ABC'[f//24]+' '+string.ascii_uppercase[f%24]
def anchor(k):
    return source(codes[k]+('W1' if k==16 else 'A1' if k in (0,1,14,15) else 'A0'))

@lru_cache(None)
def guide(k,n,i):
    letter=chr(65+(k in (1,14,15))+n%4)
    donor=source(codes[k]+letter+str(i))
    return donor.crop(donor.getbbox()).resize((100,160),Image.Resampling.BILINEAR).convert('RGBa').filter(ImageFilter.GaussianBlur(1.7))
def pigment(k,f,i):
    # Interpolate time and yaw in premultiplied space before applying the source colour.
    def sample(view):
        p=f//6
        return Image.blend(guide(k,p,view),guide(k,p+1,view),(f%6)/6)
    if k in (0,1,14,15,16):
        ref=sample(i//2+1)
        if i%2:ref=Image.blend(ref,sample((i//2+1)%8+1),.5)
        strength=.19
    else:
        ref=sample(0)
        strength=.18*max(0,math.cos(i*math.pi/8))**3
    return ref.convert('RGBA'),strength

def build(k):
    ref=anchor(k)
    color=max((n,rgb) for n,rgb in ref.getcolors() if rgb[3])[1]
    path=work/f'{k}.rgb'
    with path.open('wb') as out:
        subprocess.run([work/'render',str(k),str(int.from_bytes(bytes(color[:3]),'big'))],stdout=out,check=True)
    spirit=10<=k<14
    with path.open('rb') as stream,zipfile.ZipFile(work/f'{k}.zip','w') as z:
        first=raw(stream)
        l,t,r,b=first.getbbox()
        height=min(242,4*(63-ref.getbbox()[1]))
        if k>=14:height+=4
        sy=height/(b-t)
        sx=sy*(1.12 if k==16 else 1)
        if k in (6,7,8):sx=min(sx,1.08)
        stream.seek(0)
        for f in range(counts[k]):
            for i,angle in enumerate(angles):
                im=raw(stream)
                l,t,r,b=im.getbbox()
                ratio=min(1.,250/(sx*(r-l)),251/(sy*(b-t)))
                size=(round((r-l)*sx*ratio),round((b-t)*sy*ratio))
                tile=im.crop((l,t,r,b)).resize(size,Image.Resampling.LANCZOS)
                mask=tile.getchannel('A').point(lambda n:255 if n>=128 else 0)
                if f<24 and not spirit:
                    donor,factor=pigment(k,f,i)
                    donor=donor.resize(size,Image.Resampling.BILINEAR)
                    tile=Image.composite(donor,tile,donor.getchannel('A').point(lambda a:int(factor*a)))
                sprite=indexed(tile.convert('RGB'));sprite.putalpha(mask)
                out=Image.new('RGBA',(256,256))
                x=max(2,min(254-size[0],128+round((l-128)*sx*ratio)))
                lift=round(4+3*math.sin(f*math.pi/8)) if spirit else 0
                if k==0 and 24<=f<36:lift=round(10*math.sin(math.pi*(f-23)/13)**2)
                out.paste(sprite,(x,max(1,255-size[1]-lift)))
                z.writestr('sprites/'+key(k,f).replace(' ','')+angle+'.png',png(out,True))
        assert not stream.read(1)
    path.unlink()
    print(codes[k],counts[k]*16,flush=True)
def sprites():
    subprocess.run(['g++','-std=c++17','-O3',ROOT/'mod/bestiario015.cpp','-o',work/'render'],check=True)
    with ProcessPoolExecutor(7) as pool:list(pool.map(build,range(17)))
    files={}
    for k in range(17):
        with zipfile.ZipFile(work/f'{k}.zip') as z:files.update({n:z.read(n) for n in z.namelist()})
    pack(bank,files)

def frames(k,state,letter,action,number):
    if 10<=k<14:
        start=8*(ord(letter)-65)
        seq=range(start,start+8)
    elif state=='Spawn':seq=[50 if k in (1,14,15,16) else 0]
    elif state in ('Path','See'):
        quarter=ord(letter)-65-(k in (1,14,15))
        # The first and third beats have a native pause. Continue the animation
        # through it, but never run the chase thinker during that interval.
        start=quarter*6
        if quarter%2:seq=range(start,start+6)
        elif 'Chase' in action:seq=range(start,start+5)
        else:seq=[start+5]
    elif state=='Pain':seq=[48+number]
    elif state=='Death':
        first='HLHHGGIFHH----KKJ'[k]
        count=[4,5,4,4,4,4,4,6,4,8,0,0,0,0,4,5,4][k]
        n=ord(letter)-ord(first)
        if n<0:seq=[0]
        elif n==count-1:seq=[47]
        else:seq=range(36+n*11//(count-1),36+(n+1)*11//(count-1))
    elif k==0:seq=[range(24,27),range(27,30),range(30,33),[33,34],[35,0]][number]
    elif 'Attack' in action or 'Missile' in action:
        seq=range(30,34 if k==16 and number<8 else 36)
    elif k in (14,15,16):
        seq=range(24,27) if number==0 else range(27,30) if number==1 else [29]
    elif number==0:seq=range(24,30)
    elif k in (4,5):seq=[29,30] if number==1 else [30]
    else:seq=[29]
    return [key(k,n) for n in seq]

def replacement(k):
    actor=originals[k]
    rows=[f'actor Restored{actor} : {actor} replaces {actor}','{',' Scale 0.25',' States',' {']
    for line in native(k):
        if line.endswith(':'):state=line[:-1];number=0
        parts=line.split(maxsplit=3)
        if len(parts)<3:
            rows.append('  '+line);continue
        code,letters,dt=parts[:3]
        action=parts[3] if len(parts)>3 else ''
        ticks=int(float(dt)*2)
        for letter in letters:
            seq=frames(k,state,letter,action,number)
            number+=1
            if ticks<=0:seq=seq[:1]
            elif ticks<len(seq):seq=[seq[j*len(seq)//ticks] for j in range(ticks)]
            total=0
            for j,pose in enumerate(seq):
                end=round((j+1)*ticks/len(seq))
                suffix=action if j==0 else ''
                if j and 'A_Chase' in action:suffix='NOP '+action[action.index('A_Chase'):]
                rows.append(f'  {pose} {(end-total)/2:g} {suffix}'.rstrip())
                total=end
            assert total==ticks and (ticks<=0 or len(seq)<=ticks)
    return '\n'.join(rows+[' }','}',''])


def room(lang,group,live=False,view=12):
    tag,g=hall(lang,'mostra')
    new=f'B15{"A" if live else "M"}{group:03}X'
    wad=g.pop(f'maps/{tag}.wad').replace(tag.encode(),new.encode())
    g['melux.bin']=new.encode()+g['melux.bin'][8:]
    for n in ('mapinfo.txt','melchior.json'):g[n]=g[n].replace(tag,new).replace('Uniformi 011','Bestiario 015').replace('Uniforms 011','Bestiary 015')
    dec=g['decorate.txt'].split('actor ModelBRUN')[0]
    xlat=g['xlat/forge.txt'].split('{740, ModelBRUN')[0]
    ids=[group] if live else groups[group]
    plane=[0]*4096
    plane[35*64+32]=19
    for j,k in enumerate(ids):
        who=originals[k] if live else 'Study'+originals[k]
        if not live:
            poses=list(range(16)) if 10<=k<14 else list(range(36))+([28,26,24] if 0<k<10 else [])
            seq='\n'.join('  '+key(k,n)+(' 1.5 bright' if n==30 else ' 1.5') for n in poses)
            dec+=f'actor {who} : Actor\n{{\n Scale 0.25\n States\n {{\n Spawn:\n{seq}\n  Loop\n }}\n}}\n'
        start=740+20*j
        xlat+=f'{{{start}, {who}, 16, 0, 0}}\n'
        x=32+2*j-(len(ids)-1)
        plane[(30 if live or len(ids)==4 else 31)*64+x]=start+view
    struct.pack_into('<4096H',wad,8238,*plane)
    g[f'maps/{new}.wad']=wad
    g['decorate.txt']=dec
    g['xlat/forge.txt']=xlat+'}\n'
    return new,g

def maps():
    dec=''.join(replacement(k) for k in range(17))
    dec+='actor RestoredDeadGuard : DeadGuard replaces DeadGuard\n{\n Scale 0.25\n States\n {\n Spawn:\n  V14B X -1\n  Stop\n }\n}\n'
    # ECWolf compares the exact ClassDef pointer in A_BossDeath.
    native_info=(ROOT/'.re/ecwolf010/wadsrc/static/mapinfo/wolf3d.txt').read_text()
    info=''
    for episode,boss in [(1,'Schabbs'),(2,'Hitler'),(3,'Gift'),(5,'FatFace')]:
        block=re.search(r'map "MAP'+str(episode)+r'9"\s*\{[^}]*',native_info).group(0)
        info+=block+f'  specialaction = "Restored{boss}", "Exit_Victory"\n}}\n'
    pack(dest/'campagna015.pk3',{'decorate.txt':dec,'mapinfo.txt':info})
    for lang in ('it','en'):
        for j in range(len(groups)):
            tag,g=room(lang,j)
            pack(dest/f'{tag}-{lang}.pk3',g)

if __name__=='__main__':
    work.mkdir(parents=True,exist_ok=True)
    maps()
    if '--maps' not in sys.argv:sprites()
