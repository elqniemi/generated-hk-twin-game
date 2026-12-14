#pragma once
#include "mesh.hpp"
#include "nature_data.hpp"
namespace nature {
// The source finish is independent of the path profile. A mapped
// concrete footway can climb, follow a contour, or cross an urban park.
inline int pathFinish(Finish f,int fallback){
 switch(f){
  case Finish::Concrete:return HILL_SLAB;
  case Finish::Slab:return PATH_PLATES;
  case Finish::Pavers:return PATH_PAVERS;
  case Finish::Stone:return PATH_STONE;
  case Finish::Setts:return PATH_SETTS;
  case Finish::Asphalt:return HILL_WALK;
  case Finish::Earth:return PATH_EARTH;
  case Finish::Gravel:return PATH_GRAVEL;
  case Finish::Timber:return PATH_TIMBER;
  default:return fallback;
 }
}
// Reconstruct local coordinates after the triangles are cut against the
// DTM. Interpolating the mitres on the two ends keeps the joint continuous
// around a bend. x is signed half-widths, y is metres from the way origin.
inline void pathCoords(Mesh&m,size_t start,vec3 p,vec3 q,vec3 w,vec3 v,
                       vec3 d,float half,float along,float run){
 vec3 r=out(d);
 for(size_t j=start;j<m.v.size();j++){
  auto&vert=m.v[j];
  float x=clamp(dot(vert.pos-p,r)/max(.01f,half),-1.f,1.f);
  float t=dot(vert.pos-p-w*x,d)/max(.1f,dot(q-p+(v-w)*x,d));
  vert.uv={x,along+clamp(t,0.f,1.f)*run};
 }
}
}
