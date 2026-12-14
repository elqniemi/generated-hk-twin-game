#pragma once
#include "ferry_specs.hpp"
#include "ferry_courses.hpp"

namespace ferry {
constexpr float waterline=.69f;
struct Pier {
 string name,zh;
 vec3 berth,axis,gate,shore;
 float side;
 u32 building;
 vec3 boardingPoint(const Spec&v)const{
  return toWorld(berth,axis,boarding(v,side));
 }
};
struct Route {
 string code,operatorName;
 bool star;
 array<Pier,2> stops;
 vector<vec3> path;
 vector<float> chain;
 float length=0;
 vec3 pos(float s)const{
  if(s<=0)return path.front();
  if(s>=length)return path.back();
  auto i=std::upper_bound(chain.begin(),chain.end(),s)-chain.begin();
  return mix(path[i-1],path[i],(s-chain[i-1])/(chain[i]-chain[i-1]));
 }
 vec3 dir(float s)const{
  return unit(pos(s+8)-pos(s-8));
 }
 vec3 axis(float s)const{return dir(s);}
 // The double-ended ferry changes propulsion direction only. The cats
 // leave a turnaround basin clear of either slip for their return trip.
 vec3 heading(float s,bool reverse)const{
  if(s<=0)return stops[0].axis;
  if(s>=length)return stops[1].axis;
  auto d=dir(s);
  if(star||!reverse)return d;
  float angle=PI*smoothstep(81.f,198.f,min(s,length-s));
  return cos(angle)*d+sin(angle)*out(d);
 }
};
namespace course {
inline Pier pier(const char*name,const char*zh,u32 building,vec2 a,vec2 b,vec3 shore,
                 const Spec&ship,float side,float standOff,float along=0){
 auto d=unit(xyz(b-a)),n=out(d)*side;
 auto berth=xyz((a+b)*.5f,waterline)-n*standOff+d*along;
 auto gate=berth+d*ship.access+n*(standOff-4.9f)+Y*ship.deck;
 return {name,zh,berth,d,gate,shore,side,building};
}
template<size_t N>
inline Route make(const char*code,const char*operatorName,bool star,
                  Pier a,Pier b,const vec2(&line)[N],float lead,float tail){
 Route r{code,operatorName,star,{a,b},{},{}};
 auto&path=r.path;
 path.push_back(a.berth);
 path.push_back(a.berth+a.axis*lead);
 for(auto p:line)path.push_back(xyz(p,waterline));
 path.push_back(b.berth-b.axis*tail);
 path.push_back(b.berth-b.axis*min(tail*.7f,72.f));
 path.push_back(b.berth);
 // Corner cutting preserves both straight berth tracks. Chainage is
 // measured on the resulting curve so playback speed stays in metres/s.
 for(int pass=0;pass<3;pass++){
  vector<vec3> pts;pts.reserve(path.size()*2);pts.push_back(path.front());
  for(size_t i=1;i<path.size();i++){
   auto p=path[i-1],q=path[i];
   pts.push_back(mix(p,q,.25f));pts.push_back(mix(p,q,.75f));
  }
  pts.push_back(path.back());path.swap(pts);
 }
 r.chain.reserve(path.size());r.chain.push_back(0);
 for(size_t i=1;i<path.size();i++){
  r.length+=dist(path[i-1],path[i]);r.chain.push_back(r.length);
 }
 return r;
}
}
inline const array<Route,3>& routes(){
 using course::make;using course::pier;
 static const array<Route,3> list{{
  make("cheung-chau","Sun Ferry",false,
   pier("Central Pier 5","中環五號碼頭",1103121045,{-558.32f,3501.77f},{-537.01f,3431.17f},
        {-561.96f,4.64f,3510.9f},spec(0),1,13.8f),
   pier("Cheung Chau","長洲",1109182693,{-14079.06f,12210.16f},{-14019.15f,12201.68f},
        {-14010.7f,3.85f,12198.6f},spec(0),1,13.8f,-.8f),course::way306649135,64,200),
  make("peng-chau","Hong Kong & Kowloon Ferry",false,
   pier("Central Pier 6","中環六號碼頭",1103121206,{-463.68f,3525.52f},{-440.56f,3462.01f},
        {-472.38f,4.66f,3542.5f},spec(1),1,13.8f),
   pier("Peng Chau","坪洲",1103046964,{-13152.91f,3825.42f},{-13107.33f,3811.17f},
        {-13110.5f,3.87f,3779.25f},spec(1),-1,13.8f,-.8f),course::way306649158,64,93),
  make("star","Star Ferry",true,
   pier("Central Pier 7","中環七號碼頭",1103121430,{-371.70f,3559.19f},{-344.65f,3494.39f},
        {-377.65f,4.65f,3575.1f},spec(2),1,13.f),
   pier("Tsim Sha Tsui","尖沙咀",1108244376,{354.45f,2827.38f},{390.83f,2780.96f},
        {410.6f,3.7f,2758.1f},spec(2),-1,12.6f,-2.f),course::way224759247,70,83)
 }};
 return list;
}
}
