#pragma once
#include "shop_plan.hpp"
#include "shop_light.hpp"
#include "pavement.hpp"
#include "footway_collision.hpp"
#include "walkway_mesh.hpp"

namespace retail {
// Only the accepted panels and trunks from the street solver are solid.
using Obstruction=streets::Obstruction;

// Project a complete segment into the doorway's rectangular approach.
// A post or corner at either end matters as much as the centre.
inline bool strip(const Lot&lot,vec3 a,vec3 b,float padding,float outwards=1.36f,float height=-1.f){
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
 return clip(x.x,y.x,lot.door-r,lot.door+r)&&clip(x.z,y.z,-outwards-padding,.046f+padding)&&
        (height<0||clip(x.y,y.y,-height-.04f,lot.head()+.071f));
}

template<class Town>
bool entranceClear(const Town&city,Lot&lot){
 vec3 apron=lot.entry(-.726f);
 if(frontage::transit().hit(apron,lot.r,1.094f,-.79f,.68f,2.4f,true))return false;
 for(auto&[key,t]:city.tiles){
  if(t->lod!=2||dist(center(key),apron)>170.f)continue;
  for(auto&o:t->shopLimits)if(strip(lot,o.a,o.b,o.radius,1.36f,o.height))return false;
  for(auto&o:t->posts.items)
   if(strip(lot,o.p-o.halfSpan,o.p+o.halfSpan,o.radius(),1.36f,o.height()))return false;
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

// Two surveyed buildings often have the same party wall. A few centimetres
// of clearance along that wall should cost a narrow return, not a whole
// room. Clip each adjoining edge to the requested depth, then reserve the
// exact width it needs. Never enlarge the opening or move the fascia.
struct Returns {
 float depth,left=0,right=0;
 void include(vec3 a,vec3 b,float half){
  if(a.z>b.z)std::swap(a,b);
  float lo=-.034f,hi=depth+.112f;
  if(b.z<lo||a.z>hi)return;
  float span=max(.00001f,b.z-a.z);
  float x=a.z<lo?mix(a.x,b.x,(lo-a.z)/span):a.x;
  float y=b.z>hi?mix(a.x,b.x,(hi-a.z)/span):b.x;
  if(x>y)std::swap(x,y);
  if(x>=0)right=max(right,half-x+.066f);
  else left=max(left,half+y+.066f);
 }
};

// Fitted public passages can run behind an apparently solid frontage.
// Intersect only the vertical range that crosses the room, so an upper
// deck, or a subway well below the floor, costs no retail space. Use the
// resolved bias and width, which include changes made for tight turns.
template<class Clip>
bool reservePassage(const Lot&lot,const walkway::Strip&s,Clip&&clip){
 if(s.portal())return true; // Already reserved by frontage::transit().
 float roof=s.tube()?walkway::subwayRoof:s.covered()?walkway::roof+.12f:2.064f;
 float low=lot.p.y-roof-.071f,high=lot.p.y+lot.ceiling+s.thickness()+.039f;
 if(min(s.a.y,s.b.y)>high||max(s.a.y,s.b.y)<low)return true;
 auto deck=s.footprint();
 vec3 a=deck.a,b=deck.b;
 if(a.y>b.y)std::swap(a,b);
 if(a.y<low)a=mix(a,b,(low-a.y)/(b.y-a.y));
 if(b.y>high)b=mix(a,b,(high-a.y)/(b.y-a.y));
 vec3 dir=unit(horiz(b-a),s.axis()),across=out(dir);
 a-=dir*.093f;b+=dir*.093f;
 float half=s.half+.064f;
 auto first=lot.at(0,0,.39f)-a;
 if(abs(dot(first,across))<=half&&dot(first,dir)>=0&&dot(first,dir)<=dist(a,b))return false;
 vec3 side=across*half;
 auto x=lot.local(a-side),y=lot.local(a+side),z=lot.local(b+side),w=lot.local(b-side);
 clip(x,y);clip(y,z);clip(z,w);clip(w,x);
 return true;
}

// The original block is only one part of a city survey. A second podium,
// kiosk or passage can cross it at street level. First try the full width,
// then recover the largest usable rectangle with the measured centre clear.
template<class Town>
bool fitStreet(const Town&city,Lot&lot){
 const float half=.5f*lot.width;
 Returns fit[]={{lot.depth},{min(lot.depth,5.2f)},{min(lot.depth,2.77f)}};
 auto clip=[&](vec3 a,vec3 b){
  if(min(a.x,b.x)>half+.066f||max(a.x,b.x)<-half-.066f)return;
  lot.clipLocal(a,b,.054f);
  for(auto&candidate:fit)candidate.include(a,b,half);
 };
 const auto&net=walkway::network();
 auto mid=lot.at(0,0,lot.depth*.5f);
 auto radius=abs(lot.r)*(half+.18f)+abs(lot.n)*(lot.depth*.5f+.18f);
 auto lo=key(mid-radius),hi=key(mid+radius);
 for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
  for(auto id:net.near({x,z}))if(!reservePassage(lot,net.strips[id],clip))return false;
 for(auto&[key,t]:city.tiles){
  if(t->lod!=2||dist(center(key),lot.p)>180.f)continue;
  for(auto&f:t->buildings){
   if(f.id==std::get<0>(lot.key)||f.b<lot.p.y+.19f||f.a>lot.p.y+lot.ceiling||f.p.empty())continue;
   if(walkway::within(f.p,lot.at(0,0,.39f)))return false;
   auto previous=lot.local(f.p.back());
   for(auto q:f.p){
    auto next=lot.local(q);
    clip(previous,next);
    previous=next;
   }
  }
 }
 if(lot.depth<2.72f){
  float area=0;
  Returns best{};
  for(auto&candidate:fit){
   float remaining=lot.width-candidate.left-candidate.right;
   if(remaining<max(2.51f,.66f*lot.span())||remaining*candidate.depth<=area)continue;
   best=candidate;area=remaining*candidate.depth;
  }
  if(area==0)return false;
  lot.inset(best.left,best.right);lot.depth=best.depth;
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
 ShopLight lighting;
 // Keep the opposite street section with the room. Moving leaves should
 // neither re-query the block atlas nor change the reflected skyline.
 vec3 opposite{};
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
