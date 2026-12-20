def patch032(unit,code,render,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_play':
        edit('static void enter(){',f'#include "{render}/traps032.inc"\nstatic void enter(){{')
        edit('Factory31::enter(n);','Factory31::enter(n);enter32(n);')
        edit('Watch26::tick(); Run27::tick(); Factory31::tick();','Watch26::tick(); Run27::tick(); Factory31::tick(); Run27::tick32();')
        edit('notice28();hud29();','notice28();hud29();hud32();')
        if qa:
            edit('WIN031 relics','WIN032 relics')
            mark='if(getenv("MEL_FREEZE030") && gamestate.TimeCount<100){'
            edit(mark,'if(getenv("MEL_PROBE032")){\n'+(render.parent.parent/'strumenti/prova032.inc').read_text()+'\n}else '+mark)
            edit('std::string before=b.save();','''std::string before=b.save();
    auto &g=Grid32::net();g.b[0].hits=1;g.b[0].armed=410;g.b[0].steam=52;g.b[0].cool=402;
    auto save32=g.save();''')
            edit('m.load(nullptr);b.load(nullptr);','g=Grid32::Network();m.load(nullptr);b.load(nullptr);')
            edit('puts("SAVE031_OK")','Run27::enter32(Run27::stage());if(save32!=g.save())exit(78);puts("SAVE032_OK")')
    if unit=='wl_agent':
        mark='void APlayerPawn::Cmd_Use()'
        edit(mark,f'#include "{render}/controls032.inc"\n'+mark)
        mark='// Injected in Cmd_Use after the engine has resolved the facing tile.'
        edit(mark,'if(Grid32::use(checkx+64*checky))return;\n    '+mark)
        mark='s21.aiming=false;\n\tif(!closest)\n\t\treturn false;'
        edit(mark,'s21.aiming=false;\n\tif(!closest){Grid32::bullet(self);return false;}')
    if unit=='wl_act2':
        edit('if(!active() || now<s.cooldown || !open(source))return;', '''if(!active() || now<s.cooldown || !open(source))return;
    if(Grid32::net().isolated(source)){
        if(Grid32::trace())puts("GRID32 radio muted");
        return;
    }''')
        edit('if(!active())return;', '''int bait=Grid32::net().lure;Grid32::net().lure=0;
    if(!active())return;
    if(bait){state().cooldown=0;alarm(bait,"bait",22,false);}''')
    if unit=='wl_draw':
        mark='source=Raster016::sample(source);'
        assert code.count(mark)==2
        code=code.replace(mark,'source=Raster016::sample(source,-1,0,0,Grid32::net().alias(tilehit->GetX()+64*tilehit->GetY()));')
        if qa:
            edit('if(m.floor && (tick<last || tick-last>=(tick<90?5:25))){','if(m.floor && (tick<last || tick-last>=(getenv("MEL_PROBE032")?4:tick<90?5:25))){')
    if unit=='r_sprites':
        edit('if(!strcmp(cls,"Vent31"))alias="VENT31";','''if(!strcmp(cls,"Vent31"))alias="VENT31";
        if(!strcmp(cls,"Grate32"))alias=Grid32::net().alias(actor->tilex+64*actor->tiley);''')
    if unit=='wl_loadsave':
        mark='SaveScreenshot(fileh);'
        edit(mark,mark+'{auto s=Grid32::net().save();if(!s.empty())M_AppendPNGText(fileh,"Officina032",&s[0]);}')
        mark='Raid29::mission().load(extra);delete[] extra;'
        edit(mark,mark+'extra=M_GetPNGText(png,"Officina032");Grid32::pending()=extra?extra:"";delete[] extra;')
    return f'#include "{render}/circuit032.h"\n'+code
