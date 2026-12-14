#pragma once
#include "base.hpp"

namespace ferry::arcade {
// Centre of the four-faced clock in the Lands Department terminal mesh.
// Local x runs along the two colonnades. Local z points towards the street.
constexpr u32 building=1103121979u;
constexpr float dialHeight=25.092f,mastTop=32.713f;
inline const vec3 origin(-327.31f,0,3617.25f),axis=unit(vec3(.92388f,0,.3826834f)),street=out(axis);
inline vec3 point(float x,float y,float z){return origin+axis*x+Y*y+street*z;}
inline vec2 local(vec3 p){return {dot(p-origin,axis),dot(p-origin,street)};}
inline bool nearby(vec3 p){return abs(p.x-origin.x)<73&&abs(p.z-origin.z)<48;}

// The survey records a single outline around an open, two-storey
// passage. The stairs retain the actual 3DPN deck, risers and rails.
// At street level the surveyed paths lie on one continuous paved floor.
inline bool groundRoute(u32 id){
 switch(id){
  case 250016491:case 250019254:case 250019632:case 250019651:
  case 250019828:case 250019831:case 250019832:case 250019858:
  case 250019870:case 250019876:case 250019890:case 250019891:
  case 250019892:case 250020643:return true;
  default:return false;
 }
}
inline bool underRoof(vec3 p){
 if(p.x< -402||p.x> -235||p.z<3488||p.z>3665)return false;
 auto v=local(p);
 return (abs(v.x)<65.8f&&abs(v.y)<10.3f)||
        (abs(abs(v.x)-49.2f)<18.94f&&v.y< -26.28f);
}

struct Post {float x,z,halfX,halfZ;};
template<class Emit>void columns(Emit emit){
 for(float side:{-1.f,1.f}){
  for(float x:{-13.75f,-5.65f,5.46f,13.65f})
   emit(Post{x,9.81f*side,.772f,.817f});
  for(float x:{-64.f,-58.63f,-48.75f,-40.46f,-32.09f,-24.83f,-17.63f,
                17.68f,25.41f,33.13f,40.55f,57.96f,64.04f}){
   if(side>0&&x==-24.83f)continue; // Central pedestrian bridge
   if(side<0&&x==57.96f)continue;
   emit(Post{x,9.69f*side,.475f,.475f});
  }
 }
}
inline bool blocked(vec3 from,vec3 dest){
 if(!nearby(dest)||from.y>16.f)return false;
 auto q=local(dest),p=local(from);
 if(abs(q.x)>65.4f||abs(abs(q.y)-9.8f)>1.38f)return false;
 bool result=false;
 columns([&](Post post){
  auto gap=[&](vec2 v){
   auto d=max(abs(v-vec2(post.x,post.z))-vec2(post.halfX,post.halfZ),vec2(0));
   return dot(d,d);
  };
  auto near=gap(q);
  if(near<sq(.239f)&&near+.000008f<gap(p))result=true;
 });
 return result;
}
}
