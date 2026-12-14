#pragma once
#include "base.hpp"

namespace ferry {
// Ships, boarding ramps and passenger physics share a waterline origin.
// x points towards out(axis), y is metres above water, z points forward.
enum class Vessel { SunFast, HKKF, Star };
struct Spec {
 Vessel kind;
 float length,beam,deck,upper,access;
 const char* name;
};
inline constexpr array<Spec,3> vessels{{
 {Vessel::SunFast,40.0f,11.0f,2.15f,4.96f,11.f,"Sun Ferry  ·  Fast catamaran"},
 {Vessel::HKKF,40.0f,10.5f,2.15f,4.96f,11.f,"HKKF  ·  Hybrid catamaran"},
 {Vessel::Star,33.76f,8.6f,1.65f,4.42f,10.1f,"Star Ferry  ·  Double-ended"}
}};
inline constexpr const Spec& spec(int route){return vessels[route];}
inline constexpr const Spec& spec(Vessel kind){return spec(int(kind));}
inline vec3 boarding(const Spec&v,float side){
 return {side*v.beam*.5f,v.deck,v.access};
}
inline vec3 toWorld(vec3 origin,vec3 axis,vec3 p){
 return origin+out(axis)*p.x+Y*p.y+axis*p.z;
}
inline vec3 fromWorld(vec3 origin,vec3 axis,vec3 p){
 vec3 d=p-origin;
 return {dot(d,out(axis)),d.y,dot(d,axis)};
}
}
