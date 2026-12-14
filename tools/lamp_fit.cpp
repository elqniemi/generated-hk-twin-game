// Feed tools/luminaires.py the same seating, overpass limits and occupied
// volume as the local scene. This step does not read the fitted lamp index.
#include "streetscape.hpp"
#include <cstdio>

namespace {
vec3 bearing(vec3 p){
 float best=1e6f;
 vec3 n=Z;
 // Include adjacent owners. A road may run right along a 160 m tile seam.
 scenery::local(p).test(p,15.f,[&](const scenery::Span&s,vec3 nearest,float d2){
  if(s.elevated()||s.kind>scenery::Street)return false;
  float score=sqrt(d2)-s.half*.64f+(s.kind==scenery::Street?0.f:5.7f);
  if(score<best){
   best=score;
   n=unit(horiz(nearest-p),unit(out(horiz(s.b-s.a)),Z));
  }
  return false;
 });
 return n;
}
}
int main(){
 db.init();
 for(auto&entry:streets::survey().index){
  auto k=entry.first;
  streets::Map sector;sector.load(k);
  if(!sector.counts[streets::Lamp])continue;
  streets::Layout layout{sector,{}};
  layout.reserveApproaches();
  for(auto&m:sector.marks)if(m.layer==streets::Lamp){
   vec3 p=layout.seat(m.p);
   float mast=highways::lampHeight(p);
   int seat=sector.atWorld(p);
   int level=seat==7?3:streets::raised(seat)?2:(seat==8||seat==9)?4:seat?1:0;
   streets::LampArm arm;
   if(layout.measuredLamp(p,mast))arm=streets::LampArm::fit(layout,p,mast,bearing(p));
   else level=7;
   std::printf("%d %d %d %d %d %d %d\n",k.first,k.second,
     int(round((p.x-sector.origin.x)*50)),int(round((p.z-sector.origin.z)*50)),
     arm.yaw,arm.reach,level);
  }
 }
}
