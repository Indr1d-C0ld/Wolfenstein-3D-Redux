// QA only, drive normal input through the locked door test.
{
 static int step=0,start=0;
 int tic=gamestate.TimeCount;
 auto &cmd=control[0];
 cmd.controlx=cmd.controly=cmd.controlstrafe=0;
 cmd.buttonstate[bt_use]=false;
 auto actor=players[0].mo;
 double x=actor->x/65536.,y=actor->y/65536.;
 auto door=map->GetSpot(32,29,0);
 bool open=door->slideAmount[0] || door->slideAmount[1];
 bool key=actor->FindInventory(ClassDef::FindClass("GoldKey"))!=nullptr;
 if(tic%100==0 || tic==start+1)printf("REF %d step=%d %.2f %.2f key=%d open=%d score=%d\n",tic,step,x,y,key,open,players[0].score);
 if(tic>1200)exit(8);
 auto advance=[&](){++step;start=tic;};
 switch(step){
 case 0:case 5:if(y>30.58)cmd.controly=-55;else {cmd.buttonstate[bt_use]=true;advance();}break;
 case 1:if(open || key)exit(3);if(tic-start>50)advance();break;
 case 2:if(y<33.42)cmd.controly=55;else advance();break;
 case 3:if(x>31.58)cmd.controlstrafe=-55;else if(key)advance();break;
 case 4:if(x<32.42)cmd.controlstrafe=55;else advance();break;
 case 6:if(tic-start>60 && open)advance();break;
 case 7:if(y>25.58)cmd.controly=-55;else if(players[0].score>0){printf("REF_OK score=%d\n",players[0].score);exit(0);}break;
 }
}
