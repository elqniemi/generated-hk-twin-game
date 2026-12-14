#pragma once
#include "ozone_drinks.hpp"

namespace ozone::design {
// A rounded rectangular upholstery profile. Successive sections taper
// toward the seam, with a bowed fabric face and an inset strip of piping.
inline void cushion(Mesh&m,vec3 p,vec3 r,vec3 along,vec3 up,Paint finish,int quality){
 int steps=quality>=2?4:quality?3:2;
 int count=steps*4;
 vec3 x=unit(r),z=unit(along),y=unit(up);
 float radius=min(length(r),length(along))*.243f;
 u32 previous=0;
 bool start=true;
 auto ring=[&](float h,float size,float rise,vec3 colour){
  u32 base=m.v.size();
  for(int j=0;j<count;j++){
   int corner=j/steps;
   float t=(corner+float(j%steps)/float(steps-1))*(PI*.5f);
   vec3 curve=x*cos(t)+z*sin(t);
   vec3 foot=(r-x*radius)*(corner==0||corner==3?1.f:-1.f)
            +(along-z*radius)*(corner<2?1.f:-1.f);
   vec3 normal=unit(curve*(1.f-abs(rise))+y*rise);
   m.vertex(p+up*h+(foot+curve*radius)*size,normal,{float(j)/count,h},Paint(colour,finish.m));
   if(start)continue;
   int k=(j+1)%count;
   m.idx.insert(m.idx.end(),{previous+j,previous+k,base+k,previous+j,base+k,base+j});
  }
  previous=base;start=false;
 };
 auto cap=[&](float h,float s){
  u32 center=m.v.size();
  m.vertex(p+up*h,y*s,{},finish);
  for(int j=0;j<count;j++)m.idx.insert(m.idx.end(),{previous+j,previous+(j+1)%count,center});
 };
 vec3 c=finish.c;
 ring(-.817f,.887f,-.864f,c*.681f);cap(-.971f,-1);
 ring(-.592f,.988f,-.173f,c*.72f);
 ring(.494f,1,.131f,c*.814f);
 if(quality){
  ring(.622f,1.003f,.209f,c*1.082f);
  ring(.704f,.991f,.276f,c*.804f);
 }
 ring(.879f,.924f,.78f,c);cap(1,1);
}
inline void highChair(Mesh&m,vec2 p,vec2 aim,bool outside){
 Bench b(m,xyz(p),vec3(-aim.y,0,aim.x));
 Paint chair=outside?Paint{0xe0d4c3,Velvet}:ebony;
 for(float s:{-1.f,1.f}){
  for(float d:{-1.f,1.f}){
   auto base=b.at(s*.164f,.012f,d*.163f);
   m.rod(base,b.at(s*.143f,.674f,d*.124f),.012f,gold,7);
   b.box(s*.164f,.017f,d*.163f,.039f,.028f,.039f,black);
  }
  m.rod(b.at(s*.158f,.314f,-.162f),b.at(s*.158f,.314f,.162f),.011f,gold,7);
  m.rod(b.at(.158f,.314f,s*.159f),b.at(-.158f,.314f,s*.159f),.012f,gold,7);
  m.rod(b.at(s*.144f,.631f,-.131f),b.at(s*.144f,.631f,.131f),.016f,bronze,7);
 }
 b.turn(b.p,Y,6,{{.653f,0,bronze},{.653f,.191f,bronze},{.677f,.247f,gold},
    {.682f,.248f,chair},{.769f,.256f,chair},{.794f,.237f,chair},{.797f,0,chair}});
 auto shell=[&](int side,float h){
  return b.at(side*(.21f-.069f*h),.695f+.296f*h,.074f+.147f*h);
 };
 for(int side:{-1,1}){
  m.quad(b.at(0,.691f,.202f),shell(side,0),shell(side,1),b.at(0,1.019f,.253f),chair);
  m.rod(shell(side,1),b.at(0,1.019f,.253f),.009f,bronze,6);
  m.rod(shell(side,0),shell(side,1),.012f,chair,6);
 }
 shade(m,b.p,X*.726f,Z*.758f);
}
inline void orchid(Mesh&m,vec3 p,vec3 r){
 Bench b(m,p,r);
 b.turn(p,Y,10,{{0,.039f,black},{.028f,.047f,{0x64a6ac,Crystal}},
    {.091f,.035f,{0x548295,Crystal}},{.117f,.023f,{0x48677c,Crystal}},{.122f,.026f,gold}});
 for(float d:{-1.f,1.f}){
  vec3 flower=b.at(.062f*d,.288f+.074f*d,.028f);
  m.rod(p+Y*.078f,flower,.002f,0x495029,5);
  for(int j=0;j<5;j++){
   vec3 axis=unit(r*cos(j*1.257f)+Y*sin(j*1.257f)+b.n*.652f);
   b.oval(flower+axis*.018f,axis,.013f,.02f,rgb(j%2?0xe8a29e:0xf3dbd6),5);
  }
  b.oval(flower+b.n*.017f,b.n,.011f,.013f,rgb(0xe69725),5);
 }
}
inline void lowTable(Mesh&m,const Sofa&s,int i,int order,int quality){
 Bench b(m,xyz(s.table(i)),xyz(s.tangent()));
 if(s.outside){
  b.turn(b.p,Y,7,{{.009f,.253f,bronze},{.046f,.262f,gold},{.187f,.297f,pearl},
                          {.348f,.241f,pearl},{.405f,.281f,pearl},{.434f,.327f,bronze}});
 }else{
  b.turn(b.p,Y,quality?14:8,{{.007f,.253f,bronze},{.023f,.262f,gold},
               {.041f,.096f,black},{.069f,.043f,gold},{.393f,.032f,gold},{.427f,.174f,bronze}});
 }
 b.turn(b.p,Y,quality>1?16:10,{{.426f,.349f,bronze},{.439f,.367f,gold},
        {.458f,.371f,{0x5c4c48,Crystal}},{.463f,.366f,{0x342c36,Crystal}},
        {.463f,0,{0x342c36,Crystal}}});
 shade(m,b.p,X*.989f,Z*.989f);
 votive(m,b.at(.011f,.464f,.047f),quality);
 if((order+i)%3||s.outside){
  vec3 q=b.at(-.135f,.464f,-.164f);
  m.circle(q,X*.073f,Z*.073f,{0xbaa990,Wood},14);
  tumbler(m,q+Y*.003f,(order+i)%3,quality,false);
 }
 if(quality&&i==1&&(order%3==0||order%3==1))orchid(m,b.at(.161f,.464f,.093f),b.r);
 else{
  // Closed cloth menu and gold stamped title, facing the seat.
  vec3 q=b.at(.171f,.473f,-.115f);
  vec3 spine=b.n*.907f-b.r*.421f;
  m.box(q,out(spine),.116f,.016f,.209f,{0x603333,Hide});
  m.text(q+Y*.009f,out(spine),spine,.02f,"O Z O N E",{0xf6d8ad,LABEL,.37f},.093f);
 }
}
inline void lounge(Mesh&m,int quality,bool outside){
 seats([&](int i,vec2 p,vec2 aim,bool high){
  if(high&&(i>=firstOutside)==outside)highChair(m,p,aim,outside);
 });
 int seat=stools,order=0;
 for(auto&s:sofas){
  if(s.outside!=outside){seat+=s.count;order++;continue;}
  RNG r(92341u+order);
  Bench b(m,xyz(s.p),xyz(s.tangent()));
  float w=s.span();
  Paint hide=s.outside?Paint{0xebdac1,Velvet}:Paint{0x874732,Hide};
  b.box(0,.13f,0,w-.223f,.243f,.691f,bronze);
  b.box(0,.241f,0,w-.072f,.199f,.834f,hide);
  b.box(0,.129f,.381f,w-.224f,.021f,.037f,{0xe99453,PLAIN,.987f});
  b.box(0,.489f,-.374f,w-.073f,.706f,.158f,hide);
  if(s.outside){
   b.box(0,.482f,-.455f,w-.062f,.701f,.042f,{0x704f3c,Wood});
   b.box(0,.763f,-.476f,w-.038f,.032f,.028f,gold);
   for(int j=0;j<20;j++){
    float x=(j-9.5f)*.131f;
    b.box(x,.446f,-.482f,.036f,.546f,.018f,{0x9b7459,Wood});
   }
  }
  for(int j=0;j<s.count;j++,seat++){
   float x=(j+.5f-.5f*s.count)*.854f;
   cushion(m,b.at(x,.384f,.041f),b.r*.416f,b.n*.389f,Y*.078f,hide,quality);
   cushion(m,b.at(x,.636f,-.294f),b.r*.419f,Y*.234f-b.n*.023f,b.n*.129f+Y*.011f,hide,quality);
   if(occupied(seat)||!j||r.yes(.142f))continue;
   constexpr u32 colours[]={0x275389,0xffb429,0x8e2536,0xe9bb76,0xcf475f,0x448696,0x49346b};
   Paint cloth(r.pick(colours),Velvet);
   float twist=r.range(-.262f,.262f);
   vec3 d=b.r*cos(twist)+Y*sin(twist),u=Y*cos(twist)-b.r*sin(twist);
   cushion(m,b.at(x+r.range(-.261f,.227f),.65f,-.086f),
           d*.19f,u*.181f-b.n*.048f,b.n*.067f+u*.026f,cloth,quality);
  }
  for(float scale:{-1.f,1.f}){
   vec3 p=b.at(scale*(w*.5f-.051f),.473f,-.006f);
   cushion(m,p,b.n*.428f,Y*.184f,b.r*.079f,hide,quality);
  }
  shade(m,b.p,b.r*(w+.557f),b.n*1.586f,true);
  for(int i:{0,1})lowTable(m,s,i,order,quality);
  m.light(b.at(0,.823f,.563f),s.outside?vec3(.286f,.166f,.147f):vec3(.344f,.165f,.097f),2.52f);
  ++order;
 }
}
} // namespace ozone::design
