#pragma once
#include "shop_plan.hpp"
#include "pavement.hpp"

namespace retail {
// Checked at build time for each nearby entrance. Preserve a minimal
// copy of hard landscaping before the source drawing is released.
struct Obstruction {
 vec3 a,b;float radius;
};
inline vector<Obstruction> landscape(const streets::Map&survey){
 vector<Obstruction> limits;
 for(auto&f:survey.paths){
  if(f.layer!=streets::Planter&&!(f.layer==streets::Fence&&f.type==2))continue;
  for(size_t i=1;i<f.p.size();i++)limits.push_back({f.p[i-1],f.p[i],f.layer==streets::Planter?.23f:.1f});
 }
 for(auto&m:survey.marks)if(m.layer==streets::Tree)
  limits.push_back({m.p,m.p,clamp(m.radius,.06f,.66f)});
 return limits;
}

// Project a complete segment into the doorway's rectangular approach.
// A post or corner at either end matters as much as the centre.
inline bool strip(const Lot&lot,vec3 a,vec3 b,float padding,float outwards=1.36f){
 auto x=lot.local(a),y=lot.local(b);
 float begin=0,end=1;
 auto clip=[&](float u,float v,float lo,float hi){
  if(abs(u-v)<1e-6f)return u>=lo&&u<=hi;
  lo=(lo-u)/(v-u);hi=(hi-u)/(v-u);
  if(lo>hi)std::swap(lo,hi);
  begin=max(begin,lo);end=min(end,hi);
  return begin<=end;
 };
 float r=padding+.429f;
 return clip(x.x,y.x,lot.door-r,lot.door+r)&&clip(x.z,y.z,-outwards-padding,.046f+padding);
}

template<class Town>
bool entranceClear(const Town&city,Lot&lot){
 vec3 apron=lot.entry(-.726f);
 if(frontage::transit().hit(apron,lot.r,1.094f,-.79f,.68f,2.4f,true))return false;
 for(auto&[key,t]:city.tiles){
  if(t->lod!=2||dist(center(key),apron)>170.f)continue;
  for(auto&o:t->shopLimits)if(strip(lot,o.a,o.b,o.radius))return false;
  for(auto&o:t->posts.items)
   if(strip(lot,o.p-o.halfSpan,o.p+o.halfSpan,o.radius()))return false;
  for(auto&o:t->bridges.barriers){
   auto p=foot(apron,o.a,o.b);
   if(p.y+o.base<lot.p.y+2.2f&&p.y+o.top>lot.p.y&&strip(lot,o.a,o.b,o.width))return false;
  }
  for(auto&f:t->loops)for(size_t i=1;i<f.p.size();i++)
   if(strip(lot,f.p[i-1],f.p[i],1.27f,.61f))return false;
  for(auto&f:t->roads){
   if(f.k!=4||f.p.empty())continue;
   if(f.sub==4||f.sub==5||f.sub==10)
    if(strip(lot,f.p[0],f.p[0],f.sub==10?.23f:1.04f))return false;
  }
  for(auto&f:t->buildings){
   if(f.id==std::get<0>(lot.key)||f.b<lot.p.y+.19f||f.a>lot.p.y+2.27f||f.p.empty())continue;
   if(walkway::within(f.p,apron))return false;
   auto previous=f.p.back();
   for(auto q:f.p){
    if(strip(lot,previous,q,.086f))return false;
    previous=q;
   }
  }
 }
 for(float z:{-.18f,-.76f,-1.24f})for(float x:{-.26f,0.f,.26f}){
  auto q=lot.at(lot.door+x,0,z);
  if(abs(city.surfaceHeight(q)-lot.p.y)>.39f)return false;
  auto it=city.tiles.find(key(q));
  if(it==city.tiles.end())return false;
  int type=it->second->survey.atPoint(q);
  if(type==1||type==2)return false;
 }
 auto approach=[&](float sign){
  auto p=lot.at(lot.door+sign*(lot.gap+.158f)*.5f,0,-Lot::ramp);
  return city.surfaceHeight(p)+.011f;
 };
 lot.left=approach(-1.f);lot.right=approach(1.f);
 return abs(lot.left-lot.p.y)<.302f&&abs(lot.right-lot.p.y)<.302f;
}

// The original block is only one part of a city survey. A second podium,
// kiosk or passage can cross it at street level. Shorten to its near wall
// and try the other hand of the doorway before rejecting an unsafe slot.
template<class Town>
bool fitStreet(const Town&city,Lot&lot){
 for(auto&[key,t]:city.tiles){
  if(t->lod!=2||dist(center(key),lot.p)>180.f)continue;
  for(auto&f:t->buildings){
   if(f.id==std::get<0>(lot.key)||f.b<lot.p.y+.19f||f.a>lot.p.y+lot.ceiling||f.p.empty())continue;
   if(walkway::within(f.p,lot.at(0,0,.39f)))return false;
   auto previous=f.p.back();
   for(auto q:f.p){
    lot.clip(previous,q,.054f);
    previous=q;
   }
   if(lot.depth<2.72f)return false;
  }
 }
 float x=lot.preferredDoor(),span=min(1.47f,max(0.f,lot.width*.5f-1.219f));
 for(float candidate:{x,-x,0.f,-span,span}){
  if(lot.setDoor(candidate)&&entranceClear(city,lot))return true;
  if(span<.001f&&x==0.f)break;
 }
 return false;
}

struct Shop {
 Plan plan;
 Door door;
 Cluster shape;
 int detail=-1;
 explicit Shop(const Lot&lot):plan(lot){}
 // Return zero for unrelated street motion, +1 for a supported step and
 // -1 for a collision. Enter only from the public side of the glass.
 int step(vec3 before,vec3 after,float&height)const{
  vec3 p=plan.local(before),q=plan.local(after);
  if(abs(p.y)>.47f)return 0;
  bool owns=plan.owns(before);
  if(!owns&&(q.z< -Lot::ramp||abs(q.x)>plan.width*.5f+.18f||
             (q.z<-.16f&&abs(q.x-plan.door)>plan.gap*.5f+.079f)))return 0;
  if(!owns&&p.z>=0)return 0;
  if(q.z>=-.169f&&(!plan.shopFloor(q)||!door.clear(plan,q)))return -1;
  if(q.z<0&&abs(q.x-plan.door)>plan.gap*.5f+.079f)return 0;
  height=plan.height(q.x,q.z);
  return 1;
 }
 bool rear(vec3 p)const{
  auto q=plan.local(p);
  return abs(q.x-plan.door)<.85f&&q.z>plan.depth-1.54f&&q.z<plan.depth;
 }
};
} // namespace retail
