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
    puts("STASH041_OK");
}
if(t==228)pose(pl.mo,49,8,0);
Keyboard[SDL_SCANCODE_Q]=t>=232&&t<=238;
if(t==246&&(!g.wait39||g.coins37!=2))exit(128);
if(t==270&&(g.wait39||g.coins37!=2))exit(129);
if(t==276){
    auto &c=g.cuts[1];int q=c.entry,d=c.p-q;
    pose(pl.mo,q%64,q/64,d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90);
}
cmd.buttonstate[bt_use]=t>=281&&t<=315;
if(t==288&&g.cuts[1].hp!=3)exit(132);
if(t==319&&(g.cuts[1].hp!=-1||!g.cuts[1].quiet))exit(130);
cmd.buttonstate[bt_slot0+1]=t==323;
if(t==368){
    auto &c=g.cuts[0];int q=c.entry,d=c.p-q;
    pose(pl.mo,q%64,q/64,d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90);
    Keyboard[SDL_SCANCODE_Q]=true;
}
if(t==373){
    if(g.coins37!=2||g.wait39||g.pose39)exit(133);
    puts("BLOCKED041_OK");pose(pl.mo,49,8,0);
}
if(t==383)Keyboard[SDL_SCANCODE_Q]=true;
if(t==390&&g.pose39!=g.Coin39)exit(134);
cmd.buttonstate[bt_attack]=(t==391);
if(t==392){
    if(g.pose39||!g.wait39||g.coins37!=1)exit(135);
    puts("INTERRUPT041_OK");
}
if(t==416&&g.wait39)exit(136);
if(t==425){if(!g.knife39)exit(131);puts("HANDS041_OK");}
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
if(t==730){if(Battle::state().reload)exit(142);puts("RELOAD041_OK");}
static int crate41;
auto stand41=[&](int p){
    for(int d:{1,-1,64,-64}){
        int q=p-d;
        if(!map->GetSpot(q%64,q/64,0)->tile){
            pose(pl.mo,q%64,q/64,d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90);
            return;
        }
    }
    exit(155);
};
if(t==735){
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;if(Props35::kind(a)==1&&!a->temp1){crate41=Props35::cell(a);break;}
    }
    if(!crate41)exit(150);
    stand41(crate41);
}
if(t>=735)cmd.buttonstate[bt_use]=(t>=740&&t<752)||(t>=766&&t<807)||t==827||t==872||(t>=915&&t<968)||(t>=982&&t<1035);
if(t==760&&(Props35::at(crate41)->temp1||g.target41))exit(151);
if(t==789&&Props35::at(crate41)->temp1)exit(152);
if(t==806){if(Props35::at(crate41)->temp1!=5)exit(153);puts("LIFT041_OK");}
auto &b41=g.b[0];
if(t==820){b41.off=0;b41.hits=0;stand41(b41.pos[0]);}
if(t==849){if(!b41.off)exit(154);puts("SWITCH041_OK");b41.off=0;}
if(t==865)stand41(b41.pos[1]);
if(t==895){if(!b41.armed)exit(156);puts("LEVER041_OK");b41.armed=0;}
if(t==907){b41.steam=b41.cool=0;stand41(b41.pos[2]);}
if(t==948&&!b41.steam)exit(157);
if(t==1019&&!b41.steam)exit(158);
if(t==1044){if(b41.steam)exit(159);puts("VALVE041_OK");}

if(t==1050){pose(pl.mo,59,10,0);}
if(t>1044)cmd.buttonstate[bt_use]=t==1054||t==1100||(t>=1140&&t<1170);
if(t==1059)pl.mo->angle=ANGLE_180;
if(t==1062&&g.target41)exit(160);
if(t==1098)pose(pl.mo,59,10,0);
if(t==1124){
    bool used=false;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;if(Props35::cell(a)==700&&a->temp1&&!strcmp(a->GetClass()->GetName().GetChars(),"Supply24"))used=true;
    }
    if(!used){exit(161);}puts("SUPPLY041_OK");
}
if(t==1136){pl.mo->GiveInventory(ClassDef::FindClass("GoldKey"),1);pose(pl.mo,7,17,ANGLE_90);}
if(t==1175){
    auto d=map->GetSpot(7,16,0);
    if(!d->slideAmount[0]&&!d->slideAmount[1])exit(162);
    puts("DOOR041_OK");exit(0);
}
