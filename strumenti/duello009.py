"""One real opponent per test, stationary player, temporary WAD copies."""
from prova009 import run,bank,work,dest,zipfile,struct,Image
for name,enemy in [('vuoto',0),('fonditore',620),('vedetta',630)]:
    path=work/(name+'.pk3')
    with zipfile.ZipFile(dest/'FORGE009-it.pk3') as src,zipfile.ZipFile(path,'w') as dst:
        for key in src.namelist():
            data=src.read(key)
            if key.endswith('.wad'):
                data=bytearray(data)
                actors=list(struct.unpack_from('<4096H',data,8238))
                assert actors[54*64+56]==22 and not actors[54*64+53]
                actors=[0 if n in (620,630) else n for n in actors]
                actors[54*64+53]=enemy
                struct.pack_into('<4096H',data,8238,*actors)
            dst.writestr(key,data)
    frames=run(name,['strumenti/avvia-ecwolf.sh','--nowait','--tedlevel','FORGE009','--file',bank,'--file',path],True,damage=True)
    hud=[im.crop((332,354,384,385)).getchannel('G').point(lambda b:255 if b>150 else 0).tobytes() for im in frames]
    if not enemy:
        reference=hud[0]
        assert len(set(hud))==1
    else:
        assert any(p!=reference for p in hud),name
        print(name,'HUD salute variato',flush=True)
