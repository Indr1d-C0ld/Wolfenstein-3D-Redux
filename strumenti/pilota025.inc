// Test build only. Feed normal movement and use commands; no teleportation.
{
 static FILE *route=fopen(getenv("MEL_ROUTE"),"r");
 static int tx=-1,ty=-1,use=0,steps=0,waiting=0;
 static bool pressed=false;
 if(!route) exit(3);
 TicCmd_t &cmd=control[0];
 cmd.controlx=cmd.controly=cmd.controlstrafe=0;
 cmd.buttonstate[bt_use]=false;
 AActor *actor=players[0].mo;
 double px=actor->x/65536.,py=actor->y/65536.;
 if(use>=800 && pressed){pressed=false;tx=-1;cmd.buttonstate[bt_use]=false;cmd.controly=0;}
 if(tx<0 || (fabs(tx+.5-px)<.12 && fabs(ty+.5-py)<.12)) {
    if(fscanf(route,"%d%d%d",&tx,&ty,&use)!=3)exit(4);
    ++steps;waiting=0;pressed=false;
 }
 if(++waiting>220){
    printf("BLOCCO passo %d da %.3f %.3f verso %d %d azione %d\n",steps,px,py,tx,ty,use);
    exit(5);
 }
 double dx=tx+.5-px,dy=ty+.5-py;
 double angle=actor->angle*(360./4294967296.);
 double turn=angle+atan2(dy,dx)*(180./3.141592653589793);
 while(turn>180)turn-=360;
 while(turn< -180)turn+=360;
 cmd.controlx=clamp<int>(int(turn*20),-90,90);
 if(fabs(turn)<5) {
    if(use && !pressed && (use==54 || (actor->tilex!=tx || actor->tiley!=ty))) {
       MapSpot door=map->GetSpot(tx,ty,0);
       if(use>=800 || use==54 || (!door->slideAmount[0] && !door->slideAmount[1])) {
       cmd.buttonstate[bt_use]=true;pressed=true;
       printf("Uso passo %d in %d,%d tipo %d\n",steps,tx,ty,use);
       }
    }
    if(use<800 && use!=54)cmd.controly=-70;
 }
}
