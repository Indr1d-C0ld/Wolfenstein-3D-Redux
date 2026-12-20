#pragma once
#include <sys/stat.h>
#include <cerrno>
#include <string>
namespace Grid32 {
struct Album {
    bool got[60]={},fault=false;
    int queue[60]={},read=0,end=0,time=0,total=0;
    std::string dir;
    std::string file(int id)const{return dir+"/"+std::to_string(id+1)+".unlocked";}
    Album(){
        const char *path=getenv("MEL_ALBUM034");
        if(!path||!*path){fault=true;return;}
        dir=path;
        for(int i=0;i<60;i++){
            struct stat st;
            if(!stat(file(i).c_str(),&st)){got[i]=true;total++;}
        }
    }
    void earn(int id){
        if(fault||id<0||id>=60||got[id])return;
        if(mkdir(file(id).c_str(),0755)){
            if(errno!=EEXIST){perror("Officina album");fault=true;return;}
        }else{
            queue[end++]=id;
            if(getenv("MEL_TRACE034"))printf("AWARD34 %d\n",id+1);
        }
        got[id]=true;++total;
    }
};
inline Album &album(){static Album a;return a;}
inline void award(int id){album().earn(id);}
}
