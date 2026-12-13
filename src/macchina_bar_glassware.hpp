#pragma once
#include "macchina_bar_stock.hpp"

namespace macchina::bar_detail {
// Bench-top rotary evaporator at the payment end of the bar. The glass
// sections are separate from the opaque clamps, seals and inner liquid.
inline void bath(Mesh&m,vec3 p){
 Paint cream=lacquer(0xe4ddc6,.35f);
 contact(m,p,.558f,.463f);
 for(float s:{-1.f,1.f})for(float t:{-1.f,1.f})
  m.block(p+vec3(.164f*s,.008f,.134f*t),.042f,.016f,.038f,rubber);
 roundCase(m,p+Y*.125f,X,-Z,.435f,.351f,.22f,.032f,cream);
 roundCase(m,p+Y*.239f,X,-Z,.439f,.355f,.008f,.034f,steel(),2);
 disc(m,p+Y*.244f,Y,.159f,gunmetal,24);
 disc(m,p+Y*.245f,Y,.148f,{0x797d71,GLASS},24);
 turn(m,p,Y,24,bright,{{.242f,.163f},{.248f,.16f},{.248f,.151f},{.244f,.148f}});
 vec3 hand=p+vec3(.044f,.19f,.177f);
 roundCase(m,hand,X,Y,.122f,.053f,.007f,.025f,enamel,5);
 m.rect(hand+Z*.004f,X*.071f,Y*.019f,gunmetal);
 vec3 panel=p+vec3(0,.154f,-.176f);
 roundCase(m,panel,-X,Y,.279f,.096f,.009f,.016f,gunmetal,2);
 m.rect(panel-Z*.006f,-X*.144f,Y*.061f,0x101419);
 print(m,panel-Z*.008f,.031f,"40.0 °C",0xbce8e7,.122f,-X);
 for(float s:{-1.f,1.f}){
  vec3 a=panel+X*(s*.105f);
  drum(m,a,a-Z*.027f,.026f,enamel,14);
  m.rect(a-Z*.028f+Y*.016f,X*.003f,Y*.015f,ivory);
 }
}
inline void condenser(Mesh&m,vec3 hub){
 // Bulb below the condenser, with a circular meniscus and a ground neck.
 vec3 p=hub-Y*.206f;
 turn(m,p,Y,28,clearGlass(.19f),{{-.1f,0},{-.097f,.026f},{-.087f,.05f},{-.071f,.071f},
  {-.05f,.087f},{-.026f,.097f},{0,.1f},{.026f,.097f},{.05f,.087f},
  {.071f,.071f},{.087f,.05f},{.102f,.031f},{.173f,.024f}});
 turn(m,p,Y,18,{0xe1dcc5,73,.39f},{{-.096f,0},{-.087f,.039f},{-.066f,.069f},{-.06f,.074f},{-.06f,0}});
 turn(m,p,Y,18,lip,{{-.061f,.076f},{-.057f,.079f}});
 turn(m,p,Y,12,lip,{{.148f,.027f},{.159f,.03f},{.174f,.027f},{.192f,.02f}});
 turn(m,p,Y,12,gunmetal,{{.162f,.031f},{.173f,.031f}});
 // The transparent jacket is built around a continuous helix, rather
 // than stacked discs. Both tube ends turn in towards a central stem.
 vector<vec3> helix{hub+Y*.088f};
 for(int k=0;k<=132;k++){
  float angle=2*PI*k/12.f;
  helix.push_back(hub+Y*(.096f+.0247f*k/12.f)+forward(angle)*.041f);
 }
 helix.push_back(hub+Y*.39f);
 pipe(m,.008f,lip,helix,6);
 m.rod(hub+Y*.052f,hub+Y*.413f,.009f,lip,9);
 turn(m,hub,Y,16,clearGlass(.128f),{{-.023f,.019f},{.018f,.024f},{.052f,.05f},{.074f,.056f},
   {.392f,.056f},{.411f,.05f},{.421f,.022f}});
 for(float y:{.064f,.402f})
  turn(m,hub+Y*y,Y,16,lip,{{-.006f,.057f},{0,.059f},{.005f,.057f}});
 turn(m,hub,Y,16,lip,{{.412f,.024f},{.429f,.024f},{.435f,.017f},{.436f,0}});
 for(int j=0;j<2;j++){
  float y=.137f+j*.225f;
  pipe(m,.008f,lip,{hub+Y*y,hub+vec3(.066f,y,0),hub+vec3(.08f,y+.014f,0),hub+vec3(.08f,y+.032f,0)});
  drum(m,hub+vec3(.08f,y+.026f,0),hub+vec3(.08f,y+.038f,0),.013f,j?lacquer(0xc4375b):gunmetal,8);
  // A pair of clear coolant hoses returns behind the condenser to the
  // lift base. Keep the two lines either side of the glass clamp.
  float x=.026f+j*.031f;
  pipe(m,.005f,clearGlass(.34f),{hub+vec3(.08f,y+.037f,0),hub+vec3(.08f,y+.062f,-.004f),
    hub+vec3(.078f,y+.077f,-.026f),hub+vec3(x,y+.074f,-.077f),
    hub+vec3(x,y+.052f,-.11f),hub+vec3(x,y+.01f,-.128f),hub+vec3(x,-.506f,-.128f)},7);
  drum(m,hub+vec3(x,-.52f,-.128f),hub+vec3(x,-.496f,-.128f),.011f,gunmetal,8);
 }
 for(int j=0;j<8;j++)
  m.rect(hub+vec3(0,.191f+.023f*j,.057f),X*(j%2?.014f:.023f),Y*.002f,0x79706b);
 // Stopcock to the left of the glass fork.
 vec3 end=hub+vec3(-.119f,.074f,0);
 m.rod(hub,end,.012f,lip,9);
 m.rod(end-Y*.031f,end+Y*.03f,.008f,bright,8);
 m.bar(end+vec3(-.029f,.015f,0),end+vec3(.026f,.044f,0),.009f,.009f,ivory);
}
inline void rotary(Mesh&m){
 vec3 p(2.061f,serviceY,1.916f),hub=p+Y*.556f;
 vec3 axis=unit(vec3(.924f,-.383f,0)),up=cross(Z,axis);
 vec3 spindle=hub+axis*.17f,globe=hub+axis*.406f;
 bath(m,p+X*.386f);
 contact(m,p,.433f,.455f);
 roundCase(m,p+vec3(.014f,.012f,0),X,-Z,.31f,.342f,.024f,.024f,gunmetal,2);
 roundCase(m,p+vec3(.014f,.03f,0),X,-Z,.297f,.331f,.016f,.018f,satin,2);
 // Sliding lift column, tilt pivot and clamp ring.
 vec3 rail=p+vec3(.119f,0,-.116f);
 m.block(rail+Y*.328f,.067f,.59f,.067f,steel());
 m.rect(rail+vec3(0,.328f,.0345f),X*.022f,Y*.527f,gunmetal);
 m.block(rail+Y*.485f,.083f,.137f,.089f,enamel);
 drum(m,spindle-Z*.155f,spindle+Z*.058f,.047f,steel(),14,true);
 m.block(rail+vec3(-.071f,.417f,.008f),.116f,.018f,.038f,satin);
 drum(m,rail-X*.135f+Y*.417f,rail-X*.076f+Y*.417f,.017f,enamel,9,true);
 m.rod(p+vec3(-.057f,.036f,-.118f),p+vec3(-.057f,.804f,-.118f),.009f,bright,8);
 m.rod(p+vec3(-.057f,.737f,-.118f),p+vec3(0,.737f,-.055f),.01f,steel(),8);
 turn(m,hub,Y,16,gunmetal,{{.173f,.059f},{.19f,.059f}});
 // The lower cradle bears against the receiving flask below its equator.
 turn(m,p,Y,18,steel(),{{.254f,.06f},{.257f,.071f},{.265f,.072f},{.267f,.058f}});
 turn(m,p,Y,18,rubber,{{.265f,.062f},{.269f,.062f},{.269f,.058f}});
 m.bar(p+vec3(-.057f,.258f,-.118f),p+vec3(-.027f,.258f,-.061f),.015f,.013f,satin);
 drum(m,p+vec3(-.057f,.242f,-.118f),p+vec3(-.057f,.275f,-.118f),.016f,gunmetal,10);
 // Angled motor and seals. Its stator stands square to the drive axis.
 turn(m,hub,axis,14,lip,{{-.016f,.017f},{.087f,.021f}});
 drum(m,hub+axis*.079f,hub+axis*.252f,.049f,enamel,16,true);
 drum(m,hub+axis*.111f,hub+axis*.215f,.065f,steel(),16,true);
 roundCase(m,spindle+up*.068f,axis,up,.111f,.147f,.129f,.015f,lacquer(0xebe4cb));
 m.rect(spindle+up*.079f+Z*.066f,axis*.073f,up*.031f,gunmetal);
 print(m,spindle+up*.079f+Z*.068f,.018f,"120",0xd3f4dc,.061f,axis,up);
 turn(m,hub,axis,16,lip,{{.245f,.024f},{.254f,.033f},{.27f,.026f},{.284f,.026f}});
 // Frosted round flask, neck along the shaft, liquid surface level with
 // the worktop. Do not incline the meniscus with the rotating glass.
 turn(m,globe,axis,32,{0xf5f2d9,73,.37f},{{-.145f,.028f},{-.126f,.036f},{-.109f,.063f},
   {-.089f,.089f},{-.063f,.109f},{-.033f,.122f},{0,.126f},{.033f,.122f},{.063f,.109f},
   {.089f,.089f},{.109f,.063f},{.122f,.033f},{.126f,0}});
 turn(m,globe,Y,20,lacquer(0xe5ddb1,.29f),{{-.121f,0},{-.112f,.046f},{-.084f,.087f},{-.05f,.111f},{-.034f,.116f}});
 disc(m,globe-Y*.034f,Y,.116f,lacquer(0xf8efcd,.23f),20);
 condenser(m,hub);
}
}
