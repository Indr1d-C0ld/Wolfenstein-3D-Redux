"""Only the 026 binary gets these AI and save hooks."""
def patch(unit,code,render):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key)
        code=code.replace(key,replacement)
    if unit=='wl_act2':
        original='#include "'+str(render/'squadra022.inc')+'"'
        team=(render/'squadra022.inc').read_text().split('\n',1)[1]
        team=team.replace('if(!a->temp1){','if(a->temp1<=0){Watch26::alarm(Watch26::cell(a),"contact",29,true);')
        team=team.replace('k==2?40:k==3?74:58','Watch26::state().level==0?98:Watch26::state().level==2?35:(k==2?40:k==3?74:58)')
        team=team.replace('if(mode(a)==Recover && left(a)>0)--a->movecount;', '''if(mode(a)==Recover && left(a)>0){
            --a->movecount;
            if(Watch26::state().level==0 && left(a)>58 && !a->distance)return false;
        }''')
        edit(original,'#include "'+str(render/'squadra022.h')+'"\n#include "'+str(render/'allerta026.inc')+'"\n'+team)
        mark='if(!pathing && missile && Team22::role(self))'
        edit(mark,'if(pathing && self->temp1<0 && Team22::role(self))return Watch26::patrol(self);\n    '+mark)
    if unit=='wl_play':
        mark='#include "'+str(render/'tick021.inc')+'"'
        edit(mark,mark+'\nWatch26::tick();')
        if 'pilota026.inc' in code:
            code='#include "gamemap.h"\n#include "wl_loadsave.h"\n'+code
            mark='AActor::FinishSpawningActors();'
            edit(mark,mark+'\n'+(render.parent.parent/'strumenti/salva026.inc').read_text()+'\n')
    if unit=='wl_loadsave':
        mark='Battle::state().load(extra); delete[] extra;'
        edit(mark,mark+'extra=M_GetPNGText(png,"Officina026"); Watch26::state().load(extra); delete[] extra;')
        mark='M_AppendPNGText(fileh,"Officina021",buf);'
        edit(mark,mark+'Watch26::state().save(buf,sizeof buf);M_AppendPNGText(fileh,"Officina026",buf);')
    return '#include "'+str(render/'allerta026.h')+'"\n'+code
