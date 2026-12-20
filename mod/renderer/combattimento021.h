#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstdio>
namespace Battle {
struct State {
    int rounds[4]={0,0,0,0};
    int gun=0, reload=0, kick=0, total=0, moving=0, seq=0, window=10;
    bool enabled=false, edge=false, pending=false, aiming=false;
    int cases[12]={};
    int capacity(int w) const {return w==1?8:w==2?24:w==3?40:0;}
    int duration() const {return gun==1?63:gun==2?84:105;}
    int spare() const {return total-rounds[1]-rounds[2]-rounds[3];}
    int loaded() const {return rounds[gun];}
    bool trace() const {return getenv("MEL_TRACE021")!=nullptr;}
    void event(const char *what) const {
        if(trace())printf("B21 %s w=%d mag=%d spare=%d total=%d wait=%d kick=%d moving=%d cone=%d seq=%d\n",
            what,gun,loaded(),spare(),total,reload,kick,moving,window,seq);
    }
    void reconcile(int ammo) {
        total=std::max(0,ammo);
        for(int w=1;w<=3 && spare()<0;++w)rounds[w]=std::max(0,rounds[w]+spare());
    }
    void fill(){
        // All guns use Clip. Recover rounds from stowed guns only when the
        // active magazine and the loose supply are both empty.
        if(!loaded() && !spare()){
            for(int w=1;w<=3 && spare()<capacity(gun);++w)
                if(w!=gun)rounds[w]-=std::min(rounds[w],capacity(gun)-spare());
        }
        rounds[gun]+=std::min(spare(),capacity(gun)-loaded());
    }
    bool tick(int w,int ammo,bool key,bool ready,bool move,bool switching){
        reconcile(ammo);
        if(kick>0)--kick;
        for(auto &age:cases)if(age && ++age>36)age=0;
        moving=move;
        if(w!=gun || switching){
            if(reload)event("cancel");
            reload=kick=0;pending=false;
            gun=w;
        }
        if(key && !edge && gun && !switching && !reload)pending=true;
        edge=key;
        if(!gun || switching)return false;
        if(reload && --reload==0){fill();event("end");}
        if(ready && !reload && (pending || loaded()==0)){
            pending=false;
            if(loaded()<capacity(gun) && (spare()>0 || (!loaded() && total>0))){
                reload=duration();event("start");
            }
        }
        return reload || pending || (!loaded() && total>0);
    }
    bool blocked() const {return enabled && gun && (reload || !loaded());}
    void shot(){
        --rounds[gun];--total;
        window=std::max(2,10-(moving?3:0)-kick/10);
        kick=std::min(66,kick+(gun==1?35:gun==2?20:13));
        cases[seq%12]=1;seq=(seq+1)%12000;
        event("shot");
    }
    void save(char *buf,size_t len) const {
        snprintf(buf,len,"%d %d %d %d %d %d %d",rounds[1],rounds[2],rounds[3],gun,reload,kick,seq);
    }
    void load(const char *buf){
        *this=State();
        int a,b,c,w,t,h,s;
        if(buf && sscanf(buf,"%d%d%d%d%d%d%d",&a,&b,&c,&w,&t,&h,&s)==7 &&
           a>=0 && a<=8 && b>=0 && b<=24 && c>=0 && c<=40 && w>=0 && w<=3 &&
           t>=0 && t<=105 && h>=0 && h<=66 && s>=0 && s<12000){
            rounds[1]=a;rounds[2]=b;rounds[3]=c;gun=w;reload=std::min(t,duration());kick=h;seq=s;
        }else rounds[1]=8;
    }
};
inline State &state(){static State instance;return instance;}
}
