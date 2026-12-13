#pragma once
#include "metro.hpp"
#include "citizens.hpp"
#include "mobility.hpp"
vec3 along(const vector<vec3>&path,float offset,float total,vec3&dir){
 if(path.size()<2)return path.front();
 float t=fmod(offset,total);
 for(size_t j=1;j<path.size();j++){
  auto a=path[j-1],b=path[j];float d=length(b-a);
  if(t<=d||j==path.size()-1){dir=unit(horiz(b-a));return mix(a,b,clamp(t/max(.001f,d),0.f,1.f));}
  t-=d;
 }
 return path[0];
}
