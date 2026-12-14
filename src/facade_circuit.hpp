#pragma once
#include "base.hpp"

namespace frontage {
// This is the same integer hash and circuit layout as data/facade.glsl.
// Float-only shader hashes drift between GLSL, native C++ and Wasm.
inline float circuit(int x,int y,u32 salt){
 u32 address=u32(x)*0x9e3779b9u ^ u32(y)*0x94d049bbu ^ (seed%10000) ^ salt;
 return (hash32(address)>>8)*(1.f/16777216.f);
}
inline vec3 roomSource(int x,int y,bool office,int tint){
 float roll=circuit(x,y,0);
 if(!office){
  float suite=circuit(x/2,y,31);
  float lit=smoothstep(.57f,.76f,suite*.7f+roll*.3f);
  vec3 warm=mix(vec3(1,.452f,.163f),vec3(1,.817f,.463f),roll);
  return lit*mix(warm,vec3(.62f,.85f,1),smoothstep(.795f,.924f,suite));
 }
 float suite=circuit(x/3,y,99),level=circuit(tint,y,73);
 float lit=smoothstep(.57f,.74f,suite*.599f+level*.316f+roll*.085f);
 float warm=circuit(x/3,y,27);
 return lit*mix(vec3(1,.618f,.279f),vec3(.631f,.827f,1),smoothstep(.23f,.69f,warm));
}
}
