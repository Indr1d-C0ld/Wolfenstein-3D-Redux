static void steps37(){
    auto &g=Grid32::net();auto a=players[0].mo;
    if(!a||players[0].health<=0||!g.count36)return;
    const bool duck=Keyboard[SDL_SCANCODE_C],drop=Keyboard[SDL_SCANCODE_Q];
    g.low37=std::max(0,std::min(10,g.low37+(duck?2:-2)));
    if(g.ttl37)--g.ttl37;
    if(g.delay37)--g.delay37;
    if(g.flash37)--g.flash37;
    if(g.move37)--g.move37;
    int x=a->x,y=a->y;
    int travel=int(hypot(double(x-g.lastX37),double(y-g.lastY37)));
    g.lastX37=x;g.lastY37=y;
    if(travel>0&&travel<30000){
        g.stride37+=travel;g.move37=6;
        bool low=g.low37>=6;
        int pace=low?54000:48000;
        if(g.stride37>=pace){
            g.stride37-=pace;
            bool run=g.run37;
            int range=low?2:run?12:6;
            g.heard36(Props35::cell(a),range);
            g.ttl37=12;g.radius37=range;
            PlaySoundLocActor(low?"hush/soft":"hush/step",a);
            if(getenv("MEL_TRACE037"))printf("STEP37 reach=%d speed=%d tile=%d\n",range,travel,Props35::cell(a));
        }
    }
    g.run37=abs(control[0].controly)>=RUNMOVE||abs(control[0].controlstrafe)>=RUNMOVE;
    if(drop&&!g.held37&&g.coins37&&!g.delay37){
        double theta=double(a->angle)*6.283185307179586/4294967296.;
        int last=Props35::cell(a);
        auto clear=[](int p){
            if(p<65||p>4030||p%64==0||p%64==63)return false;
            auto s=map->GetSpot(p%64,p/64,0);
            if(s->tile&&!((s->tile->offsetHorizontal||s->tile->offsetVertical)&&
                (s->slideAmount[0]==65535||s->slideAmount[1]==65535)))return false;
            auto b=Props35::at(p);return !b||!(b->flags&FL_SOLID);
        };
        for(int i=1;i<=64;++i){
            int p=((x+int(cos(theta)*8192*i))>>16)+64*((y-int(sin(theta)*8192*i))>>16);
            if(p==last)continue;
            if(!clear(p)||(p%64!=last%64&&p/64!=last/64&&
              (!clear(last/64*64+p%64)||!clear(p/64*64+last%64))))break;
            last=p;
        }
        if(last!=Props35::cell(a)){
            --g.coins37;g.delay37=35;g.ttl37=30;g.radius37=18;
            g.heard36(last,18);
            PlaySoundLocGlobal("hush/coin",(last%64<<16)+32768,(last/64<<16)+32768);
            if(getenv("MEL_TRACE037"))printf("COIN37 origin=%d tile=%d left=%d\n",Props35::cell(a),last,g.coins37);
        }
    }
    g.held37=drop;
}
