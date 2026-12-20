int t=gamestate.TimeCount;
auto &pl=players[0];auto &cmd=control[0];auto &g=Grid32::net();
auto pose=[&](int x,int y){pl.mo->x=(x<<16)+32768;pl.mo->y=(y<<16)+32768;pl.mo->angle=0;};
if(!g.rooms37[54+9*64])exit(120);
if(getenv("MEL_ENEMY037")){
    if(t==8){
        notargetmode=true; // isolate hearing from ordinary visual acquisition in this probe only
        pose(49,8);pl.mo->angle=ANGLE_180;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;if(a->temp1>=0||!(a->flags&FL_SHOOTABLE)||a->target)continue;
            a->x=(42<<16)+32768;a->y=(8<<16)+32768;a->distance=0;a->movecount=0;
            g.expose37=0;g.move37=g.flash37=0;g.low37=0;
            bool standing=Watch26::probe37(a);g.low37=10;
            bool hidden=Watch26::probe37(a);g.expose37=64;
            bool lit=Watch26::probe37(a);g.expose37=-26;g.flash37=20;
            bool shot=Watch26::probe37(a);g.low37=g.flash37=0;
            if(!standing||hidden||!lit||!shot)exit(125);
            puts("SIGHT037_OK");break;
        }
    }
    Keyboard[SDL_SCANCODE_Q]=t>=8&&t<12;
    if(t==9)pose(55,7);
    if(t==12){if(g.coins37!=2)exit(121);pose(55,7);}
    if(t==850){puts("PATROL037_OK");exit(0);}
}else{
    if(t==2||t==55||t==107)pose(49,8);
    Keyboard[SDL_SCANCODE_C]=t>=46&&t<98;
    Keyboard[SDL_SCANCODE_Q]=t>=110&&t<118;
    cmd.controly=(t>=15&&t<39)||(t>=68&&t<92)?-70:0;
    if(t==40||t==93)printf("DIST37 t=%d dx=%d\n",t,int(pl.mo->x-(49<<16)-32768));
    if(t==100&&g.low37<1)exit(122);
    if(t==130){if(g.coins37!=2)exit(123);pose(49,8);}
    if(t>=135&&t<159)cmd.controly=-35;
    if(t==161)printf("DIST37 t=%d dx=%d\n",t,int(pl.mo->x-(49<<16)-32768));
    if(t==165){pose(26,44);pl.mo->angle=ANGLE_270;Keyboard[SDL_SCANCODE_Q]=true;}
    if(t==170){
        if(g.coins37!=2)exit(124);
        int lo=999,hi=-999;
        for(int p=65;p<4031;p++)if(g.rooms37[p]&&!map->GetSpot(p%64,p/64,0)->tile){
            int v=Forge::sample((p%64<<16)+32768,(p/64<<16)+32768);
            lo=std::min(lo,v);hi=std::max(hi,v);
        }
        printf("LIGHT37 min=%d max=%d\n",lo,hi);
        if(lo>=12||hi<38)exit(126);
        puts("STEPS037_OK");exit(0);
    }
}
