#include "squadra022.h"
namespace Team22 {
static bool lane(AActor *a){
    const double vx=a->target->x-a->x,vy=a->target->y-a->y,len=vx*vx+vy*vy;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *b=it;
        if(b==a || b==a->target || b->health<=0 || !(b->flags&FL_SHOOTABLE))continue;
        const double x=b->x-a->x,y=b->y-a->y,along=x*vx+y*vy;
        if(along<=0 || along>=len)continue;
        double cross=x*vy-y*vx;
        if(cross*cross<len*double(b->radius)*b->radius)return false;
    }
    return true;
}
static bool fire(AActor *a){
    if(ammo(a)<=0 || mode(a)==Reload){log(a,"dry");return false;}
    if(!a->target || a->target->health<=0 || !CheckLine(a,a->target)){log(a,"wall");return false;}
    if(!lane(a)){log(a,"ally");return false;}
    --a->temp1;
    log(a,mode(a)==Suppress?"suppress-shot":"shot");
    return true;
}
struct Cell {int x,y,d;dirtype first;};
// Search without opening doors. On a committed path TryWalk still checks collisions.
static bool step(AActor *a,bool shelter){
    int x0=a->tilex,y0=a->tiley,tx=a->target->tilex,ty=a->target->tiley;
    int dx=x0-tx,dy=y0-ty,best=-9999;
    Cell q[41]={{x0,y0,0,nodir}};
    int count=1;
    dirtype choice=nodir;
    for(int i=0;i<count;i++){
        Cell c=q[i];
        if(c.d>=4)continue;
        for(int dir=0;dir<8;dir+=2){
            int x=c.x+dirdeltax[dir],y=c.y+dirdeltay[dir];
            if(!map->IsValidTileCoordinate(x,y,0))continue;
            bool seen=false;
            for(int j=0;j<count;j++)if(q[j].x==x && q[j].y==y){seen=true;break;}
            if(seen)continue;
            MapSpot spot=map->GetSpot(x,y,0);
            if(spot->tile || !TrySpot(a,spot))continue;
            int u=x-tx,v=y-ty;
            if(u*u+v*v<4)continue;
            Cell next={x,y,c.d+1,c.d?c.first:dirtype(dir)};
            q[count++]=next;
            bool visible=CheckLineFrom010(x*TILEGLOBAL+TILEGLOBAL/2,y*TILEGLOBAL+TILEGLOBAL/2,a->target);
            if(visible==shelter)continue;
            int cross=dx*v-dy*u;
            int side=abs(cross)*10/std::max(1,abs(dx)+abs(dy));
            if(!shelter && side<5)continue;
            int score=shelter?-50*next.d+side:side-3*next.d-abs(std::max(abs(u),abs(v))-5);
            if(!shelter && (cross>0)==(role(a)==2))score+=6;
            if(score>best){best=score;choice=next.first;}
        }
    }
    if(choice==nodir)return false;
    a->dir=choice;
    if(!TryWalk(a)){a->dir=nodir;return false;}
    log(a,shelter?"seek-cover":"flank-step");
    return true;
}
struct Group {bool shooting=false,request=false;};
static Group survey(AActor *a){
    Group group;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *b=it;
        if(a==b || !role(b) || abs(a->x-b->x)>7*TILEGLOBAL || abs(a->y-b->y)>7*TILEGLOBAL)continue;
        if(!b->target && b->SeeState && !(b->flags&(FL_PATHING|FL_ATTACKMODE)) && CheckLine(a,b)){
            b->target=static_cast<AActor*>(a->target);GC::WriteBarrier(b,b->target);b->speed=b->runspeed;
            b->flags|=FL_ATTACKMODE|FL_FIRSTATTACK;
            b->temp1=capacity(role(b))+1;set(b,Ready);log(b,"alert");b->SetState(b->SeeState);
        }
        if(b->target!=a->target || !CheckLine(a,b))continue;
        const int m=mode(b);
        if(m==Attack || m==Suppress)group.shooting=true;
        if(m==Seek || m==Reload || m==Flank || (m==Recover && !ammo(b)))group.request=true;
    }
    return group;
}
static bool think(AActor *a,const Frame *missile){
    int k=role(a);
    if(!a->temp1){a->temp1=capacity(k)+1;set(a,Ready);log(a,"init");}
    if(mode(a)==Attack || mode(a)==Suppress){
        const bool support=mode(a)==Suppress;
        if(!ammo(a))set(a,Seek,4);
        else if(support)set(a,Recover,12);
        else set(a,Recover,k==2?40:k==3?74:58);
    }
    if(mode(a)==Reload){
        if(left(a)>1){--a->movecount;return false;}
        a->temp1=capacity(k)+1;set(a,Ready);log(a,"loaded");
    }
    if(mode(a)==Recover && left(a)>0)--a->movecount;
    if(!a->distance)a->dir=nodir;
    if(a->dir==nodir){
        bool visible=CheckLine(a,a->target);
        a->hidden=!visible;
        if(mode(a)==Seek){
            if(visible && left(a)>0 && step(a,true))--a->movecount;
            else{
                A_Face(a,a->target);
                set(a,Reload,duration(k));
                log(a,visible?"reload-open":"reload-cover");
                return false;
            }
        }else if(mode(a)==Flank && left(a)>0 && step(a,false)){
            --a->movecount;
        }else{
            const bool arrived=mode(a)==Flank;
            if(arrived){set(a,Ready);log(a,"flank-end");}
            if(mode(a)==Recover && left(a)>0){
                if(!visible){if(left(a)>24)set(a,Recover,24);return false;}
                if(left(a)>24 && !step(a,true))set(a,Recover,24);
                if(a->dir==nodir)return false;
            }else{
                Group g=survey(a);
                if(!visible){
                    SelectChaseDir(a);
                }else if(!lane(a) || (g.shooting && !g.request && !arrived)){
                    if(!lane(a))log(a,"lane-block");
                    set(a,Flank,k==2?2:1);
                    if(!step(a,false))set(a,Recover,12);
                }else{
                    set(a,g.request?Suppress:Attack);
                    log(a,g.request?"suppress":"aim");
                    a->SetState(missile);
                    return true;
                }
            }
        }
        if(a->dir==nodir){A_Face(a,a->target);return false;}
    }
    if(CheckDoorMovement(a))return true;
    a->angle=dirangle[a->dir];
    const int move=MIN<int>(a->distance,a->speed);
    if(move>0 && !MoveObj(a,move)){
        a->dir=dirtype((a->dir+4)%8);
        a->distance=TILEGLOBAL-a->distance;
    }
    if(!a->distance)a->dir=nodir;
    return false;
}
}
