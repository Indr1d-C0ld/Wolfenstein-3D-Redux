#pragma once
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <sstream>
namespace Bag28 {
// Six families, four grades. Installed items live only in their weapon socket.
enum Type {Dressing,Ammo,Plate,Barrel,Scope,Trigger};
struct Bag {
    int stock[24]={},socket[4]={},shots[4]={},talent=0,stage=0,found=0,pending=0,notice=0,last=0;
    unsigned seed=0;
    unsigned roll(unsigned key)const{
        unsigned x=seed+0x9e3779b9u*(key+1);
        x=(x^(x>>16))*0x7feb352du;x=(x^(x>>15))*0x846ca68bu;return x^(x>>16);
    }
    int power(int id)const{return 1+id%4+int(talent==3 && id>=12);}
    void add(int type,int grade){
        last=4*type+grade;stock[last]++;notice=180;
        if(getenv("MEL_TRACE028"))printf("BAG28 loot floor=%d type=%d grade=%d count=%d\n",stage,type,grade,stock[last]);
    }
    void reward(int source){
        if(!stage || (found&(1<<source)))return;
        found|=1<<source;
        unsigned k=100*stage+source*2,die=roll(k)%100;
        int rare=die<52?0:die<81?1:die<96?2:3;
        if(source==0)add(Barrel+roll(k+1)%3,std::max(1,rare));
        if(source==1)pending=1+(roll(0)%3+stage-1)%3;
        if(source==2)add(Dressing,rare);
        if(source==3)add(Barrel+roll(k+1)%3,std::max(2,rare));
        if(source>=4)add(roll(k+1)%6,rare);
    }
    void enter(int n,bool fresh){
        if(fresh || !n)*this=Bag();
        if(!n || n==stage)return;
        stage=n;found=pending=notice=0;
        if(n==1){
            seed=unsigned(strtoul(getenv("SEED028")?getenv("SEED028"):"0",nullptr,10));
            add(Barrel,0);add(Ammo,0);add(Plate,0);notice=0;
        }
    }
    int mod(int gun,int type)const{
        if(gun<1||gun>3)return 0;
        int id=socket[gun]-1;
        return id>=0 && id/4==type?power(id):0;
    }
    bool fit(int gun,int id){
        if(gun<1||gun>3||id>=24||id< -1)return false;
        if(id>=0 && (id<12||stock[id]<1))return false;
        if(id<0 && !socket[gun])return false;
        if(socket[gun])stock[socket[gun]-1]++;
        socket[gun]=id+1;shots[gun]=0;
        if(id>=0)stock[id]--;
        if(getenv("MEL_TRACE028"))printf("BAG28 fit gun=%d item=%d\n",gun,id);
        return true;
    }
    int range(int gun,int dist)const{return 1LL*dist*(100-10*mod(gun,Scope))/100;}
    int damage(int gun,int base){
        if(gun<1||gun>3||base<=0)return base;
        int result=base+2*mod(gun,Barrel),p=mod(gun,Trigger);
        if(p && ++shots[gun]>=8-p){shots[gun]=0;result+=base;}
        if(getenv("MEL_TRACE028") && socket[gun])printf("BAG28 hit gun=%d base=%d final=%d\n",gun,base,result);
        return result;
    }
    std::string save()const{
        std::ostringstream s;s<<seed<<' '<<stage<<' '<<talent<<' '<<found<<' '<<pending;
        for(int i:stock)s<<' '<<i;
        for(int i=1;i<=3;i++)s<<' '<<socket[i]<<' '<<shots[i];
        return s.str();
    }
    bool load(const char *text){
        *this=Bag();Bag b;std::istringstream s(text?text:"");
        if(!(s>>b.seed>>b.stage>>b.talent>>b.found>>b.pending)||b.stage<1||b.stage>3||b.talent<0||b.talent>3||b.pending<0||b.pending>3||b.found<0||b.found>65535)return false;
        for(int &i:b.stock)if(!(s>>i)||i<0||i>99)return false;
        for(int i=1;i<=3;i++){
            int &v=b.socket[i],&n=b.shots[i];
            if(!(s>>v>>n)||v<0||v>24||(v && v<13)||n<0||n>7)return false;
        }
        *this=b;return true;
    }
};
inline Bag &bag(){static Bag b;return b;}
}
