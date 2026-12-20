#include <initializer_list>
#include "../mod/renderer/raid029.h"
#include <cassert>
#include <cstring>
int main(){
    using namespace Raid29;
    char a[128],b[128];
    for(int n=1;n<=3;++n)for(int mask=0;mask<(1<<n);++mask){
        Mission m;m.floor=n;m.x=4;m.y=18;m.relics=mask;
        m.timer=n==2?135:0;m.phase=n==3;m.combat=m.seen=m.reached=1;
        m.save(a,sizeof a);Mission c;c.load(a);c.save(b,sizeof b);
        assert(!strcmp(a,b)&&c.won()==bool(mask&(1<<(n-1))));
    }
    Mission m;
    for(const char *s:{"3 8 1 1 0 1 8 9 1","1 0 1 0 211 0 3 4 1","2 1 1 1 0 0 99 0 2","bad"}){
        m.load(s);assert(!m.floor&&!m.relics);
    }
    puts("OK persistence + invalid states");
}
