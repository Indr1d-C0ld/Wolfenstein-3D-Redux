def patch027(unit,code,render,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_play':
        mark='void PlayFrame()\n{'
        edit(mark,'#include "'+str(render/'run027.inc')+'"\n'+mark)
        edit('ResetTimeCount();\n\tframeon = 0;', 'ResetTimeCount();\n    Run27::enter();\n\tframeon = 0;')
        edit('VH_UpdateScreen();\n}', 'Run27::hud(); VH_UpdateScreen();\n}')
        edit('PlayFrame();\n\n\t\t//','PlayFrame(); Run27::afterFrame();\n\n\t\t//')
        edit('Watch26::tick();','Watch26::tick(); Run27::tick();')
        edit('if (playstate != ex_died)\n\t\tFinishPaletteShifts ();','Run27::finish();\n    if (playstate != ex_died)\n\t\tFinishPaletteShifts ();')
        if qa:
            edit('AActor::FinishSpawningActors();','AActor::FinishSpawningActors();\n'+(render.parent.parent/'strumenti/salva027.inc').read_text()+'\n')
            code='#define RUN27_TEST\n'+code
            edit('if(playstate==ex_completed){printf("STANZE_OK score=%d\\n",players[0].score);exit(0);}','')
            pilot=(render.parent.parent/'strumenti/pilota026.inc').read_text().split('// QA only.')[1]
            pilot=pilot[pilot.index('{'):]
            pilot=pilot.replace('static FILE *route=fopen(getenv("MEL_ROUTE"),"r");','static FILE *route=nullptr;')
            pilot=pilot.replace(' if(!route)exit(3);',''' static int stage27=0;
 if(Run27::stage()!=stage27){
    if(route)fclose(route);
    stage27=Run27::stage();
    char path[2048];snprintf(path,sizeof path,"%s%d.txt",getenv("MEL_ROUTE"),stage27);
    route=fopen(path,"r");
    tx=-1;ty=-1;steps=use=waiting=0;previous=-1;lastShot=-100;pressed=false;
    if(stage27>1 && (players[0].mo->FindInventory(ClassDef::FindClass("GoldKey"))||players[0].mo->FindInventory(ClassDef::FindClass("SilverKey"))))exit(86);
    if(stage27>1 && Run27::run().gear==3 && !players[0].mo->FindInventory(ClassDef::FindClass("MachineGun")))exit(87);
 }
 if(getenv("MEL_MEDIC27"))Keyboard[SDL_SCANCODE_H]=(players[0].health<=60 && gamestate.TimeCount%8==0);
 if(!route)exit(3);''')
            edit('#include "'+str(render.parent.parent/'strumenti/pilota026.inc')+'"',pilot)
            edit('Run27::finish();','Run27::finish(); if(playstate==ex_completed && Run27::stage()==3){puts("WIN027");exit(0);}')
    elif unit=='wl_agent':
        edit('if (!godmode)\n\t\tmo->health = health -= points;', 'if(!godmode){points=Run27::damage(points);mo->health=health-=points;}')
        mark='PlaySoundLocActor(sound,this);'
        edit(mark,'''if(target->temp1 && (pump || target==boiler) && Run27::run().floor){
                auto &r=Run27::run();int bit=pump?2:1;
                if(!(r.machines&bit)){r.machines|=bit;r.xp+=25;}
            }
            '''+mark)
    elif unit=='wl_draw':
        edit('Wads.CheckNumForName("MELUX")','Wads.CheckNumForName(gamestate.mapname[1]==\'1\'?"LUX0271":gamestate.mapname[1]==\'2\'?"LUX0272":"LUX0273")')
    elif unit=='wl_loadsave':
        mark='Watch26::state().load(extra); delete[] extra;'
        edit(mark,mark+'extra=M_GetPNGText(png,"Officina027");Run27::run().load(extra);delete[] extra;')
        mark='SaveScreenshot(fileh);'
        edit(mark,mark+'{char buf[192];Run27::run().save(buf,sizeof buf);M_AppendPNGText(fileh,"Officina027",buf);}')
    return '#include "'+str(render/'run027.h')+'"\n'+code
