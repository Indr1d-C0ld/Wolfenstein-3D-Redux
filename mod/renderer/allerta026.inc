// AI for generated 64x64 levels only. Actor fields are archived natively.
// Negative temp1 encodes the patrol post. Positive values belong to Team22.
// movecount: 0 sentry, -1 outbound, -2 return to post, >0 investigate cell.
namespace Watch26 {
static int cell(AActor *a){return a->tilex+64*a->tiley;}
static int room(int p){return (p%64)/16+(p/1024)*4;}
static void report(const char *event,int p,int to=0){
    if(getenv("MEL_TRACE026"))printf("W26 %d %s r%d %d,%d -> r%d %d,%d pressure=%d\n",
       gamestate.TimeCount,event,room(p),p%64,p/64,room(to),to%64,to/64,state().level);
}
static bool active(){return Battle::state().enabled && map->GetHeader().width==64 && map->GetHeader().height==64 && gamestate.killtotal>0;}
static bool open(int p){
    if(p<64 || p>=4032 || p%64==0 || p%64==63)return false;
    auto spot=map->GetSpot(p%64,p/64,0);
    return !spot->tile || ((spot->tile->offsetHorizontal||spot->tile->offsetVertical) &&
        (spot->slideAmount[0]==65535 || spot->slideAmount[1]==65535));
}
static int delta(int dir){return dirdeltax[dir]+64*dirdeltay[dir];}
struct Field{
    short dist[4096];
    void flood(int from,int radius){
        std::fill(dist,dist+4096,short(-1));
        if(!open(from))return;
        int q[4096]={from},n=1;dist[from]=0;
        for(int i=0;i<n;++i){
            int p=q[i];
            if(dist[p]>=radius)continue;
            for(int d=0;d<8;d+=2){
                int v=p+delta(d);
                if(dist[v]>=0 || !open(v))continue;
                dist[v]=dist[p]+1;q[n++]=v;
            }
        }
    }
};
static void start(AActor *a,int order){
    if(!(a->flags&FL_PATHING)){
        a->dir=nodir;a->distance=0;
        a->flags|=FL_PATHING;
        a->SetState(a->PathState,true);
    }
    a->movecount=order;
    a->speed=order>0?a->runspeed:a->GetDefault()->speed;
}
static void alarm(int source,const char *reason,int range,bool urgent){
    auto &s=state();int now=gamestate.TimeCount;
    if(!active() || now<s.cooldown || !open(source))return;
    Field f;f.flood(source,range+4*(s.level-1));
    int sent=0,limit=s.level+int(urgent);
    // Off-site help is bounded. Prefer the shortest route, never teleport.
    while(sent<limit){
        AActor *best=nullptr;int cost=10000;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *b=it;
            if(b->temp1>=0 || b->movecount>0 || !Team22::role(b) || b->target || (b->flags&FL_ATTACKMODE))continue;
            int p=cell(b),d=f.dist[p];
            if(d<1 || (s.level==0 && room(p)!=room(source)))continue;
            if(d<cost){best=b;cost=d;}
        }
        if(!best)break;
        report(room(cell(best))==room(source)?"investigate":"reinforce",cell(best),source);
        if(!sent && room(cell(best))!=room(source))PlaySoundLocActor("officina/radio",best);
        start(best,source);++sent;
    }
    if(!sent && !urgent)return;
    s.until=now+(8+3*s.level)*70;
    s.cooldown=now+(urgent?420:210);
    s.signal=source;
    report(reason,source,source);
    if(urgent)PlaySoundLocActor("officina/alarm",players[0].mo);
}
static int destination(int home){
    int best=home,len=0;
    for(int k=0;k<4;k++){
        int d=((home+k)%4)*2;
        for(int l=1;l<=5;l++){
            int p=home+l*delta(d);
            if(!open(p)||room(p)!=room(home))break;
            if(l>len){len=l;best=p;}
        }
    }
    return best;
}
static bool patrol(AActor *a){
    if(SightPlayer(a,0,0,0,180,a->SeeState))return true;
    int home=-a->temp1,here=cell(a);
    if(a->distance<=0){
        if(a->movecount>0 && (gamestate.TimeCount>=state().until || here==a->movecount)){
            report("return",here,home);start(a,-2);
        }
        if(a->movecount==-2 && here==home){
            if(Team22::role(a)!=1){
                a->flags&=~FL_PATHING;a->movecount=0;a->dir=nodir;a->SetIdle();return true;
            }
            start(a,-1);
        }
        int goal=a->movecount>0?a->movecount:(a->movecount==-2?home:destination(home));
        if(here==goal){start(a,-2);return false;}
        Field f;f.flood(goal,64);
        int dist=f.dist[here];a->dir=nodir;
        for(int d=0;dist>0 && d<8;d+=2){
            int p=here+delta(d);
            if(f.dist[p]!=dist-1)continue;
            a->dir=dirtype(d);
            if(TryWalk(a)){report(a->movecount>0?"respond":"patrol",here,p);break;}
            a->dir=nodir;
        }
        if(a->dir==nodir){
            if(a->movecount>0 || a->movecount==-1)start(a,-2);
            return false;
        }
    }
    if(a->dir!=nodir && a->distance>0){
        a->angle=dirangle[a->dir];
        if(!MoveObj(a,MIN<int>(a->distance,a->speed))){
            a->dir=dirtype((a->dir+4)%8);a->distance=TILEGLOBAL-a->distance;
        }
    }
    return false;
}
void tick(){
    if(!active())return;
    int now=gamestate.TimeCount;
    State &s=state();auto &p=players[0];
    if(!p.mo || p.health<=0)return;
    if(now<=1 || now<s.lastTick)s=State();
    if(!s.lastTick){
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(!Team22::role(a)||!a->PathState||a->target||a->temp1)continue;
            a->flags|=FL_AMBUSH;
            a->temp1=-cell(a);a->movecount=0;
            if(Team22::role(a)==1)start(a,-1);
        }
    }
    s.lastTick=now;
    if(p.health+12<=s.previousHP)s.respite=now+560;
    s.previousHP=p.health;
    if(gamestate.killcount>s.hasKills){s.hasKills=gamestate.killcount;s.lastKill=now;}
    const int ammo=Battle::state().total;
    int level=s.level;
    if(p.health<=35 || ammo<=3 || now<s.respite)level=0;
    else if(now%70==0){
        if(level==0 && p.health>=50 && ammo>=8)level=1;
        else if(level==1 && p.health>=80 && ammo>=20 && s.hasKills>=2 && now-s.lastKill<840)level=2;
        else if(level==2 && (p.health<65 || ammo<12 || now-s.lastKill>=1050))level=1;
    }
    if(level!=s.level){s.level=level;report("pressure",cell(p.mo));}
    if(s.until && now>=s.until){report("quiet",s.signal);s.until=0;}
    int events=0;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(a->temp1!=1)continue;
        const char *n=a->GetClass()->GetName().GetChars();
        if(!strcmp(n,"Kiln24"))events|=1;
        if(!strcmp(n,"Pump24"))events|=2;
        if(!strcmp(n,"Supply24"))events|=4;
    }
    int fresh=events&~s.machines;s.machines|=events;
    if(fresh&3){s.cooldown=0;alarm(cell(p.mo),fresh&1?"boiler":"pump",31,true);}
    else if(fresh&4)alarm(cell(p.mo),"supplies",14,false);
    if(s.lastShot!=Battle::state().seq){
        s.lastShot=Battle::state().seq;
        alarm(cell(p.mo),"gunfire",23,false);
    }
}
}
