int t=gamestate.TimeCount;
auto &pl=players[0];auto &cmd=control[0];auto &g=Grid32::net();
static int crate=0;
notargetmode=true;
auto stand=[&](int p,int d){
    int q=p-d;
    pl.mo->x=(q%64<<16)+32768;pl.mo->y=(q/64<<16)+32768;
    pl.mo->angle=d==1?0:d==-1?ANGLE_180:d==64?ANGLE_270:ANGLE_90;
    pl.mo->EnterZone(map->GetSpot(q%64,q/64,0)->zone);
};
cmd.buttonstate[bt_use]=t==8||(t>=51&&t<=77)||(t>=92&&t<115)||(t>=192&&t<230);
cmd.buttonstate[bt_attack]=t==101;
if(t==102)pl.mo->angle+=ANGLE_180;
if(t==5)stand(2055,64);
if(t==37){
    auto d=map->GetSpot(7,32,0);
    if(d->slideAmount[0]||d->slideAmount[1])exit(171);
    puts("LOCK041_OK");
}
if(t==44){
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;if(Props35::kind(a)==1&&!a->temp1){crate=Props35::cell(a);Props35::hit(a,false);break;}
    }
    if(!crate)exit(172);
    for(int dir:{1,-1,64,-64}){
        int q=crate-dir;
        if(!map->GetSpot(q%64,q/64,0)->tile){stand(crate,dir);break;}
    }
}
if(t==65&&Props35::at(crate)->temp1!=1)exit(173);
if(t==69){
    if(Props35::at(crate)->temp1!=5||g.delay41!=16)exit(174);
    puts("SPLIT041_OK");
}
auto &c=g.cuts[1];
if(t==87){g.hit36(1,2);stand(c.p,c.p-c.entry);}
if(t==112){
    if(g.target41||c.hp!=1)exit(175);
    puts("ATTACK041_OK");
}
if(t==191)stand(c.p,c.p-c.entry);
if(t==212&&c.hp!=1)exit(176);
if(t==229){
    if(c.hp!=-1||!c.quiet||g.delay41!=23)exit(177);
    puts("BENT041_OK");exit(0);
}
