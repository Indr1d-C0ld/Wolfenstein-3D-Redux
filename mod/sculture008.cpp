constexpr int resolution=1;
#include "sculture.h"
void sentinel(int frame){
 bool walk=frame<8;
 double stride=walk?sin(phase):.35,bob=walk?2*cos(phase*2):0;
 double lift=walk?0:min({1.,(frame-7)/3.,(16-frame)/4.});
 double kick=frame==11?5:0,H=72+bob;
 for(int i:{-1,1}){
  double x=11.*i,y=16*stride*i,z=walk?max(0.,6*i*cos(phase)):0;
  V knee={x,5+y*.55,31+z},foot={x,y,9+z};
  tube({x*.82,0,55},knee,9,iron);orb(knee,9,black);
  orb(knee+V{0,5,0},6,brass);tube(knee,foot,7,teal);
  pillar(x,y,z+7,7,8,black);tube(foot,foot+V{0,9,0},7,black);
  tube({x-6,y+9,z+5},{x+6,y+9,z+5},4.8,black);
  tube({x-6,y+10,z+6},{x+6,y+10,z+6},3,iron);
  tube({x-7,y+13,z+2},{x+7,y+13,z+2},1.8,black);
  pillar(x,y,z+13,3,8.2,brass);
  tube(knee+V{-4,10,1},knee+V{4,10,1},1.4,black);
 }
 pillar(0,0,49,H-45,14,black);pillar(0,0,53,6,16,rust);
 pillar(0,-2,H-9,24,17,teal);pillar(0,-2,H+9,4,18,brass);
 for(int i:{-1,1}){
  pillar(8*i,-18,H-11,28,5,iron);pillar(8*i,-18,H+9,4,5.5,red);
  orb({i*11.,12,55},5,rust);
  pillar(7*i,13,51,8,4,iron);
  pillar(7*i,13,57,2,4,steel);
  tube({13.*i,10,H-2},{11.*i,11,H+11},2,brass);
 }
 for(int j=0;j<3;j++)tube({-8,15,H-6+j*4},{8,15,H-6+j*4},1.4,steel);
 pillar(0,0,H+13,11,8,black);
 orb({0,0,H+30},14,brass);pillar(0,0,H+24,10,14,black);
 pillar(0,0,H+34,3,15,gold);
 for(int i:{-1,1}){
  tube({12.*i,0,H+29},{16.*i,0,H+29},6,black);
  tube({16.*i,0,H+29},{17.*i,0,H+29},4,teal);
 }
 pillar(0,0,H+35,2,15,iron);
 tube({-4,13,H+22},{4,13,H+22},2,iron);
 tube({-7,13,H+29},{7,13,H+29},2,ice);
 for(int i:{-1,1}){
  V shoulder={19.*i,0,H+9},elbow={23.*i,5-6*i*stride,H-10+12*lift};
  orb(shoulder,10,i<0?red:brass);
  orb(shoulder+V{0,9,0},3,iron);orb(shoulder+V{0,11,0},1.6,white);tube(shoulder,elbow,6,iron);orb(elbow,7,black);
  V hand={i>0?9.:1.,(i>0?17.:31.)-kick,H-6+17*lift};
  tube(elbow,hand,6,teal);orb(hand,6,black);
 }
 V a={10,10-kick,H-2+17*lift},b={-4,44-kick,H-7+22*lift};
 tube(a,b,5,black);tube(a,a+(b-a)*.64,6,iron);
 tube(b,b+(b-a)*.13,5,steel);
 tube(b+(b-a)*.13,b+(b-a)*.15,3,black);
 for(int j=0;j<4;j++)orb(a+(b-a)*(.3+j*.1)+V{0,0,5},1.4,brass);
 if(frame==11){orb(b+(b-a)*.3,8,gold);orb(b+(b-a)*.42,5,white);}
}
int main(){
 for(int f=0;f<24;f++)for(int i=0;i<8;i++){
  cs=cos(i*pi/4);sn=sin(i*pi/4);phase=f*pi/4;
  for(auto &row:depth)fill(row,row+N,-200.);
  if(f<8)pump();else sentinel(f-8);
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   double d=depth[y][x];bool edge=false;
   for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++)
    if(y+j>=0&&y+j<N&&x+k>=0&&x+k<N&&depth[y+j][x+k]>d+8)edge=true;
   for(auto &c:rgb[y][x])c=d<-150?(edge?13:0):edge?c*.61:c;
  }
  fwrite(rgb,1,sizeof rgb,stdout);
 }
}
