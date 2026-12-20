#include "../mod/renderer/combattimento021.h"
#include <cassert>
#include <random>
using Battle::State;
int main(){
    State s;
    s.enabled=true;
    s.tick(3,41,false,true,false,false);
    assert(s.reload==105);
    while(s.reload)s.tick(3,41,false,true,false,false);
    assert(s.loaded()==40 && s.spare()==1);
    for(int i=0;i<39;i++)s.shot();
    assert(s.loaded()==1 && !s.blocked());
    s.shot();
    assert(s.blocked() && s.total==1);
    assert(s.tick(3,1,false,true,false,false));
    assert(s.reload==105);
    for(int i=0;i<105;i++)s.tick(3,1,false,true,false,false);
    assert(s.loaded()==1 && s.spare()==0);
    s.shot();
    assert(s.blocked() && s.total==0);
    s.tick(2,7,false,true,false,false);
    assert(s.reload==84);
    s.tick(2,7,false,true,false,true);
    assert(!s.reload && s.spare()==7);
    s.tick(1,7,false,true,false,false);
    while(s.reload)s.tick(1,7,false,true,false,false);
    assert(s.loaded()==7 && s.spare()==0);
    s.tick(2,7,false,true,false,false);
    while(s.reload)s.tick(2,7,false,true,false,false);
    assert(s.loaded()==7 && s.rounds[1]==0);
    s.shot();int idle=s.window;
    s.tick(2,6,false,true,true,false);
    s.shot();assert(s.window<idle);
    for(int i=0;i<80;i++)s.tick(2,5,false,true,false,false);
    assert(!s.kick);
    std::mt19937 rng(21);
    for(int i=0;i<100000;i++){
        int w=rng()%250?s.gun:int(rng()%4);
        int ammo=std::min(99,s.total+(rng()%60?0:8));
        bool lock=s.tick(w,ammo,rng()%180==0,true,rng()%2,false);
        if(w && !lock && !s.blocked() && rng()%8==0)s.shot();
        if(i%257==0){
            char buf[128];s.save(buf,sizeof buf);int total=s.total;
            s.load(buf);s.enabled=true;s.reconcile(total);
        }
        assert(s.total>=0 && s.spare()>=0 && s.total<=99);
        for(int k=1;k<=3;k++)assert(s.rounds[k]>=0 && s.rounds[k]<=s.capacity(k));
    }
    puts("OK 100000 ticks, magazine limits, last round, empty pool, switch, transfer, restore, spread and recovery");
}
