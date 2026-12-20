#include "figura.h"
// Coordinates in half texels. Orthographic camera, no image-plane rotation.
constexpr int petrol=0x007e80, hair=0xffcf26, grey=0x999899;
int k,f,ghostColor;
double a,run,aim,kick,fall;
void box(V c,double w,double d,double h,int col){
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
  V p=c+V{i*w*.62,j*d*.62,0};
  ell(p,w*.46,d*.46,h,col);
 }
}
void flare(V p,double r){
 for(int i=0;i<11;i++){
  double q=2*pi*i/11;
  bar(p,p+V{cos(q)*r,1.,sin(q)*r},1.5,red);
 }
 dot(p,r*.58,0xff7900);dot(p+V{0,r*.39,0},r*.38,hair);
 dot(p+V{0,r*.68,0},r*.2,white);
}
void cannon(V p,V v,double r,bool fire){
 V u={1,0,0},w=cross(v,u),end=p+v*19;
 bar(p-v*5,end,r,petrol);
 for(double t:{0.,4.,14.,17.})bar(p+v*t,p+v*(t+1.6),r+.7,0x06404b);
 for(int j=0;j<6;j++){
  double angle=pi*j/3+kick*.35;
  V offset=(u*cos(angle)+w*sin(angle))*r*.65;
  bar(end+offset-v*6,end+offset+v,r*.29,0x159497);
  bar(end+offset+v,end+offset+v*1.3,r*.19,ink);
 }
 bar(end,end+v*2,r*.24,ink);
 if(fire)flare(end+v*4,r*1.65);
}
void dog(){
 double g=sin(a),h=cos(a),leap=(f>=16&&f<24?sin((f-15)*pi/9):0)*19;
 V hip={0,-15,22+run*2*h+leap*.4},neck={0,13,26+run*2*g+leap};
 int fur=0xb06a36,saddle=0x473329;
 limb(hip,neck,9,fur,1.26);limb(hip+V{0,0,4},neck+V{0,0,5},8,saddle);
 for(int i=0;i<5;i++)limb(mix(hip,neck,i*.2)+V{-3,0,10},mix(hip,neck,i*.2)+V{2,-5,9},1.4,leather);
 V tail=hip;
 for(int i=1;i<=9;i++){
  V p=tail+V{sin(a+i*.33)*.95,-2.8,1.5-i*.45+g*.6};
  limb(tail,p,3.8-i*.3,i<7?saddle:ink);tail=p;
 }
 for(int s:{-1,1})for(int b:{-1,1}){
  V root=(b==1?neck:hip)+V{s*5.,0,-2};
  double q=a+(b==1?0:pi)+s*.65;
  V paw={s*6.,b*16.+run*10*cos(q)+b*aim*8,3+run*max(0.,sin(q))*8+(b==1?1.4:.22)*leap};
  V knee=mix(root,paw,.52)+V{0,-b*6.,2};
  limb(root,knee,b==1?4:5,fur);limb(knee,paw,2.4,fur);
  ell(paw,3.15,5,2.8,fur);
  for(int j=-1;j<2;j++)dot(paw+V{j*1.7,4,-.8},.75,ink);
 }
 V head=neck+V{0,7,9+aim*2};
 limb(neck,head,8,fur);ell(neck+V{0,3,4},9,8,3,boot);
 dot(neck+V{0,11,4},1.6,brass);
 ell(head,7.6,8,8,fur);
 for(int s:{-1,1}){
  V ear=head+V{5.*s,0,5};
  for(int i=0;i<10;i++)ell(ear+V{s*i*.25,0,i*.92},3.6-i*.32,2.7-i*.23,1.8,fur);
  limb(ear+V{0,2,1},ear+V{s*1.6,1.3,6},1.4,leather);
  ell(head+V{3.5*s,5,1},3,2.7,3,saddle);
  dot(head+V{3.6*s,7.5,1.5},1,gold);dot(head+V{3.6*s,8.1,1.5},.6,ink);
 }
 ell(head+V{0,9,-1},4.4,7,3.5,saddle);ell(head+V{0,15,0},3,2,2,ink);
 double jaw=2+aim*4+kick*2;
 limb(head+V{0,6,-3},head+V{0,13,-3-jaw},2.7,leather);
 for(int s:{-1,1})for(int j=0;j<3;j++)dot(head+V{2.8*s,9.+j*2,-3.3},.94,cloth);
 limb(head+V{0,9,-4},head+V{0,14,-2-jaw},1.5,red);
}
void ghost(){
 double z=4*sin(a);
 
 // Continuous mantle. Rotate the travelling hem waves with the body.
 for(int x=36;x<220;x++){
  double u=(x-127.5)/92,v=sqrt(max(0.,1-u*u));
  double q=atan2(v,u)-atan2(sn,cs);
  double hem=11+4*sin(6*q+a)+1.8*sin(q+a);
  for(int y=1;y<255-2*(hem+z);y++){
   double h=max(0.,((254.5-y)/2-74-z)/46);
   if(h>=v)continue;
   double d=46*sqrt(v*v-h*h);
   if(depth[y][x]>d)continue;
   depth[y][x]=d;
   double lum=.89+.11*d/46-.075*u+.07*h+.018*sin(6*q+a)-.025*(y-120)/135;
   for(int j=0;j<3;j++)rgb[y][x][j]=clamp(int(((ghostColor>>(16-8*j))&255)*lum+2),1,255);
  }
 }
 for(int s:{-1,1}){
  V p={22.*s,38,72+z};
  ell(p,16,10,16,0xffffff);
  dot(p+V{6*cos(a),9,4*sin(a)},5.6,ink);
 }
}
void face(V p){
 // Scale facial landmarks about the jaw, independently of armour width.
 double zoom=k==1?1.02:k==7?1.08:k==9?1.29:1.32;
 auto point=[&](V v){return p+(v-p)*zoom+V{0,0,2.5};};
 auto ell=[&](V v,double x,double y,double z,int c){::ell(point(v),x*zoom,y*zoom,z*zoom,c);};
 auto limb=[&](V v,V w,double r,int c){::limb(point(v),point(w),r*zoom,c);};
 auto dot=[&](V v,double r,int c){::dot(point(v),r*zoom,c);};
 bool mutant=k==1,blond=k==2||k==3,cap=k==5||k==6;
 int skin0=mutant?0xc1bebf:skin, locks=blond?hair:k==4?grey:leather;
 ell(p,8.7,8.4,10,skin0);ell(p+V{0,3,-4},7.8,6.6,6,skin0);
 if(k!=4)ell(p+V{0,-2,4},9.2,8.5,7,locks);
 for(int s:{-1,1}){
  ell(p+V{8.5*s,0,-1},1.6,2,3.1,skin0);
  if(blond)for(int j=0;j<5;j++)
   limb(p+V{1.6*j*s,3.,10.-j*.44},p+V{(1.6*j+.75)*s,7.-j*.5,6.-j*.5},1.25,j%2?gold:hair);
  limb(p+V{7.3*s,-4,4},p+V{7.8*s,0,k==3?-13.:-1.},2.1,locks);
  if(k==3)for(int j=0;j<5;j++)dot(p+V{9.*s,-1.,-5.-j*2.7},2.5,hair);
  if(!cap && k!=4)limb(p+V{7.*s,2,6},p+V{1.*s,7,6},2.4,locks);
  V eye=p+V{3.6*s,7.6,1};
  ell(eye,2.6,1.5,1.6,mutant?ink:shadow);
  ell(eye+V{0,1.2,0},1.9,.8,.89,mutant?0xff0000:cloth);
  dot(eye+V{0,1.8,.1},.74,mutant?red:ink);
  limb(eye+V{-s*2.1,1,.75},eye+V{2.2*s,0,2},.8,locks);
  limb(p+V{3.5*s,8,-2},p+V{5.*s,7,-5},.55,mutant?grey:shadow);
  if(k==4){ell(eye+V{0,1.9,0},3,.6,2.2,gun);ell(eye+V{0,2.4,0},2.6,.6,1.9,steel);}
 }
 ell(p+V{0,9,-1},1.7,1.8,2.9,skin0);
 ell(p+V{0,9,-5},3.7,.84,kick?2.:1.1,ink);
 ell(p+V{0,9.7,-4.7},2.7,.48,.56,white);
 if(k>=7)ell(p+V{0,9.5,-3.3},k>=7?1.95:5.,1,1.45,ink);
 if(cap){
  ell(p+V{0,0,8},12,11,5,k==5?grey:rust);
  ell(p+V{0,0,6},11,11,1.2,k==5?steel:0xff2010);
  ell(p+V{0,4,4},10,10,2,ink);dot(p+V{0,11,6},1.6,gold);
 }
}
void person(){
 bool twin=k==2||k==3,mech=k==8,robe=k==7,big=twin||mech;
 int suit[]={0,0x095709,0x070b95,0xf82b2b,0xd4d0c8,0xa7a7ac,0xad6535,0x211c22,petrol,0x7d4921};
 int col=suit[k],trim=mech?0x033c42:k==3?0xff3737:k==2?0x2226c4:col;
 double w=mech?31:twin?26:k==6?25:k==4?21:k==1?11:k==9?19:16;
 double bob=run*1.8*cos(2*a)-kick*1.7-(f>=32&&f<=33?6:0);
 V chest={f==32?-5.:f==33?5.:run*sin(a)*1.8,0,74+bob};
 for(int s:{-1,1}){
  double stride=run*s*cos(a),lift=run*max(0.,s*sin(a));
  V root={w*.54*s,0,46+bob};
  V foot={s*w*.56,15*stride,6+lift*9};
  V knee=mix(root,foot,.48)+V{0,4+lift*6,1};
  double r=w*.46;
  if(mech){
   box(mix(root,knee,.5),13,13,16,petrol);
   box(mix(knee,foot,.5),13,14,15,petrol);
   box(knee,13,15,5,0x054252);
   box(foot+V{0,3,1},14,17,6,petrol);
   for(int j:{-1,1})bar(foot+V{-10,j*9.,7},foot+V{10,j*9.,7},1.2,iron);
  }else if(!robe){
   limb(root,knee,r,col);limb(knee,foot,r*.85,big?trim:k==4?cloth:boot);
   ell(foot+V{0,3,0},r+1,r+5,6,big?col:boot);
   ell(foot+V{0,3,-4},r+1.4,r+5.4,2,ink);
   ell(knee,r+.7,r+1,6,trim);
   for(int j=0;j<3;j++)ell(mix(knee,foot,.22+j*.14),r*.96,r*.96,1.2,big?gun:leather);
  }
 }
 if(robe){
  for(int j=0;j<23;j++){
   double t=j*2*pi/23;
   limb(chest+V{11*cos(t),10*sin(t),4},{17*cos(t)+run*sin(a+t)*3,14*sin(t),5},3.7,j==5||j==7?0x6a0505:col);
  }
 }else{
  ell({0,0,48},w+1,w*.66,13,col);
  ell(chest+V{0,0,-11},w,w*.64,23,col);
  ell({0,0,54},w+1,w*.68,4,boot);
  box({0,w*.68,54},4,1,2.8,brass);
 }
 if(mech)box(chest,30,18,19,col);
 else ell(chest,w+2,w*.68,16,col);
 for(int s:{-1,1}){
  if(big){
   ell(chest+V{s*w*.46,9,2},w*.54,10,11,trim);
   for(int j=0;j<4;j++)for(int b:{-1,1})
    bar(chest+V{3.*s,18.*b,6.-j*3},chest+V{w*.78*s,18.*b,6.-j*3},.75,mech?gun:col);
   dot(chest+V{w*.78*s,9,11},2,steel);
  }else{
   limb(chest+V{10.*s,5,10},chest+V{2.*s,w*.68,-2},2.4,k==4?cloth:boot);
   for(int j=0;j<4;j++)dot(chest+V{2.*s,w*.64,1.-4*j},.87,gold);
  }
  if(!robe){
   V pouch={w*.63*s,w*.56,53};
   box(pouch,3.8,2,4,leather);
   ell(pouch+V{0,1.3,1},4,1.7,2,boot);dot(pouch+V{0,3,1},.68,brass);
   V lapel=chest+V{s*w*.46,w*.59,1};
   if(!big){
    box(lapel,3.7,1.4,3.9,col);
    bar(lapel+V{-3,1,1},lapel+V{3,1,1},.6,k==4?grey:gun);
    dot(lapel+V{0,2,0},.68,steel);
   }
   V pad=chest+V{s*w,0,9};
   ell(pad,6.6,7,2,big?gun:trim);
   for(int j=-1;j<2;j++)dot(pad+V{j*2.,5,1},.83,steel);
   if(big){
    for(int j=0;j<4;j++)dot(chest+V{s*w*.82,12.,5.-3*j},.87,steel);
    V pack=chest+V{s*w*.43,-w*.61,-3};
    box(pack,w*.36,4,12,gun);
    for(int j=-3;j<=3;j++)bar(pack+V{-5,-4,j*2.},pack+V{5,-4,j*2.},.64,ink);
   }
  }
  V shoulder=chest+V{w*s,0,4};
  double swing=run*10*s*cos(a);
  V hand=chest+V{s*(w+6),6-swing,-25};
  if(big||k==9)hand=chest+V{s*(w+6),10-swing*.45+aim*12-kick*4,-17+aim*18};
  if(k==4)hand=chest+V{s*13.,14+aim*(s<0?17.:0.)+kick*7,-7+aim*(s<0?20.:-4.)-kick*10};
  if(k==1)hand.z+=aim*22-kick*5;
  if(k==5||k==6)hand=chest+V{s*12.,18+aim*7,-9+aim*12};
  if(robe)hand=chest+V{s*50.,4,7+run*3*sin(a)+aim*3+kick*4};
  V elbow=mix(shoulder,hand,.5)+V{s*(robe?1.:5.),-5,robe?-2.:-6.};
  double r=big?10:k==6?8:5.7;
  limb(shoulder,elbow,r,col);ell(shoulder,r+1,r+1,r,trim);
  limb(elbow,hand,r*.91,twin?petrol:col);
  ell(hand,r*.75,r*.8,r*.8,big?gun:k==1?grey:skin);
  if(robe){
   for(int j=0;j<7;j++){
    V p=mix(shoulder,hand,j/6.);
    limb(p,p+V{0,0,-24.+2*j},4,j==6?brass:ink);
   }
  }
  if(!robe){
   for(int j=0;j<3;j++){
    V p=mix(elbow,hand,.23+j*.15);
    ell(p,r*.98,r*.99,1.2,big?gun:trim);
   }
   for(int j=-1;j<=1;j++)limb(hand+V{2.*j,3.,0},hand+V{2.*j,2.,-3},1.1,k==1?grey:big?boot:skin);
  }
  if(big||k==9){
   double q=(1-aim)*(mech?.28:1.04);
   cannon(hand,{0,cos(q),-sin(q)},mech?7.2:twin?7.:5.3,kick>.7);
   if(mech)cannon(hand+V{0,0,14},{0,cos(q),-sin(q)},6.7,kick>.7);
  }
  if(k==1){
   V knife=hand+V{0,2,-3};bar(hand,knife,1.7,leather);
   limb(knife,knife+V{0,3,-11},1.25,steel);
  }
  if(k==4&&s<0){
   V end=hand+V{0,8*aim,10*(1-aim)};
   bar(hand,end,1.65,steel);bar(end,end+V{0,4,3},.48,ink);
  }
 }
 if(robe){dot(chest+V{0,12,-2},4,red);if(kick)flare(chest+V{0,16,-2},9);}
 if(k==4){
  for(int j=1;j<=17;j++)dot(chest+V{10*sin(j*9.),11+sin(j)*1.5,-j*1.4},.62+j%3*.31,red);
 }
 if(k==1)cannon(chest+V{0,3,0},{0,1,0},3,kick>.7);
 if(k==5||k==6){
  V p=chest+V{-12,17,-6+aim*8};
  cannon(p,V{1-aim,.12+aim,-.5*(1-aim)}.unit(),4.4,kick>.7);
  if(k==6)cannon(p+V{29,0,3},{0,1,0},7,kick>.7);
 }
 if(twin||mech){
  // Separate breastplate and hip armour, recessed joints and brass fasteners.
  for(int side:{-1,1}){
   V plate=chest+V{side*w*.47,16.,1};
   box(plate,w*.46,4,9,col);
   bar(plate+V{-w*.36,4,6},plate+V{w*.36,4,6},.81,trim);
   for(int j=0;j<3;j++)
    bar(plate+V{-w*.33,4.,1.-j*2},plate+V{w*.33,4.,1.-j*2},.62,mech?ink:trim);
   for(int j:{-1,1})dot(plate+V{j*w*.34,4,5},.86,steel);
   V hip={side*w*.57,10.,44};
   ell(hip,w*.44,6,9,col);
  }
  ell({0,0,57},w+1,w*.72,6,boot);
  for(int j=-3;j<=3;j++)bar({j*4.,w*.69,54},{j*4.,w*.69,59},1.53,gun);
 }
 if(k==5||k==6||k==9){
  for(int j=0;j<20;j++){
   double v=j/19.;
   dot(chest+V{(v-.5)*w*1.52,w*.65*sqrt(1-pow((v-.5)*1.45,2))+1,10-v*22},2.1,boot);
  }
  for(int side:{-1,1})bar(chest+V{side*w*.63,4,10},chest+V{side*w,4,10},1.6,k==6?red:steel);
 }
 V head=chest+V{0,2,22};
 if(mech){
  bar(head+V{-14,6,15},head+V{14,6,15},2,steel);
  ell(head+V{0,-5,0},23,11,12,0x8a0000);
  for(int s:{-1,1})bar(head+V{s*14.,6,-8},head+V{s*14.,6,15},2,steel);
 }
 face(head);
}
int main(int argc,char**argv){
 if(argc!=3)return 1;
 k=atoi(argv[1]);ghostColor=atoi(argv[2]);
 for(f=0;f<(k>=10?8:k==1?35:32);f++)for(int i=0;i<16;i++){
  a=f*2*pi/(k>=10?8:16);run=f<16;
  aim=f>=16&&f<24?min(1.,(f-15)/4.):0;
  kick=f==20?1:f==21?.54:f==22?.24:f==23?.06:0;
  fall=f>=24&&f<32?(f-23)/8.:0;
  tilt=-fall*fall*1.52;base=50*(1-fall*fall)+fall*fall*(k==0?10:17);
  if(fall){
   tilt=fall*1.50;
   base=50*cos(tilt)+(k==0?43:(k==8?36:28))*sin(tilt);
  }
  cs=cos(i*pi/8);sn=sin(i*pi/8);
  for(auto &row:depth)fill(row,row+N,-200.);
  if(k==0)dog();else if(k>=10)ghost();else person();
  for(int y=0;y<N;y++)for(int x=0;x<N;x++){
   double d=depth[y][x];bool edge=false;
   for(int j=-1;j<=1;j++)for(int l=-1;l<=1;l++)
    if(y+j>=0&&y+j<N&&x+l>=0&&x+l<N&&depth[y+j][x+l]>d+5)edge=true;
   for(auto &c:rgb[y][x])c=d<-150?(edge?10:0):edge?c*.62:c;
  }
  if(fwrite(rgb,1,sizeof rgb,stdout)!=sizeof rgb)return 2;
 }
}
