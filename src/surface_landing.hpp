#pragma once
#include "surface_models.hpp"
#include "navigation.hpp"

namespace surface {
// Prefer the actual boarding floor. The street search handles bus stops
// and rail stops whose boarding area is obstructed by a local fixture.
inline bool land(City&city,Walker&w,const Route&line,int stopIndex){
 const auto&stop=line.stops.at(stopIndex);
 if(line.kind==Kind::Ferry){
  auto&pier=line.pier(stopIndex);
  w.place(stop.p,yawOf(unit(horiz(pier.boardingPoint(ferry::spec(line.crossing))-stop.p))));
  return true;
 }
 auto p=line.pos(stop.s),d=unit(horiz(line.dir(stop.s))),left=-out(d);
 auto size=dimensions(line.kind);
 auto island=isBus(line.kind)?nullptr:trackMap().platform(stop.p);
 vec3 chosen{};float least=1e6f;
 for(float radius:{0.f,.85f,1.8f,3.2f,5.6f,9.f,15.f,24.f}){
  int count=radius==0?1:16;
  for(int j=0;j<count;j++){
   auto q=city.surfacePoint(stop.p+forward(j*2.f*PI/count)*radius);
   if(island&&radius==0)q=island->p;
   if(q.y<.85f||dot(q-p,left)<size.halfWidth+.47f||FairCourt::blocked(q))continue;
   auto tile=city.tiles.find(key(q));
   bool pavement=false;
   if(tile!=city.tiles.end()){
    auto&area=*tile->second;
    if(std::any_of(area.posts.items.begin(),area.posts.items.end(),[&](const auto&post){
      if(city.damage.broken(post))return false;
      auto base=foot(q,post.p-post.halfSpan,post.p+post.halfSpan);
      return dist(base,q)<.53f+post.radius();}))continue;
    pavement=streets::raised(area.survey.atPoint(q));
   }
   float cost=radius+(pavement||(island&&radius==0)?0.f:2.55f);
   if(cost>=least||w.insideBuilding(city,q,.36f))continue;
   int clear=0;
   for(auto step:{d,-d,left,-left}){
    Walker test;test.place(q,0);
    if(test.move(city,step*.42f))clear++;
   }
   if(clear<2)continue;
   least=cost+.3f*(4-clear);chosen=q;
  }
  if(least<radius+.7f)break;
 }
 if(least>=1e6f)return false;
 w.place(chosen,yawOf(unit(horiz(p-chosen))-d*.6f));return true;
}
}
