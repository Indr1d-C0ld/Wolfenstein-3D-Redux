if(getenv("MEL_SAVE026") && gamestate.TimeCount==145){
    char before[128],after[128];
    Watch26::state().save(before,sizeof before);
    if(!Watch26::state().until)exit(50);
    auto pending=[](){
        int n=0;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();)
            if(it->temp1<0 && (it->flags&FL_PATHING))n++;
        return n;
    };
    int count=pending();
    if(!count || !GameSave::Save("officina-qa026.ecs","QA026"))exit(51);
    Watch26::state().load(nullptr);
    loadedgame=true;
    if(!GameSave::Load("officina-qa026.ecs"))exit(52);
    Watch26::state().save(after,sizeof after);
    if(strcmp(before,after)||pending()!=count)exit(53);
    printf("SAVE026_OK patrols=%d state=%s\n",count,after);exit(0);
}
