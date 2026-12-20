#include "wl_play.h"
#include "id_in.h"
namespace Arms020 {
static FTexture *sample(FTexture *orig,const Frame *frame,fixed &ox,fixed &oy) {
    auto &p=players[ConsolePlayer];
    const auto &ps=p.psprite[player_t::ps_weapon];
    if(frame!=ps.frame)return orig;
    const std::string n(orig->Name.GetChars());
    static const char *names[]={"KNIF","PISG","MCHG","CHGG"};
    int k=0;
    while(k<4 && n.compare(0,4,names[k])!=0)++k;
    if(k==4 || n.size()!=6 || n[4]<'A' || n[4]>'E')return orig;
    const int tic=int(gamestate.TimeCount);
    const auto &cmd=control[ConsolePlayer];
    static int last=-1,previous=-1,start=-1;
    static bool held=false;
    const bool key=Keyboard[sc_R] || cmd.buttonstate[bt_reload];
    char pose=n[4];
    if(tic<last || previous!=k || pose!='A' || cmd.buttonstate[bt_attack])start=-1;
    if(k && pose=='A' && key && !held && !cmd.buttonstate[bt_attack])start=tic;
    last=tic;previous=k;held=key;
    int phase=0;
    if(start>=0 && tic-start<72){
        pose='R';phase=(tic-start)/4;
    }else{
        start=-1;
        if(pose!='A'){
            const int duration=std::max(1,int(frame->duration));
            phase=std::max(0,std::min(5,6*(duration-ps.ticcount)/duration));
        }else if(p.thrustspeed && (cmd.controly || cmd.controlstrafe)){
            // Keep the bottom row below the view boundary.
            ox+=int(1.3*FRACUNIT*std::sin(tic*.16));
            oy+=int(.65*FRACUNIT*(1.-std::cos(tic*.32)));
        }
    }
    char id[24];snprintf(id,sizeof id,"W20%d%c%02d",k,pose,phase);
    static std::map<std::string,FTexture*> cache;
    auto it=cache.find(id);
    if(it!=cache.end())return it->second;
    FTexture *tex=TexMan.FindTexture(id,FTexture::TEX_Any);
    if(!tex||tex->GetWidth()!=256||tex->GetHeight()!=256){
        printf("MISSING020 %s\n",id);return orig;
    }
    // Uncropped 64x64 source, four texels per source pixel, native 2.5x projection.
    tex->SetScaledSize(160,160);
    tex->LeftOffset=-128;tex->TopOffset=16;
    cache[id]=tex;
    if(getenv("MEL_TRACE020"))printf("ARM020 %d %s %s\n",tic,n.c_str(),id);
    return tex;
}
}
