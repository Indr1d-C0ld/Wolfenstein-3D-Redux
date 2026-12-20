#include "figura.h"
int main(int argc,char**argv){
 for(int type=0;type<3;type++)for(int f=0;f<24;f++)for(int i=0;i<16;i++){
  if(argc>1 && (i%2 || (f!=0&&f!=4&&f!=12&&f!=23)))continue;
  cs=cos(i*pi/8);sn=sin(i*pi/8);
  for(auto &row:depth)fill(row,row+N,-200.);
  soldier(type,f);
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   double d=depth[y][x];bool edge=false;
   for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++)
    if(y+j>=0&&y+j<N&&x+k>=0&&x+k<N&&depth[y+j][x+k]>d+4)edge=true;
   for(auto &c:rgb[y][x])c=d<-150?(edge?10:0):edge?c*.55:c;
  }
  fwrite(rgb,1,sizeof rgb,stdout);
 }
}
