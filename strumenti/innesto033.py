def setup(render,work,table,shader):
    for i,(name,count) in enumerate(zip('FUEL33 FIRE33 SMOKE33 ASH33 LAMP33 JET32 VENT31 STEAM24'.split(),[16,24,32,1,16,32,32,32])):
        table[name]=(int(i!=4),194+i,1,count)
    shader=shader.replace('const int key=e.page','''if(e.page>=194)phase=(gamestate.TimeCount/(e.page==195?2:4))%e.count;
    const int key=e.page''')
    (work/'render023.inc').write_text(shader)
    s=(render/'circuit032.h').read_text()
    s=s.replace('bool live()', '''int dark=0,work=0,burn=0,phase33=0;
    int spill(int i)const{return pos[3]+(i+1)*((pos[0]-pos[3])/3);}
    int beacon()const{
        int t=phase33;
        return t<3 || t==5 || t==6?156:18;
    }
    const char* leak(int i)const{
        int age=burn-15-28*i;
        return age<0?"FUEL33":age<48?"FIRE33":age<260?"SMOKE33":"ASH33";
    }
    bool live()''').replace('!live()?"DEAD32"','!live()?"LAMP33"')
    s=s.replace('if(off)off=0;', 'if(off){off=0;dark=work=0;}')
    s=s.replace('Bank b[8];','Bank b[8];unsigned char owner[4096]={},depth[4096]={};')
    s=s.replace('int k;auto s=find(cell,k);','''for(int i=0;i<count;i++)for(int j=0;j<2;j++)if(b[i].spill(j)==cell)return b[i].leak(j);
        int k;auto s=find(cell,k);''')
    s=s.replace("<<s.flash;","<<s.flash<<' '<<s.dark<<' '<<s.work<<' '<<s.burn;").replace('>>s.flash))','>>s.flash>>s.dark>>s.work>>s.burn))').replace('unsigned(s.hits)>2','unsigned(s.dark)>700||unsigned(s.work)>210||unsigned(s.burn)>320||unsigned(s.hits)>2')
    (work/'circuit033.h').write_text(s)
    (work/'light033.h').write_text((render/'forge_light.h').read_text().replace('inline int sample(','inline int normal33(')+(render/'light033.inc').read_text())
def patch033(unit,code,render,work,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    edit(str(render/'circuit032.h'),str(work/'circuit033.h'))
    code=code.replace('Officina032','Officina033').replace('"forge_light.h"',f'"{work}/light033.h"')
    if unit=='wl_draw':
        code=code.replace('MEL_PROBE032','MEL_PROBE033')
        edit('post=sample(xintercept-', '''int k;auto lamp=Grid32::net().find(x+64*y,k);
        if(lamp && !lamp->live() && k==1){post=lamp->beacon()/2;return;}
        post=sample(xintercept-''')
    if unit=='wl_play':
        edit(f'#include "{render}/traps032.inc"',(render/'sector033.inc').read_text()+(render/'traps032.inc').read_text())
        edit('Grid32::pending().clear();','Grid32::pending().clear();sectors33();')
        edit('if(s.cool)--s.cool;','fuel33(s);if(pl.health<=0)return;if(s.cool)--s.cool;')
        edit('say(14,48,line,CR_GOLD);','''say(14,48,line,CR_GOLD);
    if(s && s->work)say(14,59,it()?"Riparazione nemica":"Enemy repairing",CR_GOLD);
    else if(s && !s->live())say(14,59,it()?"Blackout locale":"Local blackout",CR_GOLD);
    else if(s && !s->burn)say(14,59,it()?"Perdita infiammabile":"Fuel spill",CR_GOLD);''')
        if qa:
            edit('WIN032 relics','WIN033 relics')
            edit('SAVE032_OK','SAVE033_OK')
            edit('auto save32=g.save();','g.b[1].off=1;g.b[1].burn=38;g.b[1].dark=210;g.b[1].work=45;auto save32=g.save();')
            edit((render.parent.parent/'strumenti/prova032.inc').read_text(),(render.parent.parent/'strumenti/prova033.inc').read_text())
            code=code.replace('MEL_PROBE032','MEL_PROBE033')
    if unit=='wl_act2':
        edit('static bool patrol(AActor *a){',(render/'repair033.inc').read_text()+'\nstatic bool patrol(AActor *a){')
        edit('if(a->movecount>0 && (gamestate.TimeCount', '''if(fault33(a->movecount) && here==a->movecount){int d=fault33(a->movecount)->pos[0]-here;a->angle=d==1?0:d==-64?ANGLE_90:d==-1?ANGLE_180:ANGLE_270;a->dir=nodir;return false;}
        if(!fault33(a->movecount) && a->movecount>0 && (gamestate.TimeCount''')
        edit('s.lastTick=now;','s.lastTick=now;investigate33(now);')
    if unit=='r_sprites':
        edit('if(!strcmp(cls,"Grate32"))','if(!strcmp(cls,"Grate32")||!strcmp(cls,"Fuel33"))')
    return code
