int t=gamestate.TimeCount;
auto &pl=players[0];auto &cmd=control[0];auto &g=Grid32::net();
static AActor *victim,*watcher,*box;
static int initial=0,home=0;
auto pose=[](AActor *a,int x,int y,angle_t angle){
    a->x=(x<<16)+32768;a->y=(y<<16)+32768;a->angle=angle;
    a->EnterZone(map->GetSpot(x,y,0)->zone);
};
auto freeze=[&](AActor *a,int x,angle_t angle){
    a->flags&=~(FL_PATHING|FL_ATTACKMODE);a->target=nullptr;a->distance=0;
    a->movecount=0;a->dir=nodir;a->SetIdle();pose(a,x,8,angle);
};
auto locate=[&](){
    victim=watcher=box=nullptr;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(a->health<=0&&(a->hidden&0xfff0)==0x3800)victim=a;
        if(a->health>0&&a->temp1==-home)watcher=a;
        if(Props35::kind(a)==4&&Props35::cell(a)==566)box=a;
    }
    if(!victim||!watcher||!box)exit(139);
};
notargetmode=true;
if(t==3){
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;if(!box&&Props35::kind(a)==4)box=a;
        if(a->temp1>=0||!(a->flags&FL_SHOOTABLE)||a->target)continue;
        if(!victim)victim=a;else if(!watcher)watcher=a;
    }
    if(!victim||!watcher||!box)exit(120);
    initial=gamestate.killcount;home=-watcher->temp1;
    freeze(victim,50,ANGLE_180);freeze(watcher,57,0);pose(watcher,55,24,0);
    pose(pl.mo,49,8,0);pose(box,54,8,0);
}
if(t>=3&&t<12)freeze(victim,50,ANGLE_180);
if(t==12){if(victim->health<=0)exit(121);puts("FRONT038_OK");freeze(victim,50,0);}
Keyboard[SDL_SCANCODE_C]=t>=3&&t<22;
Keyboard[SDL_SCANCODE_Z]=t==9||(t>=13&&t<=18);
Keyboard[SDL_SCANCODE_X]=t==54||t==81||t==105;
if(t==21){
    if(victim->health>0||gamestate.killcount!=initial+1||madenoise)exit(122);
    puts("SILENT038_OK");
}
if(t==69&&!g.dragging38)exit(123);
if(t==85&&g.dragging38)exit(124);
cmd.controly=t>=132&&t<177&&pl.mo->tilex<53?-70:0;
if(t==178){
    printf("TOW38 player=%d body=%d\n",pl.mo->tilex,victim->tilex);
    if(victim->tilex<52||!g.dragging38)exit(125);
}
Keyboard[SDL_SCANCODE_L]=t==182;
if(t==189){
    if(g.dragging38||!(victim->hidden&4))exit(126);
    puts("STASH040_OK");
}
if(t==228)pose(pl.mo,49,8,0);
Keyboard[SDL_SCANCODE_Q]=t>=232&&t<=238;
if(t==246&&(!g.wait39||g.coins37!=2))exit(128);
if(t==270&&(g.wait39||g.coins37!=2))exit(129);
if(t==276){
    auto &c=g.cuts[1];int q=c.entry,d=c.p-q;
    pose(pl.mo,q%64,q/64,d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90);
}
cmd.buttonstate[bt_use]=t==281;
if(t==288&&g.cuts[1].hp!=0)exit(132);
if(t==319&&(g.cuts[1].hp!=-1||!g.cuts[1].quiet))exit(130);
cmd.buttonstate[bt_slot0+1]=t==323;
if(t==368){
    auto &c=g.cuts[0];int q=c.entry,d=c.p-q;
    pose(pl.mo,q%64,q/64,d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90);
    Keyboard[SDL_SCANCODE_Q]=true;
}
if(t==373){
    if(g.coins37!=2||g.wait39||g.pose39)exit(133);
    puts("BLOCKED040_OK");pose(pl.mo,49,8,0);
}
if(t==383)Keyboard[SDL_SCANCODE_Q]=true;
if(t==390&&g.pose39!=g.Coin39)exit(134);
cmd.buttonstate[bt_attack]=(t==391);
if(t==392){
    if(g.pose39||!g.wait39||g.coins37!=1)exit(135);
    puts("INTERRUPT040_OK");
}
if(t==416&&g.wait39)exit(136);
if(t==425){if(!g.knife39)exit(131);puts("HANDS040_OK");}
static int cell40=0;
if(t==430){
    int best=-100;
    for(int p=65;p<4030;p++){
        if(!g.owner[p]||g.depth[p]<5||map->GetSpot(p%64,p/64,0)->tile||map->GetSpot(p%64+1,p/64,0)->tile)continue;
        int v=Forge::sample((p%64<<16)+32768,(p/64<<16)+32768);
        if(v>best){best=v;cell40=p;}
    }
    if(!cell40)exit(140);
    pose(pl.mo,cell40%64,cell40/64,0);
}
if(t>=430&&t<=505){
    auto &bank=g.b[g.owner[cell40]-1];
    bank.off=t>=467&&t<505;bank.dark=bank.off?200:0;
    g.play39(g.Door39);g.age39=11;
}
if(t==507){pl.mo->GiveInventory(ClassDef::FindClass("Clip"),24);Battle::state().rounds[1]=8;}
cmd.buttonstate[bt_slot0+2]=t==510;
if(t>=510)cmd.buttonstate[bt_attack]=t==572;
Keyboard[sc_R]=t>=615&&t<=618;
if(t==640&&!Battle::state().reload)exit(141);
if(t==730){if(Battle::state().reload)exit(142);puts("RELOAD040_OK");exit(0);}
