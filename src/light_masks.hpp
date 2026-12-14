#pragma once
#include "mesh.hpp"

// Each axis splits the neighbourhood into 16 slabs. The bitwise AND of
// three slab masks conservatively covers one cell in a 16^3 light grid.
// The outer cells extend to infinity, so also work at telephoto range.
struct LightMasks {
 static constexpr int bins=16;
 static constexpr int limit=24;
 array<u32,3*bins> bits{};
 static int bin(float offset,int axis){
  return int(clamp(offset*(axis==1?.5f:.25f)+8.f,0.f,15.f));
 }
 void insert(int i,const Light&lamp,vec3 eye){
  vec3 radius(lamp.radius+.025f);
  if(!lamp.downlight)radius+=xyz(abs(lamp.halfSpan));
  auto centre=lamp.p-eye;
  for(int axis=0;axis<3;axis++){
   int first=bin(centre[axis]-radius[axis],axis);
   int last=bin(centre[axis]+radius[axis],axis);
   for(int index=first;index<=last;index++)bits[index*3+axis]|=1u<<i;
  }
 }
 u32 visible(vec3 delta)const{
  return bits[bin(delta.x,0)*3]&bits[bin(delta.y,1)*3+1]&bits[bin(delta.z,2)*3+2];
 }
};
