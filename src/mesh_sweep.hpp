#pragma once
#include "mesh.hpp"
#include <initializer_list>

namespace mesh_detail {
// A single tube swept through the bends of a pipe, handle or glass coil.
// Transport the section frame between rings so elbow joints are watertight.
inline void pipe(Mesh&m,float radius,Paint finish,const vec3* path,int count,int sides){
 if(count<2||sides<3)return;
 auto&indices=finish.m==73?m.transparent:m.idx;
 vec3 r=unit(cross(Y,path[1]-path[0]),X);
 u32 first=m.v.size();
 for(int i=0;i<count;i++){
  vec3 tangent(0);
  if(i)tangent+=unit(path[i]-path[i-1]);
  if(i+1<count)tangent+=unit(path[i+1]-path[i]);
  tangent=unit(tangent);
  vec3 s=unit(cross(tangent,r),Z);r=cross(s,tangent);
  for(int j=0;j<sides;j++){
   float t=2*PI*j/sides;
   vec3 n=cos(t)*r+sin(t)*s;
   m.vertex(path[i]+n*radius,n,{t*radius,float(i)*radius},finish);
   if(!i)continue;
   u32 a=first+(i-1)*sides+j,b=first+(i-1)*sides+(j+1)%sides;
   indices.insert(indices.end(),{a,b,b+sides,a,b+sides,a+sides});
  }
 }
}

inline void pipe(Mesh&m,float radius,Paint finish,const vector<vec3>&path,int sides=6){
 pipe(m,radius,finish,path.data(),int(path.size()),sides);
}
// Literal paths need no temporary vector allocation.
inline void pipe(Mesh&m,float radius,Paint finish,std::initializer_list<vec3> path,int sides=6){
 pipe(m,radius,finish,path.begin(),int(path.size()),sides);
}
} // namespace mesh_detail
