// Officina 010. Only the three explicitly named map actors opt in.
// temp1 and movecount are per-actor, already serialized by ECWolf.
// temp1: -1 firing animation, >0 recovery ticks, 0 free to attack.
// movecount limits sideways moves per recovery and avoids oscillation.
#include <cstdlib>
#include <cstring>
bool CheckLineFrom010(fixed, fixed, const AActor *);
namespace Squad010 {
static int role(AActor *a)
{
    const char *name=a->GetClass()->GetName().GetChars();
    if(!strcmp(name,"TurnoGuard")) return 1;
    if(!strcmp(name,"TurnoOfficer")) return 2;
    if(!strcmp(name,"TurnoSS")) return 3;
    return 0;
}
static void trace(AActor *a,const char *event)
{
    static const bool enabled=std::getenv("MEL_TRACE010")!=NULL;
    if(enabled) printf("T010 %u %s %s %d,%d hp=%d\n",
        unsigned(gamestate.TimeCount),a->GetClass()->GetName().GetChars(),
        event,int(a->tilex),int(a->tiley),a->health);
}
// Only adjacent squad members who see the caller can be alerted.
// Leave pending natural sight reactions and already engaged actors alone.
static void alert(AActor *a)
{
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *b=it;
        if(b==a || b->health<=0 || !role(b) || b->target || !b->SeeState ||
           (b->flags & (FL_ATTACKMODE|FL_PATHING)) ||
           abs(b->x-a->x)>6*TILEGLOBAL || abs(b->y-a->y)>6*TILEGLOBAL ||
           !CheckLine(a,b))continue;
        b->target=a->target;
        b->speed=b->runspeed;
        b->flags|=FL_ATTACKMODE|FL_FIRSTATTACK;
        trace(b,"alert");
        b->SetState(b->SeeState);
    }
}
static bool coverFire(AActor *a)
{
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *b=it;
        if(b!=a && b->health>0 && b->temp1==-1 && role(b) &&
           b->target==a->target && abs(a->x-b->x)<=7*TILEGLOBAL &&
           abs(a->y-b->y)<=7*TILEGLOBAL && CheckLine(a,b)) return true;
    }
    return false;
}
// A comrade crossing the shot cancels this round, including its sound.
static bool clearLane(AActor *a)
{
    const double vx=a->target->x-a->x,vy=a->target->y-a->y;
    const double length=vx*vx+vy*vy;
    for(AActor::Iterator it=AActor::GetIterator();it.Next();){
        AActor *b=it;
        if(b==a || b->health<=0 || !role(b))continue;
        const double x=b->x-a->x,y=b->y-a->y,along=x*vx+y*vy;
        if(along<=0 || along>=length)continue;
        const double cross=x*vy-y*vx;
        if(cross*cross<length*double(b->radius)*b->radius)return false;
    }
    return true;
}
static bool fire(AActor *a)
{
    if(!a->target || a->target->health<=0 || !CheckLine(a,a->target)){
        trace(a,"blocked");return false;
    }
    if(!clearLane(a)){trace(a,"ally-block");return false;}
    trace(a,"shot");
    return true;
}
struct Cell {int x,y,steps;dirtype first;};
// Search a diamond of radius three (25 cells). Never activate a trigger
// speculatively. TryWalk alone commits movement to the first free cell.
static bool reposition(AActor *a,bool retreat)
{
    Cell queue[25]={{a->tilex,a->tiley,0,nodir}};
    int count=1,best=-10000;
    dirtype choice=nodir;
    bool found=false;
    const int dx=int(a->tilex)-a->target->tilex,dy=int(a->tiley)-a->target->tiley;
    for(int i=0;i<count;i++){
        const Cell c=queue[i];
        if(c.steps==3)continue;
        for(int d=0;d<8;d+=2){
            const int x=c.x+dirdeltax[d],y=c.y+dirdeltay[d];
            if(!map->IsValidTileCoordinate(x,y,0))continue;
            bool seen=false;
            for(int j=0;j<count;j++)if(queue[j].x==x && queue[j].y==y){seen=true;break;}
            if(seen)continue;
            MapSpot spot=map->GetSpot(x,y,0);
            if(spot->tile || !TrySpot(a,spot))continue;
            const int u=x-int(a->target->tilex),v=y-int(a->target->tiley);
            if(u*u+v*v<3)continue;
            Cell next={x,y,c.steps+1,c.steps?c.first:dirtype(d)};
            queue[count++]=next;
            const bool hidden=!CheckLineFrom010(x*TILEGLOBAL+TILEGLOBAL/2,
                                                y*TILEGLOBAL+TILEGLOBAL/2,a->target);
            const int lateral=abs(dx*v-dy*u);
            const int side=MIN<int>(30,6*lateral/MAX<int>(1,abs(dx)+abs(dy)));
            const int score=(hidden==retreat?120:0)+side-(hidden?36:4)*next.steps
                -abs(MAX<int>(abs(u),abs(v))-5);
            if(score>best){best=score;choice=next.first;found=hidden;}
        }
    }
    if(choice==nodir)return false;
    a->dir=choice;
    if(!TryWalk(a)){a->dir=nodir;return false;}
    if(retreat && found){
        // Finish the route even for slower guards. Prefer the closest shelter
        // each time so a symmetric pair of crates cannot cause oscillation.
        a->temp1=MAX<int>(a->temp1,30+(TILEGLOBAL/a->speed+1)*(a->movecount+1));
    }else if(retreat){
        a->movecount=0;
    }
    trace(a,found?"seek-cover":retreat?"shift":"flank");
    return true;
}
static bool think(AActor *a,const Frame *missile)
{
    const int kind=role(a);
    if(a->temp1<0){
        a->temp1=kind==3?90:kind==2?48:68;
        a->movecount=3;
        trace(a,"recover");
    }
    if(a->temp1>0)--a->temp1;
    if(!a->distance)a->dir=nodir;
    if(a->dir==nodir){
        const bool visible=CheckLine(a,a->target);
        a->hidden=!visible;
        if(a->temp1>0 && !visible){
            if(a->movecount>=0){
                trace(a,"in-cover");
                a->temp1=kind==2?16:30;
            }
            a->movecount=-1;
            return false;
        }
        const bool partner=visible && coverFire(a);
        if(visible && !a->temp1 && !partner && clearLane(a)){
            a->temp1=-1;
            trace(a,"aim");
            alert(a);
            a->SetState(missile);
            return true;
        }
        if(!a->temp1 && visible){
            trace(a,partner?"support":"clear-lane");
            a->temp1=24;
            a->movecount=1;
            reposition(a,false);
        }else if(a->temp1>0 && a->movecount>0){
            --a->movecount;
            reposition(a,true);
        }else if(!visible){
            SelectChaseDir(a);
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
