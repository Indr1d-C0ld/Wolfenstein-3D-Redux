"""011: independent soldier bank, tactical level variants and inspection hall."""
from pathlib import Path
import struct,string,subprocess,json
from PIL import Image
from pompe008 import indexed,png
from turno010 import ROOT,dest,pack,roles,level as original
work=ROOT/'.re/011'
bank=dest/'uniformi011.pk3'
codes=('BRUN','ALBO','AZUR')
angles='12345678ABCDEFGH'
poses=string.ascii_uppercase[:24]

def sprites():
    subprocess.run(['g++','-std=c++17','-O3',ROOT/'mod/soldati011.cpp','-o',work/'render'],check=True)
    data={}
    with subprocess.Popen([work/'render'],stdout=subprocess.PIPE) as proc:
        for code in codes:
            for pose in poses:
                for angle in angles:
                    im=Image.frombytes('RGB',(256,256),proc.stdout.read(256*256*3))
                    mask=im.convert('L').point(lambda n:255 if n else 0)
                    sprite=indexed(im)
                    sprite.putalpha(mask)
                    data[f'sprites/{code}{pose}{angle}.png']=png(sprite,True)
        assert not proc.stdout.read(1) and proc.wait()==0
    pack(bank,data)

def actor(code,role):
    # NOP marks the first function slot. Keep A_Chase as a per-tick thinker
    # and keep the two 1.5 pauses and native shooting timeline of 010.
    num,name,base,_,_,_,shots,damage=role
    half=3 if shots==1 else 4.5
    seq=f'  {code} J {half} A_FaceTarget\n  {code} K {half}\n  {code} L {half} A_FaceTarget\n  {code} M {half}\n'
    for i in range(shots):
        if i:seq+=f'  {code} P 2 A_FaceTarget\n  {code} M 3\n'
        seq+=f'  {code} N 1.5 bright A_WolfAttack(0, "*", 1.0, {damage})\n  {code} O 1.5\n'
    death=(3,2.5,5.5,5.5,5.5) if shots==1 else (4,3.5,7.5,4,3.5)
    return f"""actor {name} : {base}
{{
 Scale 0.25
 States
 {{
 Spawn:
  {code} A -1 NOP A_Look
  Stop
 Path:
  {code} BC 5 NOP A_Chase
  {code} C 2.5
  {code} D 4 NOP A_Chase
  {code} E 3.5 NOP A_Chase
  {code} FG 5 NOP A_Chase
  {code} G 2.5
  {code} H 4 NOP A_Chase
  {code} I 3.5 NOP A_Chase
  Loop
 See:
  {code} BC 2.5 NOP A_Chase
  {code} C 1.5
  {code} DE 2 NOP A_Chase
  {code} FG 2.5 NOP A_Chase
  {code} G 1.5
  {code} HI 2 NOP A_Chase
  Loop
 Missile:
{seq}  {code} P 5
  Goto See
 Pain:
  {code} Q 5 A_JumpIf(health & 1, 1)
  Goto See
  {code} R 5
  Goto See
 Death:
  {code} S {death[0]} A_Fall
  {code} T {death[1]}
  {code} U {death[2]} A_Scream
  {code} V {death[3]}
  {code} W {death[4]}
  {code} X -1
  Stop
 }}
}}
"""

def level(lang,mode,case='',view=None):
    old,f=original(lang,mode!='azione',case)
    tag={'mostra':'SHOW011A','cortile':'YARD011A','azione':'TURN011A'}[mode]
    key=f'maps/{tag}.wad'
    f[key]=f.pop(f'maps/{old}.wad').replace(old.encode(),tag.encode())
    f['mapinfo.txt']=f['mapinfo.txt'].replace(old,tag).replace(' 010',' 011')
    f['melux.bin']=tag.encode()+f['melux.bin'][8:]
    f['melchior.json']=f['melchior.json'].replace(old,tag)
    dec=f['decorate.txt'].split('actor TurnoGuard')[0]
    if mode=='mostra':
        f['mapinfo.txt']=f['mapinfo.txt'].replace('Cortile','Uniformi').replace('Courtyard','Uniforms')
        xlat=f['xlat/forge.txt'].split('{700, TurnoGuard')[0]
        wad=bytearray(f[key]);tiles=list(struct.unpack_from('<4096H',wad,46))
        actors=[0]*4096;actors[35*64+32]=19
        for i,code in enumerate(codes):
            start=740+20*i
            xlat+=f'{{{start}, Model{code}, 16, 0, 0}}\n'
            actors[32*64+31+i]=start+(12 if view is None else view)
            pose=f'{code} A -1\n  Stop' if view is not None else f'{code} A 35\n  {code} BCDEFGHI 5\n  {code} JKLM 5\n  {code} N 2 bright\n  {code} OP 5\n  Loop'
            dec+=f'actor Model{code} : Actor\n{{\n Scale 0.25\n States\n {{\n Spawn:\n  {pose}\n }}\n}}\n'
        for i,t in enumerate(tiles):
            if t==53:tiles[i]=108
        struct.pack_into('<8192H',wad,46,*tiles,*actors)
        f[key]=wad
        f['xlat/forge.txt']=xlat+'}\n'
        f['melchior.json']=json.dumps(dict(map=tag,peace=True,scenario='showroom'))
        if view is not None:f.pop('animdefs.txt')
    else:
        dec+=''.join(actor(c,r) for c,r in zip(codes,roles))
    f['decorate.txt']=dec
    return tag,f

def maps():
    for lang in ('it','en'):
        for mode in ('mostra','cortile','azione'):
            tag,f=level(lang,mode)
            pack(dest/f'{tag}-{lang}.pk3',f)

if __name__=='__main__':
    work.mkdir(parents=True,exist_ok=True)
    sprites()
    maps()
