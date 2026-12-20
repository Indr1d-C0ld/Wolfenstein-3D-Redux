#pragma once
namespace Light40 {
// Indices remain native, including in shadow. No RGB blending in the inner loop.
static BYTE ramp[25][256];
static void prepare(){
    static bool ready=false;
    if(ready)return;
    for(int l=-12;l<=12;l++)for(int i=0;i<256;i++){
        auto c=GPalette.BaseColors[i];
        auto scale=[&](int v,int slope){return std::min(255,v*(256+slope*l)/256);};
        // At low light nearest RGB can land on neutral greys for pale skin.
        // Stay within the original flesh ramp and preserve highlight order.
        if(l<0&&i>=192&&i<=222){
            ramp[l+12][i]=std::min(222,i+((-l)*(231-i)+25)/50);
            continue;
        }
        ramp[l+12][i]=l?ColorMatcher.Pick(scale(c.r,12),scale(c.g,11),scale(c.b,10)):i;
    }
    ready=true;
}
struct Span {
    int a,b;
    int at(int x,int width)const{return std::max(-12,std::min(12,a+(b-a)*x/width));}
};
static Span sample(AActor *m,bool hands){
    if(!Forge::active||!m||!players[ConsolePlayer].mo)return {0,0};
    prepare();
    double angle=double(players[ConsolePlayer].mo->angle)*6.28318530718/4294967296.;
    int dx=int(24576*std::sin(angle)),dy=int(24576*std::cos(angle));
    auto edge=[](int x,int d){return std::max(x&~65535,std::min(x|65535,x+d));};
    int a=Forge::sample(edge(m->x,-dx),edge(m->y,-dy));
    int b=Forge::sample(edge(m->x,dx),edge(m->y,dy));
    if(!hands){
        int delta=std::max(-3,std::min(3,(b-a)/5));
        return {-delta,delta};
    }
    int flash=0;
    auto &s=Battle::state();
    if(s.enabled)for(int age:s.cases)if(age)flash=std::max(flash,16-age*2);
    if(getenv("MEL_TRACE040"))printf("LIGHT40 %d %d %d %d\n",int(gamestate.TimeCount),a,b,flash);
    auto level=[flash](int l){return std::min(4,l<20?l/5-4:(l-20)/19)+flash;};
    return {level(a),level(b)};
}
}
