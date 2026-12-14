#pragma once
#include "walkway.hpp"
#include "ferry_piers.hpp"

// A dry camera can still see the rain outside. This lookup runs on the
// walking grid, independent of the shadow-map size, including on Fast.
namespace rainShadow {
inline bool covered(vec3 eye){
 if(eye.y<17.6f&&eye.y>1.3f&&ferry::arcade::underRoof(eye))return true;
 for(auto&walk:ferry::pier::approaches()){
  float level;
  if(!walk.floor(eye,level)||eye.y<level-.1f||eye.y>level+3.1f)continue;
  if(ferry::pierCeiling(at(eye,level))<5.f)return true;
 }
 auto&net=walkway::network();
 for(auto i:net.near(key(eye))){
  auto&s=net.strips[i];
  if(s.tube())continue;
  if(eye.y>max(s.a.y,s.b.y)+3.6f||eye.y<min(s.a.y,s.b.y)-19.f)continue;
  auto axis=s.axis();
  auto d=dot(eye-s.a,axis);
  if(d<0||d>s.run()||abs(dot(eye-s.a,out(axis))-s.bias)>s.half+.05f)continue;
  float above=eye.y-s.height(d/max(.01f,s.run()));
  if(above<-.06f||((s.covered()||(s.flags&hillside::conveyor))&&above<2.77f))return true;
 }
 return false;
}
}
