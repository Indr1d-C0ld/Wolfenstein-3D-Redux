static void handsTick39(){
    auto &g=Grid32::net();auto &pl=players[0];
    if(!pl.mo||pl.health<=0||!g.count36)return;
    if(g.wait39&&!--g.wait39){
        int pos=g.landing39;g.landing39=0;
        g.heard36(pos,18);g.ttl37=30;g.radius37=18;
        PlaySoundLocGlobal("hush/coin",(pos%64<<16)+32768,(pos/64<<16)+32768);
        if(getenv("MEL_TRACE039"))printf("LAND39 %d\n",pos);
    }
    if(g.pose39&&++g.age39>=2*g.frames39(g.pose39))g.pose39=g.age39=0;
    if(g.dragging38&&g.move37)g.walk39=(g.walk39+1)%32;
    if(pl.ReadyWeapon){
        bool knife=pl.ReadyWeapon->IsKindOf(ClassDef::FindClass("Knife"));
        if(knife&&g.knife39==0)g.play39(g.Draw39);
        if(!knife&&g.pose39==g.Draw39)g.pose39=g.age39=0;
        g.knife39=int(knife);
    }
    if(control[0].buttonstate[bt_attack]||Battle::state().reload)g.pose39=g.age39=0;
}
