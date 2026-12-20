"""Generate native sprite banks, campaign replacements and local test scenes."""
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import math,subprocess,re,struct,zipfile,string,io,sys
from PIL import Image,ImageFilter
from originali012 import source
from uniformi011 import ROOT,angles,pack,dest,level as hall
from pompe008 import indexed,png
work=ROOT/'.re/014'
bank=dest/'bestiario014.pk3'
codes='DOGY MTNT HANS GRET SHAB GIFT FATF FAKE MECH HTLR BLKY PNKY CLYD INKY'.split()
actors='Dog Mutant Hans Gretel Schabbs Gift FatFace FakeHitler MechaHitler Hitler Blinky Pinky Clyde Inky'.split()
labels=['Pastore','Mutante','Hans','Gretel','Schabbs','Giftmacher','Fettgesicht','Sosia','Corazza','Fase finale','Blinky','Pinky','Clyde','Inky']
counts=[32,35]+[32]*8+[8]*4
def key(k,f):
    return ('Z' if f<24 else 'Y')+f'B{k:02} '+string.ascii_uppercase[f%24]
def anchor(k):
    return source(codes[k]+('A1' if k<2 else 'A0'))
def render(k):
    ref=anchor(k)
    color=max((n,rgb) for n,rgb in ref.getcolors() if rgb[3])[1]
    with (work/f'new{k}.rgb').open('wb') as out:
        subprocess.run([work/'render',str(k),str(int.from_bytes(bytes(color[:3]),'big'))],stdout=out,check=True)
def raw(stream):
    im=Image.frombytes('RGB',(256,256),stream.read(196608))
    im.putalpha(im.convert('L').point(lambda n:255 if n else 0))
    return im
