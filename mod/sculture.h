#pragma once
// Orthographic pixel sprites. Local axes: right, towards viewer, up.
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace std;
struct V{
 double x,y,z;
 V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
 V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
 V operator*(double k)const{return {x*k,y*k,z*k};}
 double dot(V v)const{return x*v.x+y*v.y+z*v.z;}
 double len()const{return sqrt(dot(*this));}
 V unit()const{return *this*(1/len());}
};
const double pi=acos(-1);
double cs,sn,phase;
V rot(V p){return {cs*p.x-sn*p.y,sn*p.x+cs*p.y,p.z};}
constexpr int N=128*resolution;
double depth[N][N];
unsigned char rgb[N][N][3];
enum {iron=0x516075,black=0x202335,brass=0xe59039,gold=0xffc566,red=0xc63821,
 teal=0x148682,ice=0x79ffff,white=0xe1dcc4,steel=0xaac0c9,rust=0x86422a};
void tube(V a,V b,double r,int col,bool ball=false){
 a=rot(a);b=rot(b);
 V axis=(b-a).unit();
 double len=(b-a).len(),k=axis.y,A=1-k*k;
 for(int y=max(0,int(N-2-resolution*(max(a.z,b.z)+r)));y<=min(N-1,int(N-1-resolution*(min(a.z,b.z)-r)));y++)
 for(int x=max(0,int(N/2-1+resolution*(min(a.x,b.x)-r)));x<=min(N-1,int(N/2+resolution*(max(a.x,b.x)+r)));x++){
  V p={(x+.5)/resolution-64-a.x,0,(N-1.5-y)/resolution-a.z},n={};
  double h=p.dot(axis),t=-1000;
  if(ball){
   double d=r*r-p.dot(p);if(d<0)continue;
   t=sqrt(d);n=(p+V{0,t,0})*(1/r);
  }else{
   double B=h*k,disc=B*B-A*(p.dot(p)-h*h-r*r);
   if(disc>=0&&A>1e-8){
    double f=(B+sqrt(disc))/A,l=h+f*k;
    if(l>=0&&l<=len){t=f;n=(p+V{0,t,0}-axis*l)*(1/r);}
   }
   if(abs(k)>1e-8){
    double l=k>0?len:0,f=(l-h)/k;
    if(f>t&&(p+V{0,f,0}-axis*l).len()<=r){t=f;n=axis*(k>0?1:-1);}
   }
  }
  if(t+a.y<=depth[y][x])continue;
  depth[y][x]=t+a.y;
  double light=max(0.,n.dot({-.51,.53,.675})),spec=pow(max(0.,n.dot({-.29,.878,.38})),22);
  double shade=.39+.69*light+.16*max(0.,n.x)+.05*((x+y)&1);
  if(col==ice)shade=1.1;
  for(int j=0;j<3;j++)rgb[y][x][j]=clamp(int(((col>>(16-j*8))&255)*shade+spec*115+4),1,255);
 }
}
void orb(V p,double r,int c){tube(p,p+V{0,0,1},r,c,true);}
void pillar(double x,double y,double z,double h,double r,int c){tube({x,y,z},{x,y,z+h},r,c);}
void pump(){
 double f=sin(phase),g=cos(phase);
 pillar(0,0,0,5,46,black);pillar(0,0,5,3,45,brass);pillar(0,0,8,4,43,iron);
 for(int i=0;i<16;i++)pillar(39*cos(i*pi/8),39*sin(i*pi/8),12,2,2,steel);
 for(int i:{-1,1}){
  double x=24.*i,z=i<0?91:72;
  pillar(x,-6,12,z-12,16,teal);orb({x,-6,z},16,teal);
  for(double h:{14.,21.,z-9,z})pillar(x,-6,h,4,17.5,brass);
  pillar(x,-6,z+14,6,7,iron);
  tube({x,-6,z+20},{0,-6,z+20},5,brass);
  orb({x,-6,z+20},5,brass);
  for(int j:{-1,1})pillar(x+j*10,8,24,z-31,2,steel);
  pillar(x,10,26,z-36,4,black);pillar(x,10,27,(z-40)*(.62+i*.28*f),2.6,ice);
  for(double y:{-23.,23.}){pillar(x,y,12,16,6,iron);pillar(x,y,27,3,7,gold);}
 }
 pillar(0,-6,92,19,5,brass);
 for(double h:{93.,104.})pillar(0,-6,h,4,6,red);
 // Telescoping piston and crank linkage
 pillar(0,21,76,15,9,red);pillar(0,21,75,4,11,brass);
 pillar(0,21,64+8*f,16-8*f,4,steel);
 tube({0,21,84},{0,-6,84},6,iron);
 tube({0,21,64+8*f},{15*g,29,39+15*f},3.4,gold);
 for(int i=0;i<32;i++){
  double a=i*pi/16,b=a+pi/16;
  tube({24*cos(a),23,39+24*sin(a)},{24*cos(b),23,39+24*sin(b)},3.8,red);
  if(i%4==0)tube({0,23,39},{24*cos(a+phase),23,39+24*sin(a+phase)},2.3,brass);
 }
 // Counterweight, flywheel rim rivets and a colour index for rotation.
 for(int i=0;i<4;i++){
  double a=phase+i*pi/2;
  orb({24*cos(a),26,39+24*sin(a)},2.3,i==0?white:black);
 }
 tube({0,15,39},{0,32,39},7,black);tube({0,32,39},{0,34,39},5,steel);
 orb({15*g,29,39+15*f},4,red);
 tube({-24,8,86},{-24,17,86},13,black);tube({-24,17,86},{-24,19,86},11,white);
 tube({-24,20,86},{-24+7*f,20,93},1.4,red);orb({-24,21,86},2,black);
 for(int j=-3;j<=3;j++){
  double a=j*pi/6;
  orb({-24+9*sin(a),19.5,86+9*cos(a)},.95,black);
 }
 for(int j=0;j<4;j++)tube({27,-6,26.+j*10},{38,-4,26.+j*10},1.6,brass);
 for(int i=0;i<8;i++){
  double a=i*pi/4;
  tube({24,-23,54},{24+13*cos(a),-23,54+13*sin(a)},2,red);
  orb({24+13*cos(a),-23,54+13*sin(a)},3,brass);
 }
 tube({24,-10,54},{24,-26,54},5,steel);
}
