// Inside Run27. Read the matching floor's optional mission descriptor.
using Raid29::mission;
static void init29(int n){
    auto &m=mission();
    int carry=n>1 && m.floor+1==n?m.relics:0;
    m=Raid29::Mission();
    if(!n)return;
    int id=Wads.CheckNumForName(n==1?"RAID0291":n==2?"RAID0292":"RAID0293");
    if(id<0 || Wads.LumpLength(id)!=11)return;
    FMemLump data=Wads.ReadLump(id);
    auto p=static_cast<const unsigned char*>(data.GetMem());
    if(memcmp(p,gamestate.mapname,8))return;
    m.x=p[8];m.y=p[9];m.combat=p[10];m.floor=n;m.relics=carry;
    if(getenv("MEL_TRACE029"))printf("RAID29 start floor=%d carry=%d at=%d,%d combat=%d\n",n,carry,m.x,m.y,m.combat);
}
static const char *relic29(int n){
    const char *names[]={"Siero","Munizioni AP","Corazza","Serum","AP rounds","Bulwark"};
    return names[n-1+(it()?0:3)];
}
static const char *room29(int n){
    const char *names[]={"Infermeria segreta","Sala radio","Comando","Hidden infirmary","Radio room","Command post"};
    return names[n-1+(it()?0:3)];
}
static void tick29(){
    auto &m=mission();auto &p=players[0];
    if(!m.floor || !p.mo || p.health<=0)return;
    if(m.notice)--m.notice;
    if((m.relics&1) && gamestate.killcount>run().kills)heal(4*(gamestate.killcount-run().kills));
    if(m.won())return;
    m.hp=0;
    if(m.combat){
        const char *name=m.floor==1?"Scout29":m.floor==2?"Major29":"Chief29";
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *a=it;
            if(stricmp(a->GetClass()->GetName().GetChars(),name))continue;
            if(!m.seen && getenv("MEL_TRACE029"))printf("RAID29 guard=%s hp=%d\n",name,a->health);
            m.seen=1;m.hp=std::max(0,int(a->health));
            if(m.floor==3 && m.hp>0 && m.hp<=97){
                a->runspeed=a->GetDefault()->runspeed*3/2;
                if(a->target)a->speed=a->runspeed;
                if(!m.phase){
                    m.phase=1;PlaySoundLocActor("officina/alarm",a);
                    if(getenv("MEL_TRACE029"))puts("RAID29 phase2");
                }
            }
            break;
        }
    }
    if(!m.reached && abs(int(p.mo->tilex)-m.x)<=1 && abs(int(p.mo->tiley)-m.y)<=1){
        bool present=false;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            if(!stricmp(it->GetClass()->GetName().GetChars(),"MelCache")){present=true;break;}
        }
        if(!present || (p.mo->tilex==m.x && p.mo->tiley==m.y)){
            m.reached=1;
            if(getenv("MEL_TRACE029"))printf("RAID29 treasure floor=%d ammo=%d score=%d\n",m.floor,ammo(),p.score);
        }
    }
    if(!m.reached || (m.combat && (!m.seen || m.hp)))return;
    if(m.floor==2 && ++m.timer<210)return;
    m.relics|=1<<(m.floor-1);m.notice=280;
    run().xp+=50;
    if(m.floor==3)run().armor=std::min(100,run().armor+35);
    PlaySoundLocActor("treasure/bible/pickup",p.mo);
    if(getenv("MEL_TRACE029"))printf("RAID29 won floor=%d relics=%d\n",m.floor,m.relics);
}
static void hud29(){
    auto &m=mission();if(!m.floor)return;
    char line[96];
    if(m.notice)snprintf(line,sizeof line,"+ %s   +50 XP",relic29(m.floor));
    else if(m.won())return;
    else if(m.timer)snprintf(line,sizeof line,it()?"Radio   %d s":"Radio   %d s",(279-m.timer)/70);
    else if(!gamestate.secretcount && !m.reached)return;
    else if(m.hp)snprintf(line,sizeof line,"%s   %d HP",m.floor==3?(m.phase?(it()?"Comandante furioso":"Enraged chief"):(it()?"Comandante":"Chief")):"Elite",m.hp);
    else snprintf(line,sizeof line,"%s",it()?"Raggiungi il tesoro":"Reach the treasure");
    say(14,35,line,CR_GOLD);
}
static void journal29(){
    auto &m=mission();if(!m.floor)return;
    IN_ClearKeysDown();
    for(;;){
        frame28(room29(m.floor));
        char line[96];
        snprintf(line,sizeof line,"%s   %d / 3",it()?"Facoltativa":"Optional",m.floor);
        say(23,41,line,CR_LIGHTBLUE);
        say(23,56,m.reached?(it()?"Tesoro raggiunto":"Treasure reached"):(it()?"Prendi il tesoro nella sala segreta":"Find the secret room treasure"),m.reached?CR_GOLD:CR_WHITE);
        if(m.combat){
            snprintf(line,sizeof line,"%s   %d HP",m.floor==3?(it()?"Comandante":"Chief"):(it()?"Ufficiale elite":"Elite officer"),m.hp);
            say(23,70,line,m.hp?CR_WHITE:CR_GOLD);
        }
        if(m.floor==2)say(23,84,it()?"Sopravvivi 3 s dopo la conquista":"Survive 3 s after capture");
        say(23,99,m.won()?(it()?"Completata   +50 XP":"Complete   +50 XP"):(it()?"Premi della spedizione":"Expedition rewards"),CR_GOLD);
        const char *effects[]={"4 HP per nemico","+1 danno","35 arm. e -1 danno","4 HP per kill","+1 damage","35 armor, -1 taken"};
        for(int i=0;i<3;i++){
            int c=m.relics&(1<<i)?CR_GOLD:i+1==m.floor?CR_WHITE:CR_GRAY;
            say(23,115+i*15,relic29(i+1),(EColorRange)c);
            say(137,115+i*15,effects[i+(it()?0:3)],(EColorRange)c);
        }
        say(23,168,it()?"J   Chiudi     Oro   Attivo":"J   Close     Gold   Active",CR_LIGHTBLUE);
        VH_UpdateScreen();IN_ProcessEvents();
        if(Keyboard[SDL_SCANCODE_J]||Keyboard[SDL_SCANCODE_ESCAPE])break;
        SDL_Delay(16);
    }
    end28();
}
