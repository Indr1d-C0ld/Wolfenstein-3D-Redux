namespace Battle {
#include "colors021.inc"
static void flash(){
    const State &s=state();
    if(!s.enabled)return;
    int age=9;
    for(int t:s.cases)if(t)age=std::min(age,t);
    if(age>6)return;
    // Palette remap before drawing the weapon. Each ray uses the visible
    // wall's projected height, and floor rows fade toward the horizon.
    for(int x=0;x<viewwidth;++x){
        const int half=std::max(1,wallheight[x]>>3);
        const int radial=100-std::abs(2*x-viewwidth)*67/viewwidth;
        for(int y=0;y<viewheight;++y){
            int d=std::abs(y-viewheight/2);
            int near=std::min(100,200*std::max(d,half)/viewheight);
            int level=std::min(7,((7-age)*radial*near+3900)/8000);
            auto &pix=vbuf[y*vbufPitch+x];
            if(level)pix=warm[level-1][pix];
        }
    }
    if(s.trace())printf("LIGHT021 %d\n",age);
}
static void overlay(){
    const State &s=state();
    if(!s.enabled)return;
    const int scale=std::max(1,viewwidth/360);
    auto point=[&](int x,int y,int c){
        if(x>=0 && x<viewwidth && y>=0 && y<viewheight)vbuf[y*vbufPitch+x]=c;
    };
    for(int i=0;i<12;++i){
        if(!s.cases[i])continue;
        double t=(s.cases[i]-1)/35.;
        double spin=(i+1)*1.3+11*t;
        int cx=int(viewwidth*(.58+.46*t)),cy=int(viewheight*(.84-(1.26+.09*(i%3))*t+1.68*t*t));
        double sn=sin(spin),cs=cos(spin);
        for(int a=-4*scale;a<=4*scale;++a)for(int b=-2*scale;b<=2*scale;++b){
            int x=int(a*cs+b*sn),y=int(-a*sn+b*cs);
            if(abs(x)>3*scale || abs(y)>scale)continue;
            int c=abs(y)==scale || x==3*scale?brass[0]:x<-2*scale?brass[3]:y<0?brass[2]:brass[1];
            point(cx+a,cy+b,c);
        }
        if(s.trace())printf("CASE021 %d %d\n",cx,cy);
    }
    if(!s.gun)return;
    // Lower right: magazine / loose reserve and reload progress.
    const int z=std::max(1,viewwidth/300);
    const int x0=viewwidth-37*z,y0=viewheight-15*z;
    auto box=[&](int x,int y,int w,int h,int c){
        for(int a=0;a<w*z;++a)for(int b=0;b<h*z;++b)point(x0+x*z+a,y0+y*z+b,c);
    };
    box(0,0,34,13,ink[0]);
    const unsigned glyph[]={31599,11415,29671,29647,23497,31183,31215,29257,31727,31695};
    auto digit=[&](int x,int v,int c){
        for(int i=0;i<15;i++)if(glyph[v%10]&(1<<(14-i)))box(x+i%3,2+i/3,1,1,c);
    };
    for(int j=0;j<3;j++){
        digit(10-4*j,s.loaded()/(j==0?1:j==1?10:100),s.reload?ink[2]:ink[1]);
        digit(29-4*j,s.spare()/(j==0?1:j==1?10:100),ink[3]);
    }
    for(int j=0;j<5;++j)box(18-j/2,2+j,1,1,ink[3]);
    box(2,9,30,2,brass[0]);
    box(2,9,s.reload?30*(s.duration()-s.reload)/s.duration():30*s.loaded()/s.capacity(s.gun),2,s.reload?ink[2]:ink[1]);
}
}
