static Grid32::Bank *near34(){
    auto &n=Grid32::net();auto p=players[0].mo;
    if(!p)return nullptr;
    int cell=p->tilex+64*p->tiley;
    if(unsigned(cell)>=4096||!n.owner[cell]||n.depth[cell]>4)return nullptr;
    return &n.b[n.owner[cell]-1];
}
static void climate34(){
    using Grid32::award;
    auto &n=Grid32::net();auto &pl=players[0];auto near=near34();
    static bool heldF=false,heldV=false;
    bool f=Keyboard[SDL_SCANCODE_F],v=Keyboard[SDL_SCANCODE_V];
    if(near && v && !heldV && near->live()){
        near->fan=!near->fan;
        if(near->fan){award(40);if(near->smoke)award(41);}
        PlaySoundLocActor("works/rotor",pl.mo);
    }
    if(near && f && !heldF && !near->spent && near->hot()){
        if(near->burn<43)award(46);
        if(near->spread)award(47);
        near->foam=280;near->spent=1;near->spread=near->wet=near->arc=0;
        near->burn=320;near->steam=0;award(45);
        PlaySoundLocActor("works/steam",pl.mo);
    }
    heldF=f;heldV=v;
    for(int i=0;i<n.count;i++){
        auto &s=n.b[i];
        if(!s.live())s.fan=0;
        if(s.foam)--s.foam;
        if(s.arc)--s.arc;
        if(s.steam && s.steam<=315 && !s.foam){
            s.wet=490;award(37);
            if(s.spread)s.spread=0;
        }else s.wet=std::max(0,s.wet-(s.fan?5:1));
        if(s.wet && s.flash==28){s.arc=25;award(38);}
        if(s.wet && s.soaked(pl.mo->tilex+64*pl.mo->tiley))award(39);
        if(s.burn==43)award(43);
        if(s.burn==78 && !s.wet && !s.foam){
            s.spread=245;award(44);
            if(getenv("MEL_TRACE034"))puts("FIRE34 spread");
        }
        if(s.spread)--s.spread;
        if(s.burn==15)award(42);
        s.smoke=std::max(0,std::min(350,s.smoke+(s.hot()?(s.burn>16?4:0):-1)-(s.fan?8:0)));
        if(!s.spread||s.spread%35)continue;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;int p=a->tilex+64*a->tiley;
            if(a->health<=0||(p!=s.mat(0)&&p!=s.mat(1)))continue;
            if(a==pl.mo)pl.TakeDamage(5,nullptr);
            else if(a->flags&FL_SHOOTABLE)DamageActor(a,pl.mo,12);
            if(pl.health<=0)return;
        }
    }
}
static void climateHud34(){
    auto s=near34();if(!s||(!s->hot()&&!s->wet&&!s->smoke&&!s->fan&&!s->foam&&s->live()))return;
    char line[100];
    snprintf(line,sizeof line,"V %s    F %s    %s",
      !s->live()?(it()?"Senza rete":"No power"):s->fan?(it()?"Ventola ON":"Fan ON"):(it()?"Ventola OFF":"Fan OFF"),
      s->spent?(it()?"Vuoto":"Empty"):(it()?"Estintore":"Extinguisher"),
      s->arc?(it()?"Scarica":"Shock"):s->spread?(it()?"Incendio":"Blaze"):s->wet?(it()?"Bagnato":"Wet"):s->smoke>60?(it()?"Fumo":"Smoke"):"");
    say(14,72,line,s->hot()?CR_GOLD:CR_LIGHTBLUE);
}
