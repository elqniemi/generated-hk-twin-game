#pragma once
#include "metro.hpp"

namespace frontage {
// The building tile can stream in before the station or bus shelter. Retain
// only the measured bounds, never pointers into another tile's meshes.
struct Reservation {
 vec3 c,r;
 float halfWidth,halfDepth,low,high;
 bool entrance,flight=false;
 float rise=0;
 bool overlaps(vec3 center,vec3 axis,float w,float d,float bottom,float top)const{
  if(bottom>=high||top<=low)return false;
  auto n=out(axis),side=out(r),v=center-c;
  float a=abs(dot(r,axis)),b=abs(dot(r,n));
  return abs(dot(v,axis))<w+a*halfWidth+b*halfDepth&&
         abs(dot(v,n))<d+b*halfWidth+a*halfDepth&&
         abs(dot(v,r))<halfWidth+a*w+b*d&&
         abs(dot(v,side))<halfDepth+b*w+a*d;
 }
 // Intersect this rectangle with a strip of fixed depth normal to a
 // shopfront. Project only the intersection onto the shop's horizontal axis.
 pair<float,float> interval(vec3 center,vec3 axis,float d)const{
  vec3 diff=c-center,side=out(r);
  float x=dot(diff,axis),w=abs(dot(axis,r))*halfWidth+abs(dot(axis,side))*halfDepth;
  float lo=x-w,hi=x+w;
  auto clip=[&](vec3 v,float size){
   float scale=dot(axis,v);if(abs(scale)<.00001f)return;
   float middle=dot(diff,v)/scale;
   float radius=(size+d*abs(dot(out(axis),v)))/abs(scale);
   lo=max(lo,middle-radius);hi=min(hi,middle+radius);
  };
  clip(r,halfWidth);clip(side,halfDepth);
  return {lo,hi};
 }
};
struct Reservations {
 map<Key,vector<fitout::Passage>> portals;
 map<Key,vector<Reservation>> tiles;
 void add(Reservation s){
  auto extent=abs(s.r)*s.halfWidth+abs(out(s.r))*s.halfDepth;
  auto lo=key(s.c-extent),hi=key(s.c+extent);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
   tiles[{x,z}].push_back(s);
 }
 Reservations(){
  for(int i=0;i<int(db.stations.size());i++){
   // Use the same threshold measurement as Metro::load without fitting
   // every station's platform screens when the first shop streams in.
   auto plan=db.metro.load({i,0});
   if(db.stations.at(i).code=="SYP")Metro::bonhamStair(plan);
   vector<const Feature*> entries,floors,ramps,links;
   for(const auto& f:plan){
    if(f.k==7&&!f.sub)floors.push_back(&f);
    if(f.k==9)ramps.push_back(&f);
    if(f.k==10&&f.sub==1)entries.push_back(&f);
    if(f.k==12)links.push_back(&f);
   }
   auto doors=arrival::openings(i,plan,entries,floors,links,ramps);
   for(const auto& t:doors){
    // Facade solids also exist at short station buildings without retail
    // faces. Cut the actual triangles, including setback walls, on both
    // sides of the measured opening. The reveals remain station geometry.
    auto reveal=t;
    reveal.depth=max(3.21f,reveal.depth);
    reveal.width+=.46f;
    reveal.run+=.55f;
    fitout::Passage passage(reveal);passage.limit[5]=.22f;
    passage.limit[4]=3.62f;passage.hi.y+=.16f;
    auto lo=key(passage.lo),hi=key(passage.hi);
    for(int x=lo.first-1;x<=hi.first+1;x++)for(int z=lo.second-1;z<=hi.second+1;z++)
     portals[{x,z}].push_back(passage);
    float back=t.walkway?1.64f:max(t.depth,3.1f),front=t.run+.33f;
    float low=min(t.ground,t.p.y)-.24f,high=max(t.ground,t.p.y)+3.62f;
    float w=max(t.width,t.shaftWidth)*.5f+.43f;
    add({t.p+t.n*((front-back)*.5f),t.r,w,(front+back)*.5f,low,high,true});
    if(!t.walkway)add({t.p+t.n*(t.front()*.5f),t.r,t.foreWidth(),t.front()*.5f,low,high,false});
   }
  }
  for(const auto& tile:db.stops.index)for(auto& stop:db.stops.load(tile.first)){
   if(stop.p.empty())continue;
   auto p=stop.p.front();
   // Shelter direction is chosen later from the local roads. Reserve the
   // full turning envelope around its flag, including the rear ad panel.
   float radius=stop.flags&1?4.25f:stop.flags&2?2.62f:stop.flags&4?1.08f:.72f;
   float ground=db.ground(p);
   add({p,X,radius,radius,ground-.29f,ground+3.46f,false});
  }
  // Some station approaches share a building with a separate street stair
  // or escalator. Its geometry lives in the public passages pack. Mirror
  // the widths in passageWidth and ignore elevated and buried flights.
  for(const auto& tile:db.structures.index)for(auto& f:db.structures.load(tile.first)){
   bool stairs=f.sub==8||f.sub==12;
   if(!stairs&&!(f.flags&8))continue;
   for(size_t j=1;j<f.p.size();j++){
    vec3 a=f.p[j-1],b=f.p[j];
    float length=dist(a,b);if(length<.05f)continue;
    bool flight=stairs&&abs(a.y-b.y)>.25f;
    if(!flight&&!(f.flags&8))continue;
    float nearA=abs(a.y-db.ground(a)),nearB=abs(b.y-db.ground(b));
    if(min(nearA,nearB)>1.65f)continue;
    float half=f.sub==8?.82f:f.sub==12?1.125f:f.sub==2?1.85f:f.sub==4?2.325f:f.sub==10?.825f:1.43f;
    auto axis=out(unit(horiz(b-a)));
    float low=min(a.y,b.y)-.35f,high=max(a.y,b.y)+(f.flags&8?2.97f:1.2f);
    add({(a+b)*.5f,axis,half+.15f,length*.5f+.18f,low,high,flight,flight,b.y-a.y});
   }
  }
 }
 bool hit(vec3 p,vec3 r,float w,float z0,float z1,float h,bool entranceOnly=false,vector<pair<float,float>>* cuts=nullptr,bool flightOnly=false)const{
  auto c=p+out(r)*((z1+z0)*.5f);
  float d=(z1-z0)*.5f;
  auto extent=abs(r)*(w*.5f)+abs(out(r))*d;
  auto lo=key(c-extent),hi=key(c+extent);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   auto tile=tiles.find({x,z});if(tile==tiles.end())continue;
   for(const auto& s:tile->second)if((!entranceOnly||s.entrance)&&(!flightOnly||s.flight)&&s.overlaps(c,r,w*.5f,d,p.y,p.y+h)){
    if(!cuts)return true;
    cuts->push_back(s.interval(c,r,d));
   }
  }
  return cuts&&!cuts->empty();
 }
 bool stair(vec3 p,vec3 r,float w,float h)const{return hit(p,r,w,-1.73f,.23f,h,true,nullptr,true);}
 struct Recess {float left,right,depth,landing;};
 // An ascending public stair can pass right through the standard 1.73 m
 // shop backing. Follow it to the inner landing and close the aperture
 // behind the flight. Bound the depth on long or nearly parallel runs.
 vector<Recess> landings(vec3 p,vec3 r,float w,float h)const{
  vec3 n=out(r),c=p-n*1.73f;
  auto extent=abs(r)*(w*.5f)+abs(n)*.07f;
  auto lo=key(c-extent),hi=key(c+extent);
  vector<Recess> pockets;
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   auto tile=tiles.find({x,z});if(tile==tiles.end())continue;
   for(const auto& s:tile->second){
    if(!s.flight||!s.overlaps(c,r,w*.5f,.07f,p.y,p.y+h))continue;
    vec3 half=-out(s.r)*(s.halfDepth-.18f)+Y*(s.rise*.5f);
    auto a=s.c-half,b=s.c+half;
    if(dot(b-a,n)>0.f)std::swap(a,b);
    float z0=dot(p-a,n),z1=dot(p-b,n);
    if(z1<1.56f||z0>1.84f||z1-z0<.19f)continue;
    float reach=min(z1,5.61f);
    auto point=[&](float d){return mix(a,b,clamp((d-z0)/(z1-z0),0.f,1.f));};
    auto end=point(reach);
    float x0=dot(point(1.73f)-p,r),x1=dot(end-p,r);
    float side=s.halfWidth/max(.48f,abs(dot(r,s.r)));
    float left=max(-w*.5f,min(x0,x1)-side),right=min(w*.5f,max(x0,x1)+side);
    if(right-left>.18f)pockets.push_back({left,right,reach+.687f,clamp(end.y,p.y,p.y+max(0.f,h-1.98f))});
   }
  }
  // Neighbouring tiles can contribute identical intervals. Adjacent
  // escalators may share a single landing.
  std::sort(pockets.begin(),pockets.end(),[](auto& a,auto& b){return a.left<b.left;});
  size_t count=0;
  for(auto q:pockets){
   if(count&&q.left<=pockets[count-1].right+.03f){
    auto& previous=pockets[count-1];
    previous.right=max(previous.right,q.right);
    if(q.depth>previous.depth){previous.depth=q.depth;previous.landing=q.landing;}
   }else pockets[count++]=q;
  }
  pockets.resize(count);
  return pockets;
 }
 // Keep the longest usable stretch inside the original tenant's slot.
 // Overlapping stair, landing and walkway reservations are unioned first.
 pair<float,float> frontageSpan(vec3 p,vec3 r,float w,float h)const{
  vector<pair<float,float>> cuts;
  if(!hit(p,r,w,-1.73f,.23f,h,true,&cuts))return {0,w};
  std::sort(cuts.begin(),cuts.end());
  float left=-w*.5f;
  pair<float,float> result{0,0};
  auto retain=[&](float right){
   if(right-left>result.second)result={(right+left)*.5f,right-left};
  };
  for(auto cut:cuts){retain(cut.first-.038f);left=max(left,cut.second+.038f);}
  retain(.5f*w);
  return result;
 }
};
const Reservations& transit(){
 static const Reservations zones;
 return zones;
}
} // namespace frontage
