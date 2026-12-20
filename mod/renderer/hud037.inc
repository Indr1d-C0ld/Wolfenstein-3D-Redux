#include "am_map.h"
static void hud37(){
    auto &g=Grid32::net();
    if(!g.count36||automap||viewwidth<160||viewheight<100)return;
    // Indexed silhouettes, with a lowered lid in shade and a bent knee while crouching.
    int z=std::max(1,int(viewwidth/360));
    auto icon=[&](int left,const char *pattern,int color){
        int u=0,v=0;
        for(auto c=pattern;*c;c++){
            if(*c=='/'){u=0;++v;continue;}
            if(*c!='.'){
                int col=*c=='#'?GPalette.BlackIndex:*c=='+'?ColorMatcher.Pick(243,225,182):color;
                for(int j=0;j<z;j++)for(int i=0;i<z;i++)
                    vbuf[(viewheight-(15-v)*z+j)*vbufPitch+(left+u)*z+i]=col;
            }
            ++u;
        }
    };
    int amber=ColorMatcher.Pick(242,164,68),blue=ColorMatcher.Pick(99,165,196);
    icon(5,g.expose37>=12||g.flash37?
        "....#####..../..##+++++##../.#++oo###++#./#++oo#+#oo++#/.#++oo##o++#./..##ooooo##../....#####....":
        "............./.##.......##./..#oo###oo#../...##ooo##.../.....###.....",g.flash37?ColorMatcher.Pick(237,60,30):g.expose37>=12?amber:blue);
    icon(22,g.low37>=6?
        "....###./....#+o#/....#oo#/.#######/#oooo#../#o#####./.#ooooo#/.####oo#/.#oooo#./.#####..":
        "..###../..#+o#./..#oo#./.#####./.#ooo#./.#ooo#./.##oo#./..#oo#./.#o#oo#/#oo##o#/###.###",g.low37>=6?blue:amber);
    for(int i=0;i<g.coins37;i++)icon(33+i*7,".###./#+oo#/#oo+#/#oo#./.##..",amber);
    if(g.ttl37)icon(57,"...##./..#o#./.#oo#./.#oo#./..##../.##.../#o#.../.#....",g.radius37>6?amber:blue);
}
