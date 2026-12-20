{
    const int tic=gamestate.TimeCount;
    int w=atoi(getenv("ARM_TEST"));
    auto *mo=players[0].mo;
    if(tic==2){
        mo->GiveInventory(ClassDef::FindClass("Clip"),60,false);
        if(w>=2)mo->GiveInventory(ClassDef::FindClass(w==2?"MachineGun":"GatlingGun"),1,false);
    }
    auto &cmd=control[0];
    cmd.buttonstate[bt_slot1+w]=tic==15;
    cmd.buttonstate[bt_attack]=tic==40 || (tic>=155 && tic<176) || tic==225;
    Keyboard[sc_R]=(tic>=72 && tic<82) || (tic>=210 && tic<218);
    cmd.controlstrafe=(tic>=182 && tic<=193)?-12:0;
    if(tic==70 || tic==148 || tic==203 || tic==245){
        auto *clip=mo->FindInventory(ClassDef::FindClass("Clip"));
        printf("CLIP020 %d %d\n",tic,clip?clip->amount:0);
    }
}
