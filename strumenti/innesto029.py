def patch029(unit,code,render,qa):
    def edit(old,new):
        nonlocal code
        assert code.count(old)==1,(unit,old,code.count(old))
        code=code.replace(old,new)
    if unit in ('wl_act2','r_sprites'):
        h=(render/'squadra022.h').read_text().replace('#pragma once','')
        h=h.replace('if(!stricmp(n,"Guard"))', '''if(!stricmp(n,"Scout29")||!stricmp(n,"Major29"))return 2;
    if(!stricmp(n,"Chief29"))return 3;
    if(!stricmp(n,"Guard"))''')
        edit(f'#include "{render}/squadra022.h"',h)
    if unit=='r_sprites':
        edit('#include "v_palette.h"', '#include "v_palette.h"\n#include "colormatcher.h"')
        mark='const BYTE *src;\n\tbyte *destBase = vbuf + actx + startX'
        edit(mark,f'#include "{render}/uniformi029.inc"\n\t'+mark)
    if qa and unit=='wl_draw':
        mark='R_RenderView();\n\n\tVL_UnlockSurface();'
        edit(mark,'R_RenderView();\n'+(render.parent.parent/'strumenti/frame029.inc').read_text()+'\n\tVL_UnlockSurface();')
    if unit=='wl_act2':
        if not qa:edit(f'#include "{render}/allerta026.inc"',(render/'allerta026.inc').read_text())
        edit('if(!Team22::role(a)||!a->PathState', 'if(strstr(a->GetClass()->GetName().GetChars(),"29") || !Team22::role(a)||!a->PathState')
    if unit=='wl_play':
        edit('namespace Run27 {','#include "w_wad.h"\nnamespace Run27 {')
        edit('static void equip',f'#include "{render}/raid029.inc"\nstatic void equip')
        edit('if(!n){r=Run();return;}','if(!n){init29(0);r=Run();return;}')
        edit('r.floor=n;r.kills','init29(n);r.floor=n;r.kills')
        edit('int before=r.xp;', 'int before=r.xp;tick29();')
        edit('notice28();','notice28();hud29();')
        code=code.replace('H[%d] I','H[%d] I J')
        edit('I zaino   P abilita   H kit','J incarico   I zaino   P   H')
        edit('I bag   P skills   H kit','J mission   I bag   P   H')
        edit('else if(Keyboard[SDL_SCANCODE_I])inventory28();','else if(Keyboard[SDL_SCANCODE_J])journal29();else if(Keyboard[SDL_SCANCODE_I])inventory28();')
        if qa:
            edit('puts("WIN027")',r'printf("WIN029 relics=%d\n",Raid29::mission().relics)')
            edit('if(getenv("MEL_QASAVE28") && gamestate.TimeCount==170){','''if(getenv("MEL_QASAVE28") && gamestate.TimeCount==170){
    auto &m=Raid29::mission();m.reached=1;m.relics=1;
    char pre[96],post[96];m.save(pre,sizeof pre);''')
            edit('b.load(nullptr);loadedgame=true;', 'm.load(nullptr);b.load(nullptr);loadedgame=true;')
            edit('puts("SAVE028_OK")','m.save(post,sizeof post);if(!m.floor||strcmp(pre,post))exit(77);puts("SAVE029_OK")')
    if unit=='wl_agent':
        edit('Bag28::bag().damage(gun28, damage)','Bag28::bag().damage(gun28, damage)+(damage>0 && (Raid29::mission().relics&2)?1:0)')
        edit('points=Run27::damage(points);','if(points>1 && (Raid29::mission().relics&4))--points;points=Run27::damage(points);')
    if unit=='wl_loadsave':
        mark='SaveScreenshot(fileh);'
        edit(mark,mark+'{char buf[96];Raid29::mission().save(buf,sizeof buf);M_AppendPNGText(fileh,"Officina029",buf);}')
        mark='Bag28::bag().load(extra);delete[] extra;'
        edit(mark,mark+'extra=M_GetPNGText(png,"Officina029");Raid29::mission().load(extra);delete[] extra;')
    return f'#include "{render}/raid029.h"\n'+code
