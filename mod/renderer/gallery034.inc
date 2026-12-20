struct Badge34 {const char *name,*goal,*english,*hint;};
static const Badge34 badges34[]={
#include "badges034.inc"
};
static_assert(sizeof badges34/sizeof *badges34==60,"album");
static void icon34(int id,double x,double y,double w){
    char label[10];snprintf(label,sizeof label,"MED34%02d",id);
    auto tex=TexMan.FindTexture(label,FTexture::TEX_Any);
    if(!tex)return;
    double h=w;screen->VirtualToRealCoords(x,y,w,h,320,200,true,true);
    screen->DrawTexture(tex,x,y,DTA_DestWidthF,w,DTA_DestHeightF,h,DTA_TopOffset,0,DTA_LeftOffset,0,TAG_DONE);
}
static void toast34(){
    auto &a=Grid32::album();
    if(a.fault){say(14,150,it()?"Registro non disponibile":"Album unavailable",CR_RED);return;}
    if(a.read>=a.end)return;
    int id=a.queue[a.read];auto &b=badges34[id];
    box(145,123,166,35,26);box(146,124,164,33,233);
    icon34(id,148,125,30);
    say(180,128,it()?"Traguardo   G":"Unlocked   G",CR_GOLD);
    say(180,141,it()?b.name:b.english);
}
static void gallery34(){
    static int page=0;
    auto &a=Grid32::album();
    const char *section[]={"Addestramento","Specialisti","Combattimento","Arsenale","Incursioni","Circuiti","Acqua","Incendi","Officina","Spedizioni",
      "Training","Specialists","Combat","Arsenal","Raids","Circuits","Water","Fire","Workshop","Expeditions"};
    IN_ClearKeysDown();
    for(;;){
        frame28(it()?"Traguardi":"Achievements");
        char line[80];snprintf(line,sizeof line,"%d / 60",a.total);say(241,19,line,CR_GOLD);
        snprintf(line,sizeof line,"%d / 10    %s",page+1,section[page+(it()?0:10)]);say(23,39,line,CR_LIGHTBLUE);
        for(int i=0;i<6;i++){
            int id=page*6+i,x=17+144*(i%2),y=51+39*(i/2);
            auto &b=badges34[id];
            box(x,y,141,37,238);
            icon34(a.got[id]?id:60,x+1,y+2,32);
            if(a.got[id]){
                say(x+35,y+6,it()?b.name:b.english,CR_GOLD);
                say(x+35,y+20,it()?b.goal:b.hint);
            }else{
                snprintf(line,sizeof line,"?   %02d",id+1);
                say(x+39,y+12,line,CR_GRAY);
            }
        }
        say(23,173,it()?"A D   Pagina       G   Chiudi":"A D   Page       G   Close",CR_LIGHTBLUE);
        VH_UpdateScreen();IN_ProcessEvents();
        if(Keyboard[SDL_SCANCODE_G]||Keyboard[SDL_SCANCODE_ESCAPE])break;
        int d=(Keyboard[SDL_SCANCODE_A]||Keyboard[SDL_SCANCODE_LEFT])?-1:(Keyboard[SDL_SCANCODE_D]||Keyboard[SDL_SCANCODE_RIGHT])?1:0;
        if(d){page=(page+10+d)%10;IN_ClearKeysDown();}
        SDL_Delay(16);
    }
    end28();
}
static void medals34(){
    using Grid32::award;
    auto &a=Grid32::album();auto &r=run();auto &b=bag();auto &m=mission();auto &w=Battle::state();
    if(!r.floor||!r.gear)return;
    if(a.read<a.end && ++a.time>=150){a.time=0;++a.read;}
    award(r.gear-1);
    if(r.med)award(3);
    if(r.supply)award(4);
    if(r.plate)award(5);
    if(b.talent)award(5+b.talent);
    if(r.med&&r.supply&&r.plate)award(9);
    if(r.med>=3||r.supply>=3||r.plate>=3)award(10);
    if(r.xp>=1000)award(11);
    if(r.kills>=1)award(12);
    if(r.kills>=5)award(13);
    if(r.kills>=10)award(14);
    if(w.enabled&&w.reload)award(15);
    if(w.enabled&&w.kick>=3)award(16);
    if(owns28(3))award(17);
    for(int k=1;k<=3;k++)if(b.socket[k])award(17+k);
    for(int k=0;k<24;k++)if(b.stock[k]&&k%4)award(20+k%4);
    if(m.reached)award(24);
    for(int i=0;i<3;i++)if(m.relics&(1<<i))award(25+i);
    if(m.relics==7)award(28);
    if(gamestate.secretcount)award(29);
    if(r.machines&1)award(48);
    if(r.machines&2)award(49);
    if((r.machines&3)==3)award(50);
    if(r.armor>=80)award(51);
    if(ammo()>=90)award(52);
}
