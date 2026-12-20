#pragma once
namespace Props35 {
inline int kind(AActor *a){
    const char *name=a->GetClass()->GetName().GetChars();
    if(!strcmp(name,"Crate35"))return 1;
    if(!strcmp(name,"Glass35"))return 2;
    if(!strcmp(name,"Drum35"))return 3;
    if(!strcmp(name,"Locker35"))return 4;
    return 0;
}
inline int cell(AActor *a){return a->tilex+a->tiley*64;}
inline AActor *at(int q){
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *a=it;
        if(cell(a)==q && kind(a))return a;
    }
    return nullptr;
}
inline const char *art(AActor *a){
    int k=kind(a),s=a->temp1;
    if(!k)return nullptr;
    static const char *base[]={"","BOX35","PANE35","TANK35","CASE35"};
    static const char *bits[]={"","WOOD35","CUT35","IRON35","JUNK35"};
    if(s>=30)return "BOOM35";
    if(s>=20)return "FUSE35";
    if(s==6 && a->movecount>0 && k!=3)return k==1?"CHIP35":k==2?"SHARD35":"FLAKE35";
    if(s==6)return bits[k];
    if(k==1&&s==5)return "OPEN35";
    if(k==1&&s)return "SPLIT35";
    if(k==4&&s)return "DENT35";
    if(k==3&&s)return "LEAK35";
    return base[k];
}
inline void hit(AActor *a,bool blast){
    int k=kind(a);
    if(!k||a->temp1>=6)return;
    const char *sound="debris/knock";
    if(k==3){
        if(blast||a->temp1)a->temp1=20;
        else a->temp1=1;
        sound="debris/metal";
    }else if(blast||k==2||++a->temp1>=(k==4?3:2)){
        a->temp1=6;a->movecount=28;a->flags&=~FL_SOLID;
        sound=k==2?"debris/glass":k==4?"debris/metal":"debris/wood";
    }
    PlaySoundLocActor(sound,a);
    if(getenv("MEL_TRACE035"))printf("HIT35 %d tile=%d state=%d solid=%d\n",k,cell(a),a->temp1,int(bool(a->flags&FL_SOLID)));
}
}
