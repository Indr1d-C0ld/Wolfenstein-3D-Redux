// Precompute cable sectors by walkable route. Walls and closed doors split feeds.
static void sectors33(){
    auto &n=Grid32::net();
    int queue[4096],len=0;
    for(int i=0;i<n.count;i++){
        int p=n.b[i].pos[3];n.owner[p]=i+1;queue[len++]=p;
    }
    const int steps[]={1,-1,64,-64};
    for(int head=0;head<len;head++){
        int p=queue[head];
        if(n.depth[p]>=6)continue;
        for(int d:steps){
            int q=p+d;
            if(q<64||q>=4032||q%64==0||q%64==63||n.owner[q]||map->GetSpot(q%64,q/64,0)->tile)continue;
            n.owner[q]=n.owner[p];n.depth[q]=n.depth[p]+1;queue[len++]=q;
        }
    }
}
static void fuel33(Grid32::Bank &s){
    s.phase33=(gamestate.TimeCount/4)%16;
    if(s.live())s.dark=s.work=0;
    else if(++s.dark>=700)s.dark=630;
    if(s.flash==28 && !s.burn){
        s.burn=1;
        if(getenv("MEL_TRACE033"))puts("FUEL33 ignite");
    }
    if(!s.burn||s.burn>=320)return;
    ++s.burn;
    for(int i=0;i<2;++i){
        if(s.burn!=15+28*i)continue;
        int p=s.spill(i);
        PlaySoundLocGlobal("works/burst",((p%64)<<16)+32768,((p/64)<<16)+32768);
        if(getenv("MEL_TRACE033"))printf("FUEL33 blast=%d cell=%d t=%d\n",i,p,gamestate.TimeCount);
        auto &pl=players[0];
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if((a!=pl.mo && !(a->flags&FL_SHOOTABLE))||a->health<=0)continue;
            int d=abs(int(a->tilex)-p%64)+abs(int(a->tiley)-p/64);
            if(d>1||(d && map->GetSpot(a->tilex,a->tiley,0)->tile))continue;
            if(a==pl.mo)pl.TakeDamage(d?7:14,nullptr);
            else DamageActor(a,pl.mo,d?18:36);
            if(pl.health<=0)return;
        }
    }
}
