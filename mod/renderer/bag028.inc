// Included inside Run27, sharing the VGA drawing and keyboard functions.
using Bag28::bag;
static const char *item28(int id){
    static const char *names[]={"Benda","Cartucce","Piastra","Canna","Ottica","Grilletto","Bandage","Rounds","Plate","Barrel","Scope","Trigger"};
    return names[id/4+(it()?0:6)];
}
static const char *grade28(int id){
    static const char *names[]={"Comune","Raro","Epico","Leggendario","Common","Rare","Epic","Legendary"};
    return names[id%4+(it()?0:4)];
}
static EColorRange tint28(int id){
    static const EColorRange c[]={CR_WHITE,CR_LIGHTBLUE,CR_PURPLE,CR_GOLD};
    return c[id%4];
}
static const char *talent28(int i){
    static const char *names[]={"Nessuno","Chirurgo","Furiere","Tecnico","None","Surgeon","Quartermaster","Engineer"};
    return names[i+(it()?0:4)];
}
static const char *gun28(int i){
    static const char *names[]={"","Pistola","Mitra","Minigun","","Pistol","SMG","Minigun"};
    return names[i+(it()?0:4)];
}
static bool owns28(int k){
    const char *names[]={"","Pistol","MachineGun","GatlingGun"};
    return k>=1 && k<=3 && players[0].mo->FindInventory(ClassDef::FindClass(names[k]));
}
static int amount28(int id){
    int p=bag().power(id);
    switch(id/4){
        case 0:return 10*p+(bag().talent==1?10:0);
        case 1:return 6*p+(bag().talent==2?6:0);
        case 2:return 10*p;
        case 3:return 2*p;
        case 4:return 10*p;
        default:return 8-p;
    }
}
static bool use28(int id,int gun){
    auto &b=bag();auto &r=run();
    if(id<0 || id>=24 || !b.stock[id])return false;
    int amount=amount28(id);
    switch(id/4){
        case 0:if(players[0].health>=100)return false;heal(amount);break;
        case 1:if(ammo()>=99 || !players[0].mo->GiveInventory(ClassDef::FindClass("Clip"),amount))return false;break;
        case 2:if(r.armor>=100)return false;r.armor=std::min(100,r.armor+amount);break;
        default:return owns28(gun)&&b.fit(gun,id);
    }
    --b.stock[id];trace("use28");return true;
}
static void icon28(int id,int cx,int y){
    const char *assets[]={"R1350000","R1360000","MOD0283","MOD0280","MOD0281","MOD0282"};
    int sizes[]={32,52,20,20,20,20};
    auto *tex=TexMan.FindTexture(assets[id/4],FTexture::TEX_Any);
    if(!tex)return;
    double w=sizes[id/4],h=id>=8?14:w,x=cx-w*.5,t=y+11-h;
    screen->VirtualToRealCoords(x,t,w,h,320,200,true,true);
    screen->DrawTexture(tex,x,t,DTA_DestWidthF,w,DTA_DestHeightF,h,DTA_TopOffset,0,DTA_LeftOffset,0,TAG_DONE);
}
static void end28(){
    DrawPlayScreen();IN_ClearKeysDown();IN_CenterMouse();ResetTimeCount();
}
static int key28(){
    IN_ProcessEvents();
    int codes[]={SDL_SCANCODE_1,SDL_SCANCODE_2,SDL_SCANCODE_3,SDL_SCANCODE_RETURN,SDL_SCANCODE_ESCAPE,SDL_SCANCODE_I,SDL_SCANCODE_T,SDL_SCANCODE_D,SDL_SCANCODE_DOWN,SDL_SCANCODE_UP,SDL_SCANCODE_W,SDL_SCANCODE_S};
    for(int k:codes)if(Keyboard[k]){IN_ClearKeysDown();return k;}
    SDL_Delay(16);return 0;
}
static void frame28(const char *title){
    box(10,9,300,182,26);box(12,11,296,178,233);box(12,11,296,24,160);
    say(22,17,title,CR_GOLD,true);
}
static void event28(){
    auto &b=bag();int e=b.pending;if(!e)return;
    const char *titles[]={"","Cassaforte rovente","Borsa del mercante","Banco da campo","","Hot safe","Quartermaster","Field bench"};
    const char *details[]={"","Forza la serratura e perdi 10 HP","Scambia 8 colpi della riserva","Ricicla 10 punti di armatura","","Force the lock and lose 10 HP","Trade 8 spare rounds","Recycle 10 armor points"};
    int mod=12+4*(b.roll(55+b.stage)%3)+(e==1?3:2);
    bool ok=e==1?players[0].health>10:e==2?(Battle::state().enabled?Battle::state().spare()>=8:ammo()>=8):run().armor>=10;
    IN_ClearKeysDown();
    for(;;){
        frame28(titles[e+(it()?0:4)]);
        say(23,49,details[e+(it()?0:4)]);
        box(21,70,278,33,238);icon28(mod,39,82);
        char s[120];snprintf(s,sizeof s,"%s   /   %s",item28(mod),grade28(mod));
        say(62,82,s,tint28(mod));
        snprintf(s,sizeof s,it()?"Vita %d   Scorta %d   Arm. %d":"HP %d   Spare %d   Armor %d",players[0].health,Battle::state().enabled?Battle::state().spare():ammo(),run().armor);
        say(23,115,s,CR_LIGHTBLUE);
        say(23,143,ok?(it()?"1   Accetta":"1   Accept"):(it()?"Risorse insufficienti":"Not enough resources"),ok?CR_GOLD:CR_GRAY);
        say(23,162,it()?"2   Rinuncia e prendi una benda":"2   Leave with a bandage");
        VH_UpdateScreen();
        int k=key28();
#ifdef RUN27_TEST
        if(getenv("AUTO27"))k=ok?SDL_SCANCODE_1:SDL_SCANCODE_2;
#endif
        if(k==SDL_SCANCODE_1 && ok){
            if(e==1)players[0].mo->health=players[0].health-=10;
            if(e==2){
                auto *clip=players[0].mo->FindInventory(ClassDef::FindClass("Clip"));
                if(!clip||clip->amount<8){ok=false;continue;}
                clip->amount-=8;Battle::state().reconcile(clip->amount);
            }
            if(e==3)run().armor-=10;
            b.add(mod/4,mod%4);trace("deal");break;
        }
        if(k==SDL_SCANCODE_2 || k==SDL_SCANCODE_ESCAPE){b.add(0,0);trace("decline");break;}
    }
    b.pending=0;end28();
}
static void inventory28(){
    auto &b=bag();int row=0,gun=1;bool talents=false;
    for(int i=1;i<=3;i++)if(owns28(i)&&players[0].ReadyWeapon==players[0].mo->FindInventory(ClassDef::FindClass(i==1?"Pistol":i==2?"MachineGun":"GatlingGun")))gun=i;
    const char *message=nullptr;
    IN_ClearKeysDown();b.notice=0;
    for(;;){
        int list[24],n=0;
        for(int j=0;j<24;++j)if(b.stock[j])list[n++]=j;
        row=std::max(0,std::min(row,n-1));int id=n?list[row]:-1;
        char line[128];
        if(talents){
            frame28(it()?"Specializzazione":"Specialization");
            say(22,44,it()?"Una scelta per tutta la spedizione":"One choice for this expedition",CR_LIGHTBLUE);
            const char *perks[]={"Bende +10 HP, kit +15 HP","Cartucce +6, banco +8 colpi","Modifiche piu forti di un grado","Bandages +10 HP, kits +15 HP","Rounds +6, bench +8 rounds","Mods gain one power grade"};
            for(int i=1;i<=3;i++){
                int y=64+32*(i-1);box(20,y-4,279,28,238);
                snprintf(line,sizeof line,"%d   %s",i,talent28(i));say(25,y,line,b.talent==i?CR_GOLD:CR_WHITE);
                say(44,y+12,perks[i-1+(it()?0:3)],CR_LIGHTBLUE);
            }
            say(22,162,b.talent?(it()?"Talento attivo":"Active talent"):run().xp<100?(it()?"Si sblocca a 100 XP":"Unlocks at 100 XP"):(it()?"1-3 scegli il talento":"1-3 choose talent"),CR_GOLD);
            say(22,175,it()?"T   Torna allo zaino":"T   Back to bag");
        }else{
            frame28(it()?"Inventario":"Inventory");
            snprintf(line,sizeof line,"%d/%d",n?row+1:0,n);say(244,20,line);
            int top=std::max(0,row-5);
            for(int j=top;j<std::min(n,top+6);j++){
                int y=47+18*(j-top),v=list[j];
                box(18,y-5,136,17,j==row?26:160);
                icon28(v,31,y);say(46,y,item28(v),tint28(v));
                snprintf(line,sizeof line,"x%d",b.stock[v]);say(130,y,line);
            }
            if(!n)say(26,52,it()?"Zaino vuoto":"Empty bag");
            if(n){
                say(163,44,grade28(id),tint28(id));
                const char *values[]={"+%d HP","+%d colpi","+%d arm.","Danno +%d","Dist. -%d%%","x2 ogni %d colpi","+%d HP","+%d rounds","+%d armor","Damage +%d","Dist. -%d%%","x2 every %d hits"};
                snprintf(line,sizeof line,values[id/4+(it()?0:6)],amount28(id));say(163,57,line);
            }
            snprintf(line,sizeof line,"%d   %s",gun,gun28(gun));say(163,76,line,CR_GOLD);
            int mod=b.socket[gun]-1;
            say(163,89,mod<0?(it()?"Nessuna mod":"No mod"):item28(mod),mod<0?CR_GRAY:tint28(mod));
            if(mod>=0)say(163,101,grade28(mod),tint28(mod));
            snprintf(line,sizeof line,"T   %s",talent28(b.talent));say(163,119,line,run().xp>=100&&!b.talent?CR_GOLD:CR_LIGHTBLUE);
            if(message)say(163,133,message,CR_GOLD);
            else {snprintf(line,sizeof line,"HP %d   A %d",players[0].health,run().armor);say(163,133,line);}
            say(19,156,it()?"W/S scorri   INVIO usa o monta   I esci":"W/S select   ENTER use or fit   I exit");
            say(19,172,it()?"1-3 arma    D smonta    T talenti":"1-3 weapon    D remove    T talents",CR_LIGHTBLUE);
        }
        VH_UpdateScreen();
        int k=key28();if(!k)continue;
        message=nullptr;
        if(k==SDL_SCANCODE_ESCAPE || k==SDL_SCANCODE_I)break;
        if(k==SDL_SCANCODE_T){talents=!talents;continue;}
        if(k>=SDL_SCANCODE_1&&k<=SDL_SCANCODE_3){
            int num=k-SDL_SCANCODE_1+1;
            if(talents){
                if(!b.talent && run().xp>=100){b.talent=num;talents=false;trace("specialist");}
            }else if(owns28(num))gun=num;
            else message=it()?"Non posseduta":"Not owned";
        }
        if(talents)continue;
        if(k==SDL_SCANCODE_UP||k==SDL_SCANCODE_W)row=(row+std::max(1,n)-1)%std::max(1,n);
        if(k==SDL_SCANCODE_DOWN||k==SDL_SCANCODE_S)row=(row+1)%std::max(1,n);
        if(k==SDL_SCANCODE_D)b.fit(gun,-1);
        if(k==SDL_SCANCODE_RETURN && n)message=use28(id,gun)?(it()?"Fatto":"Done"):(it()?"Al massimo":"At capacity");
    }
    end28();
}
static void notice28(){
    auto &b=bag();
    if(b.notice>0 && run().gear && !Keyboard[SDL_SCANCODE_I]){
        char text[96];snprintf(text,sizeof text,"I   + %s   %s",item28(b.last),grade28(b.last));
        say(14,22,text,tint28(b.last));
    }else if(!b.talent && run().xp>=100){
        say(14,22,it()?"I   T   Talento disponibile":"I   T   Talent available",CR_GOLD);
    }
}
