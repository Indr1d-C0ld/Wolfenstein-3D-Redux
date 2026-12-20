// Controlled room visits in seed 42. Inputs travel through Cmd_Use and A_GunAttack.
int t=gamestate.TimeCount;
auto &pl=players[0];auto &cmd=control[0];
auto facing=[&](int p,int d,int n){
    int q=p+n*d;
    pl.mo->x=(q%64<<16)+32768;pl.mo->y=(q/64<<16)+32768;
    pl.mo->angle=d==1?ANGLE_180:d==-1?0:d==64?ANGLE_90:ANGLE_270;
};
if(getenv("MEL_CHAIN035")){
    facing(166,64,4);
    if(t==3){
        AActor *b=Props35::at(1700),*g=Props35::at(1300),*c=Props35::at(1916);
        if(!b||!g||!c)exit(110);
        auto place=[](AActor *a,int q){a->x=((q%64)<<16)+32768;a->y=((q/64)<<16)+32768;};
        place(b,230);place(g,294);place(c,227);
        Props35::hit(Props35::at(166),true);
    }
    if(t==95){
        auto second=Props35::at(230),window=Props35::at(294),box=Props35::at(227);
        if(!second||!window||!box||second->temp1!=6||window->temp1!=6||box->temp1||pl.health>=100)exit(111);
        puts("CHAIN035_OK");exit(0);
    }
}else{
if(t<82)facing(1916,-1,(t>=13&&t<=27)?1:2);
else if(t<160)facing(1300,64,2);
else if(t<289)facing(166,64,3);
else facing(3049,-64,2);
static int before;
auto stock=[](){int n=0;for(int a:Bag28::bag().stock)n+=a;return n;};
if(t==11)before=stock();
cmd.buttonstate[bt_use]=(t>=15&&t<=18)||t==25;
cmd.buttonstate[bt_attack]=(t==44||t==97||t==129||t==177||t==209||t==301||t==333||t==365);
auto check=[](int p,int state){
    auto a=Props35::at(p);
    if(!a||a->temp1!=state||bool(a->flags&FL_SOLID)!=(state<6)){printf("BAD35 %d expected=%d got=%d\n",p,state,a?a->temp1:-1);exit(106);}
};
if(t==32){check(1916,5);if(stock()!=before+1)exit(107);}
if(t==79)check(1916,6);
if(t==87||t==120){
    extern void ClipMove(AActor*,int32_t,int32_t);
    facing(1300,64,1);
    for(int k=0;k<8;k++)ClipMove(pl.mo,0,-8192);
    bool passed=Props35::cell(pl.mo)==1300;
    printf("WALK35 tick=%d passed=%d\n",t,int(passed));
    if(passed!=(t==120))exit(112);
}
if(t==124)check(1300,6);
if(t==156 && Grid32::net().marks.empty())exit(108);
if(t==203)check(166,1);
if(t==285){check(166,6);if(pl.health>=100)exit(109);}
if(t==398){check(3049,6);puts("BREAK035_OK");exit(0);}
}
