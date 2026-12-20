static bool tested=false;
if(!tested && getenv("MEL_QASAVE22")){
    int before=-1;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();)
        if(it->temp1==1 && it->movecount==5*128+40)before=it->movecount;
    if(before>0){
        tested=true;
        if(!GameSave::Save("officina-qa022.ecs","QA022"))exit(51);
        loadedgame=true;
        if(!GameSave::Load("officina-qa022.ecs"))exit(52);
        bool match=false;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();)
            if(it->temp1==1 && it->movecount==before)match=true;
        if(!match)exit(53);
        playstate=ex_abort;
        puts("SAVE022 ok");
    }
}
