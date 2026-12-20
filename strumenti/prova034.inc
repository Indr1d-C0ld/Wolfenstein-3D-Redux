// QA only. Place a tester in front of the first bank and send real use/attack inputs.
auto &network=Grid32::net();
if(!network.count)exit(80);
auto &bank=network.b[0];auto &pl=players[0];auto &cmd=control[0];
static int orig32=bank.pos[0];int t=gamestate.TimeCount,step=(orig32-bank.pos[3])/3;
auto move32=[&](AActor *a,int q){
    a->x=(q%64<<16)+32768;a->y=(q/64<<16)+32768;
};
int front=orig32-step;
if(getenv("MEL_CACHE034")){
    auto &r=Run27::run();auto &bag=Bag28::bag();
    if(t==3){
        if(r.floor!=3)exit(100);
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(!strcmp(a->GetClass()->GetName().GetChars(),"GatlingGunUpgrade")){
                move32(pl.mo,a->tilex+64*a->tiley);a->Touch(pl.mo);puts("CACHE34 pickup");break;
            }
        }
        r.xp=300;Run27::train(1);Run27::train(2);Run27::train(3);
        bag.talent=1;
    }
    if(t==8){
        if(!Run27::owns28(3))exit(101);
        bag.add(3,0);if(!Run27::use28(12,3))exit(102);
        bag.talent=2;move32(pl.mo,bank.pos[3]);bank.armed=840;
    }
    Keyboard[SDL_SCANCODE_F]=t==14;
    if(t==36){
        for(int id:{4,7,8,10,18,21,35,47})if(!Grid32::album().got[id-1]){printf("missing %d\n",id);exit(103);}
        if(!bank.spent||bank.burn!=320)exit(104);
        puts("CACHE034_OK");exit(0);
    }
}else if(getenv("MEL_WET034")){
    move32(pl.mo,bank.mat(0));
    if(t==10)bank.steam=300;
    if(t==25){bank.steam=0;bank.flash=28;}
    if(t==40 && (pl.health>=100||!bank.arc||!bank.wet))exit(95);
    if(t==112){
        if(bank.spread||!bank.wet)exit(96);
        puts("WET034_OK");exit(0);
    }
}else if(getenv("MEL_MIST033")){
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
if(t==89)bank.wet=0;
if(t==88 && (bank.steam||!bank.cool))exit(85);
if(getenv("MEL_BLOCK033")){
    static int initial=0;
    if(t==98){initial=Run27::ammo();bank.pos[0]+=step;}
    if(t==125){if(bank.hits||Run27::ammo()>=initial)exit(91);puts("BLOCK033_OK");exit(0);}
}
if(t==160 && bank.hits!=2)exit(86);
if(t==202 && (bank.live()||bank.burn<45||bank.dark<45))exit(92);
if(t==240){
    if(!bank.spread||bank.smoke<170||Grid32::clear34(front,orig32-5*step))exit(97);
    printf("FIRE34 smoke=%d blocked\n",bank.smoke);
}
Keyboard[SDL_SCANCODE_F]=t==250;
if(t==254 && (!bank.spent||bank.spread||!bank.foam))exit(98);
if(t==261||t==266){move32(pl.mo,front);cmd.buttonstate[bt_use]=true;}
Keyboard[SDL_SCANCODE_V]=t==270;
if(t==320){
    if(!bank.fan||bank.smoke||!Grid32::clear34(front,orig32-5*step))exit(99);
    puts("FIRE034_OK");exit(0);
}
}
