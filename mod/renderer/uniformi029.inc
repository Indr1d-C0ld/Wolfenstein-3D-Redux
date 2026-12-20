// Remap only the fabric ramp, before ECWolf light attenuation.
const char *uniform=actor->GetClass()->GetName().GetChars();
int rank29=!stricmp(uniform,"Scout29")?1:!stricmp(uniform,"Major29")?2:!stricmp(uniform,"Chief29")?3:0;
BYTE shaded29[256];
if(rank29){
    static BYTE ramp[4][256];
    static bool ready[4]={};
    if(!ready[rank29]){
        for(int i=0;i<256;++i){
            const auto &c=GPalette.BaseColors[i];
            int r=c.r,g=c.g,b=c.b;
            BYTE v=i;
            if(rank29<3 && r==g && g==b && r>=96 && r<250)
                v=rank29==1?ColorMatcher.Pick(r,g*9/10,b*7/10):ColorMatcher.Pick(r*7/10,g*9/10,b);
            if(rank29==3 && b>r+36 && b>g+28)
                v=ColorMatcher.Pick(b*4/5,r/2,g/2);
            ramp[rank29][i]=v?v:i;
        }
        ready[rank29]=true;
    }
    for(int i=0;i<256;++i)shaded29[i]=colormap[ramp[rank29][i]];
    colormap=shaded29;
}
