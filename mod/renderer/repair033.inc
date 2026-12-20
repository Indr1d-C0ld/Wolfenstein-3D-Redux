// An investigation uses the ordinary patrol order. Combat interrupts the job.
static Grid32::Bank *fault33(int goal){
    auto &n=Grid32::net();
    for(int i=0;i<n.count;++i){
        auto &s=n.b[i];
        if(!s.live() && goal==s.spill(1) && s.dark>=140 && (!s.burn||s.burn>=130))return &s;
    }
    return nullptr;
}
static void investigate33(int now){
    auto &n=Grid32::net();
    for(int i=0;i<n.count;++i){
        auto &s=n.b[i];int goal=s.spill(1);
        if(!fault33(goal)){s.work=0;continue;}
        bool assigned=false,working=false;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(a->health<=0||a->temp1>=0||a->target||(a->flags&FL_ATTACKMODE)||!Team22::role(a)||a->movecount!=goal)continue;
            assigned=true;
            if(cell(a)==goal && a->distance<=0)working=true;
        }
        if(!working)s.work=0;
        else if(++s.work>=210){
            s.hits=s.off=s.dark=s.work=0;
            Grid32::signal(&s,"restored");
            report("repair33",goal,goal);
            PlaySoundLocGlobal("switches/normbutn",((goal%64)<<16)+32768,((goal/64)<<16)+32768);
        }
        if(assigned||now%70!=0)continue;
        Field f;f.flood(goal,18);int cost=19;AActor *best=nullptr;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(a->health<=0||a->temp1>=0||a->target||(a->flags&FL_ATTACKMODE)||!Team22::role(a)||a->movecount>0)continue;
            int d=f.dist[cell(a)];
            if(d>=0&&d<cost){best=a;cost=d;}
        }
        if(best){report("inspect33",cell(best),goal);start(best,goal);}
    }
}
