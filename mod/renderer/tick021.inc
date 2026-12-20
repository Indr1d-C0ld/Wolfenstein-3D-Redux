{
    auto &s=Battle::state();
    s.enabled=getenv("MEL_ADV021") && Net::InitVars.mode==Net::MODE_SinglePlayer;
    auto &p=players[0];
    if(s.enabled && p.mo && p.state==player_t::PST_LIVE){
        auto &cmd=control[0];
        auto *clip=p.mo->FindInventory(ClassDef::FindClass("Clip"));
        int w=0;
        if(p.ReadyWeapon){
            static const ClassDef *guns[]={nullptr,ClassDef::FindClass("Pistol"),ClassDef::FindClass("MachineGun"),ClassDef::FindClass("GatlingGun")};
            for(int i=1;i<=3;i++)if(guns[i] && p.ReadyWeapon->IsKindOf(guns[i]))w=i;
            if(s.trace() && gamestate.TimeCount==25)printf("WEAPON021 %s %d\n",p.ReadyWeapon->GetClass()->GetName().GetChars(),w);
        }
        bool switching=p.PendingWeapon!=WP_NOCHANGE;
        if(s.tick(w,clip?clip->amount:0,Keyboard[sc_R]||cmd.buttonstate[bt_reload],
                  p.flags & player_t::PF_WEAPONREADY,cmd.controly||cmd.controlstrafe,switching))
            cmd.buttonstate[bt_attack]=false;
    }
}
