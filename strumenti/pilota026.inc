if(getenv("MEL_QA026")){
    // Exercise input-driven shots and the adaptive thresholds on an isolated test build.
    int now=gamestate.TimeCount;
    auto &p=players[0];auto &cmd=control[0];
    cmd.buttonstate[bt_attack]=(now==100);
    if(now==240){p.health=p.mo->health=30;}
    if(now==360){p.health=p.mo->health=95;p.mo->GiveInventory(ClassDef::FindClass("Clip"),32);gamestate.killcount=2;}
    if(now==950){puts("PROBE_OK");exit(0);}
 }else
// QA only. Read a planned path and visible enemy coordinates. Only set player inputs.
{
 static FILE *route=fopen(getenv("MEL_ROUTE"),"r");
 static int tx=-1,ty=-1,use=0,steps=0,waiting=0,previous=-1,lastShot=-100;
 static bool pressed=false;
 if(!route)exit(3);
 TicCmd_t &cmd=control[0];
 cmd.controlx=cmd.controly=cmd.controlstrafe=0;
 cmd.buttonstate[bt_use]=cmd.buttonstate[bt_attack]=false;
 AActor *actor=players[0].mo;
 double px=actor->x/65536.,py=actor->y/65536.;
 int tic=gamestate.TimeCount;
 if(actor->health<=0){printf("DEFEAT step=%d kills=%d\n",steps,gamestate.killcount);exit(8);}
 if(tic>8900)exit(9);
 if(use>=800 && pressed){pressed=false;tx=-1;}
 if(tx<0 || (fabs(tx+.5-px)<.12 && fabs(ty+.5-py)<.12)){
    if(fscanf(route,"%d%d%d",&tx,&ty,&use)!=3)exit(4);
    ++steps;waiting=0;pressed=false;
 }
 AInventory *clip=actor->FindInventory(ClassDef::FindClass("Clip"));
 int ammo=clip?clip->amount:0;
 if(ammo!=previous || tic%200==0){
   printf("STAT %d step=%d cell=%d,%d hp=%d ammo=%d kills=%d\n",tic,steps,int(actor->tilex),int(actor->tiley),actor->health,ammo,gamestate.killcount);
   if(previous>ammo)lastShot=tic;
   previous=ammo;
 }
 if(++waiting>1200){printf("BLOCK %d %.2f %.2f -> %d %d\n",steps,px,py,tx,ty);exit(5);}
 double dx=tx+.5-px,dy=ty+.5-py;
 double angle=actor->angle*(360./4294967296.);
 double best=1e6;
 bool enemy=false;
 for(AActor::Iterator it=AActor::GetIterator();it.Next();){
    if(it==actor || !(it->flags&FL_SHOOTABLE) || it->health<=0 || !CheckLine(it,actor))continue;
    double x=it->x/65536.-px,y=it->y/65536.-py;
    double dist=x*x+y*y;
    if(dist>49 || dist>=best || (ammo==0&&dist>2.25))continue;
    best=dist;dx=x;dy=y;enemy=true;
 }
 double turn=angle+atan2(dy,dx)*(180./3.141592653589793);
 while(turn>180)turn-=360;
 while(turn< -180)turn+=360;
 cmd.controlx=clamp<int>(int(turn*20),-90,90);
 if(getenv("MEL_MOBILE026")){
    if(!enemy && Battle::state().gun && Battle::state().loaded()<=3 && Battle::state().spare()>0 && !Battle::state().reload)
        cmd.buttonstate[bt_reload]=true;
    if(enemy && best>6 && fabs(turn)<10)cmd.controly=-42;
 }
 if(enemy){
    if(fabs(turn)<5 && tic-lastShot>=3)cmd.buttonstate[bt_attack]=(tic%6)<4;
 }else if(fabs(turn)<5){
    if(use && !pressed && (use==54 || (actor->tilex!=tx || actor->tiley!=ty))){
       MapSpot door=map->GetSpot(tx,ty,0);
       if(use>=800 || use==54 || (!door->slideAmount[0] && !door->slideAmount[1])){
           cmd.buttonstate[bt_use]=true;pressed=true;
           printf("USE step=%d tile=%d\n",steps,use);
       }
    }
    if(use<800 && use!=54)cmd.controly=-70;
 }
}
