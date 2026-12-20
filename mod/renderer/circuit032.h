#pragma once
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <sstream>
namespace Grid32 {
struct Bank {
    int pos[4]={}; // breaker, lever, valve, outlet
    int hits=0,off=0,armed=0,steam=0,cool=0,flash=0;
    bool live()const{return !off && hits<2;}
    void isolate(){off=1;armed=0;}
    void toggle(){
        if(hits==2){hits=0;off=1;}
        else if(off)off=0;
        else isolate();
    }
    const char *look(int k)const{
        if(k==0)return hits==2?"BURNT32":off?"OFF32":hits?"HIT32":"PWR32";
        if(k==1)return !live()?"DEAD32":armed?"ARM32":"SW32";
        if(k==2)return steam?"OPEN32":cool?"COOL32":"VAL32";
        return flash?"ZAP32":steam?"JET32":armed?"HOT32":"GRID32";
    }
};
struct Network {
    Bank b[8];
    int count=0,last=-1,notice=0,lure=0;
    bool held=false;
    char tag[9]={};
    void init(const unsigned char *p,int n,const char *mapname){
        *this=Network();
        if(!p||n<9||memcmp(p,mapname,8)||p[8]>8||n!=9+8*p[8])return;
        count=p[8];memcpy(tag,p,8);p+=9;
        for(int i=0;i<count;++i)for(int &v:b[i].pos){
            v=p[0]+256*p[1];p+=2;
            if(v<65||v>4030||v%64==0||v%64==63){count=0;return;}
        }
    }
    Bank *find(int cell,int &k){
        for(int i=0;i<count;++i)for(k=0;k<4;++k)if(b[i].pos[k]==cell)return &b[i];
        return nullptr;
    }
    const char *alias(int cell){
        int k;auto s=find(cell,k);return s?s->look(k):nullptr;
    }
    bool isolated(int cell)const{
        for(int i=0;i<count;++i){
            int p=b[i].pos[3];
            if(!b[i].live() && abs(p%64-cell%64)+abs(p/64-cell/64)<=6)return true;
        }
        return false;
    }
    std::string save()const{
        std::ostringstream o;o<<tag<<' '<<count<<' '<<lure;
        for(int i=0;i<count;++i){
            auto &s=b[i];o<<' '<<s.hits<<' '<<s.off<<' '<<s.armed<<' '<<s.steam<<' '<<s.cool<<' '<<s.flash;
        }
        return o.str();
    }
    bool restore(const char *text){
        std::istringstream input(text?text:"");Network copy=*this;
        std::string name;int size;
        if(!(input>>name>>size>>copy.lure)||name!=tag||size!=count)return false;
        bool valid=!copy.lure;
        for(int i=0;i<count;++i){
            auto &s=copy.b[i];valid|=copy.lure==s.pos[3];
            if(!(input>>s.hits>>s.off>>s.armed>>s.steam>>s.cool>>s.flash))return false;
            if(unsigned(s.hits)>2 || unsigned(s.off)>1 || unsigned(s.armed)>840 || unsigned(s.steam)>350 ||
               unsigned(s.cool)>700 || unsigned(s.flash)>28 || (s.armed&&!s.live()) || (s.hits==2&&!s.off))return false;
        }
        if(!valid)return false;
        *this=copy;return true;
    }
};
inline Network &net(){static Network state;return state;}
inline std::string &pending(){static std::string s;return s;}
inline bool trace(){return getenv("MEL_TRACE032")!=nullptr;}
inline void signal(Bank *s,const char *action){
    auto &n=net();n.last=int(s-n.b);n.notice=150;
    if(trace())printf("GRID32 %s bank=%d hits=%d power=%d armed=%d steam=%d cool=%d flash=%d\n",action,n.last,s->hits,int(s->live()),s->armed,s->steam,s->cool,s->flash);
}
}
