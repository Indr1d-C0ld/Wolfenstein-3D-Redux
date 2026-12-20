// QA only. Place a tester in front of the first bank and send real use/attack inputs.
auto &network=Grid32::net();
if(!network.count)exit(80);
auto &bank=network.b[0];auto &pl=players[0];auto &cmd=control[0];
static int orig32=bank.pos[0];int t=gamestate.TimeCount,step=(orig32-bank.pos[3])/3;
auto move32=[&](AActor *a,int q){
    a->x=(q%64<<16)+32768;a->y=(q/64<<16)+32768;
};
int front=orig32-step;
int place=t<25?front-step:t<35?bank.pos[1]-step:t<53?front:t<66?bank.pos[2]-step:t<75?bank.pos[3]:t<86?bank.pos[2]-step:front;
if((t>=10&&t<=23)||(t>=30&&t<=34)||(t>=57&&t<=65)||(t>=144&&t<=159))place=orig32-5*step;
move32(pl.mo,place);
pl.mo->angle=step==1?0:step==-64?ANGLE_90:step==-1?ANGLE_180:ANGLE_270;
cmd.buttonstate[bt_use]=(t>=26&&t<=29)||t==36||t==47||t==55||t==79||t==165||t==175||t==185;
cmd.buttonstate[bt_attack]=(t==98||t==131);
if(t==33 && !bank.armed)exit(81);
if(t==43 && (bank.live()||bank.armed))exit(82);
if(t==61 && (!bank.live()||!bank.steam))exit(83);
if(t==66)bank.steam=280;
if(t==74 && pl.health==100)exit(84);
if(t==88 && (bank.steam||!bank.cool))exit(85);
if(getenv("MEL_BLOCK032")){
    static int initial=0;
    if(t==98){initial=Run27::ammo();bank.pos[0]+=step;}
    if(t==125){if(bank.hits||Run27::ammo()>=initial)exit(91);puts("BLOCK032_OK");exit(0);}
}
if(t==160 && bank.hits!=2)exit(86);
if(t==172 && (bank.hits||bank.live()))exit(87);
if(t==180 && !bank.live())exit(88);
if(t==185)move32(pl.mo,bank.pos[1]-step);
if(t==189){
    if(!bank.armed)exit(89);
    if(getenv("MEL_ENEMY032")){
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(a!=pl.mo && a->health>0 && (a->flags&FL_SHOOTABLE)){
                move32(a,bank.pos[3]);break;
            }
        }
    }else move32(pl.mo,bank.pos[3]);
}
if(t==193){if(!bank.flash||bank.armed)exit(90);puts("TRAP032_OK");exit(0);}
