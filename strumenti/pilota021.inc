{
    int t=gamestate.TimeCount;
    int w=atoi(getenv("ARM_TEST"));
    auto *mo=players[0].mo;
    auto &cmd=control[0];
    if(t==2){
        mo->GiveInventory(ClassDef::FindClass("Clip"),85,false);
        if(w>=2)mo->GiveInventory(ClassDef::FindClass(w==2?"MachineGun":"GatlingGun"),1,false);
    }
    cmd.buttonstate[bt_slot1+w]=t==12;
    cmd.buttonstate[bt_attack]=(t>=24 && t<130 && (w!=1||t%30<10)) || (t>=172 && t<190) || (t>=280 && t<380);
    Keyboard[sc_R]=t>=153 && t<161;
    cmd.controlstrafe=(t>=276 && t<365)?-2:0;
    if(t==148 || t==198 || t==273 || t==390){
        auto *clip=mo->FindInventory(ClassDef::FindClass("Clip"));
        printf("CHECK021 %d %d\n",t,clip?clip->amount:0);
    }
}
