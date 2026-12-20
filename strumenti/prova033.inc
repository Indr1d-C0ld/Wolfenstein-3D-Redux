// QA only. Place a tester in front of the first bank and send real use/attack inputs.
auto &network=Grid32::net();
if(!network.count)exit(80);
auto &bank=network.b[0];auto &pl=players[0];auto &cmd=control[0];
static int orig32=bank.pos[0];int t=gamestate.TimeCount,step=(orig32-bank.pos[3])/3;
auto move32=[&](AActor *a,int q){
    a->x=(q%64<<16)+32768;a->y=(q/64<<16)+32768;
};
int front=orig32-step;
if(getenv("MEL_MIST033")){
    move32(pl.mo,orig32-5*step);
    pl.mo->angle=ANGLE_90;
    if(t==2)bank.steam=350;
    if(t==140){puts("MIST033_OK");exit(0);}
}else if(getenv("MEL_ENEMY033")){
    if(t==69){
        bank.hits=2;bank.isolate();bank.dark=150;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(a->temp1<0 && a->health>0 && !a->target && a->PathState && !(a->flags&FL_ATTACKMODE)){
                move32(a,bank.pos[3]);a->dir=nodir;a->distance=0;a->movecount=0;
                printf("TEST33 start %s\n",a->GetClass()->GetName().GetChars());break;
            }
        }
    }
    move32(pl.mo,network.b[network.count-1].spill(1));
    if(t>70 && bank.live()){puts("REPAIR033_OK");exit(0);}
    if(t>900)exit(94);
}else{
int place=t<25?front-step:t<35?bank.pos[1]-step:t<53?front:t<66?bank.pos[2]-step:t<75?bank.pos[3]:t<86?bank.pos[2]-step:front;
if((t>=10&&t<=23)||(t>=30&&t<=34)||(t>=57&&t<=65)||((t>=38&&t<=45)||t>=144))place=orig32-5*step;
move32(pl.mo,place);
pl.mo->angle=step==1?0:step==-64?ANGLE_90:step==-1?ANGLE_180:ANGLE_270;
cmd.buttonstate[bt_use]=(t>=26&&t<=29)||t==36||t==47||t==55||t==79;
cmd.buttonstate[bt_attack]=(t==98||t==131);
if(t==33 && !bank.armed)exit(81);
if(t==43 && (bank.live()||bank.armed))exit(82);
if(t==61 && (!bank.live()||!bank.steam))exit(83);
if(t==66)bank.steam=280;
if(t==74 && pl.health==100)exit(84);
if(t==88 && (bank.steam||!bank.cool))exit(85);
if(getenv("MEL_BLOCK033")){
    static int initial=0;
    if(t==98){initial=Run27::ammo();bank.pos[0]+=step;}
    if(t==125){if(bank.hits||Run27::ammo()>=initial)exit(91);puts("BLOCK033_OK");exit(0);}
}
if(t==160 && bank.hits!=2)exit(86);
if(t==202 && (bank.live()||bank.burn<45||bank.dark<45))exit(92);
if(t==300){
    if(bank.burn<140||!network.owner[bank.pos[3]])exit(93);
    puts("TRAP033_OK");exit(0);
}
}
