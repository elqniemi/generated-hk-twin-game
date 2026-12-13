#pragma once
#include "base.hpp"

// Centre Point's north-facing wall in the LandsD building pack. Local X
// follows Gloucester Road east, Z runs straight into Shop 4, Y is up.
// The room proportions are estimated from four on-site reference photos.
namespace macchina {
constexpr u32 block=1103127069;
constexpr float low=9.30f,high=24.58f,back=10.22f,ceiling=3.45f;
constexpr float door=17.21f,opening=1.96f,floorHeight=4.15f;
constexpr vec3 a{1448.8900f,floorHeight,4319.4502f};
inline const vec3 side=unit(vec3{1472.6801f,floorHeight,4312.0898f}-a),depth=out(side);
inline const vec3 origin=a-side*2.95f;
inline vec3 place(vec3 p){return origin+side*p.x+Y*p.y+depth*p.z;}
inline vec3 local(vec3 p){return {dot(side,p-origin),p.y-floorHeight,dot(depth,p-origin)};}
inline mat4 matrix(){return mat4(vec4(side,0),vec4(Y,0),vec4(depth,0),vec4(origin,1));}
inline bool near(vec3 p){
 return abs(p.x-1464.f)<20.f&&abs(p.z-4319.f)<22.f&&abs(p.y-floorHeight)<4.4f;
}
inline bool inside(vec3 p){
 if(!near(p))return false;
 vec3 q=local(p);
 return q.x>=low&&q.x<=high&&q.z>=0&&q.z<back&&q.y>=-.48f&&q.y<ceiling+.01f;
}
inline bool forecourt(vec3 p){
 if(!near(p))return false;
 vec3 q=local(p);
 return q.x>low-.17f&&q.x<high+.17f&&q.z>=-3.46f&&q.z<back+.28f&&abs(q.y)<.82f;
}
inline bool exteriorDoor(vec3 p){
 vec3 q=local(p);
 return abs(q.x-door)<.77f&&q.z>-.86f&&q.z<.24f&&abs(q.y)<.48f;
}
struct Solid{float x,z,rx,rz;};
constexpr Solid diningSeats[]={{19.40f,1.66f,.42f,1.f},{21.31f,1.66f,.42f,1.f},{23.19f,1.66f,.42f,1.f},
                              {19.40f,4.31f,.42f,1.f},{21.31f,4.31f,.42f,1.f},{23.19f,4.31f,.42f,1.f}};
constexpr Solid fixed[]={
 {12.52f,1.535f,2.38f,1.065f},   // full-size display car
 {15.48f,2.41f,.252f,.252f},     // helmet in a vitrine
 {13.64f,4.97f,2.15f,1.388f},    // lounge
 {13.58f,9.04f,4.27f,1.20f},     // counter
 {18.55f,7.88f,.41f,.42f},       // structural column
 {23.61f,8.48f,.65f,.77f},       // drinks stand
 {9.7f,2.39f,.21f,.226f},
 {21.44f,9.94f,3.05f,.24f},
 {9.49f,4.45f,.156f,1.88f},
 {20.04f,7.41f,.312f,.31f},
};
inline bool blocked(vec3 q,float margin=.18f){
 auto hit=[&](Solid s){
  vec2 p=max(vec2(abs(q.x-s.x)-s.rx,abs(q.z-s.z)-s.rz),vec2(0));
  return dot(p,p)<=sq(margin);
 };
 if(q.x<=low+margin+.07f||q.x>=high-margin-.07f||q.z>back-.07f-margin)return true;
 if(q.z<.10f+margin&&abs(q.x-door)>opening*.5f-margin-.05f)return true;
 for(auto s:fixed)if(hit(s))return true;
 for(auto s:diningSeats)if(hit(s))return true;
 for(float x:{15.78f,15.24f,14.72f,14.04f,13.42f})if(hit({x,7.36f,.225f,.221f}))return true;
 return false;
}
inline bool approach(vec3 q){
 return q.x>low-.2f&&q.x<high+.2f&&q.z>=-.235f&&q.z<back+.2f&&abs(q.y)<.7f;
}
inline float height(vec3 q,float street){
 // The doorway is open. A low stone bevel follows the pavement to the
 // level floor. The same ramp is used by the mesh and the walker.
 return mix(street,floorHeight,clamp((q.z+.76f)/.92f,0.f,1.f));
}
}
