#pragma once
namespace Team22 {
// Only the four WL6 ranged classes use this encoding. ECWolf archives both
// short fields. temp1: magazine+1, movecount: mode*128 + remaining chase ticks.
enum Mode { Ready, Attack, Suppress, Recover, Seek, Reload, Flank, Return };
inline int role(AActor *a){
    if(!Battle::state().enabled || !a || a->health<=0)return 0;
    const char *n=a->GetClass()->GetName().GetChars();
    if(!stricmp(n,"Guard"))return 1;
    if(!stricmp(n,"Officer"))return 2;
    if(!stricmp(n,"WolfensteinSS"))return 3;
    if(!stricmp(n,"Mutant"))return 4;
    return 0;
}
inline int capacity(int k){return k==3?12:k==4?6:k==2?5:4;}
inline int duration(int k){return k==3?106:k==4?84:k==2?60:76;}
inline int mode(AActor *a){return a->temp1>0?a->movecount/128:Ready;}
inline int left(AActor *a){return a->movecount%128;}
inline int ammo(AActor *a){return a->temp1-1;}
inline void set(AActor *a,Mode m,int ticks=0){a->movecount=m*128+ticks;}
inline void log(AActor *a,const char *event){
    if(getenv("MEL_TRACE022"))printf("T22 %u %p %s %s ammo=%d mode=%d time=%d xy=%d,%d\n",
        unsigned(gamestate.TimeCount),(void*)a,a->GetClass()->GetName().GetChars(),event,ammo(a),mode(a),left(a),a->tilex,a->tiley);
}
}
