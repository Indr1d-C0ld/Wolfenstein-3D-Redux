"""Officina 010. Local WL6 supplies all soldiers, sounds and animation frames."""
from converti import ROOT,resources
import json,struct,zipfile,tempfile
dest=ROOT/'mod/pk3'
# id, class, base, sprite, aim, flash, attack intervals, maximum damage
roles=[
 (700,'TurnoGuard','Guard','GARD','FG','H',2,14),
 (710,'TurnoOfficer','Officer','OFFI','FG','H',1,22),
 (720,'TurnoSS','WolfensteinSS','SSWV','EF','G',3,12)]
def definitions():
    dec='';xlat=''
    for num,name,base,sprite,aim,flash,shots,damage in roles:
        xlat+=f'{{{num}, {name}, 4, HOLOWALL, 1}}\n'
        seq=f'  {sprite} {aim} {9 if shots!=1 else 6} A_FaceTarget\n'
        for i in range(shots):
            if i: seq+=f'  {sprite} {aim[-1]} 5 A_FaceTarget\n'
            seq+=f'  {sprite} {flash} 3 bright A_WolfAttack(0, "*", 1.0, {damage})\n'
        dec+=f"""actor {name} : {base}
{{
 States
 {{
 Missile:
{seq}  {sprite} {aim[0]} 5
  Goto See
 }}
}}
"""
    return dec,xlat

def level(lang,arena,case=''):
    tag='YARD010A' if arena else 'TURN010A'
    m=json.loads((ROOT/'005-generatore/esempi/43/mappa.json').read_text())
    f=resources(m,False,lang,tag)
    title=('Cortile' if arena else 'Cambio turno') if lang=='it' else ('Courtyard' if arena else 'Shift Change')
    f['mapinfo.txt']=f['mapinfo.txt'].replace('Officina 43' if lang=='it' else 'Foundry 43',title+' 010')
    dec,xlat=definitions()
    f['xlat/forge.txt']=f['xlat/forge.txt'].rstrip()[:-1]+xlat+'}\n'
    f['decorate.txt']+=dec
    key=f'maps/{tag}.wad'
    wad=bytearray(f[key]);actors=list(struct.unpack_from('<4096H',wad,8238))
    if arena:
        tiles=[50]*4096;actors=[0]*4096
        for y in range(24,37):
            for x in range(23,42):tiles[64*y+x]=108
        for x in (24,30,34,40):
            tiles[23*64+x]=51
            tiles[37*64+x]=52
        tiles[23*64+32]=54
        crates=[(26,27),(27,27),(30,28),(34,28),(37,27),(38,27),
                (25,31),(28,32),(36,32),(39,31),(30,33),(34,33)]
        squad=[(29,26,703),(32,26,723),(35,26,713)]
        if case:
            crates=[];squad=[(32,27,703)]
            if case=='cover':crates=[(31,29),(33,29)]
            elif case=='blocked':crates=[(32,30)]
            elif case=='ally':squad+=[(32,30,713)]
            elif case=='heavy':squad=[(32,27,723)]
            elif case=='officer':squad=[(32,27,713)]
            else:assert case=='guard'
        for x,y in crates:tiles[64*y+x]=53
        for x,y,n in squad+[(32,35,19),(32,34,524),(24,34,47),(40,34,47),
                            (26,30,508),(38,30,508),(28,25,27),(36,25,27),(30,34,27),(34,34,27)]:
            p=64*y+x
            assert tiles[p]==108 and not actors[p]
            actors[p]=n
        struct.pack_into('<4096H',wad,46,*tiles)
        f['melux.bin']=tag.encode()+bytes(255 if t==54 else 1 if a==27 else 0 for t,a in zip(tiles,actors))
        f['melchior.json']=json.dumps(dict(map=tag,scenario=case or 'courtyard',peace=False))
    else:
        spots=[i for i,n in enumerate(actors) if n==108]
        assert len(spots)==17
        for j,i in enumerate(spots):
            actors[i]=720 if j in (3,10,15) else 710 if j in (1,7,13) else 700
    struct.pack_into('<4096H',wad,8238,*actors)
    f[key]=wad
    return tag,f

def pack(out,files):
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        path=ROOT/tmp/'turno.pk3'
        with zipfile.ZipFile(path,'w') as z:
            for n,data in sorted(files.items()):z.writestr(zipfile.ZipInfo(n),data,compress_type=zipfile.ZIP_DEFLATED)
        path.replace(out)

if __name__=='__main__':
    for lang in ('it','en'):
        for arena in (False,True):
            tag,f=level(lang,arena)
            pack(dest/f'{tag}-{lang}.pk3',f)
