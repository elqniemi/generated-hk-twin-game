#pragma once
#include "ozone_design.hpp"

namespace ozone::design {
// Each shelf uses several profiles with a rolled foot, label, shoulder,
// neck and cap. The glass, liquor and foil take independent tints.
inline void bottle(Mesh&m,vec3 p,u32 key,int quality,bool premium=false){
 RNG r(key);
 constexpr u32 stock[]={0x385548,0x596f94,0x5e2a1a,0x945333,0x132424,0x9b6a2a,
                         0x7d2829,0x273b62,0xa5afa4,0x4c6037,0xcca55c,0x3e2318};
 constexpr u32 papers[]={0xe9dbc2,0xdfc79a,0xcac7be,0x2a2330,0x12141a,0x22334b,0xdec7b4};
 constexpr u32 caps[]={0x231e21,0xc18a46,0x312922,0x692a2a,0xd7cab0,0xb87943};
 float radius=r.range(.028f,.049f),h=r.range(.234f,.339f);
 int shape=r.i(4),sides=shape==1?4:quality>=2?8:6;
 float shoulder=(shape==1?.692f:shape==2?.532f:.634f)*h;
 float neck=radius*r.range(.31f,.43f);
 Paint foil{r.pick(caps),Brass},label{r.pick(papers)},fluid{r.pick(stock),Crystal,.164f};
 Paint liquid{fluid.c*1.19f,Crystal,.237f};
 Bench b(m,p,X);
 if(!quality&&!premium){
  b.box(0,shoulder*.5f,0,radius*1.73f,shoulder,radius*1.73f,fluid);
  b.box(0,(h+shoulder)*.5f,0,neck*2,h-shoulder,neck*2,foil);
  b.face(0,shoulder*.46f,radius*.896f,radius*1.36f,shoulder*.39f,label);
  return;
 }
 b.turn(p,Y,sides,{{0,radius*.879f,fluid},{.013f,radius,liquid},{shoulder,radius,fluid},
    {shoulder+h*.128f,neck,liquid},{h-.036f,neck,liquid},{h-.034f,neck+.002f,foil},
    {h,neck+.002f,foil},{h,0,foil}});
 float band=shoulder*r.range(.423f,.606f);
 b.turn(p,Y,sides,{{shoulder*.46f-band*.5f,radius+.001f,label},
                    {shoulder*.46f+band*.5f,radius+.001f,label}});
 if(!premium||quality<1)return;
 float y=shoulder*.46f,z=radius+.002f;
 m.circle(b.at(0,y+.014f,z),X*.013f,Y*.014f,foil,6);
 for(int j:{0,1,2})b.face(0,y-.007f-j*.006f,z,.036f-.005f*j,.003f,
                 label.c.x<.42f?Paint{0xf6e8ca}:Paint{0x272433});
}
inline void votive(Mesh&m,vec3 p,int quality){
 Bench b(m,p,X);
 int sides=quality>1?12:7;
 b.turn(p,Y,sides,{{0,.054f,bronze},{.014f,.057f,gold},{.089f,.061f,{0xde8737,Flame,.937f}},
            {.096f,.062f,gold},{.096f,.054f,gold},{.073f,.048f,{0xffc872,Flame,1.091f}},
            {.073f,0,{0xffda92,Flame,1.363f}}});
 b.turn(p,Y,6,{{.073f,.004f,{0xf3943b,Flame,2.1f}},{.091f,.012f,{0xffedb5,Flame,3.8f}},
                {.128f,0,{0xffd268,Flame,1.32f}}});
 m.light(p+Y*.154f,{.681f,.296f,.097f},1.63f);
}
inline void tumbler(Mesh&m,vec3 p,int kind,int quality,bool full){
 const u32 drinks[]={0xe5a93e,0xd17479,0x3eab89};
 Paint juice{drinks[kind],Crystal,.234f},clear{0xa9bbc0,Crystal,.079f};
 int sides=full?16:quality>1?10:7;
 float h=kind==1?.182f:kind==2?.161f:.126f;
 float neck=kind==1?.075f:kind==2?.043f:.047f;
 Bench b(m,p,X);
 b.turn(p,Y,sides,{{0,.043f,steel},{.009f,.044f,clear},{.011f,.039f,clear},
                    {kind==1?.091f:.016f,kind==1?.007f:.039f,clear},
                    {h-.015f,neck,juice},{h,neck,clear},{h,neck-.002f,steel},
                    {h-.013f,neck-.003f,juice},{h-.014f,0,juice}});
 if(!quality&&!full)return;
 vec3 top=p+Y*h;
 if(kind!=1)for(int j:{0,1,2}){
  vec3 d=forward(1.781f*j+.21f);
  m.box(top+d*.021f-Y*.006f,d,.026f,.027f,.023f,{0xb7d4da,Crystal});
 }
 if(kind==1){
  for(int j:{-1,1})b.oval(top+X*(.023f*j),Y,.017f,.016f,rgb(j<0?0xf9d1c5:0xb62043));
  m.rod(top-X*.092f+Y*.012f,top+X*.059f-Y*.002f,.002f,gold,5);
 }else{
  vec3 q=top+Z*(neck-.006f)+Y*.005f;
  m.circle(q,X*.029f,Y*.029f,kind==2?0x719632:0xea8437,12);
  m.circle(q+Z*.002f,X*.025f,Y*.025f,kind==2?0xd4e675:0xffdf7c,12);
  if(full)for(int j=0;j<7;j++){
   float t=float(j)*.8976f;
   vec3 d=X*cos(t)+Y*sin(t);
   m.bar(q+Z*.003f,q+Z*.003f+d*.024f,.001f,.002f,0xffedc4);
  }
  m.rod(top-X*.007f-Y*.017f,top-X*.054f+Y*.084f,.003f,steel,6);
 }
 if(full||kind==2)for(int j:{-1,0,1}){
  vec3 stem=top+vec3(.029f,0,-.013f);
  vec3 tip=stem+vec3(.019f*j,.049f-.009f*abs(j),.014f*j);
  vec3 mid=.5f*(stem+tip),v=unit(cross(tip-stem,Z))*.011f;
  m.tri(stem,mid-v,tip,0x478742);m.tri(stem,mid+v,tip,0x649b52);
 }
}
inline void shaker(Mesh&m,vec3 center,vec3 axis,int sides){
 Bench b(m,center,X);
 b.turn(center,axis,sides,{{-.122f,0,steel},{-.122f,.031f,steel},{-.109f,.035f,steel},
    {.027f,.047f,steel},{.031f,.049f,gold},{.037f,.047f,steel},{.071f,.04f,steel},
    {.083f,.024f,steel},{.113f,.024f,gold},{.113f,0,gold}});
}
inline void martini(Mesh&m,vec3 p,int sides){
 Bench b(m,p,X);
 b.turn(p,Y,sides,{{0,.038f,steel},{.007f,.004f,steel},{.113f,.003f,steel},
   {.166f,.057f,{0x90939f,Crystal}},{.166f,.054f,steel},{.115f,0,{0x717c83,Crystal}}});
}
} // namespace ozone::design
