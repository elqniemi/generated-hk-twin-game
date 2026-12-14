#pragma once
#include "base.hpp"
#include "ferry_arcade.hpp"

namespace ferry::pier {
// Waterfront edge from the same OSM ways used by the Central landmarks.
inline constexpr vec3 coast[]={{-870.37f,0,3420.17f},{-782.77f,0,3440.79f},{-687.74f,0,3465.25f},
   {-593.55f,0,3490.71f},{-499.45f,0,3520.62f},{-407.04f,0,3553.43f},
   {-341.87f,0,3582.02f},{-249.58f,0,3624.48f}};
constexpr float quayHeight=4.55f,quayWidth=8.46f,rampHeight=5.51f,rampWidth=19.1f;
inline vector<vec3> edge(int layer){return {coast[layer-55],coast[layer-56]};}

// The covered west stair starts 63 cm outside the simplified seawall.
// Extend its level stone landing over the water to the surveyed heel.
constexpr u32 westStair=250019842;
constexpr float stairLeft=28.38f,stairRight=35.28f,stairDepth=2.21f;

// At the other stair heels and the two public entrances the survey
// extends beyond the simplified edge of the seawall. A landing is set
// out in the clock's local frame and terminates on the actual quay line.
struct Landing {
 u32 id;
 float x,half,front;
 float shore(float u)const{
  int i=x< -27?5:6;
  auto a=arcade::local(coast[i]),b=arcade::local(coast[i+1]);
  return mix(a.y,b.y,(u-a.x)/(b.x-a.x));
 }
 bool inside(vec2 p)const{
  return abs(p.x-x)<=half&&p.y>=front&&p.y<=shore(p.x)+.05f;
 }
 void seat(vec3&v)const{
  if(v.y>4.5f)return;
  // The lower doors meet a short ramp from the public apron to the
  // original 4.10 m and 3.70 m interior levels, below the stair flights.
  float z=arcade::local(v).y;
  if(id==250019634)v.y=mix(quayHeight,4.10f,clamp((-z-29.27f)/4.62f,0.f,1.f));
  else if(id==250019882)v.y=mix(quayHeight,3.70f,clamp((-z-27.77f)/9.42f,0.f,1.f));
  else v.y=quayHeight;
 }
};
inline constexpr Landing landings[]={{250019843,-31.75f,2.14f,-31.03f},
 {250019634,-51.62f,1.94f,-29.53f},{250019885,66.94f,2.13f,-28.43f},
 {250019886,32.35f,2.11f,-28.45f},{250019882,45.52f,1.94f,-28.02f}};

// Both lower doors are just inside the recorded building outline. Join
// the exposed end of the ramp to the quay, through the full wall depth.
// The same short opening controls collision and gallery rail clipping.
template<class Strip>bool doorway(Strip&s){
 if(!((s.id==250019634&&(s.flags&16))||(s.id==250019882&&(s.flags&32))))return false;
 for(auto&landing:landings)if(s.id==landing.id){
  auto lip=arcade::point(landing.x,quayHeight,landing.shore(landing.x)+.73f);
  if(s.flags&16)s.a=lip;else s.b=lip;
  return true;
 }
 return false;
}

inline float rimHeight(vec3 p){
 float x=arcade::local(p).x;
 float level=4.704f+.582f*clamp(-x/52.f,0.f,1.f);
 return mix(level,rampHeight,smoothstep(58.f,63.f,-x));
}
}
