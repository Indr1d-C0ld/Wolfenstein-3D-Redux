if(getenv("MEL_QASAVE27") && gamestate.TimeCount==170){
    auto &r=Run27::run();
    auto &p=players[0];
    r.xp+=100;
    p.health=p.mo->health=40;
    Run27::train(1);
    if(p.health!=60 || r.points()!=0)exit(71);
    Keyboard[SDL_SCANCODE_H]=true;Run27::tick();Run27::tick();Keyboard[SDL_SCANCODE_H]=false;
    if(p.health!=100 || r.kits!=1)exit(72);
    r.armor=12;
    if(Run27::damage(9)!=4 || r.armor!=7)exit(73);
    char before[192],after[192];r.save(before,sizeof before);
    if(!GameSave::Save("run027.ecs","QA027"))exit(74);
    r.load(nullptr);loadedgame=true;
    if(!GameSave::Load("run027.ecs"))exit(75);
    r.save(after,sizeof after);
    if(strcmp(before,after))exit(76);
    printf("SAVE027_OK %s\n",after);exit(0);
}
