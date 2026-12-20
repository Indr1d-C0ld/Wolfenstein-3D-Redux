namespace Run27 {
static bool it(){return getenv("MEL_LANG027") && !strcmp(getenv("MEL_LANG027"),"it");}
static int stage(){
    const char *tag=gamestate.mapname;
    return tag[0]=='Q' && tag[1]>='1' && tag[1]<='3'?tag[1]-'0':0;
}
static void say(int x,int y,const char *s,EColorRange color=CR_WHITE,bool big=false){
    screen->DrawText(big?BigFont:SmallFont,color,x,y,s,DTA_320x200,true,TAG_DONE);
}
static void box(int x,int y,int w,int h,int c){
    double a=x,b=y,u=w,v=h;
    screen->VirtualToRealCoords(a,b,u,v,320,200,true,true);
    VWB_Clear(c,a,b,a+u,b+v);
}
static int ammo(){
    auto *clip=players[0].mo->FindInventory(ClassDef::FindClass("Clip"));
    return clip?clip->amount:0;
}
static void trace(const char *event){
    auto &r=run();
    if(getenv("MEL_TRACE027"))printf("RUN27 %s floor=%d xp=%d points=%d gear=%d talents=%d,%d,%d ammo=%d hp=%d armor=%d kits=%d\n",
       event,r.floor,r.xp,r.points(),r.gear,r.med,r.supply,r.plate,ammo(),players[0].health,r.armor,r.kits);
}
static void heal(int n){
    auto &p=players[0];p.mo->health=p.health=std::min(100,p.health+n);
}
static void equip(int k){
    auto &r=run();r.gear=k;
    if(k==1)r.armor=45;
    if(k==2)r.kits=2;
    if(k==3)players[0].mo->GiveInventory(ClassDef::FindClass("MachineGun"));
    trace("equip");
}
static void train(int k){
    auto &r=run();if(!r.points())return;
    if(k==1){++r.med;heal(20);}
    if(k==2){++r.supply;players[0].mo->GiveInventory(ClassDef::FindClass("Clip"),12);}
    if(k==3){++r.plate;r.armor=std::min(100,r.armor+15);}
    trace("train");
}
static void enter(){
    int n=stage();auto &r=run();
    if(!n){r=Run();return;}
    if(n==r.floor && gamestate.TimeCount>0)return;
    if(n==1 || n!=r.floor+1)r=Run();
    r.floor=n;r.kills=r.secret=r.machines=0;
    players[0].lives=0;
    if(n>1){
        heal(20*r.med);
        if(r.supply)players[0].mo->GiveInventory(ClassDef::FindClass("Clip"),12*r.supply);
        r.armor=std::min(100,r.armor+15*r.plate);
    }
    trace("enter");
}
static void tick(){
    auto &r=run();if(!r.floor)return;
    int before=r.xp;
    if(gamestate.killcount>r.kills){r.xp+=20*(gamestate.killcount-r.kills);r.kills=gamestate.killcount;}
    if(gamestate.secretcount>r.secret){r.secret=gamestate.secretcount;r.xp+=40;++r.kits;}
    if(before!=r.xp)trace("xp");
    static bool held=false;
    if(!held && Keyboard[SDL_SCANCODE_H] && r.kits && players[0].health>0 && players[0].health<100){
        --r.kits;heal(40);PlaySoundLocActor("misc/health_pickup",players[0].mo);trace("kit");
    }
    held=Keyboard[SDL_SCANCODE_H];
}
static void hud(){
    auto &r=run();if(!r.floor || automap || !r.gear || Keyboard[SDL_SCANCODE_P] || playstate!=ex_stillplaying)return;
    char line[128];
    snprintf(line,sizeof line,it()?"P%d/3  LV %d  XP %d/100  P [%d]  ARM %d  H [%d]":"F%d/3  LV %d  XP %d/100  P [%d]  ARM %d  H [%d]",r.floor,1+r.xp/100,r.xp%100,r.points(),r.armor,r.kits);
    say(12,9,line,r.points()?CR_GOLD:CR_WHITE);
}
static void panel(int page){
    // 0 loadout, 1 skills, 2 victory, 3 defeat
    auto &r=run();
    const char *en[]={"Field equipment","Training","Mission complete","Expedition lost"};
    const char *itTitle[]={"Equipaggiamento","Addestramento","Missione compiuta","Spedizione fallita"};
    const char *enGear[]={"1    Vest       +45 armor","2    Medic    2 kits of 40 HP","3    Assault   Machine gun"};
    const char *itGear[]={"1   Corazza   +45 protezione","2   Soccorso   2 kit da 40 HP","3   Assalto   Mitra"};
    const char *enSkill[]={"Field care    +20 health","Logistics     +12 rounds","Armorer      +15 armor"};
    const char *itSkill[]={"Medicina      +20 salute","Logistica      +12 colpi","Armaiolo      +15 armatura"};
    IN_ClearKeysDown();
    for(;;){
        char line[128];
        box(15,14,290,172,26);
        box(17,16,286,168,233);
        box(17,16,286,27,160);
        say(32,24,it()?itTitle[page]:en[page],CR_GOLD,true);
        snprintf(line,sizeof line,it()?"Piano %d/3   LV %d   XP %d   Punti %d":"Floor %d/3   LV %d   XP %d   Points %d",r.floor,1+r.xp/100,r.xp,r.points());
        say(32,49,line);
        snprintf(line,sizeof line,it()?"Vita %d   Colpi %d   Arm. %d   Kit %d":"HP %d   Ammo %d   Armor %d   Kits %d",players[0].health,ammo(),r.armor,r.kits);
        say(32,63,line,CR_LIGHTBLUE);
        int ranks[]={r.med,r.supply,r.plate};
        for(int i=0;i<3;i++){
            int y=84+i*21;
            box(27,y-5,266,19,238);
            const char *icons[]={"R1260000","R1350000","R1370000","R1360000"};
            int id=page?(i==0?1:i==1?3:0):i;
            FTexture *icon=TexMan.FindTexture(icons[id],FTexture::TEX_Any);
            int size[]={18,36,32,55};
            if(icon){
                double x=46-size[id]*.5,top=y+12-size[id],w=size[id],h=w;
                screen->VirtualToRealCoords(x,top,w,h,320,200,true,true);
                screen->DrawTexture(icon,x,top,DTA_DestWidthF,w,DTA_DestHeightF,h,DTA_TopOffset,0,DTA_LeftOffset,0,TAG_DONE);
            }
            if(!page)say(65,y,it()?itGear[i]:enGear[i]);
            else{
                snprintf(line,sizeof line,"%d   %s   [%d]",i+1,it()?itSkill[i]:enSkill[i],ranks[i]);
                say(65,y,line,CR_WHITE);
            }
        }
        if(!page){
            say(32,149,it()?"Una vita. P scheda, H usa un kit.":"One life. P skills, H use kit.",CR_LIGHTBLUE);
            say(32,166,it()?"1-3 scegli   ESC corazza":"1-3 choose   ESC vest",CR_GOLD);
        }else if(page==1){
            say(32,149,it()?"Bonus ora e a ogni nuovo piano.":"Bonuses now and on each new floor.",CR_LIGHTBLUE);
            say(32,166,it()?"1-3 potenzia    INVIO continua":"1-3 upgrade    ENTER continue",CR_GOLD);
        }else say(32,159,it()?"INVIO termina":"ENTER finish",CR_GOLD);
        VH_UpdateScreen();
#ifdef RUN27_TEST
        if(getenv("AUTO27")){
            if(page==0)equip(atoi(getenv("AUTO27")));
            if(page==1){
                if(getenv("MEL_MEDIC27")){
                    while(r.points())train(players[0].health<=75?1:ammo()<18?2:3);
                }else if(r.points())train(r.floor==1?3:2);
            }
            break;
        }
#endif
        IN_ProcessEvents();
        int key=Keyboard[SDL_SCANCODE_1]?1:Keyboard[SDL_SCANCODE_2]?2:Keyboard[SDL_SCANCODE_3]?3:0;
        if(!page && Keyboard[SDL_SCANCODE_ESCAPE]){equip(1);break;}
        if(!page && key){equip(key);break;}
        if(page && (Keyboard[SDL_SCANCODE_RETURN]||Keyboard[SDL_SCANCODE_ESCAPE]||Keyboard[SDL_SCANCODE_KP_ENTER]))break;
        if(page==1 && key){train(key);IN_ClearKeysDown();}
        SDL_Delay(16);
    }
    IN_ClearKeysDown();IN_CenterMouse();ResetTimeCount();
}
static void afterFrame(){
    auto &r=run();
    if(!r.floor || playstate!=ex_stillplaying || screenfaded)return;
    if(!r.gear)panel(0);
    else if(Keyboard[SDL_SCANCODE_P])panel(1);
}
static void finish(){
    auto &r=run();if(!r.floor)return;
    if(playstate==ex_completed){
        r.xp+=50;trace("exit");
        panel(r.floor==3?2:1);
    }else if(playstate==ex_died){players[0].lives=0;trace("death");panel(3);}
}
}
