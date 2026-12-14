#pragma once
#include "macchina_car_marks.hpp"

namespace macchina::car_detail {

struct Wheel {
 vec3 c;
 float halfWidth,side;
 static constexpr int sectors=44;
 static constexpr float radius=.328f;
 Wheel(bool rear,float sign):c(rear?rearAxle:frontAxle,.332f,sign*(rear?.82f:.854f)),
                            halfWidth(rear?.19f:.156f),side(sign){}
 vec3 polar(float angle,float r,float z)const{
  vec3 p=c+vec3(r*cos(angle),r*sin(angle),side*z);
  p.y=max(p.y,.006f);
  return p;
 }
 void lathe(Mesh&m,const vector<vec2>&section,Paint paint,int steps=sectors)const{
  patch(m,steps,int(section.size())-1,paint,[&](int i,int j){
   return polar(turn*i/steps,section[j].x,section[j].y);
  },true,false,{turn*section.front().x,.2f});
 }
 // Each tire has an uninterrupted centre rib. The transverse channels
 // bend around the crown and meet eight narrow circumferential grooves.
 // Share edges with the groove strips, including the last sector at 2pi.
 void tread(Mesh&m)const{
  float shoulder=halfWidth-.027f,centre=.082f*halfWidth;
  // A continuous carcass closes the channels where the transverse cuts
  // run out into the longitudinal grooves.
  lathe(m,{{.32f,-shoulder-.001f},{.32f,shoulder+.001f}},rubber(0x0d0c0d));
  auto angle=[&](float t,float z){
   return turn*t/sectors+.142f*sq(1.f-abs(z)/shoulder);
  };
  auto point=[&](float t,float z,float r){
   float q=abs(z)/shoulder;
   return polar(angle(t,z),r-.005f*q*q*q*q,z);
  };
  for(int s:{-1,1}){
   float z0=centre;
   for(int band=0;band<4;band++){
    float z1=mix(centre,shoulder,(band+1)*.25f),z=z0+.0029f;
    patch(m,sectors,1,rubber(0x141214),[&](int i,int j){
     return point(i,(j?z:z0)*s,radius-.0016f);
    },true,false,{turn*radius,z-z0});
    // One indexed strip per band. Adjacent tread blocks share a recessed
    // edge, with the two shoulders of each block slightly rounded over.
    constexpr float angular[]={0,.042f,.958f};
    constexpr float bevel[]={0,-.078f,.078f};
    constexpr u32 hue[]={0x0b090b,0x2b2a2b,0x282728};
    for(int i=0;i<=3*sectors;i++){
     int k=i%3;
     float t=i/3+angular[k];
     u32 first=m.v.size();
     for(float u:{z,z1}){
      float a=angle(t,u)+bevel[k];
      vec3 n=normal(vec3(cos(a),sin(a),side*s*.13f*pow(u/shoulder,3.f)));
      vec3 p=point(t,u*s,radius-(k?0.f:.0021f));
      m.vertex(p,n,{turn*radius*t/sectors,u*s},rubber(hue[k]));
     }
     if(i)cell(m,first-2,first,first+1,first-1);
    }
    z0=z1;
   }
   float b=halfWidth;
   lathe(m,{{.323f,s*shoulder},{.320f,s*(b-.016f)},{.313f,s*(b-.009f)},
            {.303f,s*(b-.004f)},{.283f,s*b},{.247f,s*(b-.001f)},
            {.216f,s*(b-.006f)},{.197f,s*(b-.013f)},{.188f,s*(b-.021f)}},rubber());
  }
  patch(m,sectors,1,rubber(0x282729),[&](int i,int j){
   return point(i,j?centre:-centre,radius);
  },true,false,{turn*radius,2*centre});
 }
 void sidewall(Mesh&m,bool rear)const{
  float b=halfWidth;
  for(float r:{.222f,.306f}){
   float z=b-(r>.3f?.005f:.0046f);
   lathe(m,{{r-.002f,z},{r,z+.0017f},{r+.002f,z}},rubber(0x1e1d20));
  }
  auto arc=[=](float angle,float rr){
   return Map([=](float x,float y){return polar(angle-side*x/rr,rr+y,b+.0016f);});
  };
  // The exposed front has a buff stencil. The rear outer face carries
  // a much fainter moulded impression, with the brighter print inboard.
  auto mark=scaleMap(arc(PI*(rear?.563f:.535f),.259f),-.08f,0,.037f,.031f,.004f);
  Paint stencil(rear?0x4b4641:0x938b7c);
  decal(m,mark,stencil,{{0,0},{.324f,1},{.696f,1},{1.015f,0},{.718f,0},{.516f,.736f},{.296f,0}});
  strip(m,mark,stencil,.298f,.185f,.739f,.384f);
  decal(m,mark,stencil,{{.9f,1},{1.21f,1},{1.429f,.298f},{1.642f,1},
         {1.941f,1},{1.608f,0},{1.233f,0}});
  car_detail::arc(m,mark,stencil,{2.473f,.5f},{.547f,.517f},{.231f,.275f});
  decal(m,mark,stencil,{{3.111f,0},{3.111f,1},{3.434f,1},{3.862f,.452f},{3.862f,1},
        {4.165f,1},{4.165f,0},{3.854f,0},{3.417f,.551f},{3.417f,0}});
  label(m,arc(PI*1.535f,.259f),0,0,.123f,.023f,"AVON",0x3e3b39,.12f);
  auto inside=[=](float x,float y){return polar(PI*.628f+side*x/.26f,.26f+y,-b-.0012f);};
  label(m,inside,0,-.013f,.154f,.029f,"AVON",0x908571,.12f,4,2);
  label(m,arc(.16f,.251f),0,0,.137f,.012f,"RACING RADIAL",0x474342);
  label(m,arc(PI+.12f,.246f),0,0,.123f,.0095f,"FOR RACING ONLY",0x424041);
  strip(m,arc(PI+.12f,.258f),rubber(0x383639),-.042f,0,.042f,.003f,5);
  strip(m,arc(PI+.12f,.264f),rubber(0x383639),-.038f,0,.038f,.003f,5);
 }
 void wheelCentre(Mesh&m,bool rear,Mesh* upright=nullptr)const{
  float b=halfWidth,d=b-(rear?.112f:.058f);
  Paint rim(0x1e1c20,77,.36f),spoke(0x242226,77,.33f);
  lathe(m,{{.19f,b-.028f},{.192f,b-.014f},{.188f,b-.01f},{.181f,b-.01f},
           {.178f,b-.016f},{.174f,d},{.166f,d-.006f},{.158f,d-.007f},
           {.154f,d-.013f},{.152f,-b+.043f},{.181f,-b+.019f},{.191f,-b+.018f}},rim);
  lathe(m,{{.185f,b-.009f},{.1865f,b-.009f}},steel);
  vec3 n=Z*side,hub=c+n*d;
  disc(m,hub-n*.062f,.148f*X,.148f*side*Y,carbon(0x1c1b1b),32);
  lathe(m,{{.148f,d-.062f},{.148f,-b+.031f}},carbon(0x212124),28);
  disc(m,c-n*(b-.031f),.148f*X,-side*.148f*Y,carbon(),28);
  // Carbon brake disc behind the spokes, with a thin swept track, a
  // ventilated bell and a dark caliper tight against the inboard face.
  lathe(m,{{.085f,d-.061f},{.089f,d-.06f},{.136f,d-.06f},{.14f,d-.061f}},
        carbon(0x302d2e),28);
  for(int j=0;j<12;j++){
   float t=turn*j/12;
   vec3 radial(cos(t),sin(t),0),q=hub+radial*.106f-n*.059f;
   m.rect(q,(radial+cross(n,radial)*.65f)*.021f,cross(n,radial)*.003f,ink);
  }
  vec3 caliper=hub-.033f*n+X*.123f;
  panel(upright?*upright:m,caliper,X*side,Y,.052f,{{-.023f,-.062f},{.005f,-.058f},{.018f,-.028f},
    {.019f,.029f},{.003f,.075f},{-.026f,.069f},{-.033f,.042f},{-.033f,-.031f}},
    enamel(0x3e3734,.39f),carbon(),carbon());
  for(float y:{-.035f,.04f})stud(upright?*upright:m,caliper-X*.009f+Y*y+n*.001f,n,.006f,steel,6);
  for(int k=0;k<5;k++){
   float t=k*turn/5.f+.108f;
   vec3 r(cos(t),sin(t),0),u=side*cross(Z,r);
   // Flat brushed fronts, tapering into the recessed barrel.
   auto blade=[&](float a,float h,float z){return hub+r*a+u*h+n*z;};
   vector<vec3> outline;
   for(float s:{-1.f,1.f}){
    if(s>0)std::reverse(outline.begin(),outline.end());
    outline.push_back(blade(.033f,s*.026f,.017f));
    outline.push_back(blade(.065f,s*.018f,.015f));
    outline.push_back(blade(.132f,s*.013f,.003f));
    outline.push_back(blade(.166f,s*.027f,-.004f));
   }
   for(int j=0;j<3;j++)
    m.quad(outline[j],outline[j+1],outline[6-j],outline[7-j],spoke);
   for(int j=0;j<8;j++){
    auto a=outline[j],p=outline[(j+1)%8];
    m.quad(a,p,p-.025f*n,a-.025f*n,rim);
   }
   stud(m,hub+r*.044f+.022f*n,n,.005f,steel,6);
  }
  m.rod(hub-.02f*n,hub+n*.021f,.053f,rim,20);
  disc(m,hub+n*.021f,X*.053f,Y*side*.053f,rim,20);
  m.tube(hub+n*.022f,hub+n*.032f,.037f,.034f,{0xa59069,METAL},6);
  m.rod(hub+n*.032f,hub+n*.044f,.022f,steel,14);
  stud(m,hub+n*.044f,n,.022f,ink,14);
  stud(m,hub+n*.045f,n,.011f,carbon(),10);
  vec3 valve=polar(.34f,.169f,b-.022f);
  m.rod(valve-.024f*n,valve,.004f,steel,7);stud(m,valve,n,.004f,alloy,7);
  for(int j=-2;j<=2;j++){
   float t=(rear?.235f:PI)+.046f*j;
   vec3 a=polar(t,.173f,b-.023f),b0(cos(t),sin(t),0);
   m.box3(a,b0*.004f,cross(n,b0)*.0076f,n*.017f,{0xd7cab0,METAL});
  }
 }
 void build(Mesh&m,bool rear)const{
  m.block(at(c,.003f),.354f,.006f,halfWidth*2+.004f,carbon(0x332c28));
  m.pane(at(c,.0018f)-side*Z*.155f,X*.83f,-Z*.625f,shadow);
  tread(m);sidewall(m,rear);wheelCentre(m,rear);
 }
};

inline void suspension(Mesh&m,bool rear,float s,Mesh* rolling=nullptr){
 Wheel wheel(rear,s);
 const float x=wheel.c.x;
 vec3 n=Z*s;
 auto atSide=[=](float offset,float h,float z){return vec3(x+offset,h,z*s);};
 auto mount=[&](vec3 p,float radius){
  m.rod(p-.019f*n,p+n*.012f,radius,carbon(),10);
  stud(m,p+n*.012f,n,radius,steel,10);stud(m,p+n*.014f,n,radius*.54f,ink,6);
 };
 auto link=[&](vec3 a,vec3 b,float radius){
  m.rod(a,b,radius,carbon(),8);
  vec3 d=unit(b-a);
  m.rod(a+d*.009f,a+d*.042f,radius+.0017f,steel,8);
  m.rod(b-d*.028f,b,radius+.002f,steel,8);
 };
 float inner=rear?.18f:.20f,outer=rear?.648f:.725f;
 vec3 top=atSide(0,.419f,outer),low=atSide(0,.219f,outer);
 m.rod(low,top,.038f,{0x302d2b,METAL},10);
 m.rod(atSide(0,.332f,rear?.11f:.615f),atSide(0,.332f,outer+.06f),
       rear?.024f:.046f,{0x423e3d,METAL},12);
 for(int j=0;j<2;j++){
  float off=rear?(j?.17f:-.312f):(j?.295f:-.178f);
  vec3 a=atSide(off,.421f,inner),b=atSide(off,.224f,inner-.01f);
  if(rear&&j){a.y-=.031f;b.y-=.016f;}
  if(!rear&&!j)b.y=.278f;
  mount(a,.022f);mount(b,.019f);
  link(a,top,.0125f);link(b,low,.0135f);
 }
 vec3 p=atSide(rear?-.39f:.122f,rear?.443f:.562f,rear?.164f:.189f);
 mount(p,.024f);
 link(p,low-.04f*n,.014f);
 link(atSide(rear?.179f:-.17f,.366f,inner),atSide(rear?.076f:-.082f,.352f,outer),.0105f);
 hose(m,{atSide(-.163f,.365f,inner),atSide(-.181f,.384f,.37f),
         atSide(-.142f,.375f,.506f),top-.027f*X},.004f,0x19181b,5);
 // The forward-facing cooling scoop turns into the upright, inside
 // the tire's inner sidewall. Return its lip into a recessed dark throat.
 vec3 mouth=atSide(-.131f,.31f,outer-.055f);
 auto intake=[&](int i,float scale,float x){
  float t=turn*i/12;
  auto round=[](float v)->float{return copysign(pow(abs(v),.62f),v);};
  return mouth+X*x+Y*(.053f*scale*round(sin(t)))+n*(.032f*scale*round(cos(t)));
 };
 patch(m,12,3,carbon(),[&](int i,int j){
  vec3 a=intake(i,1,0),b=intake(i,.73f,.129f)+n*.06f;
  return mix(a,b,j/3.f)+.012f*Y*sin(PI*j/3);
 },true);
 patch(m,12,2,carbon(0x393638),[&](int i,int j){return intake(i,1.f-.093f*j,j*.002f);},true);
 patch(m,12,1,ink,[&](int i,int j){return intake(i,.814f,.004f+j*.018f);},true);
 disc(m,mouth+.022f*X,n*.028f,Y*.049f,ink,12);
 if(rolling){
  wheel.tread(*rolling);wheel.sidewall(*rolling,rear);wheel.wheelCentre(*rolling,rear,&m);
 }else wheel.build(m,rear);
}
} // namespace macchina::car_detail
