#pragma once
// Separate 015 infantry rig, sharing primitives with figura.h.
void infantry(int type,int phaseIndex,double a,double aim,double recoil,double fall){
 bool detailed=true;
 int f=phaseIndex<24?1:phaseIndex==30?13:phaseIndex==48?16:phaseIndex==49?17:0;
 bool officer=type==1,heavy=type==2,walk=f>=1&&f<=8,pain=f==16||f==17;
 int coat=officer?0xe4e3df:heavy?0x152fa6:0xb76c3d;
 int seam=officer?0x9e9ea6:heavy?0x101965:0x784226;
 int trim=officer?white:heavy?0x314acc:0xd08b53;

 tilt=fall*pi*.5;
 base=50*cos(tilt)+11*sin(tilt);
 double stride=walk?cos(a):0,bob=walk?-1.35*cos(2*a):0;
 double h=(heavy?3:0)+bob-(pain?3:0);
 double sway=walk?1.2*sin(a):pain?(f==16?3:-3):0;
 double width=heavy?12.7:10.3;
 V chest={sway,0,69+h};
 if(detailed){
  if(heavy){coat=0x14229c;trim=0x2538ae;width=14.;}
  if(officer){coat=0xeeeeef;trim=0xf6f6ff;}
  if(walk)chest.y+=1.7+.55*cos(2*a);
  chest.y-=recoil*1.9;
 }
 for(int s:{-1,1}){
  double x=s*(heavy?7:6),step=walk?stride*14*s:aim*5*s;
  double lift=walk?max(0.,-s*sin(a)*6):0;
  V hip={x*.79,0,49+bob*.45},knee={x+fall*s*3,2+step*.53+lift+fall*8,27+lift*.48};
  V foot={x+s*(aim*3+fall*6),step,5+lift};
  knee=joint(hip,foot,23,1);
  V bootTop=mix(foot,knee,.62);
  if(detailed){
   // Inner trouser seams, folded leather and a welt on the sole.
   limb(hip+V{s*5.8,0,0},knee+V{s*5.6,0,0},.8,seam);
   for(int j=0;j<3;j++)
    limb(foot+V{-3.,4.,.25+j*1.8},foot+V{3.,4.,.75+j*1.8},.6,gun);
   ell(foot+V{0,3,-2.8},5,8.35,.8,gun);
  }
  limb(hip,knee,6.6,coat,.94);ell(knee,5.3,5.6,5.1,coat);
  limb(knee,bootTop,5.4,seam);ell(bootTop+V{0,0,2},5.7,5.5,3.8,coat);
  for(int j=0;j<3;j++){
   V p=mix(knee,hip,.08+j*.12)+V{0,5,0};
   limb(p+V{-3,0,-.7},p+V{3,0,.7},.7,j==1?trim:seam);
  }
  limb(foot,bootTop,4.7,boot);
  ell(bootTop,5,5,1.8,ink);ell(bootTop+V{0,0,.6},4.9,5,1,gun);
  ell(foot+V{0,2,-1},4.8,8,4,boot);
  ell(foot+V{0,5,-1},4.7,6,3,boot);
  ell(foot+V{0,2,-3.6},5,9,1.25,ink);
  limb(foot+V{-2,4,2},bootTop+V{-2,4,-2},.64,gun);
  for(int j=0;j<2;j++)ell(foot+V{0,4,2.+j*2},3.4,1.1,.7,ink);
 }
 // Tunic, flared hem, collar, belts and cross strap.
 ell({0,0,49},width+1,7.6,9,coat);
 ell({0,0,44},width+1.6,8,3.7,coat);
 ell(chest+V{0,0,-8},width,7.9,17,coat);
 ell(chest,width+1,8.5,10,coat);
 ell(chest+V{0,0,5},width+3,7.6,5,coat);
 double beltDepth=detailed?8.3:width;
 if(detailed)ell({0,0,53},width,8.5,3.05,leather);
 else bar({0,0,51},{0,0,55},width,leather);
 ell({0,0,53},width+.6,beltDepth+.6,2.1,boot);
 bar({-2.,beltDepth,53},{2.,beltDepth,53},1.95,officer?gold:steel);
 bar({-1.,beltDepth+1.7,53},{1.,beltDepth+1.7,53},.87,leather);
 for(int s:{-1,1}){
  ell({s*8.,7,52},3.2,2.2,4.5,leather);
  ell({s*8.,8,54},3.2,2.1,1.8,boot);
  dot({s*8.,10,54},.65,brass);
  V pocket=chest+V{5.8*s,7,-2};
  ell(pocket,3.6,1.15,3.8,seam);
  ell(pocket+V{0,.4,0},3.3,1,3.5,coat);
  bar(pocket+V{-3,1,1},pocket+V{3,1,1},.8,trim);
  dot(pocket+V{0,1.5,.4},.62,officer?gold:steel);
  V ep=chest+V{9.*s,1,8};
  limb(ep+V{-3,0,0},ep+V{3,0,-s*.55},1.3,ink);
  for(int j=-1;j<2;j++)dot(ep+V{1.4*j,1,.25},.6,officer?gold:trim);
 }
 for(int j=0;j<5;j++)dot(chest+V{0,8.5,3.-j*3.4},.72,officer?gold:steel);
 for(int side:{-1,1}){
  V p=chest+V{-9,side*5.,8},q=chest+V{-1,side*9.,-3},r={8,side*8.,55};
  limb(p,q,1.84,boot);limb(q,r,1.84,boot);
  V b=mix(p,q,.5);
  bar(b+V{-1.4,side*1.6,-1},b+V{1.4,side*1.6,1},.64,brass);
 }
 bar(chest+V{0,0,6},chest+V{0,0,14},4,skin);
 ell(chest+V{0,0,9},7,6,3,ink);
 for(int s:{-1,1})limb(chest+V{6.*s,3,9},chest+V{2.*s,7,5},1.55,boot);
 if(detailed){
  for(int s:{-1,1}){
   V p=chest+V{6.*s,8,-2};
   for(int j=0;j<4;j++)dot(p+V{-2.4+j*1.5,1.0,-2.},.32,trim);
   limb(chest+V{2.*s,7,5},chest+V{3.9*s,7.2,7},.68,officer?gold:steel);
   for(int j=0;j<3;j++){
    V edge=chest+V{7.*s,5.6,-7.-j*2};
    limb(edge,edge+V{-4.*s,1.9,-1.2},.64,j==1?trim:seam);
   }
   for(int j=0;j<3;j++){
    V fold=chest+V{s*7.,-6.,1.-j*4};
    limb(fold,fold+V{-s*4.,-2.,-2.},.65,seam);
   }
   V tab=chest+V{(width+1)*s,4.,7.5};
   limb(tab,tab+V{-s*5.,0,1.5},1.06,boot);
   dot(tab+V{0,1,0},.62,officer?gold:steel);
  }
  if(officer){
    V pin=chest+V{6,8.6,3};
    for(int j=0;j<4;j++)bar(pin+V{j-2.,0,0},pin+V{j-2.,0,1.6},.53,j%2?red:gold);
  }
 }
 // Face with sculpted cheeks, brows, jaw, hair and individual highlights.
 V head=chest+V{-.55*sway,0,-bob*.52}+V{0,1.2+aim*2-recoil*2,18-aim*1.3};
 ell(head,7.1,7.2,9,skin);
 ell(head+V{0,-2,1.8},7.4,6.3,7.9,detailed && (heavy||officer)?0xf1ad44:officer?0xcd8033:leather);
 ell(head+V{0,3,-4},5.35,4.6,4.7,skin);
 for(int s:{-1,1}){
  ell(head+V{s*6.9,0,-1},1.4,1.45,2.6,skin);
  ell(head+V{s*3.6,5.7,-2.1},2,1.5,1.7,skin);
  V eye=head+V{s*2.85,6.7,.1};
  ell(eye,2.15,.84,1.16,shadow);
  if(!pain&&fall<.4){
   ell(eye+V{0,.66,0},1.45,.52,.62,cloth);
   dot(eye+V{-.22*s,1.08,0},.62,ink);
  }
  limb(eye+V{-1.8*s,.88,.62},eye+V{1.8*s,.1,1.5},.64,leather);
 }
 for(int side:{-1,1}){
  limb(head+V{1.8*side,7,-2.4}, head+V{3.2*side,6.6,-4.4},.35,shadow);
  ell(head+V{6.95*side,1,-1.2},.8,1,1.3,shadow);
 }
 ell(head+V{0,7,-.85},1.14,1.5,2.45,skin);
 ell(head+V{0,8,-2},1.5,1.2,.89,light);
 ell(head+V{0,7.6,-4.7},2.45,.44,pain?1.1:.48,lip);
 if(heavy&&!detailed)ell(head+V{0,7.6,-3.8},3.4,.75,.9,leather);
 ell(head+V{0,6.4,-6.5},2.5,1.22,1.3,skin);
 if(type==0){
  ell(head+V{0,-.3,4.5},8.8,9.3,7.4,0x64636a);
  ell(head+V{0,0,3.2},10,10.6,1.65,gun);
  ell(head+V{0,0,2.65},10.4,10.9,.8,boot);
  for(int s:{-1,1}){
   ell(head+V{s*7.7,-1,1},1.65,6,3.7,gun);
   dot(head+V{8.95*s,0,1},.7,steel);
   limb(head+V{s*6.7,2,-2},head+V{s*4.4,5,-6},.66,leather);
  }
 }else{
  int cap=heavy?0x10185d:0x192464;
  ell(head+V{0,-.6,6},8.4,9.1,4.8,cap);
  ell(head+V{0,1,7.7},officer?10:8.6,9.3,2.9,cap);
  ell(head+V{0,0,5.8},9,9.6,1.12,officer?red:0x273595);
  ell(head+V{0,4.3,3.4},8,7.4,1.37,ink);
  if(officer){ell(head+V{0,9,6},1.9,1,1.9,steel);dot(head+V{0,10,6},.85,gold);}
 }
 if(detailed){
  for(int s:{-1,1}){
   limb(head+V{3.7*s,5.7,-3},head+V{2.8*s,6.6,-4.5},.46,shadow);
   if(!pain && fall<.4)dot(head+V{2.85*s-.26,7.95,.36},.28,white);
  }
  if(type==0){
   ell(head+V{0,0,3.54},10.4,10.8,.46,steel);
   limb(head+V{-3,8.7,7},head+V{-6,6,9},.46,steel);
  }else if(!heavy){
   ell(head+V{0,1,7.7},10.25,9.65,2.95,0xe3e4ee);
   ell(head+V{0,1,9.1},10.02,9.58,1.9,0xd01812);
   ell(head+V{0,0,5.75},9.5,9.95,1.2,ink);
   bar(head+V{-3,9,6},head+V{3,9,6},.6,steel);
   dot(head+V{0,10,6},.98,white);
  }
 }
 // Articulated arms. The barrel is locked to the firing hand.
 V grip=chest+V{heavy?-6.:-13.,heavy?12.:3.,heavy?-9.:-22.};
 grip=mix(grip,chest+V{-1.6,heavy?16.:24.,11},aim)+V{0,-5*recoil,recoil*2};
 if(pain&&heavy)grip=grip+V{2,-1,5};
 if(fall>0)grip=grip+V{-19*fall,-9*fall,0};
 V axis=mix(heavy?V{1,.05,0}:V{.28,.6,-.85},V{0,1,.08*recoil},aim).unit();
 V muzzle=grip+axis*(heavy?22:11);
 V support=heavy?grip+axis*11+V{0,0,-1.7}:grip+V{3,0,-1};
 for(int s:{-1,1}){
  V shoulder=chest+V{(width+1.8)*s,-2.4*s*stride,4+.6*s*stride};
  V hand=chest+V{(width+4)*s,1-s*stride*12,-23+abs(stride)*2};
  if(heavy||aim||fall)hand=mix(hand,s<0?grip:support,heavy||fall||s<0?1.:min(1.,aim*1.65));
  if(pain&&!heavy)hand=chest+V{16.*s,10,2.+s*7};
  V elbow=mix(shoulder,hand,.49)+V{s*(2.5+aim*4),-2.5,-(heavy?8.:2.)-aim*3};
  if(walk&&!heavy)elbow=joint(shoulder,hand,15,-1)+V{s*1.6,0,0};
  ell(shoulder,5.3,6,5.6,coat);
  limb(shoulder,elbow,4.65,coat);
  ell(elbow,4.4,4.5,4.2,seam);
  limb(elbow,hand,4.1,coat);
  if(detailed){
   for(int j=0;j<3;j++){
    V c=mix(shoulder,elbow,.49+.125*j);
    limb(c+V{-2.6,4.,-.8},c+V{2.6,4.,.8},.58,j==1?trim:seam);
   }
  }
  V badge=mix(shoulder,elbow,.37)+V{s*4.,0,0};
  ell(badge,.9,2.85,3.8,seam);
  for(int j=0;j<2;j++)for(int b:{-1,1})
   limb(badge+V{s*.9,0,j*1.6-1.6},badge+V{s*.8,2.*b,j*1.6-.4},.42,trim);
  V cuff=mix(hand,elbow,.24);
  limb(cuff,mix(hand,elbow,.38),3.94,officer?gun:seam);
  limb(cuff,mix(hand,elbow,.27),3.99,trim);
  ell(hand,3.2,3.35,4.15,skin);
  for(int j=-1;j<=1;j++)limb(hand+V{-1.7,2.8,j*1.38},hand+V{1.7,2.8,j*1.38},.75,skin);
 }
 if(!heavy && !aim && !fall){
  V holster=chest+V{-10,6,-19};
  limb(holster,holster+V{-1,-1,-8},2.75,leather);
  limb(holster,holster+V{0,2,2},1.6,gun);
 }
 if(heavy||aim||fall){
  bar(grip,grip+V{0,0,3},1.9,boot);
  V top=grip+V{0,0,3},end=muzzle+V{0,0,3};
  bar(top-axis*(heavy?6:1),end,heavy?2.36:1.55,gun);
  if(heavy){
   bar(top+axis*7,top+axis*7+V{0,0,-9},1.9,ink);
   for(int j=0;j<5;j++)bar(end-axis*(j*1.45),end-axis*(j*1.45+.7),2.52,ink);
  }
  bar(end,end+axis*1.5,1.95,ink);
  bar(end+axis*1.51,end+axis*1.8,1.17,steel);
  bar(end+axis*1.81,end+axis*2,.77,ink);
  if(detailed){
   for(int j=0;j<4;j++){
    V serration=top+axis*(1.6*j);
    bar(serration+V{0,0,1.15},serration+V{0,0,2.1},.53,steel);
   }
   if(heavy)limb(top-axis*3,top-axis*10+V{0,0,-1.1},2.4,leather);
  }
  if(phaseIndex==30){
   V flash=end+axis*5;
   for(int j=0;j<9;j++)bar(flash,flash+V{cos(2*pi*j/9)*8,3,sin(2*pi*j/9)*8},1.22,red);
   dot(flash,5,gold);dot(flash+axis*3,3.9,white);
  }
 }
}
