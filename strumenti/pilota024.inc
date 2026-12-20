{
 static int step=0,start=0;
 int tic=gamestate.TimeCount;
 auto &cmd=control[0];
 cmd.controlx=cmd.controly=cmd.controlstrafe=0;
 cmd.buttonstate[bt_use]=false;
 auto actor=players[0].mo;
 double x=actor->x/65536.,y=actor->y/65536.;
 auto door=map->GetSpot(34,26,0);
 bool open=door->slideAmount[0] || door->slideAmount[1];
 bool key=actor->FindInventory(ClassDef::FindClass("SilverKey"))!=nullptr;
 auto clip=actor->FindInventory(ClassDef::FindClass("Clip"));
 int ammo=clip?clip->amount:0;
 static const int route[][3]={
 {22,35,0},{22,31,1},{22,35,0},{32,35,0},{32,31,2},{32,35,0},
 {22,35,0},{22,31,3},{22,35,0},{42,35,0},{42,31,4},{42,31,5},
 {42,35,0},{34,35,0},{34,27,6},{34,23,7},{37,23,8}};
 if(tic%100==0)printf("ROUTE024 %d %d %.2f %.2f %d %d %d\n",tic,step,x,y,key,open,ammo);
 if(tic>1800)exit(8);
 int act=route[step][2];
 double dx=route[step][0]+.5-x,dy=route[step][1]+.5-y;
 if(fabs(y-33.5)<.09){
    const char *pose=step==1?"dry":step==4?"cold":step==5?"hot":step==8?"water":step==10?"ammo":step==12?"bare":nullptr;
    if(pose)setenv("POSE024",pose,1);
 }
 if(step==16 && fabs(dx)<.10){
    static int rotate=0;
    if(rotate++<20)cmd.controlx=90;
    else cmd.buttonstate[bt_use]=rotate==21;
 }
 else if(fabs(dx)>.10)cmd.controlstrafe=dx<0?-55:55;
 else if(fabs(dy)>.10)cmd.controly=dy<0?-55:55;
 else if(!act)++step;
 else if(!start){start=tic;cmd.buttonstate[bt_use]=act!=7;}
 else if(tic-start>65){
    printf("ACT024 %d key=%d door=%d ammo=%d score=%d\n",act,key,open,ammo,players[0].score);
    if((act<3 && key)||(act>=3 && !key)||(act==6&&!open)||(act>=4&&ammo!=24))exit(4);
    if(act==7 && players[0].score!=1000)exit(5);
    ++step;start=0;
 }
}
