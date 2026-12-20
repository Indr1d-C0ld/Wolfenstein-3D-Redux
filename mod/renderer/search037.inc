// Breadth-first from the sound. Stop at the first other room, never cross closed gates.
static int nextRoom37(int from){
    auto &g=Grid32::net();
    short q[4096]={short(from)},d[4096]={};int n=1;
    unsigned char origin=g.rooms37[from];
    bool solid[4096]={};
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *b=it;
        if((b->flags&FL_SOLID)&&!(b->flags&FL_SHOOTABLE)&&unsigned(cell(b))<4096)solid[cell(b)]=true;
    }
    d[from]=1;
    for(int i=0;i<n;++i){
        int p=q[i],r=g.rooms37[p];
        if(!origin&&r)origin=r;
        if(r && r!=origin){
            for(int j:{1,-1,64,-64}){
                int v=p+j;
                if(open(v)&&g.rooms37[v]==r&&!solid[v]&&!d[v])return v;
            }
            return p;
        }
        if(d[p]>30)continue;
        for(int j:{1,-1,64,-64}){
            int v=p+j;if(!open(v)||d[v]||solid[v])continue;
            q[n++]=v;d[v]=d[p]+1;
        }
    }
    return 0;
}
static void sweep37(AActor *a,int home,int here){
    auto &g=Grid32::net();auto it=g.sweep37.find(home);
    if(it==g.sweep37.end())return;
    auto &s=it->second;
    if(s.goal!=a->movecount||gamestate.TimeCount>=s.until){
        if(s.goal==a->movecount)start(a,-2);
        g.sweep37.erase(it);return;
    }
    if(here!=s.goal)return;
    int next=s.phase?0:nextRoom37(here);
    if(!next){report("finish37",here,home);g.sweep37.erase(it);start(a,-2);return;}
    s.goal=next;s.phase=1;s.until=gamestate.TimeCount+1750;
    state().until=std::max(int(state().until),s.until);
    report("sweep37",here,next);start(a,next);
}
