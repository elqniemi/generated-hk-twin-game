#pragma once
#include "macchina_bar_geometry.hpp"

namespace macchina {
// Top of the leather, facing the bar (-Z). The third stool is pulled back.
inline constexpr array<vec3,5> barSeats{{
 {-2.18f,.79f,2.85f},{-1.64f,.79f,2.84f},{-1.12f,.79f,2.94f},
 {-.44f,.79f,2.85f},{.18f,.79f,2.85f}
}};

namespace bar_detail {
inline void stools(Mesh&m){
 constexpr float angles[]={-.09f,.055f,.38f,-.062f,.012f};
 constexpr u32 hide[]={0x5b3b2c,0x533529,0x613e2d,0x583a2b,0x56372b};
 for(int i=0;i<5;i++){
  vec3 p=at(barSeats[i],0),f=forward(angles[i]),r=rightOf(-f);
  // Clip the soft contact shadow at the edge of the stool zone.
  float clip=max(0.f,p.z+.34f-3.14f);
  contact(m,p-Z*(clip*.5f),.68f,.68f-clip);
  m.v[m.v.size()-4].uv.y=m.v[m.v.size()-3].uv.y=1-clip/.68f;
  // Shallow pressed pedestal, dark gasket, bright ferrule and stem.
  turn(m,p,Y,24,rubber,{{0,.186f},{.009f,.186f}});
  turn(m,p,Y,24,steel(0xb4aea6,.21f),{{.009f,.187f},{.013f,.187f},{.020f,.156f},{.036f,.039f},{.041f,.029f}});
  turn(m,p,Y,12,bright,{{.036f,.03f},{.067f,.03f},{.072f,.022f},{.618f,.022f}});
  turn(m,p,Y,12,gunmetal,{{.608f,.024f},{.62f,.024f}});
  turn(m,p,Y,12,steel(),{{.62f,.028f},{.669f,.028f},{.678f,.049f},{.682f,.09f}});
  vec3 a=p+Y*.307f,b=a+f*.149f;
  m.rod(a,b,.012f,steel(),8);
  drum(m,b-r*.15f,b+r*.15f,.011f,bright,10,true);
  turn(m,a,f,10,steel(),{{.017f,.019f},{.025f,.019f},{.035f,.012f}});
  for(float s:{-1.f,1.f})
   turn(m,b,r*s,10,gunmetal,{{.139f,.0115f},{.144f,.0115f}});
  turn(m,p,Y,24,gunmetal,{{.68f,.021f},{.68f,.179f}});
  turn(m,p,Y,24,steel(0xd0cdc6,.18f),{{.68f,.179f},{.685f,.186f},{.705f,.186f}});
  turn(m,p,Y,24,rubber,{{.705f,.187f},{.713f,.187f}});
  // Two separate leather sections meet at a darker welt. Tangents ease
  // into the top until the last ring, leaving a broad, shallow crown.
  auto start=m.v.size();
  turn(m,p,Y,36,{hide[i],74,.49f},{{.71f,.18f},{.715f,.193f},{.727f,.198f},{.759f,.198f}});
  turn(m,p,Y,36,{0x3e291f,74,.48f},{{.757f,.1985f},{.762f,.199f}});
  turn(m,p,Y,36,{hide[i],74,.43f},{{.762f,.198f},{.775f,.194f},{.785f,.178f},{.79f,.13f},{.79f,0}});
  // Small variations in the tension of the hide are limited to the
  // shoulder of the cushion. Keep the patron anchor and welt watertight.
  for(size_t j=start;j<m.v.size();j++){
   auto&v=m.v[j];
   vec3 radial=horiz(v.pos-p);
   float weight=smoothstep(.145f,.192f,length(radial))*smoothstep(.71f,.732f,v.pos.y);
   if(weight<=0)continue;
   float t=atan2(radial.x,radial.z)+i*.83f;
   float fold=cos(9*t)+.65f*cos(15*t+i);
   v.pos+=weight*(unit(radial)*(.00083f*fold)+Y*(.00069f*sin(7*t)));
   vec3 n=vec3(unpackSnorm4x8(v.normal));
   n+=out(unit(radial))*((.037f*sin(9*t)+.028f*sin(15*t+i))*weight);
   v.normal=packSnorm4x8(vec4(unit(n),0));
  }
 }
}
inline void driver(Mesh&m,vec3 p,bool bass){
 float r=bass?.232f:.139f;
 int n=bass?32:22;
 // The inset driver has a silver cast rim, flexible rolled surround,
 // recessed paper cone and a convex cloth dust cap.
 turn(m,p,Z,n,bass?gunmetal:steel(0xc9c3ba,.39f),{{0,r},{.022f,r},{.029f,.97f*r},{.029f,.882f*r}});
 turn(m,p,Z,n,rubber,{{.027f,.884f*r},{.038f,.85f*r},{.041f,.792f*r},{.033f,.74f*r}});
 turn(m,p,Z,n,{bass?0x423e3bu:0x383432u,76,.84f},{{.033f,.74f*r},{.016f,.55f*r},{.005f,.29f*r}});
 // Narrow ribs stiffen the woofer cone. Keep the central dust cap smooth.
 if(bass)for(int j=0;j<3;j++){
  float radius=r*(.57f+.052f*j),z=.016f+(.02f+.052f*j)*(.017f/.19f);
  turn(m,p,Z,n,{0x363432,76,.64f},{{z+.0014f,radius+.003f},{z+.0025f,radius},{z-.0009f,radius-.003f}});
 }
 turn(m,p,Z,n,{0x161618,76,.74f},{{.005f,.29f*r},{.011f,.273f*r},{.027f,.195f*r},{.034f,0}});
 for(int j=0;j<4;j++){
  float t=PI*(j*.5f+.25f);
  vec3 u=X*cos(t)+Y*sin(t),v=cross(Z,u);
  vec3 q=p+u*(bass?r:r*.944f)+Z*.031f;
  if(bass)m.box3(q,v*.032f,u*.056f,Z*.012f,enamel);
  disc(m,q+Z*(bass?.007f:0.f),Z,bass?.008f:.005f,bass?bright:rubber,6);
  if(bass)m.rect(q+Z*.008f,v*.01f,u*.002f,0x1d1b18);
 }
}
inline void speaker(Mesh&m,float side){
 // Matched left and right studio monitors with the horns to the outside.
 vec3 p(side*2.445f,2.194f,.451f),outside=X*side;
 m.block(p-Z*.209f,.821f,1.312f,.414f,0x181516);
 m.block(p-Z*.193f,.778f,1.259f,.384f,{0x4c3025,75,.39f});
 m.block(p-Z*.004f,.746f,1.196f,.008f,{0x2a507c,76,.78f});
 for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
  disc(m,p+vec3(.343f*a,.537f*b,.002f),Z,.007f,0x121a26,6);
 }
 driver(m,p-Y*.238f,true);
 driver(m,p+outside*.086f+Y*.166f,false);
 // Two flared bass reflex ports, inner shadow visible from oblique views.
 for(float y:{.067f,.251f}){
  vec3 a=p-outside*.258f+Y*y;
  turn(m,a,Z,16,lacquer(0x0d1523,.62f),{{.002f,.065f},{.011f,.062f},{.012f,.056f},{.003f,.047f}});
  disc(m,a+Z*.002f,Z,.049f,0x040608,16);
 }
 vec3 h=p+outside*.106f+Y*.413f;
 roundCase(m,h+Z*.024f,X,Y,.307f,.163f,.048f,.025f,enamel,2);
 m.rect(h+Z*.049f,X*.267f,Y*.128f,0x07080b);
 for(int j=-3;j<=3;j++){
  float edge=.088f-.008f*abs(j);
  m.block(h+vec3(0,j*.018f,edge*.5f+.024f),.282f,.007f,edge-.047f,lacquer(0x181b24,.42f));
 }
 vec3 t=p-outside*.12f+Y*.425f;
 drum(m,t,t+Z*.012f,.049f,enamel,16);
 disc(m,t+Z*.013f,Z,.036f,{0x11151c,72,.71f},16);
 m.block(t+Z*.016f,.012f,.089f,.006f,gunmetal);
 vec3 panel=p-outside*.122f+Y*.186f;
 m.block(panel+Z*.005f,.083f,.278f,.01f,0x101318);
 m.rect(panel+Y*.116f+Z*.011f,X*.078f,Y*.043f,ivory);
 print(m,panel+Y*.117f+Z*.013f,.016f,"MONITOR",0x21232a,.072f);
 for(int j=0;j<3;j++){
  vec3 q=panel+Y*(.056f-.077f*j)+Z*.012f;
  disc(m,q,Z,.025f,gunmetal,12);
  drum(m,q,q+Z*.015f,.018f,lacquer(0x131318,.54f),10);
  m.rect(q+Y*.01f+Z*.016f,X*.003f,Y*.012f,ivory);
  for(int k=-3;k<=3;k++){
   vec3 d=Y*cos(k*.55f)+X*sin(k*.55f);
   m.rect(q+d*.028f+Z*.001f,cross(d,Z)*.002f,d*.005f,0x948f81);
  }
  m.rect(q-Y*.031f,X*.054f,Y*.003f,0x9a9a94);
 }
}
}
}
