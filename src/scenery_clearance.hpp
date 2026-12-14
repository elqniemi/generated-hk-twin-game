#pragma once
#include "scenery_field.hpp"
#include "lane_clearance.hpp"
#include "ferry_arcade.hpp"

namespace scenery {
// A podium can be a separate parcel underneath several surveyed towers.
// A candidate on the podium must clear every portion above its own level,
// including a taller part with the same survey ID. Shrink the mounting pad
// before discarding it. Mapped rooftop hardware never enters this query.
inline float roofSpaceAt(const Field&field,vec3 p,float radius,float height){
 auto free=[&](float r){
  if(field.built(p,r+.096f,height))return false;
  return !field.test(p,r+.096f,[&](const Span&s,vec3 q,float){return s.crosses(p,height,q);});
 };
 if(free(radius))return radius;
 constexpr float minimum=2.15f;
 if(radius<=minimum||!free(minimum))return 0;
 float lo=minimum,hi=radius;
 for(int j=0;j<4;j++){
  float mid=(lo+hi)*.5f;
  if(free(mid))lo=mid;else hi=mid;
 }
 return lo;
}
inline float roofSpace(vec3 p,float radius,float height){
 return roofSpaceAt(local(p),p,radius,height);
}

// Never move a survey point. Reject the trunk only when its occupied
// volume intersects a walking line, a deck, a fixture or a swept vehicle.
// Inferred planting must additionally clear the entire paved shoulder.
inline bool trunk(vec3 p,float radius,float height,bool measured){
 // The terminal outline is open to pedestrians, but the arcade and
 // upper deck still occupy the volume above its granite promenade.
 if(ferry::arcade::underRoof(p)&&p.y<13.51f)return false;
 if(!measured&&ferry::arcade::nearby(p)){
  auto v=ferry::arcade::local(p);
  if(abs(v.x)<65.5f+.31f*height&&abs(v.y)<11.16f+.31f*height)return false;
 }
 float size=measured?radius:radius*1.56f+.13f;
 if(local(p).built(p,size,height))return false;
 bool conflict=local(p).test(p,size,[&](const Span&s,vec3 q,float d2){
  if(s.kind==Street)return false; // resolved against the pavement below
  if(s.kind==Tree)return !measured;
  if(s.walk()&&d2>=sq(s.width(measured)+size))return false;
  return s.crosses(p,height,q);
 });
 if(conflict)return false;
 streets::LaneClearance lanes(key(p));
 return !lanes.blocksTraffic(p,size,height)&&(measured||!lanes.conflicts(p,size));
}
// Reduce the clump rather than erase the verge wholesale. Short grass
// may feather over the worn edge of a path. Rocks, stumps and tall plants
// cannot occupy the centre or float over a covered stair.
inline float spread(vec3 p,float height,float reach,bool soft,u32 self=0){
 float room=reach;
 auto&field=local(p);
 if(field.built(p,min(.17f,reach),height))return 0;
 field.test(p,reach,[&](const Span&s,vec3 q,float d2){
  if(self&&self==s.id&&s.kind==Fixture)return false;
  if(s.kind==Tree&&soft)return false;
  float inset=soft&&height<.41f&&s.walk()?min(.19f,s.half*.24f):0;
  float gap=sqrt(d2)-s.half+inset;
  if(gap<room&&s.crosses(p,height,q))room=max(0.f,gap);
  return room<.05f;
 });
 if(room<min(.16f,reach*.42f)||room<reach*.22f)return 0;
 return min(room,reach);
}
inline float growth(vec3 p,float h,float factor){
 return spread(p,h*1.21f,h*factor,true)/factor;
}
inline bool bench(vec3 p,vec3 axis){
 streets::LaneClearance lanes(key(p));
 for(float x:{-.77f,-.385f,0.f,.385f,.77f}){
  vec3 seat=p+axis*x;
  if(lanes.blocksTraffic(seat,.37f,.98f)||local(seat).built(seat,.37f,.98f))return false;
  if(local(seat).test(seat,.37f,[&](const Span&s,vec3 q,float d2){
   if(s.kind==Street)return false;
   return d2<sq(s.width(true)+.37f)&&s.crosses(seat,.98f,q);
  }))return false;
 }
 return true;
}
}
inline bool trailConflict(vec3 p,float margin,bool measured=true){
 return scenery::local(p).path(p,margin,1.8f,measured);
}
