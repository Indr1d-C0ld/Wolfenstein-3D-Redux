#pragma once
#include <cstdio>
namespace Watch26 {
struct State {
    int level=1, until=0, cooldown=0, lastShot=0, machines=0, previousHP=100;
    int respite=0, hasKills=0, lastKill=-2000, lastTick=0, signal=0;
    void save(char *buf,size_t n) const{
        snprintf(buf,n,"%d %d %d %d %d %d %d %d %d %d %d",level,until,cooldown,lastShot,machines,previousHP,respite,hasKills,lastKill,lastTick,signal);
    }
    void load(const char *s){
        State t;
        if(s && sscanf(s,"%d %d %d %d %d %d %d %d %d %d %d",&t.level,&t.until,&t.cooldown,&t.lastShot,&t.machines,&t.previousHP,&t.respite,&t.hasKills,&t.lastKill,&t.lastTick,&t.signal)==11 && t.level>=0 && t.level<=2)*this=t;
        else *this=State();
    }
};
inline State &state(){static State data;return data;}
void tick();
}
