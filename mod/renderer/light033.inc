namespace Forge {
inline int sample(int x,int y){
    int base=normal33(x,y);
    if(unsigned(x)>=4194304u||unsigned(y)>=4194304u)return base;
    int p=(x>>16)+64*(y>>16);
    auto &n=Grid32::net();
    int id=n.owner[p];
    if(!id)return base;
    auto &s=n.b[id-1];
    if(s.burn>=15 && s.burn<78 && n.depth[p]<=3)return 145-24*n.depth[p];
    if(s.live())return base;
    int level=-37+base/8;
    if(n.depth[p]<=4)level+=s.beacon()*(5-n.depth[p])/8;
    return level;
}
}
