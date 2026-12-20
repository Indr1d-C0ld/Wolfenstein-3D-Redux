namespace Watch26 {
static int reach37(int lux,int low,bool moving,bool flash){
    if(flash)return 30;
    int base=lux<0?5:lux<12?8:lux<38?13:21;
    return std::max(2,base-(low>=6?base*2/5:0)+(moving?2:0));
}
static bool sense37(AActor *a){
    auto &g=Grid32::net();auto p=players[0].mo;
    if(!p||!g.count36||!Team22::role(a)||strstr(a->GetClass()->GetName().GetChars(),"29"))return true;
    int reach=reach37(g.expose37,g.low37,g.move37>0,g.flash37>0);
    double dx=double(p->x-a->x)/65536.,dy=double(p->y-a->y)/65536.;
    if(dx*dx+dy*dy<=reach*reach && clearSmoke34(a,p) && CheckLine(a,p))return true;
    if(!(a->flags&FL_ATTACKMODE)&&a->target==p){
        a->target=nullptr;a->sighttime=a->GetDefault()->sighttime;a->sightrandom=0;
        a->flags|=FL_AMBUSH;
    }
    return false;
}
}
