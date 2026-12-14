#pragma once
#include "lane_clearance.hpp"

// A fixture can sit on a footpath beside a lane or directly under a deck.
// Keep the survey point fixed and turn or shorten the overhang independently.
namespace streets {
struct LampArm {
 u8 yaw=0,reach=0;
 vec3 axis()const{return forward(yaw*(2*PI/256));}
 static float offset(int reach){
  constexpr float length[]={1.63f,1.08f,.61f,0.f};
  return length[reach];
 }
 // The envelope includes the diffuser and cable fairing, down to the
 // lower strut connection. Keep the lamp inside the flyover trim radius.
 template<class Layout> bool obstructed(const Layout&layout,vec3 p,float mast)const{
  vec3 n=axis();
  float end=offset(reach);
  auto&field=scenery::local(p);
  vec3 a=p+Y*(mast-.72f);
  if(layout.railConflict(a,a+n*(end+.45f),.22f,.74f))return true;
  auto collision=[&](vec3 q,float radius,float height){
   if(field.built(q,radius,height)||LaneClearance::blocksTraffic(q,radius,height))return true;
   return field.test(q,radius,[&](const scenery::Span&s,vec3 nearest,float){
    if(s.kind==scenery::Fixture&&dist(nearest,p)<.01f)return false;
    return s.kind>=scenery::Deck&&s.kind!=scenery::Street&&s.crosses(q,height,nearest);
   });
  };
  for(float t=.25f;t<end-.3f;t+=.21f)
   if(collision(a+n*t,.135f,.72f))return true;
  for(float t:{-.32f,0.f,.32f})
   if(collision(a+n*(end+t)+Y*.4f,.255f,.32f))return true;
  return false;
 }
 template<class Layout> static LampArm fit(const Layout&layout,vec3 p,float mast,vec3 n){
  auto heading=u8(int(round(yawOf(n)*(256/(2*PI)))));
  // A low underpass calls for the short bracket, even if a full-size
  // arm would just miss the underside of the overpass.
  for(int length=mast<5.4f?1:0;length<3;length++)for(int turn:{0,16,-16,32,-32,64,-64}){
   LampArm aim{u8(heading+turn),u8(length)};
   if(!aim.obstructed(layout,p,mast))return aim;
  }
  return {heading,3}; // A post-top downlight with no arm.
 }
};
}
