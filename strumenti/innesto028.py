def patch028(unit,code,render,qa):
    def edit(key,replacement):
        nonlocal code
        assert code.count(key)==1,(unit,key,code.count(key))
        code=code.replace(key,replacement)
    if unit=='wl_play':
        src=render/'run027.inc'
        edit(f'#include "{src}"',src.read_text())
        edit('static void equip',f'#include "{render}/bag028.inc"\nstatic void equip')
        edit('int n=stage();auto &r=run();','int n=stage();auto &r=run();bag().enter(n,n==1 && gamestate.TimeCount==0 && !loadedgame);')
        edit('int before=r.xp;', 'int before=r.xp;if(bag().notice>0)--bag().notice;')
        mark='if(gamestate.killcount>r.kills){'
        edit(mark,mark+'for(int n=r.kills+1;n<=gamestate.killcount && n<=34;++n)if(n%3==1)bag().reward(4+(n-1)/3);')
        edit('r.secret=gamestate.secretcount;', 'bag().reward(3);r.secret=gamestate.secretcount;')
        edit('--r.kits;heal(40);','--r.kits;heal(bag().talent==1?55:40);')
        edit('IN_ClearKeysDown();IN_CenterMouse();ResetTimeCount();','DrawPlayScreen();IN_ClearKeysDown();IN_CenterMouse();ResetTimeCount();')
        edit('void hud(){','void hud(){if(bag().pending || Keyboard[SDL_SCANCODE_I])return;')
        edit('say(12,9,line,r.points()?CR_GOLD:CR_WHITE);','say(12,9,line,r.points()?CR_GOLD:CR_WHITE);notice28();')
        code=code.replace('  H [%d]', ' H[%d] I')
        mark='else if(Keyboard[SDL_SCANCODE_P])panel(1);'
        edit(mark,'else if(bag().pending)event28(); else if(Keyboard[SDL_SCANCODE_I])inventory28(); '+mark)
        edit('Una vita. P scheda, H usa un kit.','I zaino   P abilita   H kit')
        edit('One life. P skills, H use kit.','I bag   P skills   H kit')
        if qa:
            mark='AActor::FinishSpawningActors();'
            edit(mark,mark+'\n'+(render.parent.parent/'strumenti/salva028.inc').read_text())
            edit('if(page==0)equip(atoi(getenv("AUTO27")));','if(page==0){equip(atoi(getenv("AUTO27")));if(!getenv("MEL_QASAVE28")&&!use28(12,r.gear==3?2:1))exit(88);}')
            edit('if(getenv("MEL_MEDIC27")){','if(r.xp>=100&&!bag().talent){bag().talent=3;}if(getenv("MEL_MEDIC27")){')
    elif unit=='wl_agent':
        mark='PlaySoundLocActor(sound,this);'
        edit(mark,'if(target->temp1 && Run27::run().floor)Bag28::bag().reward(supply?0:pump?2:1);\n'+mark)
        edit('GiveInventory(ClassDef::FindClass("Clip"),16)','GiveInventory(ClassDef::FindClass("Clip"),Bag28::bag().talent==2?24:16)')
        edit('dist = FixedMul(dist, snipe);','''int gun28=0;
        if(player->ReadyWeapon){
            static const ClassDef *guns[]={nullptr,ClassDef::FindClass("Pistol"),ClassDef::FindClass("MachineGun"),ClassDef::FindClass("GatlingGun")};
            for(int i=1;i<=3;i++)if(guns[i] && player->ReadyWeapon->IsKindOf(guns[i]))gun28=i;
        }
        dist = Bag28::bag().range(gun28, FixedMul(dist,snipe));''')
        edit('DamageActor (closest, self, damage);','DamageActor (closest, self, Bag28::bag().damage(gun28, damage));')
    elif unit=='wl_loadsave':
        mark='SaveScreenshot(fileh);'
        edit(mark,mark+'{auto s=Bag28::bag().save(); M_AppendPNGText(fileh,"Officina028",&s[0]);}')
        mark='Run27::run().load(extra);delete[] extra;'
        edit(mark,mark+'extra=M_GetPNGText(png,"Officina028");Bag28::bag().load(extra);delete[] extra;')
    return f'#include "{render}/bag028.h"\n'+code
