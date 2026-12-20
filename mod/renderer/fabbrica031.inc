namespace Factory31 {
static unsigned char source[4096];
static int next[5];
static void enter(int n){
    memset(source,0,sizeof source);
    memset(next,0,sizeof next);
    if(!n)return;
    int id=Wads.CheckNumForName(n==1?"NOISE311":n==2?"NOISE312":"NOISE313");
    if(id<0 || Wads.LumpLength(id)!=4104)return;
    FMemLump data=Wads.ReadLump(id);
    auto raw=static_cast<const unsigned char*>(data.GetMem());
    if(!memcmp(raw,gamestate.mapname,8))memcpy(source,raw+8,sizeof source);
}
static void tick(){
    auto *p=players[0].mo;
    if(!p||!Run27::run().floor||players[0].health<=0)return;
    int now=gamestate.TimeCount;
    if(now%4!=1)return;
    bool power=Run27::run().machines&1,alarm=Watch26::state().until>now;
    int x=p->tilex,y=p->tiley;
    const char *names[]={"","works/steam","works/arc","works/drop","works/rotor"};
    int periods[]={0,power?128:256,128,64,power?112:168};
    int best[5]={0,26,17,17,37},pos[5]={};
    for(int j=std::max(0,y-6);j<=std::min(63,y+6);++j)
    for(int i=std::max(0,x-6);i<=std::min(63,x+6);++i){
        int q=64*j+i,k=source[q],d=(x-i)*(x-i)+(y-j)*(y-j);
        if(k && d<best[k]){best[k]=d;pos[k]=q;}
    }
    for(int k=1;k<=4;k++){
        if(!pos[k] || (k==3 && (Run27::run().machines&2)) || (k==2 && power && !alarm))continue;
        if(now<next[k] && next[k]-now<=256)continue;
        int q=pos[k];
        PlaySoundLocGlobal(names[k],((q%64)<<16)+32768,((q/64)<<16)+32768);
        if(getenv("MEL_TRACE031"))printf("SOUND31 %s tile=%d t=%d power=%d pump=%d alarm=%d\n",names[k],q,now,int(power),int(bool(Run27::run().machines&2)),int(alarm));
        next[k]=now+periods[k];
    }
}
}
