def setup38(render,work):
    s=(work/'circuit037.h').read_text().replace('struct Network {','struct Network {\n'+(render/'memory038.inc').read_text())
    s=s.replace('save37(o);','save37(o);save38(o);').replace('!copy.load37(input)','!copy.load37(input)||!copy.load38(input)')
    (work/'circuit038.h').write_text(s)
    hud=(render/'hud037.inc').read_text().rstrip()
    (work/'hud038.inc').write_text(hud[:-1]+(render/'eye038.inc').read_text()+'}\n')
def patch038(unit,code,render,work,qa):
    code=code.replace('circuit037.h','circuit038.h').replace('Officina037','Officina038')
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_agent':
        edit('if(Grid32::net().low37>=6)','if(Grid32::net().dragging38)speed=speed*65/100;\n    if(Grid32::net().low37>=6)')
    if unit=='wl_draw':
        edit(str(render/'hud037.inc'),str(work/'hud038.inc'))
        edit('if (obj->sprite == SPR_NONE)','if (obj->sprite == SPR_NONE || (obj->health<=0 && (obj->hidden&0xfff4)==0x3804))')
    if unit=='wl_act2':
        edit('#include "wl_state.h"',f'#include "wl_state.h"\n#include "wl_play.h"\n#include "id_in.h"\n#include "{work}/light033.h"')
        edit('static bool sense37(AActor*);','static bool acquire38(AActor*);')
        edit('if(Watch26::sense37(self))','if(Watch26::acquire38(self))')
        edit('if(sense37(a)&&clearSmoke34','if(acquire38(a)&&clearSmoke34')
        edit('if(Watch26::sense37(b) &&','if(Watch26::acquire38(b) &&')
        edit('static bool patrol(AActor *a){','''static bool acquire38(AActor *a){
    if(a->temp1<0 && Team22::role(a)&&Grid32::net().doubt38[-a->temp1].score<100)return false;
    return sense37(a);
}
static bool patrol(AActor *a){''')
        code=code.replace('PlaySoundLocActor(self->deathsound, self);','if((self->hidden&0xfff1)!=0x3801)PlaySoundLocActor(self->deathsound, self);')
        edit('static int destination(int home){',f'#include "{render}/bodies038.inc"\nstatic int destination(int home){{')
        edit('s.lastTick=now;investigate33(now);','s.lastTick=now;bodies38(now);awareness38(now);investigate33(now);')
    if unit=='wl_play':
        edit('static void hud(){if(bag()',f'#include "{render}/hud038.inc"\nstatic void hud(){{if(bag()')
        edit('hud36();toast34();','hud36();hud38();toast34();')
        if qa:
            edit('WIN037 relics','WIN038 relics')
            edit('puts("SAVE037_OK")','puts("SAVE038_OK")')
            edit((render.parent.parent/'strumenti/prova037.inc').read_text(),(render.parent.parent/'strumenti/prova038.inc').read_text())
    return code.replace('MEL_PROBE037','MEL_PROBE038')
