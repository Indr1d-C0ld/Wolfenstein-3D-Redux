// Static coordinates come exclusively from the generated level's CUT036 lump.
struct Cut36 {
    int p=0,entry=0,hp=0;
    bool door=false,quiet=false;
};
Cut36 cuts[6];
int count36=0,stock36=2,charge36=-1,timer36=0,noise36=0,range36=0;
bool held36=false;
void init36(const unsigned char *data,int size){
    if(!data||size<9||memcmp(tag,data,8)||data[8]>3||size!=9+8*data[8])return;
    count36=data[8]*2;data+=9;
    for(int i=0;i<count36;i++,data+=4){
        auto &c=cuts[i];
        c.p=data[0]+256*data[1];c.entry=data[2]+256*data[3];
        if(c.p<130||c.p>=3968||c.entry<65||c.entry>=4031||
            abs(c.p%64-c.entry%64)+abs(c.p/64-c.entry/64)!=1){count36=0;return;}
        c.door=i%2;c.hp=c.door?3:6;
    }
}
int index36(int p)const{
    for(int i=0;i<count36;i++)if(cuts[i].p==p)return i;
    return -1;
}
void heard36(int p,int range){
    if(range>=range36){noise36=p;range36=range;}
}
const char *look36(int i)const{
    auto &c=cuts[i];
    if(charge36==i)return c.door?"FUSED36":"FUSEW36";
    if(c.door)return c.hp==3?"DOOR36":c.hp==2?"BEND36":"RIP36";
    return c.hp==6?"WALL36":c.hp>=3?"CRACK36":"GAP36";
}
void hit36(int i,int amount){
    auto &c=cuts[i];if(c.hp<=0)return;
    c.hp=c.hp>amount?c.hp-amount:0;
    if(getenv("MEL_TRACE036"))printf("HIT36 cell=%d hp=%d\n",c.p,c.hp);
}
void save36(std::ostringstream &o)const{
    o<<' '<<count36<<' '<<stock36<<' '<<charge36<<' '<<timer36<<' '<<noise36<<' '<<range36;
    for(int i=0;i<count36;i++)o<<' '<<cuts[i].p<<' '<<cuts[i].hp<<' '<<cuts[i].quiet;
}
bool load36(std::istringstream &in){
    int n;
    if(!(in>>n>>stock36>>charge36>>timer36>>noise36>>range36)||n!=count36||
       unsigned(stock36)>2||charge36< -1||charge36>=n||unsigned(timer36)>210||
       (charge36<0)!=(timer36==0)||unsigned(noise36)>=4096||unsigned(range36)>32)return false;
    for(int i=0;i<n;i++){
        auto &c=cuts[i];int p;
        if(!(in>>p>>c.hp>>c.quiet)||p!=c.p||c.hp< -1||c.hp>(c.door?3:6))return false;
    }
    return true;
}
