#include "../mod/renderer/bag028.h"
#include <cassert>
using namespace Bag28;
int main(){
    int seen=0;
    for(unsigned seed=0;seed<1000;seed++){
        Bag b;
        b.enter(1,true);
        b.seed=seed;
        int events=0;
        for(int i=1;i<=3;i++){
            b.enter(i,false);
            b.reward(1);
            events|=1<<b.pending;
            int offer=b.pending;b.pending=0;
            b.reward(1);assert(!b.pending);
            for(int src:{0,2,3,4,5,6,7,8,9,10,11,12,13,14,15}){
                b.reward(src);
                if(src==0)assert(b.last>=12&&b.last%4>=1);
                if(src==3)assert(b.last>=12&&b.last%4>=2);
                seen|=1<<b.last;
                auto state=b.save();
                b.reward(src);assert(state==b.save());
                Bag c;assert(c.load(state.c_str())&&c.save()==state);
            }
            Bag d;d.seed=seed;d.stage=i;d.reward(1);
            assert(offer==d.pending);
        }
        assert(events==14);
    }
    assert(seen==0xffffff);
    Bag b;b.enter(1,true);
    assert(!b.fit(0,12)&&!b.fit(1,4)&&b.fit(1,12)&&!b.fit(2,12));
    assert(b.damage(1,10)==12&&b.damage(2,10)==10);
    b.talent=3;assert(b.damage(1,10)==14);
    b.add(Scope,3);assert(b.fit(1,19)&&b.stock[12]==1);
    assert(b.range(1,1000)==500&&b.range(2,1000)==1000);
    assert(b.fit(1,-1)&&b.stock[19]==1&&!b.fit(1,-1));
    b.add(Trigger,3);assert(b.fit(3,23));
    assert(b.damage(3,5)==5&&b.damage(3,5)==5);
    Bag c;assert(c.load(b.save().c_str())&&c.damage(3,5)==10);
    assert(!c.load("12 2 4 5")&&!c.load(nullptr));
    b.enter(1,true);assert(!b.talent&&!b.socket[3]&&b.stock[12]==1);
    puts("OK 1000 seeds, 3000 floors, 24 items, 3 events, sockets, effects, save/load, reset");
}
