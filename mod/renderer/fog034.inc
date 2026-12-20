static void haze34(){
    auto a=players[0].mo;if(!a)return;
    int intensity=Grid32::density(a->tilex+64*a->tiley);
    if(!intensity)return;
    // ECWolf remaps some DAC entries at load. Match against the live framebuffer.
    static unsigned char veil[8][256];
    static bool ready=false;
    if(!ready){
        for(int k=0;k<8;k++)for(int i=0;i<256;i++){
            int best=999999;auto c=GPalette.BaseColors[i];
            if(c.r>195 && c.g>80 && c.b<145) {veil[k][i]=i;continue;}
            int grey=(c.r*3+c.g*5+c.b)/9;
            int r=(int(c.r)*(8-k)+(grey/3+64)*k)/8;
            int g=(int(c.g)*(8-k)+(grey/3+66)*k)/8;
            int b=(int(c.b)*(8-k)+(grey/3+70)*k)/8;
            for(int j=1;j<256;j++){
                auto p=GPalette.BaseColors[j];
                int d=(r-p.r)*(r-p.r)+(g-p.g)*(g-p.g)+(b-p.b)*(b-p.b);
                if(d<best){best=d;veil[k][i]=j;}
            }
        }
        ready=true;
    }
    int t=gamestate.TimeCount;
    for(int x=0;x<viewwidth;x+=3){
        int far=wallheight[x]<viewheight*3;
        for(int y=0;y<viewheight;y+=3){
            int u=(x+t/3)/12,v=(y+t)/12;
            int w=((u*17+v*13+(u^v)*9)&7);
            int k=std::min(7,(intensity*(far?6:4)+w*42)/350);
            if(!k)continue;
            for(int j=y;j<y+3&&j<viewheight;j++)for(int i=x;i<x+3&&i<viewwidth;i++){
                auto &pix=vbuf[j*vbufPitch+i];pix=veil[k][pix];
            }
        }
    }
}
