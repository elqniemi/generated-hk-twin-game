#pragma once
#include "macchina_car_geometry.hpp"

namespace macchina::car_detail {

// Cambered, closed wing sections. The two span stations can have different
// chord and incidence, especially on the stepped front flap.
inline void foil(Mesh&m,vec3 a,vec3 b,vec3 c,vec3 d,float sag,float thickness,Paint p,Paint under){
 auto profile=[&](int i,int j,int sign){
  float t=.5f-.5f*cos(PI*i/16.f);
  vec3 start=j?c:a,end=j?d:b;
  float y=-4.f*t*(1-t)*sag+sign*thickness*sqrt(t)*(1-t);
  return mix(start,end,t)+Y*y;
 };
 for(int s:{-1,1})patch(m,16,1,s>0?p:under,[&](int i,int j){return profile(i,j,s);});
 for(int j:{0,1}){
  vector<vec2> edge;
  for(int i=0;i<=16;i++)edge.push_back(vec2(profile(i,j,1)));
  for(int i=15;i>0;i--)edge.push_back(vec2(profile(i,j,-1)));
  decal(m,plane(Z*(j?c.z:a.z),X,Y),p,edge);
 }
}
inline void frontWing(Mesh&m,float s){
 vec3 n=Z*s;
 panel(m,.69f*n,s*X,Y,.009f,{
  {-2.216f*s,.038f},{-2.216f*s,.207f},{-2.207f*s,.226f},{-2.171f*s,.246f},
  {-2.083f*s,.274f},{-1.955f*s,.303f},{-1.833f*s,.324f},{-1.669f*s,.345f},
  {-1.65f*s,.341f},{-1.635f*s,.321f},{-1.619f*s,.166f},{-1.6f*s,.102f},
  {-1.572f*s,.069f},{-1.509f*s,.059f},{-1.499f*s,.039f}},white,white,carbon());
 m.block({-1.856f,.032f,.684f*s},.721f,.014f,.024f,carbon());
 foil(m,{-2.199f,.164f,s*.06f},{-1.868f,.202f,s*.06f},
        {-2.199f,.19f,s*.683f},{-1.873f,.237f,s*.683f},.047f,.045f,white,white);
 foil(m,{-1.96f,.239f,s*.113f},{-1.823f,.263f,s*.113f},
        {-1.96f,.225f,s*.36f},{-1.823f,.249f,s*.36f},.011f,.027f,white,white);
 foil(m,{-1.96f,.225f,s*.36f},{-1.823f,.249f,s*.36f},
        {-1.96f,.219f,s*.479f},{-1.731f,.281f,s*.479f},.011f,.027f,white,white);
 foil(m,{-1.96f,.219f,s*.479f},{-1.731f,.281f,s*.479f},
        {-1.96f,.236f,s*.683f},{-1.674f,.319f,s*.683f},.011f,.027f,white,white);
 for(int j=0;j<7;j++){
  float x=-1.674f-.009f*j;
  m.bar({x,.272f,s*.691f},{x-.006f,.299f,s*.691f},.0024f,.0015f,carbon());
 }
 for(auto p:{vec2(-2.163f,.174f),vec2(-1.975f,.171f),vec2(-1.917f,.235f),vec2(-1.706f,.302f)})
  stud(m,vec3(p,.691f*s),n,.0034f,steel,7);
}
// A curved turning vane sits well clear of the sidepod. The forward
// corner is supported from the tub, rather than touching the suspension.
inline float vaneZ(float x){
 return .398f+.26f*smoothstep(-.891f,-.176f,x);
}
inline float vaneTop(float x){return mix(.466f,.415f,smoothstep(-.88f,-.06f,x));}
inline void vane(Mesh&m,float s){
 vec3 n=Z*s;
 auto point=[&](float x,float t){return vec3(x,mix(.043f,vaneTop(x),t),s*vaneZ(x));};
 for(int part=0;part<2;part++){
  auto sample=[&](int i,int j){
   float t=j?mix(.088f,1.f,(j-1)/5.f):0.f,cut=-.946f+t*.273f;
   return point(mix(part?cut:-1.062f,part?-.065f:cut,i/14.f),t);
  };
  patch(m,14,1,carbon(),sample);
  patch(m,14,5,part?white:red,[&](int i,int j){return sample(i,j+1);});
  patch(m,14,6,carbon(),[&](int i,int j){return sample(i,j)-.005f*n;});
  for(int j:{0,6})patch(m,14,1,j?white:carbon(),[&](int i,int k){return sample(i,j)-k*.005f*n;});
 }
 for(float x:{-1.062f,-.065f}){
  vec3 p=point(x,0),q=point(x,1);
  m.quad(p,q,q-.005f*n,p-.005f*n,x<-.5f?red:white);
 }
 for(float x:{-.879f,-.214f}){
  vec3 low=point(x,.056f);
  m.bar({x,.071f,s*.212f},low,.018f,.012f,carbon());
  vec3 high=point(x,.913f);
  vec3 attach(x+.012f,.387f,(x<-.5f?.231f:.272f)*s);
  m.rod(attach-.014f*n,attach+.007f*n,.014f,carbon(),9);
  stud(m,attach+.008f*n,n,.014f,carbon(),9);
  m.rod(attach,high,.005f,carbon(),7);
  m.rod(attach+.008f*n,attach+.032f*n,.0063f,steel,7);
  m.rod(low+.019f*Y,{x+.055f,.383f,.235f*s},.004f,carbon(),6);
  for(float y:{.91f,.08f})stud(m,point(x,y)+.001f*n,n,.0046f,ink,8);
 }

}
inline void floorAndTail(Mesh&m){
 vector<vec2> outline;
 for(float s:{1.f,-1.f}){
  if(s<0)std::reverse(outline.begin(),outline.end());
  for(vec2 q:{vec2(-1.076f,.108f),vec2(-.96f,.235f),vec2(-.24f,.27f),vec2(-.108f,.45f),
              vec2(.02f,.585f),vec2(.124f,.652f),vec2(.236f,.684f),vec2(.551f,.686f),
              vec2(.741f,.677f),vec2(.902f,.622f),vec2(1.047f,.552f),vec2(1.315f,.536f)})
   outline.push_back({q.x,q.y*s});
 }
 panel(m,.039f*Y,X,Z,.05f,outline,carbon(),carbon(0x242225),carbon());
 // The central gearbox casing extends through the red cowling to the
 // mounting post. Its raised exit tunnels leave a slot on either side.
 m.block({1.822f,.263f,0},.582f,.28f,.313f,carbon());
 m.block({1.662f,.331f,0},.384f,.162f,.344f,red);
 panel(m,2.153f*X,-Z,Y,.328f,{{-.161f,.444f},{-.149f,.295f},{-.092f,.212f},
       {-.061f,.186f},{.061f,.186f},{.092f,.212f},{.149f,.295f},{.161f,.444f}},
       carbon(0x222226),carbon(),carbon());
 m.block({1.977f,.445f,0},.343f,.056f,.31f,red);
 m.block({1.99f,.357f,0},.206f,.251f,.371f,carbon());
 m.block({2.162f,.405f,0},.15f,.25f,.131f,carbon());
 for(float s:{-1.f,1.f}){
  float z=s*.525f;
  auto ramp=[&](float t,float w){
   return vec3(1.307f+.861f*t,.052f+.123f*t*t,z*w);
  };
  for(int j:{0,1})patch(m,9,1,carbon(),[&](int i,int k){return ramp(i/9.f,k)+j*.014f*Y;});
  for(float k:{.245f,.579f,1.f}){
   patch(m,9,1,carbon(),[&](int i,int j){
    float t=i/9.f;
    return ramp(t,k)+Y*(j*(.03f+.193f*t));
   });
   m.bar(ramp(1,k),ramp(1,k)+.225f*Y,.008f,.009f,carbon());
  }
  m.bar(ramp(1,0),ramp(1,1),.01f,.018f,carbon());
  for(int j=0;j<2;j++){
   vec3 a{1.875f,.423f,s*(.064f+.129f*j)},b{2.165f,.454f,s*(.064f+.129f*j)};
   float r=j?.045f:.062f;
   patch(m,12,1,red,[&](int i,int k){
    float t=PI*i/12;
    return (k?b:a)+r*(sin(t)*Y+cos(t)*Z);
   });
   disc(m,b,Z*r,Y*r,carbon(),16);
   disc(m,b+X*.001f,Z*(r-.006f),Y*(r-.006f),0x0d0e10,16);
  }
  // Swept cover over the two longitudinal tunnels. The flutes emerge
  // from the engine cowling and run out just ahead of the beam wing.
  constexpr vec2 crown[]={{0,.477f},{.021f,.486f},{.044f,.514f},{.055f,.522f},
   {.069f,.524f},{.085f,.519f},{.107f,.499f},{.121f,.488f},{.133f,.486f},
   {.159f,.493f},{.18f,.505f},{.195f,.508f},{.21f,.504f},{.225f,.49f},
   {.239f,.465f},{.24f,.45f},{.236f,.426f},{.224f,.408f}};
  auto deck=[=](int i,int j){
   auto q=crown[j];
   float t=i/10.f;
   float flare=smoothstep(.04f,.53f,t);
   float h=mix(.396f-.035f*sq(q.x/.24f),q.y,flare);
   return vec3(1.498f+.658f*t,h-.004f*cos(PI*t),s*q.x*mix(.63f,1.f,flare));
  };
  patch(m,10,17,red,deck);
  patch(m,10,1,red,[&](int i,int j){
   auto q=deck(i,17);
   return j?vec3(q.x,.359f,q.z*.67f):q;
  });
  patch(m,1,17,carbon(0x282225),[&](int i,int j){
   vec3 q=deck(10,j);
   return i?vec3(q.x-.009f,.387f,q.z*.91f):q;
  });
  for(int j=0;j<3;j++)
   m.rod({1.863f,.27f+.044f*j,s*.105f},{2.097f,.24f+.062f*j,s*.169f},.014f,steel,7);
  // Cast flanges, braces and a cable run below the red beam wing.
  vec3 flange{2.156f,.337f,s*.103f};
  stud(m,flange,X,.045f,carbon(0x353436),16);
  stud(m,flange+.002f*X,X,.031f,carbon(0x151519),16);
  for(int k=0;k<6;k++){
   float t=turn*k/6;
   stud(m,flange+X*.003f+.037f*(cos(t)*Y+sin(t)*Z),X,.0043f,steel,6);
  }
  vec3 tab{2.167f,.217f,s*.288f};
  m.rod(flange,tab,.008f,carbon(),7);
  m.bar({2.107f,.419f,s*.138f},{2.165f,.325f,s*.294f},.011f,.023f,carbon());
  stud(m,tab+.007f*X,X,.008f,steel,6);
  hose(m,{{2.172f,.423f,s*.077f},{2.18f,.368f,s*.089f},{2.184f,.296f,s*.083f},
          {2.169f,.238f,s*.039f},{2.156f,.229f,s*.024f}},.006f,rubber(),6);
  for(int j=0;j<4;j++)stud(m,{2.174f,.182f,s*(.053f+.128f*j)},X,.004f,steel,6);
  // A black doubler plate at the wishbone roots.
  m.block({1.944f,.316f,s*.186f},.122f,.235f,.012f,carbon());
  for(int j=0;j<4;j++)stud(m,{1.922f,.227f+.055f*j,s*.194f},s*Z,.008f,steel,6);
 }
 m.pane({.31f,.001f,0},X*3.57f,-Z*1.918f,{0x140f0b,SHADOW,2});
 m.pane({-1.386f,.001f,0},X*1.864f,-Z*1.21f,shadow);
 m.pane({-1.884f,.0015f,0},X*.822f,-Z*1.59f,shadow);
 m.pane({1.72f,.0015f,0},X*1.2f,-Z*1.53f,shadow);
}
inline void rearWing(Mesh&m){
 for(float s:{-1.f,1.f}){
  vec3 n=Z*s;
  panel(m,.508f*n,s*X,Y,.009f,{
   {1.844f*s,.968f},{1.852f*s,.984f},{1.868f*s,.994f},{2.32f*s,.994f},
   {2.32f*s,.383f},{2.05f*s,.383f},{2.004f*s,.391f},{1.974f*s,.411f},
   {1.956f*s,.438f},{1.91f*s,.551f},{1.874f*s,.68f},{1.851f*s,.787f},
   {1.84f*s,.895f}},red,carbon(),carbon(0x32191a));
  for(vec2 p:{vec2(1.978f,.738f),vec2(2.064f,.734f),vec2(2.283f,.902f),
              vec2(2.305f,.948f),vec2(2.283f,.808f),vec2(2.278f,.566f),
              vec2(2.196f,.541f),vec2(2.145f,.551f),vec2(2.06f,.513f)}){
   stud(m,vec3(p,.509f*s),n,.0057f,ink,8);stud(m,vec3(p,.51f*s),n,.0024f,steel,6);
  }
 }
 auto blade=[&](float x,float y,float end,float top,float sag,float thickness,Paint p,Paint lower){
  foil(m,{x,y,-.502f},{end,top,-.502f},{x,y,.502f},{end,top,.502f},sag,thickness,p,lower);
 };
 blade(1.898f,.756f,2.24f,.808f,.034f,.062f,red,red);
 blade(2.133f,.813f,2.311f,.896f,.021f,.043f,white,white);
 blade(2.218f,.897f,2.319f,.992f,.009f,.034f,white,white);
 blade(1.986f,.526f,2.302f,.624f,.044f,.058f,red,carbon());
 m.block({2.295f,.613f,0},.022f,.032f,1.008f,carbon());
 for(int j=-3;j<=3;j++)stud(m,{2.315f,.985f,j*.16f},X,.0038f,steel,7);
 for(float s:{-1.f,1.f}){
  m.block({2.214f,.444f,s*.083f},.189f,.213f,.012f,carbon());
  m.bar({1.858f,.34f,.286f*s},{2.139f,.538f,.5f*s},.021f,.019f,carbon());
  m.bar({2.039f,.32f,.11f*s},{2.19f,.528f,.11f*s},.021f,.034f,steel);
 }
 // Rear rain light, its layered lens and ribbed cover.
 m.block({2.272f,.466f,0},.063f,.132f,.131f,carbon());
 m.block({2.303f,.465f,0},.019f,.11f,.107f,enamel(0x630912,.16f));
 for(int i=-6;i<=6;i++)
  m.block({2.314f,.465f,i*.0075f},.005f,.099f,.0038f,enamel(0xb90a19,.18f));
 for(int j=-3;j<=3;j++)
  m.block({2.317f,.465f+j*.013f,0},.002f,.002f,.095f,{0xab0a13,PLAIN,.18f});
 for(float s:{-1.f,1.f})for(float t:{-1.f,1.f})stud(m,{2.306f,.466f+.057f*t,s*.058f},X,.004f,steel,6);
}
} // namespace macchina::car_detail
