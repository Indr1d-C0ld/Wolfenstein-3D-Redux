#pragma once
#include <cstdio>
namespace Run27 {
struct Run {
    int floor=0,gear=0,xp=0,med=0,supply=0,plate=0,armor=0,kits=0,kills=0,secret=0,machines=0;
    int points() const {return xp/100-med-supply-plate;}
    void save(char *buf,size_t n)const{
        snprintf(buf,n,"%d %d %d %d %d %d %d %d %d %d %d",floor,gear,xp,med,supply,plate,armor,kits,kills,secret,machines);
    }
    void load(const char *text){
        Run r;
        if(text && sscanf(text,"%d %d %d %d %d %d %d %d %d %d %d",&r.floor,&r.gear,&r.xp,&r.med,&r.supply,&r.plate,&r.armor,&r.kits,&r.kills,&r.secret,&r.machines)==11 &&
            r.floor>=1 && r.floor<=3 && r.gear>=1 && r.gear<=3 && r.xp>=0 && r.xp<=100000 && r.med>=0 && r.med<=1000 && r.supply>=0 && r.supply<=1000 && r.plate>=0 && r.plate<=1000 && r.points()>=0 && r.armor>=0 && r.armor<=100 && r.kits>=0 && r.kits<=10)*this=r;
        else *this=Run();
    }
};
inline Run &run(){static Run r;return r;}
inline int damage(int raw){
    auto &r=run();
    if(raw<=0 || !r.floor)return raw;
    int absorb=r.armor<(raw+1)/2?r.armor:(raw+1)/2;
    r.armor-=absorb;return raw-absorb;
}
}
