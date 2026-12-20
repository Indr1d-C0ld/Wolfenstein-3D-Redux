using N38=Grid32::Network;
static bool soldier38(AActor *a){
    const char *n=a->GetClass()->GetName().GetChars();
    return !stricmp(n,"Guard")||!stricmp(n,"Officer")||!stricmp(n,"WolfensteinSS")||!stricmp(n,"Mutant");
}
static double gap38(AActor *a,AActor *b){return hypot(double(b->x-a->x),double(b->y-a->y))/65536.;}
static bool faces38(AActor *a,AActor *b,double threshold){
    double t=double(a->angle)*6.283185307179586/4294967296.;
    double x=b->x-a->x,y=a->y-b->y;
    return x*cos(t)+y*sin(t)>threshold*hypot(x,y);
}
static void note38(int code){
    auto &g=Grid32::net();g.message38=code;g.notice38=80;
}
static void order38(AActor *a,int pos,int now){
    auto &s=state();s.until=std::max(int(s.until),now+1050);
    auto &j=Grid32::net().sweep37[-a->temp1];j.goal=pos;j.phase=0;j.until=now+1050;
    start(a,pos);
}
static bool passage38(AActor *body,AActor *p){
    if(!CheckLine(body,p))return false;
    int prev=cell(body);
    for(int i=1;i<=16;i++){
        int x=(body->x+(p->x-body->x)*i/16)>>16,y=(body->y+(p->y-body->y)*i/16)>>16;
        int pos=x+64*y;
        if(pos==prev)continue;
        if(!open(pos))return false;
        if(x!=prev%64&&y!=prev/64&&(!open(x+64*(prev/64))||!open(prev%64+y*64)))return false;
        for(AActor::Iterator it=AActor::GetIterator();it.Next();){
            AActor *b=it;
            if(b!=p&&b!=body&&(b->flags&FL_SOLID)&&cell(b)==pos)return false;
        }
        prev=pos;
    }
    return true;
}
static void bodies38(int now){
    auto &g=Grid32::net();auto p=players[0].mo;
    bool z=Keyboard[SDL_SCANCODE_Z],x=Keyboard[SDL_SCANCODE_X],l=Keyboard[SDL_SCANCODE_L];
    bool take=z&&!g.z38,grab=x&&!g.x38,stash=l&&!g.l38;
    g.z38=z;g.x38=x;g.l38=l;g.prompt38=0;
    if(g.notice38)--g.notice38;
    AActor *mark=nullptr,*near=nullptr,*held=nullptr,*locker=nullptr;
    double best=1.35,dist=1.45;
    int dir=p->angle<ANGLE_45||p->angle>7*ANGLE_45?1:p->angle<3*ANGLE_45?-64:p->angle<5*ANGLE_45?-1:64;
    int front=cell(p)+dir;
    bool full=false;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(!strcmp(a->GetClass()->GetName().GetChars(),"Locker35")&&cell(a)==front&&a->temp1<6)locker=a;
        if(!soldier38(a))continue;
        double d=gap38(p,a);
        if(a->health>0){
            if(a->temp1<0&&d<best&&!a->target&&!(a->flags&FL_ATTACKMODE)&&(a->flags&FL_SHOOTABLE)
               &&g.doubt38[-a->temp1].score<60&&faces38(p,a,.65)&&!faces38(a,p,-.55)&&passage38(a,p)){
                mark=a;best=d;
            }
            continue;
        }
        if((a->hidden&0xfff0)!=N38::Mark38)a->hidden=N38::Mark38;
        if(a->hidden&N38::Stored38){
            bool intact=false;
            for(AActor::Iterator j=AActor::GetIterator();j.Next();){
                AActor *b=j;
                if(cell(b)==cell(a)&&!strcmp(b->GetClass()->GetName().GetChars(),"Locker35")&&b->temp1<6){intact=true;break;}
            }
            if(intact){if(cell(a)==front)full=true;continue;}
            a->hidden&=~N38::Stored38;
            report("exposed38",cell(a),cell(a));
        }
        if(a->hidden&N38::Tow38){held=a;continue;}
        if(d<dist&&!(a->flags&FL_SOLID)&&passage38(a,p)){near=a;dist=d;}
    }
    if(take&&mark&&!held&&g.low37>=6){
        report("silent38",cell(p),cell(mark));
        g.doubt38.erase(-mark->temp1);g.sweep37.erase(-mark->temp1);
        mark->hidden=N38::Mark38|N38::Quiet38;mark->health=0;
        mark->killerx=p->x;mark->killery=p->y;mark->flags&=~FL_SOLID;
        mark->Die();mark=nullptr;note38(1);
    }
    if(grab){
        if(held){held->hidden&=~N38::Tow38;report("drop38",cell(p),cell(held));held=nullptr;note38(2);}
        else if(near){held=near;held->hidden|=N38::Tow38;report("drag38",cell(p),cell(held));g.notice38=0;}
    }
    if(held){
        double d=gap38(held,p);
        if(d>1.55||!passage38(held,p)){
            held->hidden&=~N38::Tow38;held=nullptr;note38(2);
        }else if(stash&&locker&&!full&&open(cell(p))){
            held->hidden=(held->hidden&~N38::Tow38)|N38::Stored38;
            held->x=locker->x;held->y=locker->y;held->EnterZone(locker->GetZone());
            report("stash38",cell(p),cell(held));held=nullptr;note38(3);
            PlaySoundLocActor("breach/latch",locker);
        }else if(d>.59){
            double step=(d-.59)/d;
            held->x+=int((p->x-held->x)*step);held->y+=int((p->y-held->y)*step);
            held->EnterZone(map->GetSpot(held->tilex,held->tiley,0)->zone);
        }
    }
    g.dragging38=held!=nullptr;
    g.prompt38=held?(locker?(full?5:4):3):mark?(g.low37>=6?1:6):near?2:0;
}
static void awareness38(int now){
    auto &g=Grid32::net();auto p=players[0].mo;g.peak38=0;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(a->health<=0||a->temp1>=0||!Team22::role(a)||(a->flags&FL_ATTACKMODE))continue;
        int home=-a->temp1;
        auto &d=g.doubt38[home];
        bool seen=!notargetmode&&faces38(a,p,0)&&sense37(a);
        if(seen){
            int old=d.score;
            int rise=g.flash37?100:gap38(a,p)<2?12:g.dragging38?7:g.expose37>=38?5:g.low37>=6?1:3;
            d.score=std::min(100,old+rise);d.last=cell(p);
            if(old<40&&d.score>=40)report("doubt38",cell(a),d.last);
            if(old<100&&d.score==100)report("confirm38",cell(a),d.last);
        }else{
            if(d.last&&d.score>=40&&open(d.last)){
                order38(a,d.last,now);report("lost38",cell(a),d.last);
            }
            d.last=0;d.score=std::max(0,d.score-1);
        }
        g.peak38=std::max(g.peak38,d.score);
        if(now%7||a->target)continue;
        for(AActor::Iterator j=AActor::GetIterator();j.Next();){
            AActor *b=j;
            if(b->health>0||(b->hidden&0xfff0)!=N38::Mark38||(b->hidden&(N38::Stored38|N38::Seen38))||!soldier38(b))continue;
            int light=Forge::active?Forge::sample(b->x,b->y):24;
            if(gap38(a,b)>(light<12?4:9)||!faces38(a,b,0)||!clearSmoke34(a,b)||!CheckLine(a,b))continue;
            b->hidden|=N38::Seen38;
            report("found38",cell(a),cell(b));note38(4);
            d.score=std::max(d.score,70);
            order38(a,cell(b),now);
            if(!g.isolated(cell(a))){
                PlaySoundLocActor("officina/radio",a);
                alarm(cell(b),"body38",22,false);
            }
            break;
        }
    }
}
