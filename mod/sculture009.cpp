constexpr int resolution=2;
#include "sculture.h"
constexpr int blue=0x304493, enamel=0x087b84, ember=0xff4a12, bone=0xe7d5a5;
void pin(V c,double r,int color){
 tube(c,c+V{0,1.3,0},r,black);
 tube(c+V{0,1.3,0},c+V{0,2,0},r*.75,color);
}
void hose(V a,V b,V c,double radius,int accent){
 V last=a;
 for(int k=1;k<=18;k++){
  double u=k/18.,v=1-u;
  V next=a*(v*v)+b*(2*u*v)+c*(u*u);
  tube(last,next,radius,black);
  orb(next,radius+.15,k%3==0?accent:iron);
  last=next;
 }
}
void pressure(){
 pump();
 for(int s:{-1,1}){
  double x=24.*s;
  for(double z:{17.,s<0?83.:64.})
   for(int j=0;j<12;j++){
    double a=j*pi/6;
    orb({x+17.5*cos(a),-6+17.5*sin(a),z-1},1.2,steel);
   }
  for(int j=0;j<9;j++)tube({x+3,13,31.+3*j},{x+(j%4?5.:7.),13,31.+3*j},.48,white);
  hose({x,-19,36},{s*46.,-30,18},{s*14.,-30,12},2.1,brass);
 }
 for(int j=0;j<12;j++){
  double a=j*pi/6;
  orb({-24+12*cos(a),17,86+12*sin(a)},.86,gold);
 }
 for(int i=0;i<3;i++)pillar(17+i*7,-6,92,2,1.2,steel);
 tube({24,-7,68},{24,13,68},9,black);
 pin({24,13,68},8,brass);pin({24,15,68},6,black);
 tube({24,18,68},{24+4*cos(phase),18,68+4*sin(phase)},.85,ice);
 for(int j=0;j<5;j++)pin({-12.+j*6,42,6},1.2,steel);
}
void unit(bool heavy,int pose){
 // A-H gait, I-K sighting, L flash, M-P recovery, Q idle, R stagger, S-V collapse.
 double stride=pose<8?sin(phase):.18;
 double drop=clamp((pose-17)/4.,0.,1.);
 double aim=pose>=8&&pose<=15?min({1.,(pose-7)/3.,(16-pose)/4.}):0;
 double kick=pose==11?6:pose==12?3:0;
 double H=(heavy?69:73)+(pose<8?1.7*cos(2*phase):0)-drop*47-(pose==17?6:0);
 int coat=heavy?red:enamel,trim=heavy?brass:steel,eye=drop>.7?black:heavy?ember:ice;
 double spread=heavy?15:10;
 for(int i:{-1,1}){
  double x=spread*i,y=(heavy?12:17)*stride*i+16*drop;
  double z=pose<8?max(0.,(heavy?4:7)*i*cos(phase)):0;
  V ankle={x,y,z+9},knee={x+i*2,5+.6*y+14*drop,31+z-drop*19},hip={x*.72,0,H-16};
  // Armoured greaves, hydraulic struts and articulated toe caps.
  tube(hip,knee,heavy?10:7,iron);orb(knee,heavy?10:8,black);
  tube(knee,ankle,heavy?9:6,coat);
  tube(knee+V{i*6.,4,0},ankle+V{i*6.,4,1},1.7,steel);
  pin(knee+V{0,6,0},heavy?9:7,trim);
  pin(knee+V{0,8,0},4,iron);
  for(int j=-1;j<2;j++)pin(knee+V{j*2.,10,0},.8,white);
  pillar(x,y,z+7,5,heavy?10:7,black);pillar(x,y,z+11,2,heavy?10:7,trim);
  for(int j=0;j<4;j++){
   double a=6.-j*.9;
   tube({x-a,y+4*j,z+6},{x+a,y+4*j,z+6},5,j==3?iron:black);
   tube({x-6,y+4*j,z+2},{x+6,y+4*j,z+2},2,black);
  }
  for(int j=0;j<3;j++)tube({x-4,y+14,z+5.+j*2},{x+4,y+14,z+5.+j*2},.64,steel);
 }
 double R=heavy?20:14;
 pillar(0,0,H-22,30,R-3,black);
 for(int j=0;j<4;j++)pillar(0,0,H-20+j*4,2,R-2,iron);
 pillar(0,0,H-18,6,R+1,rust);
 for(int j=0;j<12;j++){
  double u=j*pi/6;
  pillar(R*cos(u),R*sin(u),H-19,7,3.8,j%3?iron:trim);
 }
 pin({0,R+2,H-15},5,trim);
 pillar(0,-2,H-9,24,R,coat);
 pillar(0,-2,H+10,4,R+1,trim);
 for(int s:{-1,1}){
  double x=s*(R-5);
  tube({x,10,H+13},{s*6.,R-1,H-9},3,black);
  for(int j=0;j<5;j++)orb({s*(6+(R-11)*j/4),R-1-(R-11)*j/4,H-7+j*4.5},1.3,trim);
  pillar(s*9,-R,H-9,29,heavy?8:5,heavy?rust:blue);
  for(double h:{-8.,1.,14.,19.})pillar(s*9,-R,H+h,2,heavy?8.5:5.5,trim);
  pillar(s*9,-R,H+21,heavy?8:4,3,black);
 }
 // Port authority crest, illuminated pressure indicator and vents.
 pin({0,R-1,H+5},7,trim);pin({0,R+1,H+5},5,black);
 for(int j=-1;j<=1;j++)tube({j*2.,R+4,H+3},{j*2.,R+4,H+6+(j==0?2:0)},.8,eye);
 for(int j=0;j<3;j++)tube({-5,R,H-7+j*2},{5,R,H-7+j*2},.78,steel);
 pillar(0,0,H+14,11,9,black);
 double h=H+30-6*drop;
 if(heavy){
  // Riveted furnace hood, single caged lens and twin breathing hoses.
  orb({0,0,h},15,rust);pillar(0,0,h-7,13,15,red);
  pillar(0,0,h+5,3,16,brass);pillar(0,0,h+8,3,12,iron);
  for(int j=0;j<12;j++)orb({15*cos(j*pi/6),15*sin(j*pi/6),h+6},1.2,white);
  pin({0,12,h},11,black);pin({0,14,h},9,brass);
  pin({0,16,h},7,black);pin({0,18,h},5,eye);
  if(drop<.7)orb({-1,21,h+1},aim>.7?3:1.6,white);
  for(int s:{-1,1}){
   hose({s*10.,10,h-6},{s*28.,28,h-19},{s*18.,4,H+7},2.5,brass);
   pillar(s*12,-17,H+10,23,4,iron);
   for(int j=0;j<4;j++)pillar(s*12,-17,H+20+j*4,2,4.7,black);
  }
 }else{
  // Streamlined hood and offset aerial. Three optical slits.
  orb({0,-1,h},12,blue);pillar(0,0,h-7,12,12,black);
  pillar(0,0,h+4,3,14,teal);
  for(int j=-1;j<=1;j++){
   tube({-8,11.,h+j*3},{8,11.,h+j*3},1.5,black);
   tube({-7,12.,h+j*3},{7,12.,h+j*3},.8,j?teal:eye);
  }
  tube({-12,0,h},{-17,-3,h+17},1,steel);orb({-17,-3,h+17},2,eye);
  for(int s:{-1,1}){
   tube({s*10.,0,h},{s*14.,0,h},5,trim);
   tube({s*14.,0,h},{s*15.,0,h},3,blue);
  }
  hose({12,-2,h-2},{26,-25,h},{9,-14,H+9},1.7,teal);
 }
 double lift=aim*16-7*drop;
 for(int s:{-1,1}){
  V shoulder={s*(R+5),0,H+8},elbow={s*(R+10),7-5*s*stride,H-10+lift*.55};
  double rr=heavy?13:9;
  orb(shoulder,rr,s==1?coat:trim);
  pillar(shoulder.x,0,H+6,3,rr+1,black);
  for(int j=-1;j<=1;j++)pin(shoulder+V{j*4.,rr-1,0},1.4,steel);
  tube(shoulder,elbow,rr*.6,iron);orb(elbow,rr*.64,black);
  V hand={s>0?11.:-3.,(s>0?18.:31.)-kick,H-7+lift};
  tube(elbow,hand,rr*.55,coat);orb(hand,6,black);
  for(int j=0;j<3;j++)orb(hand+V{0,4,j*2.-2},2.2,iron);
  if(heavy && s<0)hose(shoulder+V{0,-6,5},{-45,-9,H+16},{-11,-19,H-5},3,brass);
 }
 V a={11,11-kick,H-3+lift},b={-5,43-kick,H-8+lift+aim*5},v=(b-a).unit();
 tube(a,b,heavy?7:4,black);
 tube(a,a+v*18,heavy?8:5,iron);
 for(int j=0;j<5;j++)tube(a+v*(j*3+2),a+v*(j*3+3),heavy?8.6:5.6,trim);
 if(heavy){
  for(int j=0;j<3;j++){
   V shift={4*cos(j*2*pi/3),0,4*sin(j*2*pi/3)};
   tube(a+v*18+shift,b+shift,3,steel);pin(b+shift,2.7,black);
  }
 }else{
  tube(a+V{0,0,6},a+V{0,0,6}+v*13,2.6,black);
  orb(a+V{0,0,6}+v*13,1.9,ice);
  tube(b-v*5,b+v*5,3,steel);pin(b+v*5,2.5,black);
 }
 if(pose==11){
  V flash=b+v*7;
  for(int j=0;j<7;j++)tube(flash,flash+V{10*cos(j*2*pi/7),4,10*sin(j*2*pi/7)},1.4,gold);
  orb(flash,7,ember);orb(flash+v*4,5,white);
 }
}
int main(){
 for(int f=0;f<52;f++)for(int i=0;i<16;i++){
  cs=cos(i*pi/8);sn=sin(i*pi/8);phase=f*pi/4;
  for(auto &row:depth)fill(row,row+N,-200.);
  if(f<8)pressure();else unit(f<30,(f-8)%22);
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   double d=depth[y][x];bool edge=false;
   for(int j=-1;j<=1;j++)for(int k=-1;k<=1;k++)
    if(y+j>=0&&y+j<N&&x+k>=0&&x+k<N&&depth[y+j][x+k]>d+5)edge=true;
   double patina=1.-((x*43+y*67+x*y*3)%23==0?.14:0.);
   for(auto &c:rgb[y][x])c=d<-150?(edge?13:0):c*patina*(edge?.55:1.);
  }
  if(fwrite(rgb,1,sizeof rgb,stdout)!=sizeof rgb)return 1;
 }
}
