"""Generate dedicated 16-view sprite bank, inspection hall and combat map."""
from pathlib import Path
import string,struct,json,subprocess,zipfile,io
from PIL import Image
from pompe008 import ROOT,indexed,png
from converti import resources
work=ROOT/'.re/009'
dest=ROOT/'mod/pk3'
angles='12345678ABCDEFGH'
models=[('P9MP',8),('F9ND',22),('V9DT',22)]

def packed(name,files):
    path=work/name
    with zipfile.ZipFile(path,'w') as z:
        for key,data in sorted(files.items()):
            z.writestr(zipfile.ZipInfo(key),data,compress_type=zipfile.ZIP_DEFLATED)
    path.replace(dest/name)

def sprites():
    subprocess.run(['g++','-std=c++17','-O3',ROOT/'mod/sculture009.cpp','-o',work/'render'],check=True)
    files={}
    with subprocess.Popen([work/'render'],stdout=subprocess.PIPE) as proc:
        for code,count in models:
            for pose in string.ascii_uppercase[:count]:
                for angle in angles:
                    raw=proc.stdout.read(256*256*3)
                    im=Image.frombytes('RGB',(256,256),raw)
                    mask=im.convert('L').point(lambda n:255 if n else 0)
                    sprite=indexed(im)
                    sprite.putalpha(mask)
                    files[f'sprites/{code}{pose}{angle}.png']=png(sprite,True)
        assert not proc.stdout.read(1) and proc.wait()==0
    packed('officina009.pk3',files)

def actor(name,code,hp,speed,delay):
    recovery=5 if name=='Fonditore' else 3
    return f"""
actor {name} : Guard
{{
 Scale 0.25
 Health {hp}
 Speed 1, {speed}
 States
 {{
 Spawn:
  {code} Q -1 NOP A_Look
  Stop
 Path:
  {code} ABCDEFGH 5 NOP A_Chase
  Loop
 See:
  {code} ABCDEFGH 3 NOP A_Chase
  Loop
 Missile:
  {code} IJK {delay} A_FaceTarget
  {code} L 2 bright A_WolfAttack
  {code} MNOP {recovery}
  Goto See
 Pain:
  {code} R 5
  Goto See
 Death:
  {code} S 5 A_Fall
  {code} T 5 A_Scream
  {code} U 5
  {code} V -1
  Stop
 }}
}}
"""

def exhibit(name,code,seq):
    return f"""
actor {name} : Actor
{{
 Scale 0.25
 States
 {{
 Spawn:
  {code} {seq}
  Loop
 }}
}}
"""

def level(lang,combat):
    tag='FORGE009' if combat else 'EXHIB009'
    if combat:
        m=json.loads((ROOT/'005-generatore/esempi/43/mappa.json').read_text())
        f=resources(m,False,lang,tag)
        f['mapinfo.txt']=f['mapinfo.txt'].replace('Officina 43' if lang=='it' else 'Foundry 43','Fonderia 009' if lang=='it' else 'Forge 009')
    else:
        with zipfile.ZipFile(dest/f'PUMP008A-{lang}.pk3') as z:
            f={k.replace('PUMP008A',tag):z.read(k).replace(b'PUMP008A',tag.encode()) if not k.endswith('.png') else z.read(k) for k in z.namelist() if not k.startswith('sprites/')}
        f['mapinfo.txt']=f['mapinfo.txt'].replace(b' 008',b' 009')
        f['xlat/forge.txt']=f['xlat/forge.txt'].decode().split('{600, PumpUnit')[0]+'}'
        f['decorate.txt']=f['decorate.txt'].decode().split('actor PumpUnit')[0]
    key=f'maps/{tag}.wad'
    wad=bytearray(f[key]);actors=list(struct.unpack_from('<4096H',wad,8238))
    xlat=f['xlat/forge.txt'].rstrip()[:-1]
    if combat:
        guards=[i for i,n in enumerate(actors) if n==108]
        assert len(guards)==17
        for j,i in enumerate(guards):actors[i]=620 if j%2==0 else 630
        xlat+='{620, Fonditore, 4, HOLOWALL, 1}\n{630, Vedetta, 4, HOLOWALL, 1}\n'
        f['decorate.txt']+=actor('Fonditore','F9ND',38,2,9)+actor('Vedetta','V9DT',20,4,5)
    else:
        actors[actors.index(601)]=actors[actors.index(611)]=0
        for x,y,n in [(54,12,601),(53,11,621),(55,11,631)]:
            assert actors[x+64*y]==0
            actors[x+64*y]=n
        xlat+='{600, PumpNine, 4, 0, 0}\n{620, HeavyStand, 4, 0, 0}\n{630, ScoutStand, 4, 0, 0}\n'
        f['decorate.txt']+=exhibit('PumpNine','P9MP','ABCDEFGH 4')
        for name,code,t in [('HeavyStand','F9ND',6),('ScoutStand','V9DT',4)]:
            f['decorate.txt']+=exhibit(name,code,f'Q 18\n  {code} ABCDEFGH {t}\n  {code} IJK {t}\n  {code} L 2 bright\n  {code} MNOP {t}')
    f['xlat/forge.txt']=xlat+'}\n'
    struct.pack_into('<4096H',wad,8238,*actors)
    f[key]=wad
    packed(f'{tag}-{lang}.pk3',f)

if __name__=='__main__':
    work.mkdir(parents=True,exist_ok=True)
    sprites()
    for lang in ('it','en'):
        for combat in (False,True):level(lang,combat)
