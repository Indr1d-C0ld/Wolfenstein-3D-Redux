// Included from wl_draw.cpp after the renderer globals.
#include "w_wad.h"
#include "forge_light.h"
#include <cstdlib>
#include <cstring>
namespace Forge {
    bool active=false;
    uint8_t lux[size*size];
    static uint8_t flags[4096],blocked[4096];
    static int post=0,mode=0;
    static bool shadows=false;

    // Integer grid traversal from lamp centre to sub-tile sample.
    // Endpoints are both inside the grid. Block diagonal corner leaks.
    static bool visible(int x,int y,int u,int v) {
        int dx=2*u+1-(2*x+1)*density,dy=2*v+1-(2*y+1)*density;
        int sx=dx<0?-1:1,sy=dy<0?-1:1;
        int nx=abs(dy),ny=abs(dx),ix=nx,iy=ny;
        int tx=u/density,ty=v/density;
        while(x!=tx || y!=ty) {
            if (ix==iy && (blocked[64*y+x+sx] || blocked[64*(y+sy)+x])) return false;
            bool stepX=ix<=iy,stepY=iy<=ix;
            if(stepX){x+=sx;ix+=2*nx;}
            if(stepY){y+=sy;iy+=2*ny;}
            if(blocked[64*y+x]) return false;
        }
        return true;
    }

    static void bake() {
        memset(lux,0,sizeof lux);
        for(int p=0;p<4096;p++) {
            if(!flags[p] || flags[p]>2) continue;
            const int x=p%64,y=p/64,cx=x*density+8,cy=y*density+8;
            const int r=(flags[p]==1?7:5)*density;
            for(int j=MAX(0,cy-r); j<MIN(size,cy+r); ++j)
            for(int i=MAX(0,cx-r); i<MIN(size,cx+r); ++i) {
                if(blocked[(j/density)*64+i/density]) continue;
                const float dx=i+.5f-cx,dy=j+.5f-cy;
                float f=1-(dx*dx+dy*dy)/(r*r);
                if(f<=0) continue;
                int value=int((flags[p]==1?88:70)*f*f+.5f);
                uint8_t &out=lux[j*size+i];
                if(value<=out || (shadows && !visible(x,y,i,j))) continue;
                out=uint8_t(value);
            }
        }
    }

    static int begin() {
        static int marker=-2;
        const int current=map->GetMarketLumpNum();
        bool changed=marker!=current;
        if(changed) {
            marker=current;
            mode=0;
            const char *opt=getenv("MEL_GRAFICA");
            int lump=Wads.CheckNumForName("MELUX");
            if(opt && lump>=0 && mapwidth==64 && mapheight==64 && Wads.LumpLength(lump)==4104) {
                FMemLump data=Wads.ReadLump(lump);
                const uint8_t *bytes=static_cast<const uint8_t*>(data.GetMem());
                if(map->GetHeader().name.Len()==8 &&
                   !memcmp(bytes,map->GetHeader().name.GetChars(),8)) {
                    memcpy(flags,bytes+8,4096);
                    if(!strcmp(opt,"classica")) mode=1;
                    if(!strcmp(opt,"luce")) mode=2;
                    if(!strcmp(opt,"avanzata")) mode=3;
                    printf("Officina renderer: %s (%d)\n",opt,mode);
                }
            }
        }
        active=mode>=2;
        shadows=mode==3;
        post=0;
        if(active) {
            for(int p=0;p<4096;++p) {
                MapSpot s=map->GetSpot(p%64,p/64,0);
                bool closed=s->tile!=NULL;
                if(closed && (s->tile->offsetHorizontal || s->tile->offsetVertical))
                    closed=s->slideAmount[0]!=65535 && s->slideAmount[1]!=65535;
                if(blocked[p]!=closed){blocked[p]=closed;changed=true;}
            }
            if(changed) bake();
        }
        return mode;
    }
    static void wall() {
        post=0;
        if(!active || !tilehit || !tilehit->tile || tilehit->tile->offsetVertical || tilehit->tile->offsetHorizontal) return;
        int x=tilehit->GetX(),y=tilehit->GetY();
        if(unsigned(x)>=64 || unsigned(y)>=64 || flags[y*64+x]==255) return;
        // ScalePost flushes the previous ray. Save the hit with its column.
        post=sample(xintercept-(lastside==1?xtilestep*128:0),
                    yintercept-(lastside==0?ytilestep*128:0));
    }
}
