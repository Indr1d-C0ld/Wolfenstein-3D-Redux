#pragma once
#include <cstdio>
namespace Raid29 {
struct Mission {
    int floor=0, relics=0, seen=0, reached=0, timer=0, phase=0;
    int x=0,y=0,combat=0,hp=0,notice=0;
    bool won()const{return floor>0 && (relics&(1<<(floor-1)));}
    void save(char *buf,size_t n)const{
        snprintf(buf,n,"%d %d %d %d %d %d %d %d %d",floor,relics,seen,reached,timer,phase,x,y,combat);
    }
    void load(const char *text){
        Mission m;
        if(text && sscanf(text,"%d %d %d %d %d %d %d %d %d",&m.floor,&m.relics,&m.seen,&m.reached,&m.timer,&m.phase,&m.x,&m.y,&m.combat)==9 &&
           m.floor>=1 && m.floor<=3 && m.relics>=0 && m.relics<(1<<m.floor) &&
           m.timer>=0 && m.timer<=210 && m.x>0 && m.x<63 && m.y>0 && m.y<63 &&
           !( (m.combat|m.seen|m.reached|m.phase)&~1))*this=m;
        else *this=Mission();
    }
};
inline Mission &mission(){static Mission m;return m;}
}
