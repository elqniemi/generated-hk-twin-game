#pragma once
#include "surface_transit.hpp"

namespace ferry {
// All motion is relative to the waterline. The renderer and the player use
// exactly the same transform, even when travel time is accelerated.
struct Pose {
 vec3 centre,right,up,bow;
 mat4 frame()const{return {vec4(right,0),vec4(up,0),vec4(bow,0),vec4(centre,1)};}
 vec3 point(vec3 v)const{return centre+right*v.x+up*v.y+bow*v.z;}
 vec3 local(vec3 p)const{
  vec3 v=p-centre;
  return {dot(right,v),dot(up,v),dot(bow,v)};
 }
};
inline Pose pose(const surface::Route&l,const surface::State&st,float seconds,float rain){
 vec3 p=l.pos(st.s),d=l.heading(st.s);
 float free=smoothstep(3.f,78.f,min(st.s,l.length-st.s));
 float wave=free*mix(.45f,1.f,rain)*(l.crossing==2?1.f:.82f);
 float phase=2.79f*l.crossing+(l.inbound?1.64f:0.f);
 float a=seconds*1.193f+phase,b=seconds*1.778f+.38f*phase;
 float heel=.0128f*sin(a)+.0065f*sin(b);
 float trim=.0049f*cos(1.11f*a)+.0023f*sin(1.32f*b);
 float turn=dot(l.heading(st.s+7.f)-l.heading(st.s-7.f),out(d))*st.speed;
 heel=heel*wave+.013f*clamp(turn,-1.f,1.f)*free;
 trim=trim*wave+.006f*smoothstep(2.f,9.f,st.speed)*free;
 p.y+=wave*(.081f*sin(b)+.047f*cos(a));
 vec3 up=unit(Y-out(d)*heel-d*trim),right=unit(cross(d,up));
 return {p,right,up,unit(cross(up,right))};
}
inline float doorSide(const surface::Route&l,const surface::State&st){
 return st.stop<0?0.f:l.side[st.stop]*st.doors;
}
}
