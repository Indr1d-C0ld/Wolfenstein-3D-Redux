static int face36(){
    auto a=players[0].mo;if(!a)return -1;
    int d=a->angle<ANGLE_45||a->angle>7*ANGLE_45?1:a->angle<3*ANGLE_45?-64:a->angle<5*ANGLE_45?-1:64;
    return Grid32::net().index36(Props35::cell(a)+d);
}
static void tick36(){
    auto &g=Grid32::net();
    bool press=Keyboard[SDL_SCANCODE_B];
    if(press&&!g.held36){
        int i=face36();
        if(i>=0&&g.cuts[i].hp>0 && g.charge36<0 && g.stock36){
            --g.stock36;g.charge36=i;g.timer36=210;
            PlaySoundLocActor("switches/normbutn",players[0].mo);
        }
    }
    g.held36=press;
    if(g.timer36){
        int p=g.cuts[g.charge36].p;
        if(g.timer36%35==0)PlaySoundLocGlobal("breach/beep",(p%64<<16)+32768,(p/64<<16)+32768);
        if(!--g.timer36)g.hit36(g.charge36,6);
    }
    for(int i=0;i<g.count36;i++){
        auto &c=g.cuts[i];if(c.hp!=0)continue;
        int p=c.p;
        auto src=map->GetSpot(c.entry%64,c.entry/64,0),spot=map->GetSpot(p%64,p/64,0);
        bool explosive=g.charge36==i;
        if(explosive){g.charge36=-1;g.timer36=0;}
        spot->SetTile(nullptr);spot->zone=src->zone;spot->sector=src->sector;
        c.hp=-1;
        if(!c.quiet){
            AActor::Spawn(ClassDef::FindClass(c.door?"Scrap36":"Rubble36"),(p%64<<16)+32768,(p/64<<16)+32768,0,0);
            g.heard36(p,explosive?30:c.door?15:21);
            if(explosive)blast35(nullptr,p);
        }
        PlaySoundLocGlobal(c.quiet?"breach/latch":c.door?"debris/metal":"breach/stone",(p%64<<16)+32768,(p/64<<16)+32768);
        if(getenv("MEL_TRACE036"))printf("OPEN36 cell=%d door=%d quiet=%d blast=%d\n",p,int(c.door),int(c.quiet),int(explosive));
    }
}
static void hud36(){
    auto &g=Grid32::net();int i=face36();char line[96];
    if(g.timer36){
        snprintf(line,sizeof line,it()?"Carica   %d.%d s   Via!":"Charge   %d.%d s   Run!",g.timer36/70,(g.timer36%70)/7);
        say(14,86,line,CR_GOLD);
    }else if(i>=0&&g.cuts[i].hp>0){
        auto &c=g.cuts[i];
        snprintf(line,sizeof line,it()?"%s   B carica [%d]":"%s   B charge [%d]",
            c.door?(it()?"USA porta":"USE door"):(it()?"Muro fragile":"Weak wall"),g.stock36);
        say(14,48,line,CR_GOLD);
    }
}
