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
notargetmode=t<180;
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
Keyboard[SDL_SCANCODE_X]=t==65||t==73||t==77;
if(t==21){
    if(victim->health>0||gamestate.killcount!=initial+1||madenoise)exit(122);
    puts("SILENT038_OK");
}
if(t==69&&!g.dragging38)exit(123);
if(t==75&&g.dragging38)exit(124);
cmd.controly=t>=80&&t<126&&pl.mo->tilex<53?-70:0;
if(t==127){
    printf("TOW38 player=%d body=%d\n",pl.mo->tilex,victim->tilex);
    if(victim->tilex<52||!g.dragging38)exit(125);
}
Keyboard[SDL_SCANCODE_L]=t==130;
if(t==135){
    if(g.dragging38||(victim->hidden&4)==0)exit(126);
    puts("STASH038_OK");
    pose(pl.mo,49,8,0);freeze(watcher,56,ANGLE_180);
}
if(t>=136&&t<155)freeze(watcher,56,ANGLE_180);
if(t==148){
    if(victim->hidden&8)exit(127);
    g.doubt38[home].score=42;
    if(!GameSave::Save("hush038.ecs","QA038"))exit(128);
    g=Grid32::Network();loadedgame=true;
    if(!GameSave::Load("hush038.ecs"))exit(129);
    Run27::enter32(Run27::stage());locate();
    if(!(victim->hidden&4)||g.doubt38[home].score!=42)exit(130);
    puts("HIDDEN_SAVE038_OK");
}
if(t==155){
    if(victim->hidden&8)exit(131);
    Props35::hit(box,true);freeze(watcher,56,ANGLE_180);
}
if(t==168){
    if((victim->hidden&12)!=8)exit(132);
    puts("DISCOVERY038_OK");
}
if(t==180){freeze(watcher,53,ANGLE_180);g.doubt38[home].score=0;pose(pl.mo,49,8,0);}
if(t==197){
    printf("DOUBT38 score=%d\n",g.doubt38[home].score);
    if(g.doubt38[home].score<40||g.doubt38[home].score>=100)exit(133);
    pose(pl.mo,54,12,0);
}
if(t==204){
    if(g.doubt38[home].last||g.doubt38[home].score>=80)exit(134);
    puts("LOST038_OK");freeze(watcher,53,ANGLE_180);pose(pl.mo,49,8,0);
}
if(t==250){
    if(g.doubt38[home].score!=100 && !(watcher->flags&FL_ATTACKMODE))exit(135);
    puts("ALERT038_OK");exit(0);
}
