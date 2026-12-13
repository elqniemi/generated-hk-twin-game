#pragma once
#include "macchina_car_marks.hpp"
#include "macchina_car_aero.hpp"
#include "macchina_car_body.hpp"

namespace macchina::car_detail {
inline void noseMarks(Mesh&m){
 auto map=[](float lift){
  return Map([=](float z,float x){return vec3(x,noseHeight(x,z)+lift,z);});
 };
 auto a=map(.0025f),b=map(.0039f);
 eight(m,a,b,0,-1.745f,.147f,.186f,red);
 shell(m,map(.0027f),map(.004f),0,-2.023f,.122f,.104f);
 shellWord(m,a,0,-2.075f,.114f,.033f);
 label(m,a,0,-2.121f,.107f,.017f,"BOSS");
 label(m,a,0,-2.144f,.082f,.008f,"HUGO BOSS");
 arc(m,a,ink,{0,-2.195f},{.047f,.022f},{.045f,.020f});
 label(m,b,0,-2.202f,.056f,.015f,"Ford",0x18181a,.31f);
 mclaren(m,a,0,-1.319f,.275f,.044f);
}
inline float wallZ(float x,float y){
 // Intersect a horizontal line with the curved side of the radiator.
 // The stations move forward as the flank turns under the chassis.
 auto sideAt=[&](PodStation a){
  float t=clamp((a.height-.043f-y)/(a.height-.156f),0.f,1.f);
  return vec2(mix(a.x,a.bottom,t),a.w-.011f*t*t);
 };
 auto a=sideAt(pods[0]);
 for(int i=1;i<=13;i++){
  auto b=sideAt(pods[i]);
  if(x<=b.x)return mix(a.y,b.y,(x-a.x)/(b.x-a.x));
  a=b;
 }
 return a.y;
}
inline void sideMarks(Mesh&m,float s){
 auto wall=[=](float lift){
  return Map([=](float u,float v){
   float x=.225f+s*u;
   return vec3(x,v,s*(wallZ(x,v)+lift));
  });
 };
 shell(m,wall(.0028f),wall(.0043f),0,.278f,.163f,.149f);
 shellWord(m,wall(.0032f),0,.15f,.396f,.107f);
 auto shoulderMap=[=](float x,float v){
  float u=.30f+s*x,t=clamp(v/.04f,0.f,PI*.5f);
  float h=.508f-(u-.304f)*.018f;
  float y=h-.043f+.046f*sin(t),z=wallZ(u,.441f)-.043f+.046f*cos(t);
  if(v>.063f)z-=v-.063f;
  return vec3(u,y,s*z);
 };
 label(m,shoulderMap,0,.022f,.313f,.039f,"COURTAULDS",0x111114,0,2,6);
 // The same woven C motif appears above the name and on the turning vane.
 auto motif=[&](const Map&f){
  decal(m,f,ink,{{0,1},{.429f,.66f},{0,.66f}});
  decal(m,f,ink,{{0,.323f},{.307f,.589f},{.613f,.669f},{1,1},
   {1,.673f},{.76f,.621f},{.501f,.368f}});
  arc(m,f,ink,{1,.253f},{.461f,.267f},{.237f,.115f},PI*.5f,PI*1.5f,15);
 };
 motif(scaleMap(shoulderMap,-.026f,.069f,.052f,.041f));
 auto board=[=](float x,float y){
  float t=-.474f+s*x;
  return vec3(t,y,s*(vaneZ(t)+.0023f));
 };
 motif(scaleMap(board,-.062f,.215f,.124f,.19f));
 strip(m,board,ink,-.063f,.158f,.063f,.162f,4);
 strip(m,board,ink,-.063f,.193f,.063f,.197f,4);
 for(float x:{-.063f,.06f})strip(m,board,ink,x,.158f,x+.003f,.197f);
 label(m,board,0,.168f,.118f,.019f,"COURTAULDS",0x111114,0,2,2);
}
inline void ford(Mesh&m,const Map&f){
 arc(m,f,ink,{0,0},{.114f,.044f},{.111f,.041f},0,turn,36);
 label(m,f,0,.052f,.166f,.022f,"Powered by",0x111113,.18f,2,3);
 auto p=scaleMap(f,-.077f,-.027f,.051f,.048f,.011f);
 line(m,p,ink,.079f,{{.15f,.7f},{-.01f,.728f},{-.08f,.867f},{-.016f,.978f},
   {.18f,1.04f},{.66f,1.015f},{1.08f,1.015f},{1.25f,1.08f}});
 line(m,p,ink,.094f,{{.051f,.27f},{-.041f,.177f},{-.019f,.044f},{.099f,.008f},
   {.254f,.06f},{.345f,.166f},{.55f,.81f},{.68f,.956f}});
 line(m,p,ink,.067f,{{.22f,.484f},{.753f,.487f},{.797f,.539f}});
 arc(m,p,ink,{.944f,.333f},{.253f,.319f},{.128f,.244f});
 line(m,p,ink,.088f,{{1.11f,.141f},{1.26f,.25f},{1.442f,.631f},{1.389f,.046f},
   {1.588f,.525f},{1.771f,.609f},{1.827f,.487f},{1.732f,.384f}});
 arc(m,p,ink,{2.054f,.334f},{.243f,.312f},{.138f,.235f});
 line(m,p,ink,.094f,{{2.396f,1.055f},{2.236f,.138f},{2.292f,.043f},{2.486f,.251f}});
}
inline void coverMarks(Mesh&m,float s){
 auto cover=[=](float center,float lift=.002f){
  return Map([=](float u,float y){
   float x=center+s*u;
   return vec3(x,y,s*(engineWidth(x,y)+lift));
  });
 };
 mclaren(m,cover(.662f,.0033f),0,.631f,.742f,.108f);
 auto upper=cover(.302f,.0027f);
 label(m,upper,-.024f,.924f,.142f,.043f,"BOSS",0x111114,0,2,5);
 label(m,upper,-.024f,.9f,.112f,.013f,"HUGO BOSS");
 label(m,upper,-.044f,.98f,.078f,.02f,"Brasil",0x121215,.14f,2,3);
 strip(m,upper,0x1e8141,.004f,.978f,.041f,1.001f);
 auto flag=cover(.302f,.0039f);
 decal(m,flag,0xffcf18,{{.005f,.989f},{.022f,.999f},{.04f,.989f},{.022f,.979f}});
 stud(m,cover(.302f,.005f)(.022f,.989f),s*Z,.0053f,0x152656,9);
 ford(m,scaleMap(cover(1.214f,.0042f),0,.572f,1,1));
 auto sill=[=](float u,float y){
  float x=-.016f+s*u,t=(x+.436f)/.595f;
  auto lip=sillPoint(t,0,s);
  float baseline=.522f+.109f*(x+.13f)+.008f*smoothstep(-.076f,.122f,x);
  // The taller chevron wraps over the rolled lip on the opposite side.
  float height=baseline+y-lip.y;
  float a=atan(max(0.f,height)/.013f);
  return vec3(x,lip.y+min(0.f,height)+.014f*sin(a),
              lip.z+s*(.0018f-.042f*(1.f-cos(a))));
 };
 mclaren(m,sill,0,0,.251f,.034f);
 auto driver=plane(vec3(-.278f,.519f,s*.269f),s*X,Y);
 strip(m,driver,0x141316,-.023f,0,.013f,.009f);
 strip(m,driver,red,-.023f,-.008f,.013f,-.001f);
 decal(m,driver,red,{{.011f,.018f},{.031f,0},{.011f,-.016f}});
}
// The front endplates carry a broad, raked slab-serif wordmark. Keep
// its lettering and the winged foot together on the same piece of paint.
inline void tyreSponsor(Mesh&m,const Map&f){
 auto g=scaleMap(f,-.243f,.063f,.051f,.047f,.012f);
 arc(m,g,ink,{.486f,.5f},{.486f,.507f},{.198f,.342f},.753f,5.854f);
 decal(m,g,ink,{{.455f,.395f},{.455f,.551f},{.971f,.551f},{.971f,.416f},{.887f,.416f},
   {.887f,.084f},{.679f,.043f},{.658f,.398f}});
 for(float x:{1.544f,2.602f})
  arc(m,g,ink,{x,.5f},{.486f,.51f},{.173f,.353f});
 arc(m,g,ink,{3.544f,.5f},{.544f,.5f},{.236f,.343f},-PI*.5f,PI*.5f,13);
 strip(m,g,ink,3.211f,0,3.522f,1);
 for(float y:{0.f,.847f})strip(m,g,ink,3.129f,y,3.548f,y+.153f);
 // Wing, ankle and tapered sole.
 decal(m,g,ink,{{4.172f,-.062f},{4.324f,.293f},{4.484f,.642f},{4.429f,.936f},
  {4.461f,1.235f},{4.591f,1.366f},{4.715f,1.36f},{4.952f,1.46f},{5.065f,1.399f},
  {4.85f,1.247f},{4.69f,1.197f},{4.678f,.859f},{4.626f,.598f},
  {4.606f,.245f},{4.572f,.049f},{4.404f,.039f},{4.476f,.41f},{4.22f,-.102f}});
 for(int j=0;j<4;j++){
  float t=.141f*j;
  decal(m,g,ink,{{4.448f,.696f+t},{4.158f,.754f+t},{4.041f,.941f+t},
                 {4.315f,.88f+t},{4.425f,.794f+t}});
 }
 for(int j=0;j<3;j++){
  float t=.151f*j;
  decal(m,g,ink,{{4.198f+t*.47f,.079f+t},{4.464f+t*.339f,.194f+t},
                 {4.452f+t*.362f,.148f+t},{4.18f+t*.47f,.046f+t}});
 }
 decal(m,g,ink,{{5.076f,1},{5.492f,1},{5.642f,.656f},{5.869f,1},{6.158f,1},
  {5.764f,.459f},{5.764f,.139f},{5.858f,.139f},{5.858f,0},{5.347f,0},{5.347f,.139f},
  {5.447f,.139f},{5.447f,.409f}});
 decal(m,g,ink,{{6.242f,0},{6.242f,.135f},{6.315f,.135f},{6.315f,.87f},{6.242f,.87f},
  {6.242f,1},{7.127f,1},{7.127f,.733f},{6.946f,.733f},{6.923f,.852f},{6.607f,.852f},
  {6.607f,.578f},{6.945f,.578f},{6.945f,.423f},{6.607f,.423f},{6.607f,.147f},
  {6.957f,.147f},{6.987f,.261f},{7.158f,.261f},{7.158f,0}});
 decal(m,g,ink,{{7.214f,0},{7.612f,1},{7.916f,1},{8.287f,0},{7.928f,0},
  {7.714f,.725f},{7.444f,0}});
 strip(m,g,ink,7.452f,.253f,7.985f,.394f);
 strip(m,g,ink,8.398f,0,8.685f,1);
 arc(m,g,ink,{8.784f,.705f},{.462f,.295f},{.159f,.16f},-PI*.5f,PI*.5f,12);
 for(float y:{.409f,.861f})strip(m,g,ink,8.646f,y,8.789f,y+.139f);
 decal(m,g,ink,{{8.663f,.532f},{8.962f,.497f},{9.261f,0},{8.916f,0}});
}
inline void pneumaticSponsor(Mesh&m,const Map&f){
 auto g=scaleMap(f,-.115f,-.026f,.0348f,.054f);
 arc(m,g,ink,{.466f,.5f},{.46f,.513f},{.184f,.298f},.696f,5.589f,16);
 decal(m,g,ink,{{.957f,0},{1.223f,1},{1.598f,1},{1.904f,0},{1.586f,0},
                {1.414f,.752f},{1.246f,0}});
 strip(m,g,ink,1.22f,.196f,1.655f,.394f);
 decal(m,g,ink,{{2,0},{2,1},{2.379f,1},{2.581f,.59f},{2.79f,1},{3.156f,1},
  {3.156f,0},{2.876f,0},{2.876f,.585f},{2.675f,.113f},{2.493f,.113f},{2.267f,.58f},{2.267f,0}});
 arc(m,g,ink,{3.747f,.5f},{.505f,.511f},{.207f,.304f});
 for(float x:{4.339f,5.305f})
  decal(m,scaleMap(g,x,0,1,1),ink,{{0,1},{.869f,1},{.869f,.78f},{.372f,.223f},
          {.875f,.223f},{.875f,0},{0,0},{0,.214f},{.484f,.777f},{0,.777f}});
 strip(m,g,ink,6.292f,0,6.583f,1);
}
inline void plates(Mesh&m,float s){
 auto end=[=](float d){return plane(vec3(2.145f,0,s*(.508f+d)),s*X,Y);};
 auto a=end(.0013f),b=end(.0025f),c=end(.0036f);
 auto k=[&](const Map&f,Paint p,float w,float h){
  decal(m,scaleMap(f,-.5f*w,.88f-.5f*h,w,h),p,{{0,0},{0,1},{.35f,1},{.35f,.655f},
   {.535f,1},{1,1},{.616f,.527f},{1,0},{.517f,0},{.35f,.292f},{.35f,0}});
 };
 k(a,ink,.253f,.196f);k(b,white,.238f,.18f);
 auto script=Map([=](float x,float y){return c(x-.006f,.88f+y+.684f*x);});
 // Slanted hand-lettering across the K.
 auto hand=scaleMap(script,-.084f,-.03f,.043f,.064f,.015f);
 line(m,hand,ink,.153f,{{0,.465f},{.144f,.664f},{.259f,.646f},{.216f,.032f},
  {.437f,.594f},{.554f,.715f},{.626f,.663f},{.587f,.064f},{.82f,.556f},
  {.955f,.682f},{1.019f,.58f},{1.007f,.167f},{1.096f,.074f},{1.313f,.276f}});
 arc(m,hand,ink,{1.603f,.357f},{.314f,.34f},{.183f,.237f});
 line(m,hand,ink,.159f,{{1.944f,.65f},{1.856f,.105f},{1.953f,.042f},{2.17f,.26f},
  {2.315f,.679f},{2.282f,.043f},{2.586f,.602f},{2.737f,.657f},{2.796f,.528f}});
 line(m,hand,ink,.148f,{{3.25f,1.16f},{3.097f,.116f},{3.198f,.051f},{3.483f,.201f}});
 line(m,hand,ink,.096f,{{2.924f,.661f},{3.54f,.684f}});
 strip(m,a,ink,-.121f,.57f,.121f,.774f);
 strip(m,b,white,-.115f,.576f,.115f,.768f);
 decal(m,c,red,{{-.092f,.582f},{.107f,.582f},{.107f,.685f}});
 auto diagonal=Map([=](float x,float y){return c(x,.672f+y+.49f*x);});
 pneumaticSponsor(m,diagonal);
 eight(m,a,b,.073f*s,.406f,.117f,.154f,white);
 auto front=plane({-1.955f,0,s*.692f},X*s,Y);
 tyreSponsor(m,front);
}
inline void crownPort(Mesh&m){
 // Recessed oval visible in the rear view, just aft of the air inlet.
 auto cap=[](float x,float z){
  x+=.322f;
  auto f=engineSection(x);
  float drop=.107f*(1.f-sqrt(max(0.f,1.f-sq(z/f.y))));
  return vec3(x,f.x-drop+.0014f,-z);
 };
 arc(m,cap,steel,{0,0},{.035f,.023f},{.031f,.019f},0,turn,20);
 auto hole=[&](float x,float z){return cap(x,z)+.0004f*Y;};
 vector<vec2> edge;
 for(int k=0;k<20;k++)edge.emplace_back(.031f*cos(turn*k/20),.019f*sin(turn*k/20));
 decal(m,hole,0x151418,edge);
 for(float s:{-1.f,1.f})stud(m,cap(s*.033f,0)+Y*.0007f,Y,.0016f,ink,6);
}
inline void livery(Mesh&m){
 noseMarks(m);crownPort(m);
 for(float s:{-1.f,1.f}){
  plates(m,s);sideMarks(m,s);coverMarks(m,s);
 }
 auto flap=[](float z,float t){
  return vec3(2.214f+.101f*t,.897f+.095f*t-.036f*t*(1-t)+.034f*sqrt(t)*(1-t),z);
 };
 mclaren(m,scaleMap(flap,0,.11f,1,8.5f),0,0,.663f,.094f,false);
 m.bar({2.07f,.757f,0},{2.312f,.98f,0},.016f,.017f,white);
}
} // namespace macchina::car_detail
