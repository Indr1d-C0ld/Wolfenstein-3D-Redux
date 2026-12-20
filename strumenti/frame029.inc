// Test-only: snapshot the indexed viewport near a live raid target.
if(const char *dir=getenv("MEL_FRAMES029")){
    const auto &m=Raid29::mission();
    static int last=-100;
    int tick=gamestate.TimeCount;
    if(m.floor && m.hp && gamestate.secretcount && (tick<last || tick-last>=12)){
        last=tick;
        char path[2048];snprintf(path,sizeof path,"%s/%d-%05d.ppm",dir,m.floor,tick);
        if(FILE *f=fopen(path,"wb")){
            fprintf(f,"P6\n%d %d\n255\n",viewwidth,viewheight);
            for(int y=0;y<viewheight;y++)for(int x=0;x<viewwidth;x++){
                const auto &c=GPalette.BaseColors[vbuf[y*vbufPitch+x]];
                putc(c.r,f);putc(c.g,f);putc(c.b,f);
            }
            fclose(f);
        }
    }
}
