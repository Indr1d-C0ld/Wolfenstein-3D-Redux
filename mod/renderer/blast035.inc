// Short flood, stopped by intact walls and doors. A damaged drum waits for its own fuse.
static void blast35(AActor *src){
    int p=Props35::cell(src);
    short q[64]={short(p)},cost[64]={};
    int count=1;
    auto distance=[&](int pos){
        for(int i=0;i<count;++i)if(q[i]==pos)return int(cost[i]);
        return 99;
    };
    for(int i=0;i<count;++i){
        if(cost[i]>=3)continue;
        for(int d:{1,-1,64,-64}){
            int v=q[i]+d;
            if(v<64||v>=4032||v%64==0||v%64==63||distance(v)!=99)continue;
            auto spot=map->GetSpot(v%64,v/64,0);
            if(spot->tile && !((spot->tile->offsetHorizontal||spot->tile->offsetVertical)&&
                (spot->slideAmount[0]==65535||spot->slideAmount[1]==65535)))continue;
            q[count]=v;cost[count++]=cost[i]+1;
        }
    }
    PlaySoundLocActor("works/burst",src);
    if(getenv("MEL_TRACE035"))printf("BLAST35 p=%d cells=%d\n",p,count);
    auto &n=Grid32::net();
    for(int i=0;i<n.count;++i){
        auto &s=n.b[i];
        if(!s.wet&&!s.foam&&!s.burn&&std::min(distance(s.spill(0)),distance(s.spill(1)))<=2)s.burn=1;
    }
    auto &pl=players[0];
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;int d=distance(Props35::cell(a));
        if(d>3||a==src)continue;
        if(Props35::kind(a)){Props35::hit(a,true);continue;}
        if(a->health<=0)continue;
        if(a==pl.mo)pl.TakeDamage(38-10*d,nullptr);
        else if(a->flags&FL_SHOOTABLE)DamageActor(a,pl.mo,96-26*d);
    }
}
static void tick35(){
    auto &n=Grid32::net();
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        int kind=Props35::kind(a);
        if(!kind)continue;
        if(a->temp1==6){if(a->movecount>0)--a->movecount;continue;}
        if(kind!=3)continue;
        if(a->temp1<20){
            int p=Props35::cell(a);
            for(int i=0;i<n.count;i++){
                auto &s=n.b[i];
                if(s.hot()&&!s.wet&&!s.foam&&abs(p%64-s.spill(1)%64)+abs(p/64-s.spill(1)/64)<=1)
                    Props35::hit(a,true);
            }
        }else if(++a->temp1==30){
            a->flags&=~FL_SOLID;blast35(a);
        }else if(a->temp1>=78)a->temp1=6;
    }
}
static void hud35(){
    auto p=players[0].mo;if(!p)return;
    int dir=p->angle<ANGLE_45||p->angle>7*ANGLE_45?1:p->angle<3*ANGLE_45?-64:p->angle<5*ANGLE_45?-1:64;
    auto a=Props35::at(Props35::cell(p)+dir);
    if(a&&Props35::kind(a)==1&&a->temp1<6)
        say(14,48,a->temp1==5?(it()?"Cassa vuota":"Empty crate"):(it()?"USA   Apri cassa":"USE   Open crate"),CR_GOLD);
}
