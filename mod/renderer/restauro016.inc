#include <map>
#include <set>
#include <string>
#include <cstring>
#include "wl_game.h"
namespace Raster016 {
struct Entry {int kind, page, views, count;};
static const std::map<std::string,Entry> catalog={
#include "catalog016.inc"
};
static FTexture *sample(FTexture *orig, int yaw=-1, int elapsed=0, int duration=0) {
    if(!orig)return orig;
    std::string name(orig->Name.GetChars());
    if(yaw>=0 && name.size()==6 && name[5]>='2' && name[5]<='8')name[5]='1';
    auto it=catalog.find(name);
    if(it==catalog.end())return orig;
    const Entry &e=it->second;
    if(e.views==1)yaw=0;
    int phase=0;
    if(e.count>1){
        if(e.kind!=2)phase=(gamestate.TimeCount/7)%e.count;
        else if(duration>0)phase=std::min(e.count-1,std::max(0,elapsed*e.count/duration));
    }
    const int key=e.page*10000+yaw*100+phase;
    static std::map<int,FTexture*> cache;
    auto cached=cache.find(key);
    if(cached!=cache.end())return cached->second;
    char id[12];snprintf(id,sizeof id,"R%07d",key);
    FTexture *tex=TexMan.FindTexture(id,FTexture::TEX_Any);
    if(!tex||tex->GetWidth()!=256||tex->GetHeight()!=256){
        printf("MISSING016 %s %s\n",name.c_str(),id);return orig;
    }
    tex->SetScaledSize(64,64);
    if(e.kind!=0){tex->LeftOffset=128;tex->TopOffset=256;}
    if(getenv("MEL_TRACE016"))printf("RESTORE %s %s\n",name.c_str(),id);
    cache[key]=tex;
    return tex;
}
}
