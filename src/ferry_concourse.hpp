#pragma once
namespace ferry {
inline void pierMesh(Mesh&m,Key k,int lod){
 for(const auto&walk:pier::approaches()){
  if(key((walk.stop.gate+walk.stop.shore)*.5f)!=k)continue;
  for(size_t i=1;i<walk.line.size();i++){
   vec3 a=walk.line[i-1],b=walk.line[i],u=walk.rim[i-1],v=walk.rim[i];
   m.quad(a-u,a+u,b+v,b-v,{0xb7b4a7,SLAB},{0,0},{dist(a,b)*.5f,1.65f});
  }
 }
}
}