def build(k):
    render(k)
    ref=anchor(k)
    # Keep one physical scale for every frame. The WL6 shadow occupies the bottom rows.
    height=min(242,4*(63-ref.getbbox()[1]))
    path=work/f'new{k}.rgb'
    with path.open('rb') as stream,zipfile.ZipFile(work/f'{k}.zip','w') as z:
        first=raw(stream)
        l,t,r,b=first.getbbox()
        sy=height/(b-t)
        sx=min(sy,248/((106 if k==7 else 122 if k==8 else 118 if k>=10 else 104)*2))
        if k==0:sx=sy
        stream.seek(0)
        for f in range(counts[k]):
            for i,angle in enumerate(angles):
                im=raw(stream)
                l,t,r,b=im.getbbox()
                ratio=min(1.,250/(sx*(r-l)),251/(sy*(b-t)))
                size=(round((r-l)*sx*ratio),round((b-t)*sy*ratio))
                tile=im.crop((l,t,r,b)).resize(size,Image.Resampling.LANCZOS)
                mask=tile.getchannel('A').point(lambda n:255 if n>=128 else 0)
                # Reproject pigments from the nearest available WL6 walk frame.
                if f<16 and k<10:
                    letter=chr(65+(k==1)+(f//4))
                    view=str(1+i//2) if k<2 else '0'
                    donor=source(codes[k]+letter+view)
                    donor=donor.crop(donor.getbbox()).resize(size,Image.Resampling.BILINEAR)
                    color=donor.convert('RGBa').filter(ImageFilter.GaussianBlur(2)).convert('RGBA')
                    amount=.15 if k<2 else .16*max(0,math.cos(i*math.pi/8))**3
                    tile=Image.composite(color,tile,color.getchannel('A').point(lambda a:int(amount*a)))
                sprite=indexed(tile.convert('RGB'));sprite.putalpha(mask)
                out=Image.new('RGBA',(256,256))
                x=max(2,min(254-size[0],128+round((l-128)*sx*ratio)))
                y=255-size[1]-(round(4+3*math.sin(f*math.pi/4)) if k>=10 else 0)
                out.paste(sprite,(x,max(1,y)))
                z.writestr('sprites/'+key(k,f).replace(' ','')+angle+'.png',png(out,True))
    path.unlink()
    print(codes[k],counts[k]*16,flush=True)
def sprites():
    subprocess.run(['g++','-std=c++17','-O3',ROOT/'mod/bestiario014.cpp','-o',work/'render'],check=True)
    with ProcessPoolExecutor(7) as pool:list(pool.map(build,range(14)))
    files={}
    for k in range(14):
        with zipfile.ZipFile(work/f'{k}.zip') as z:files.update({n:z.read(n) for n in z.namelist()})
    pack(bank,files)

from remaster013 import codes as old,extra
originals=actors+['Guard','Officer','WolfensteinSS']
def native(k):
    actor=originals[k]
    folder=ROOT/'.re/ecwolf010/wadsrc/static/actors/wolf'
    path='wolfguards' if k<2 or k>=14 else 'wolfbosses' if k<7 else 'hitler' if k<10 else 'wolfghosts'
    data=(folder/(path+'.txt')).read_text()
    block=re.search(r'^actor '+actor+r'\b.*?\bstates\s*\{(.*?)\n\s*\}',data,re.M|re.S|re.I).group(1)
    return [s.split('//')[0].strip() for s in block.splitlines() if s.split('//')[0].strip()]

def frames(k,state,letter,action,number):
    if k>=14:
        idx=k-14
        def slot(c):return (extra[idx] if c.islower() else old[idx])+' '+c.upper()
        if state=='Spawn':seq='A'
        elif state in ('See','Path'):
            start=4*(ord(letter)-ord('A' if k==16 else 'B'))
            seq='BaCbDcEdFeGfHgIh'[start:start+4]
            if 'Chase' not in action:seq=seq[-1]
        elif state=='Pain':seq='QR'[number]
        elif state=='Death':seq=(['S','T','UV','W','X'] if k==15 else ['S','TU','VW','X'])[number]
        else:seq='NOYPZ' if 'WolfAttack' in action else 'JK' if number==0 else 'LM'
        return [slot(c) for c in seq]
    if k>=10:start=4*(ord(letter)-65);seq=range(start,start+4)
    elif state=='Spawn':seq=[34 if k==1 else 0]
    elif state in ('Path','See'):
        start=4*(ord(letter)-65-(k==1))
        seq=range(start,start+4) if 'Chase' in action else [start+3]
    elif state=='Pain':seq=[32+number]
    elif state=='Death':
        first='HLHHGGIFHH'[k]
        count=[4,5,4,4,4,4,4,6,4,8][k]
        n=ord(letter)-ord(first)
        seq=[0] if n<0 else range(n*8//count+24,(n+1)*8//count+24)
    elif k==0:seq=[[16,17],[18,19],[20,21],[22,23],[16,0]][number]
    elif 'Attack' in action or 'Missile' in action:seq=[20,21,22,23]
    elif number==0:seq=[16,17,18,19]
    elif k in (4,5):seq=[19,20]
    else:seq=[18,19]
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
            elif ticks<len(seq):seq=seq[::math.ceil(len(seq)/ticks)]
            total=0
            for j,pose in enumerate(seq):
                end=round((j+1)*ticks/len(seq))
                suffix=action if j==0 else ''
                if j and 'A_Chase' in action:suffix='NOP '+action[action.index('A_Chase'):]
                rows.append(f'  {pose} {(end-total)/2:g} {suffix}'.rstrip())
                total=end
            assert total==ticks and (ticks<=0 or len(seq)<=ticks)
    return '\n'.join(rows+[' }','}',''])

groups=[[0,1],[2,3,4],[5,6],[7,8,9],[10,11,12,13]]
def room(lang,group,live=False,view=12):
    tag,g=hall(lang,'mostra')
    new=f'B14{"A" if live else "M"}{group:03}X'
    wad=g.pop(f'maps/{tag}.wad').replace(tag.encode(),new.encode())
    g['melux.bin']=new.encode()+g['melux.bin'][8:]
    for n in ('mapinfo.txt','melchior.json'):g[n]=g[n].replace(tag,new).replace('Uniformi 011','Bestiario 014').replace('Uniforms 011','Bestiary 014')
    dec=g['decorate.txt'].split('actor ModelBRUN')[0]
    xlat=g['xlat/forge.txt'].split('{740, ModelBRUN')[0]
    ids=[group] if live else groups[group]
    plane=[0]*4096
    plane[35*64+32]=19
    for j,k in enumerate(ids):
        who=originals[k] if live else 'Study'+actors[k]
        if not live:
            poses=list(range(8)) if k>=10 else list(range(24))+[22,19,17,16]
            seq='\n'.join('  '+key(k,n)+(' 2 bright' if n==20 else ' 2.5') for n in poses)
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
    dec+='actor RestoredDeadGuard : DeadGuard replaces DeadGuard\n{\n Scale 0.25\n States\n {\n Spawn:\n  RGRD X -1\n  Stop\n }\n}\n'
    # ECWolf compares the exact ClassDef pointer in A_BossDeath.
    native_info=(ROOT/'.re/ecwolf010/wadsrc/static/mapinfo/wolf3d.txt').read_text()
    info=''
    for episode,boss in [(1,'Schabbs'),(2,'Hitler'),(3,'Gift'),(5,'FatFace')]:
        block=re.search(r'map "MAP'+str(episode)+r'9"\s*\{[^}]*',native_info).group(0)
        info+=block+f'  specialaction = "Restored{boss}", "Exit_Victory"\n}}\n'
    pack(dest/'campagna014.pk3',{'decorate.txt':dec,'mapinfo.txt':info})
    for lang in ('it','en'):
        for j in range(len(groups)):
            tag,g=room(lang,j)
            pack(dest/f'{tag}-{lang}.pk3',g)

if __name__=='__main__':
    work.mkdir(parents=True,exist_ok=True)
    maps()
    if '--maps' not in sys.argv:sprites()
