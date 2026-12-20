"""Reuse the 021 hooks and build separate test and release executables."""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[1]
src=root/'strumenti/compila021.py'
s=src.read_text().replace("root/'.re/021'","root/'.re/022'").replace("='armi021'","='tattica022'").replace("='prova021'","='prova022'")
s=s.replace("    elif unit=='wl_play':",'''        code=code.replace('tex=Raster016::sample(tex,view,elapsed,span);',(render/'ricarica022.inc').read_text())
        code=code.replace('void ScaleSprite(AActor *actor','#include "'+str(render/'squadra022.h')+'"\\nvoid ScaleSprite(AActor *actor')
    elif unit=='wl_act2':
        original='#include "squadra010.inc"'
        code=code.replace(original,original+'\\n#include "'+str(render/'squadra022.inc')+'"')
        mark='if (!pathing && missile && Squad010::role(self))'
        assert mark in code
        code=code.replace(mark,'if(!pathing && missile && Team22::role(self)) return Team22::think(self,missile);\\n    '+mark)
        code=code.replace('if(Squad010::role(self) && !Squad010::fire(self))','if(Team22::role(self) && !Team22::fire(self))return true;\\n    if(Squad010::role(self) && !Squad010::fire(self))')
    elif unit=='wl_play':''').replace("'wl_loadsave']","'wl_loadsave','wl_act2']").replace('pilota021.inc','pilota022.inc').replace('salva021.inc','salva022.inc')
exec(compile(s,str(src),'exec'))
