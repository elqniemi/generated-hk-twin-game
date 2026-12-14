#pragma once
#include "macchina_car_body.hpp"

namespace macchina::car_detail {

inline float softSquare(float t){return copysign(pow(abs(t),.57f),t);}
inline void mirror(Mesh&m,float s){
 vec3 n=s*Z;
 vec3 c(-.415f,.627f,.304f*s);
 vec3 r=unit(n+.21f*X),face=unit(X-.21f*n);
 auto rim=[&](int i,float scale,float depth){
  float t=turn*i/24;
  return c+face*depth+scale*(r*.056f*softSquare(cos(t))+Y*.032f*softSquare(sin(t)));
 };
 constexpr vec2 profile[]={{.06f,-.044f},{.4f,-.041f},{.69f,-.034f},{.883f,-.024f},
  {.964f,-.013f},{1,.002f},{.988f,.018f},{.931f,.024f},{.859f,.024f}};
 patch(m,24,8,white,[&](int i,int j){return rim(i,profile[j].x,profile[j].y);},true);
 stud(m,c-face*.044f,-face,.0035f,white);
 patch(m,24,1,rubber(),[&](int i,int j){return rim(i,.859f-.065f*j,.024f-.003f*j);},true);
 vector<vec2> edge;
 for(int k=0;k<24;k++){
  float t=turn*k/24;
  edge.push_back(vec2(.0446f*softSquare(cos(t)),.0256f*softSquare(sin(t))));
 }
 decal(m,plane(c+face*.021f,r,Y),{0x9caab2,GLASS},edge);
 vec3 base(-.398f,.506f,s*.254f);
 hose(m,{base-.006f*n,base+.009f*n,base+.024f*n+.012f*Y,base+.032f*n+.043f*Y,c-.024f*Y},.0051f,carbon(),8);
 stud(m,base+.004f*n,n,.012f,carbon());
 stud(m,base+.005f*n,n,.006f,steel,6);
}
inline void steering(Mesh&fixed,Mesh* turning=nullptr){
 vec3 p(-.425f,.582f,0),r=-Z,n=unit(X+.25f*Y),u=cross(n,r);
 auto local=[&](float x,float y,float depth){return p+x*r+y*u+n*depth;};
 Mesh&m=turning?*turning:fixed;
 fixed.rod(p-.183f*n,p,.025f,steel,12);
 fixed.rod(p-.079f*n,p,.044f,carbon(),16);
 fixed.box3(p-.094f*n+u*.036f,r*.244f,u*.133f,n*.058f,rubber(0x171719));
 fixed.box3(p-.062f*n+u*.066f,r*.149f,u*.045f,n*.01f,ink);
 fixed.rect(local(0,.067f,-.056f),r*.126f,u*.032f,{0x33403b,GLASS});
 // Keep the road car's working lamps inside the steering rim at eye level.
 for(int j=-4;j<=4;j++)stud(fixed,local(j*.012f,turning?.09f:.099f,-.061f),n,.0034f,
   j>2?0xa2221e:j>0?0xc1942a:0x326139,7);
 // The instrument panel is behind the thin three-spoke steering wheel.
 auto ring=[&](float t,int j){
  float a=turn*j/10;
  vec3 radial=r*cos(t)+u*sin(t);
  float thick=.015f+.0035f*pow(abs(cos(t)),8.f);
  return local(.13f*cos(t),.124f*sin(t),0)+thick*(radial*cos(a)+n*sin(a));
 };
 patch(m,48,10,rubber(0x1b191a),[&](int i,int j){return ring(turn*i/48,j);},true,true);
 patch(m,2,10,0x73706a,[&](int i,int j){
  return ring(PI*.5f+.04f*(i-1),j)+Y*.0009f;
 },false,true);
 vector<vec2> spoke={{-.128f,.042f},{-.099f,.017f},{-.052f,.015f},{-.027f,.035f},
   {.027f,.035f},{.052f,.015f},{.099f,.017f},{.128f,.042f},{.127f,-.012f},
   {.081f,-.012f},{.038f,-.028f},{.017f,-.076f},{.016f,-.12f},{-.016f,-.12f},
   {-.017f,-.076f},{-.038f,-.028f},{-.081f,-.012f},{-.127f,-.012f}};
 panel(m,p+n*.012f,r,u,.016f,spoke,carbon(0x28272a),steel,carbon());
 for(float s:{-1.f,1.f}){
  vec3 q=local(s*.098f,.022f,.012f);
  stud(m,q+n*.001f,n,.012f,steel,10);
  stud(m,q+n*.003f,n,.008f,enamel(s>0?0xbd2020:0xe9a630),10);
  m.bar(local(s*.084f,-.05f,-.029f),local(s*.087f,.053f,-.029f),.01f,.019f,steel);
 }
 for(int j=0;j<6;j++){
  float t=turn*j/6;
  stud(m,local(.026f*cos(t),.026f*sin(t),.013f),n,.004f,alloy,6);
 }
 stud(m,p+n*.014f,n,.016f,{0xc59335,METAL},16);
 stud(m,p+n*.015f,n,.007f,{0xe2ac48,METAL},10);
 label(m,plane(p+n*.0135f,r,u),0,-.048f,.029f,.0065f,"momo",0xe7be55);
}
inline void bucket(Mesh&m){
 // Seat centre line from the footwell through the seat pan to the
 // shoulder pads. Narrow the seat and lift the bolsters independently.
 constexpr vec4 points[]={
  {-.536f,.226f,.132f,.045f},{-.438f,.188f,.153f,.07f},{-.332f,.147f,.157f,.09f},
  {-.25f,.141f,.162f,.099f},{-.18f,.155f,.172f,.097f},{-.13f,.209f,.181f,.085f},
  {-.085f,.298f,.185f,.074f},{-.043f,.395f,.187f,.069f},{.011f,.487f,.188f,.052f},
  {.052f,.555f,.175f,.039f},{.07f,.597f,.143f,.026f},{.071f,.614f,.122f,.013f}};
 auto seat=[&](int i,float t){
  auto p=points[i];
  float roll=smoothstep(3.f,7.f,float(i)),rise=p.w*pow(abs(t),3.f);
  return vec3(p.x-rise*roll,p.y+rise*(1-roll),t*p.z);
 };
 m.block({.075f,.385f,0},.072f,.436f,.439f,carbon());
 m.block({-.182f,.113f,0},.69f,.056f,.384f,carbon());
 patch(m,11,16,rubber(0x29272b),[&](int i,int j){return seat(i,(j-8)/8.f);});
 for(float s:{-1.f,1.f}){
  vector<vec3> edge;
  for(int j=0;j<12;j++)edge.push_back(seat(j,s));
  hose(m,edge,.008f,carbon(),7);
  patch(m,11,1,carbon(),[&](int i,int j){
   vec3 p=seat(i,s);
   if(j)p+=vec3(.039f,-.102f,.008f*s);
   return p;
  });
  // Return the trailing sill to the fairing. The outer wall is continuous
  // down into the sidepod and across the rear of the seat.
  auto aft=[&](float t,float w){
   vec3 a=sillPoint(1,0,s);a.y=mix(a.y,.48f,w);
   vec3 b{.263f,.703f-.213f*w,s*(engineWidth(.263f,.703f-.213f*w)-.004f)};
   return mix(a,b,t)+vec3(.018f*sin(t*PI),-.011f*sin(t*PI),s*.022f*sin(t*PI));
  };
  patch(m,10,7,white,[&](int i,int j){return aft(i/10.f,j/7.f);});
  auto roll=[&](float t,float w){
   float angle=w*PI*.5f;
   vec3 outer=aft(t,0);
   vec3 inset=-s*.042f*(1.f-cos(angle))*Z+Y*(.013f*sin(angle));
   return outer+inset*mix(1.f,.26f,t);
  };
  patch(m,10,5,white,[&](int i,int j){return roll(i/10.f,j/5.f);});
  patch(m,10,6,white,[&](int i,int j){
   float t=i/10.f,w=j/6.f;
   vec3 a=roll(t,1),b=mix(vec3(.084f,.632f,s*.076f),vec3(.186f,.716f,s*.085f),t);
   return mix(a,b,w)+.005f*Y*sin(w*PI);
  });
  patch(m,7,3,carbon(),[&](int i,int j){
   vec3 a=roll(0,1),b(.084f,.632f,s*.076f);
   return mix(a,b,i/7.f)-Y*(j*.041f);
  });
  m.block({.112f,.364f,s*.171f},.106f,.389f,.107f,carbon());
  vector<vec3> strap={{-.206f,.197f,s*.017f},{-.161f,.215f,s*.052f},
   {-.099f,.317f,s*.076f},{-.053f,.413f,s*.084f},{.004f,.512f,s*.091f},
   {.038f,.591f,s*.091f},{.059f,.619f,s*.087f},{.114f,.593f,s*.085f}};
  patch(m,7,1,rubber(0x19181a),[&](int i,int j){return strap[i]+Z*(j-.5f)*.055f;});
  for(float z:{-.024f,.024f}){
   vector<vec3> stitch;
   for(auto p:strap)stitch.push_back(p+Z*z-.0009f*X+.0006f*Y);
   hose(m,stitch,.00075f,0x615f5a,4);
  }
  vec3 q=(strap[3]+strap[4])*.5f-X*.0015f,up=unit(strap[4]-strap[3]);
  auto badge=plane(q,up,Z);
  for(float t:{-1.f,1.f}){
   strip(m,badge,0xcac0a6,-.041f,t*.017f,.041f,t*.017f+.0017f);
   strip(m,badge,0xcac0a6,t*.041f,-.017f,t*.041f+.0017f,.017f);
  }
  label(m,badge,0,-.009f,.064f,.019f,"BOSS",0xe4ddca);
  vec3 adjuster=strap[2]-X*.003f;
  m.box3(adjuster,.064f*Z,up*.036f,.008f*unit(cross(Z,up)),steel);
  m.box3(adjuster-X*.005f,.049f*Z,up*.023f,.005f*unit(cross(Z,up)),rubber());
  m.bar({-.165f,.215f,s*.168f},{-.204f,.202f,0},.05f,.012f,rubber());
 }
 vec3 buckle(-.207f,.21f,0);
 m.rod(buckle-Y*.014f,buckle,.031f,steel,16);stud(m,buckle,Y,.031f,alloy);
 stud(m,buckle+.001f*Y,Y,.022f,enamel(0xa41f20),14);
 m.block(buckle+.004f*Y,.009f,.005f,.048f,steel);
 // The padded face has a shallow crown. Its continuous rounded return
 // extends into the white intake support on all four sides.
 auto cushion=[](float t,float depth,float scale){
  float v=softSquare(sin(t))*scale,z=softSquare(cos(t))*scale;
  return vec3(.083f+.051f*v+depth,.736f+.118f*v,(.087f-.012f*v)*z);
 };
 constexpr vec2 section[]={{.13f,-.016f},{.48f,-.013f},{.79f,-.008f},{.932f,-.003f},
                           {.984f,.003f},{1,.012f},{1,.027f},{.96f,.054f}};
 patch(m,32,7,rubber(0x1d1e23),[&](int i,int j){
  return cushion(i*turn/32,section[j].y,section[j].x);
 },true);
 vector<vec2> cap;
 for(int k=0;k<32;k++){
  vec3 p=cushion(k*turn/32,-.016f,.13f);
  cap.push_back({p.z,p.y-.736f});
 }
 decal(m,plane({.067f,.736f,0},Z,Y+X*(.051f/.118f)),rubber(0x1d1e23),cap);
 patch(m,32,1,carbon(),[&](int i,int j){return cushion(turn*i/32,.012f+.002f*j,1.005f);},true);
}
inline void cockpit(Mesh&m,Mesh* turning=nullptr){
 bucket(m);steering(m,turning);
 for(float s:{-1.f,1.f})mirror(m,s);
 // Nose pick-up and aerial ahead of the cockpit.
 auto probe=[&](float x,float h,float z){
  vec3 p(x,noseHeight(x,z),z);
  m.rod(p,p+.008f*Y,.009f,steel,8);stud(m,p+.008f*Y,Y,.009f,steel);
  m.rod(p+.007f*Y,p+h*Y,.0036f,ink,7);
  m.rod(p+h*Y,p+h*Y-.02f*X,.0043f,steel,8);
  stud(m,p+h*Y-.02f*X,-X,.0043f,ink,7);
 };
 probe(-1.922f,.042f,-.004f);probe(-2.264f,.021f,0);probe(-.88f,.029f,.033f);
}
} // namespace macchina::car_detail
