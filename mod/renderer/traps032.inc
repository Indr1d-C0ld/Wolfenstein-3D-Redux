// Inside Run27. Use ECWolf's damage path, including difficulty, armor, XP and drops.
static void enter32(int floor){
    auto &n=Grid32::net();n=Grid32::Network();
    if(floor){
        int lump=Wads.CheckNumForName(floor==1?"BANK0321":floor==2?"BANK0322":"BANK0323");
        if(lump>=0){
            FMemLump data=Wads.ReadLump(lump);
            n.init(static_cast<const unsigned char*>(data.GetMem()),Wads.LumpLength(lump),gamestate.mapname);
            if(!Grid32::pending().empty() && n.restore(Grid32::pending().c_str()) && Grid32::trace())puts("GRID32 restored");
            if(Grid32::trace())printf("GRID32 enter %s count=%d\n",n.tag,n.count);
        }
    }
    Grid32::pending().clear();
}
static void tick32(){
    auto &n=Grid32::net();auto &pl=players[0];
    if(!control[0].buttonstate[bt_use])n.held=false;
    if(n.notice>0)--n.notice;
    if(!pl.mo||pl.health<=0)return;
    for(int i=0;i<n.count;++i){
        auto &s=n.b[i];int p=s.pos[3];
        if(s.cool)--s.cool;
        if(!s.flash&&!s.armed&&!s.steam)continue;
        bool pulse=s.steam && s.steam%70==0;
        bool trigger=false;
        if(s.armed){
            for(AActor::Iterator it=AActor::GetIterator();it.Next();){
                AActor *a=it;
                if((a==pl.mo || (a->flags&FL_SHOOTABLE)) && a->health>0 &&
                   a->tilex+64*a->tiley==p){trigger=true;break;}
            }
            if(trigger){s.armed=0;s.flash=28;Grid32::signal(&s,"trip");}
            else --s.armed;
        }
        bool shock=s.flash==28;
        if(s.flash)--s.flash;
        if(s.steam)--s.steam;
        if(!pulse&&!shock)continue;
        PlaySoundLocGlobal(shock?"works/arc":"works/steam",((p%64)<<16)+32768,((p/64)<<16)+32768);
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if((a!=pl.mo && !(a->flags&FL_SHOOTABLE))||a->health<=0)continue;
            int d=abs(int(a->tilex)-p%64)+abs(int(a->tiley)-p/64);
            if(d>1)continue;
            if(d && map->GetSpot(a->tilex,a->tiley,0)->tile)continue;
            int hp=a->health;bool player=a==pl.mo;
            if(player)pl.TakeDamage(shock?15:5,nullptr);
            else DamageActor(a,pl.mo,shock?45:14);
            if(Grid32::trace())printf("GRID32 damage %s %s hp=%d -> %d\n",shock?"arc":"steam",player?"player":"enemy",hp,a->health);
            if(pl.health<=0)return;
        }
    }
}
static void hud32(){
    auto &n=Grid32::net();auto p=players[0].mo;
    if(!p||!n.count)return;
    int x=p->tilex,y=p->tiley;
    int dir=p->angle<ANGLE_45||p->angle>7*ANGLE_45?1:p->angle<3*ANGLE_45?-64:p->angle<5*ANGLE_45?-1:64;
    int k;auto s=n.find(x+64*y+dir,k);
    char line[96];const char *label=nullptr;
    if(s&&k<3){
        if(k==0)label=s->hits==2?(it()?"Ripara quadro":"Repair panel"):s->off?(it()?"Ridare corrente":"Restore power"):(it()?"Isola circuito":"Cut circuit");
        if(k==1)label=!s->live()?(it()?"Manca corrente":"No power"):s->armed?(it()?"Disarma":"Disarm"):(it()?"Arma ed attira":"Arm and lure");
        if(k==2)label=s->steam?(it()?"Chiudi valvola":"Close valve"):s->cool?(it()?"In pressione":"Recharging"):(it()?"Apri valvola":"Open valve");
        snprintf(line,sizeof line,"%s   %s",it()?"USA":"USE",label);
    }else if(n.notice && n.last>=0){
        s=&n.b[n.last];
        snprintf(line,sizeof line,it()?"%s   Leva %ds   Vapore %ds":"%s   Trap %ds   Steam %ds",
            s->hits==2?(it()?"Guasto":"Broken"):s->off?(it()?"Isolato":"Off"):s->hits?(it()?"Danno 1/2":"Hit 1/2"):(it()?"Attivo":"On"),
            (s->armed+69)/70,(s->steam+69)/70);
    }else return;
    say(14,48,line,CR_GOLD);
}
