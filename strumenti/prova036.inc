int t=gamestate.TimeCount;
auto &pl=players[0];auto &cmd=control[0];auto &g=Grid32::net();
if(g.count36!=6)exit(115);
auto face=[&](int i){
    auto &c=g.cuts[i];int q=c.entry,d=c.p-q;
    pl.mo->x=(q%64<<16)+32768;pl.mo->y=(q/64<<16)+32768;
    pl.mo->angle=d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90;
};
if(getenv("MEL_ENEMY036")){
    face(5);
    if(t==10){
        int q=g.cuts[0].entry;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;if(a->temp1>=0||!(a->flags&FL_SHOOTABLE)||a->target)continue;
            a->x=(q%64<<16)+32768;a->y=(q/64<<16)+32768;a->movecount=0;break;
        }
        g.hit36(0,6);
    }
    if(t==80){if(g.noise36||g.cuts[0].hp!=-1)exit(117);puts("NOISE036_OK");exit(0);}
}else{
    face(t<30?0:t<75?1:t<210?3:t<252?0:2);
    Keyboard[SDL_SCANCODE_B]=t>=10&&t<=15;
    cmd.buttonstate[bt_use]=t==55;
    cmd.buttonstate[bt_attack]=t==90||t==122||t==154||t==260||t==292||t==324||t==356;
    if(t==7||t==240){
        extern void ClipMove(AActor*,int32_t,int32_t);
        int d=g.cuts[0].p-g.cuts[0].entry;
        for(int k=0;k<8;k++)ClipMove(pl.mo,(d%64)*8192,(d/64)*8192);
        if((Props35::cell(pl.mo)==g.cuts[0].p)!=(t==240))exit(118);
    }
    if(t==244){
        // First seed-42 passage, including both corners and both thresholds.
        extern void ClipMove(AActor*,int32_t,int32_t);
        for(int p:{2906,2905,2969,2968,2967}){
            int d=p-Props35::cell(pl.mo);
            for(int k=0;k<8;k++)ClipMove(pl.mo,(d%64)*8192,(d/64)*8192);
            if(Props35::cell(pl.mo)!=p)exit(121);
        }
        puts("TRAVERSE036_OK");
    }
    if(t==380){
        if(g.stock36!=1||g.cuts[0].hp!=-1||!g.cuts[1].quiet||g.cuts[3].hp!=-1||g.cuts[2].hp!=2)exit(119);
        puts("BREACH036_OK");
        face(4);
        g.charge36=4;g.timer36=1;g.stock36=0;
    }
    if(t==385){
        if(pl.health>=100||g.cuts[4].hp!=-1||g.timer36)exit(122);
        puts("DANGER036_OK");exit(0);
    }
}
