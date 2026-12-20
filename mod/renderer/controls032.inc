namespace Grid32 {
static bool use(int p){
    auto &n=net();int k;
    auto s=n.find(p,k);if(!s||k==3)return false;
    if(n.held)return true;
    n.held=true;
    const char *sound="switches/normbutn";
    if(k==0){
        s->toggle();signal(s,"breaker");
    }else if(k==1){
        if(!s->live()){signal(s,"disconnected");sound="misc/do_nothing";}
        else{
            s->armed=s->armed?0:840;
            if(s->armed){n.lure=s->pos[3];sound="officina/radio";}
            signal(s,"lever");
        }
    }else if(s->steam){s->steam=0;signal(s,"closed");}
    else if(s->cool){signal(s,"cooldown");sound="misc/do_nothing";}
    else{s->steam=350;s->cool=700;sound="works/steam";signal(s,"valve");}
    PlaySoundLocGlobal(sound,((p%64)<<16)+32768,((p/64)<<16)+32768);
    return true;
}
// First opaque surface on the crosshair ray, only after ECWolf has spent a round.
static void bullet(AActor *a){
    if(!net().count)return;
    const double theta=a->angle*(6.283185307179586/4294967296.);
    double x=a->x/65536.,y=a->y/65536.,dx=cos(theta),dy=-sin(theta);
    int i=int(x),j=int(y),sx=dx<0?-1:1,sy=dy<0?-1:1;
    double stepX=1/std::max(1.e-10,fabs(dx)),stepY=1/std::max(1.e-10,fabs(dy));
    double tx=(sx>0?i+1-x:x-i)*stepX,ty=(sy>0?j+1-y:y-j)*stepY;
    while(std::min(tx,ty)<=12){
        if(tx<ty){i+=sx;tx+=stepX;}else{j+=sy;ty+=stepY;}
        if(i<0||i>=64||j<0||j>=64)return;
        auto spot=map->GetSpot(i,j,0);
        if(!spot->tile)continue;
        if((spot->tile->offsetHorizontal||spot->tile->offsetVertical)&&
           (spot->slideAmount[0]==65535||spot->slideAmount[1]==65535))continue;
        int k;auto s=net().find(i+j*64,k);
        if(s && !k && s->hits<2){
            if(++s->hits==2){
                if(!s->off)s->flash=28;
                s->isolate();
            }
            signal(s,"bullet");
            PlaySoundLocGlobal("works/arc",(i<<16)+32768,(j<<16)+32768);
        }
        return;
    }
}
}
