// Injected in Cmd_Use after the engine has resolved the facing tile.
if(!strcmp(map->GetHeader().name.GetChars(),"VGA024AA")){
    AActor *boiler=nullptr,*target=nullptr;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(!strcmp(a->GetClass()->GetName().GetChars(),"Kiln24"))boiler=a;
        if(a->tilex==checkx && a->tiley==checky)target=a;
    }
    if(target){
        const char *name=target->GetClass()->GetName().GetChars();
        const char *sound="misc/do_nothing";
        const bool pump=!strcmp(name,"Pump24"),supply=!strcmp(name,"Supply24");
        if(target==boiler || pump || supply){
            if(!target->temp1){
                if(target==boiler){target->temp1=1;sound="switches/elevbutn";}
                else if(pump && boiler && boiler->temp1 && GiveInventory(ClassDef::FindClass("SilverKey"),1)){
                    target->temp1=1;sound="switches/normbutn";
                }else if(supply && GiveInventory(ClassDef::FindClass("Clip"),16)){
                    target->temp1=1;sound="misc/ammo_pickup";
                }
            }
            PlaySoundLocActor(sound,this);
            if(getenv("MEL_TRACE024"))printf("USE024 %s %d %s\n",name,target->temp1,sound);
            return;
        }
    }
}
