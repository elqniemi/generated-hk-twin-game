#pragma once
#include "walkway.hpp"

namespace ferry::pier {
// A lower gallery and a public balcony can have identical map positions.
// Match the original link before using its height, including the two
// short entrance ramps. A pedestrian on the quay stays on the quay.
inline float crowdFloor(const Feature&f,vec3 p,float baseline){
 if(p.x< -406||p.x> -232||p.z<3478||p.z>3665)return baseline;
 if(((f.flags&7)!=2&&f.id!=250019847)||arcade::groundRoute(f.id))return baseline;
 auto&net=walkway::network();
 float best=1e6f,result=baseline;
 for(auto i:net.near(key(p))){
  auto&s=net.strips[i];if(s.id!=f.id)continue;
  auto t=proj(p,s.a,s.b);auto gap=dist(p,mix(s.a,s.b,t));
  if(gap<best&&gap<s.half-.22f){
   best=gap;result=s.height(t);
  }
 }
 return result;
}

// Ambient walkers keep the surveyed route and source ID. At the six
// landings, the 3DPN links predate the added gate approaches. Fit only
// the conflicting walks around the public ends of their guard rails.
// Keep paths used for mapping and station graph searches untouched.
inline const vector<vec3>& crowdPath(const Feature&f){
 switch(f.id){
  case 250009282:{ // Central 5, swing behind the octagonal booth
   static const vector<vec3> path{
    f.p.front(),{-572.24f,4.55f,3501.45f},{-569.32f,4.55f,3505.60f},
    {-568.60f,4.55f,3510.16f},{-567.18f,4.55f,3512.19f},{-564.74f,4.55f,3513.17f},
    {-561.95f,4.55f,3513.47f},{-559.34f,4.55f,3512.93f},{-556.80f,4.55f,3510.f},f.p.back()};
   return path;
  }
  case 250016447:{ // Central 6
   if(f.p.size()!=4)return f.p;
   static const vector<vec3> path{
    f.p.front(),{-480.25f,4.55f,3531.4f},{-477.8f,4.55f,3534.92f},
    {-476.8f,4.55f,3540.5f},{-475.73f,4.67f,3544.f},{-473.62f,4.85f,3544.54f},
    {-470.1f,4.85f,3545.f},{-467.12f,4.65f,3540.4f},f.p[1],f.p[2],f.p.back()};
   return path;
  }
  case 250016523:{ // Central 7, west of the stair
   static const vector<vec3> path{f.p.front(),{-385.53f,4.55f,3564.85f}};
   return path;
  }
  case 250016538:{ // Between the west stair and the arcade
   static const vector<vec3> path{
    {-377.36f,4.55f,3566.63f},{-375.84f,4.55f,3567.98f},
    {-373.96f,4.55f,3569.72f},{-365.75f,4.55f,3575.21f}};
   return path;
  }
  case 110006912:{ // Cheung Chau
   static const vector<vec3> path{
    f.p.front(),{-14009.94f,3.8f,12193.8f},{-14009.19f,3.84f,12197.9f}};
   return path;
  }
  case 110006872:{ // Peng Chau
   if(f.p.size()!=4)return f.p;
   static const vector<vec3> path{
    f.p.front(),{-13114.7f,3.81f,3780.13f},{-13112.72f,3.81f,3777.81f},
    {-13109.12f,3.81f,3776.64f},{-13101.79f,3.81f,3777.18f},f.p[1],f.p[2],f.p.back()};
   return path;
  }
  case 240018694:{ // Tsim Sha Tsui bus interchange
   static const vector<vec3> path{
    f.p.front(),{415.62f,3.56f,2765.33f},{413.96f,3.54f,2760.32f},
    {412.64f,3.54f,2757.04f},{411.33f,3.54f,2755.81f}};
   return path;
  }
  case 240022605:{
   static const vector<vec3> path{{411.33f,3.54f,2755.81f},f.p.back()};
   return path;
  }
  default:return f.p;
 }
}
}
