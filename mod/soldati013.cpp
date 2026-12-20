#include "figura.h"
// A-X map to the native state slots, Y/Z refine recoil and lowering.
// A second bank contains the eight intermediate phases of a walking cycle.
int main(){
 for(int type=0;type<3;type++)for(int f=0;f<34;f++)for(int i=0;i<16;i++){
  cs=cos(i*pi/8);sn=sin(i*pi/8);
  for(auto &row:depth)fill(row,row+N,-200.);
  int pose=f<24?f:f==24?14:f==25?15:f-25;
  soldier(type,pose,f>=26?.5:f>=24?1.:0.,true);
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   double d=depth[y][x];bool edge=false;
   for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++)
    if(y+j>=0&&y+j<N&&x+k>=0&&x+k<N&&depth[y+j][x+k]>d+4)edge=true;
   for(auto &c:rgb[y][x])c=d<-150?(edge?10:0):edge?c*.58:c;
  }
  if(fwrite(rgb,1,sizeof rgb,stdout)!=sizeof rgb)return 1;
 }
}
