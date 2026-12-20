if(getenv("MEL_QASAVE28") && gamestate.TimeCount==170){
    auto &b=Bag28::bag();
    Run27::run().xp+=100;
    b.talent=3;
    if(!Run27::use28(12,1)||b.damage(1,10)!=14)exit(71);
    b.reward(1);b.reward(3);
    std::string before=b.save();
    if(!GameSave::Save("run028.ecs","QA028"))exit(74);
    b.load(nullptr);loadedgame=true;
    if(!GameSave::Load("run028.ecs"))exit(75);
    if(before!=b.save())exit(76);
    puts("SAVE028_OK");exit(0);
}
