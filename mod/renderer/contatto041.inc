// Entry through Cmd_Use. Revalidate the adjacent cell before applying any effect.
namespace Grid32 {
static int face41(AActor *a){
    int d=a->angle<ANGLE_45||a->angle>7*ANGLE_45?1:a->angle<3*ANGLE_45?-64:a->angle<5*ANGLE_45?-1:64;
    return Props35::cell(a)+d;
}
static int kind41(int p,int &delay){
    auto &g=net();
    int ci=g.index36(p);
    if(ci>=0){
        auto &c=g.cuts[ci];
        delay=18+5*c.hp;
        return c.door&&c.hp>0&&ci!=g.charge36?10:0;
    }
    auto crate=Props35::at(p);
    if(crate&&Props35::kind(crate)==1&&crate->temp1<5){
        delay=crate->temp1?16:26;return 11;
    }
    int k;
    auto b=g.find(p,k);
    if(b&&k<3){
        delay=k==0?(b->hits==2?20:7):k==1?13:b->steam?40:30;
        return 12+k;
    }
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;if(Props35::cell(a)!=p||a->temp1)continue;
        auto name=a->GetClass()->GetName().GetChars();
        if(!strcmp(name,"Supply24")){delay=15;return 15;}
        if(!strcmp(name,"Kiln24")){delay=10;return 12;}
        if(!strcmp(name,"Pump24")){delay=17;return 13;}
    }
    auto spot=map->GetSpot(p%64,p/64,0);
    if(spot->tile&&(spot->tile->offsetVertical||spot->tile->offsetHorizontal)){
        delay=10;return 9;
    }
    return 0;
}
static bool busy41(){
    auto &s=Battle::state();
    return s.reload||s.kick||control[0].buttonstate[bt_attack]||net().dragging38;
}
static void begin41(int p,int kind,int delay){
    auto &g=net();
    g.play39(kind);g.anchor41=g.target41=p;g.delay41=delay;
    if(getenv("MEL_TRACE041"))printf("BEGIN41 %d %d %d %d\n",int(gamestate.TimeCount),kind,p,delay);
}
void advance41(){
    auto &g=net();auto &pl=players[0];auto a=pl.mo;
    bool held=control[0].buttonstate[bt_use];
    if(!held)g.latch41=false;
    if(!g.target41)return;
    int p=g.target41,delay=0;
    int kind=g.pose39;
    if(!a||pl.health<=0||kind<9||busy41()||face41(a)!=p||
       ((kind==10||kind==11||kind==14)&&!held)||kind41(p,delay)!=kind){
        if(getenv("MEL_TRACE041"))printf("CANCEL41 %d %d\n",int(gamestate.TimeCount),p);
        g.target41=0;
        if(kind>=9)g.age39=g.pose39=0;
        return;
    }
    if(g.age39<g.delay41)return;
    g.target41=0;
    int d=p-Props35::cell(a);
    auto side=d==1?MapTrigger::West:d==-1?MapTrigger::East:d==64?MapTrigger::North:MapTrigger::South;
    g.held=false;
    if(getenv("MEL_TRACE041"))printf("CONTACT41 %d %d %d\n",int(gamestate.TimeCount),kind,p);
    // A delayed door contact represents the first edge, even if USE is still down.
    // Leave ECWolf lock checks and the following input tick intact.
    auto &heldUse=control[0].buttonheld[bt_use];
    auto previous=heldUse;
    if(kind==9)heldUse=0;
    apply41(a,p%64,p/64,side);
    heldUse=previous;
}
}
