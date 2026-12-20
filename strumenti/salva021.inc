static bool testedSave=false;
if(!testedSave && getenv("MEL_QASAVE") && gamestate.TimeCount==186){
    auto &s=Battle::state();
    char a[128],b[128];
    s.save(a,sizeof a);
    if(!s.reload || !GameSave::Save("officina-qa021.ecs","QA021"))exit(51);
    s.load(nullptr);
    testedSave=true;loadedgame=true;
    if(!GameSave::Load("officina-qa021.ecs"))exit(52);
    s.save(b,sizeof b);
    if(strcmp(a,b))exit(53);
    playstate=ex_abort;
    printf("SAVE021 ok %s\n",b);
}
