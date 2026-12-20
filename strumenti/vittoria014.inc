// QA only. Force deaths, leaving native state transitions and death camera intact.
{
 static bool phase1=false,phase2=false;
 AActor::Iterator it=AActor::GetIterator();
 while(it.Next()){
   AActor *unit=it;
   const char *name=unit->GetClass()->GetName().GetChars();
   bool mech=!strcmp(name,"RestoredMechaHitler");
   bool boss=!strcmp(name,"RestoredSchabbs")||!strcmp(name,"RestoredGift")||!strcmp(name,"RestoredFatFace")||!strcmp(name,"RestoredHitler");
   if((mech&&!phase1)||(boss&&!phase2)){
     printf("QA_DEATH %s\n",name);fflush(stdout);
     if(mech)phase1=true;else phase2=true;
     unit->target=players[0].mo;unit->health=0;unit->Die();
     break;
   }
 }
}
