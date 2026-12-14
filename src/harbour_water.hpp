#pragma once
#include "mesh.hpp"
#include "draw_distance.hpp"

namespace harbourWater {
constexpr float level=.69f;
// The horizon origin advances in exact 80 m grid steps. The centre of
// the mesh is dense enough to displace visible swells near eye level,
// then successive square rings take the ocean past the far plane.
// Keeping shared edges between all rings also avoids clipping a pair of
// enormous triangles through the entire depth range at the waterline.
inline void surface(Mesh&m,vec3 origin,int quality){
 const float spacing=quality==0?8.f:4.f;
 const int half=int(80.f/spacing);
 constexpr float ring[]={84,92,108,136,208,384,720,1440,2880,5760,sight::farPlane*1.04f};
 int radius=half+int(std::size(ring)),n=2*radius+1;
 auto coordinate=[&](int i){
  int a=abs(i);
  if(a<=half)return i*spacing;
  return i<0?-ring[a-half-1]:ring[a-half-1];
 };
 auto base=u32(m.v.size());
 m.v.reserve(m.v.size()+n*n);m.idx.reserve(m.idx.size()+6*(n-1)*(n-1));
 for(int z=-radius;z<=radius;z++)for(int x=-radius;x<=radius;x++){
  m.vertex({origin.x+coordinate(x),level,origin.z+coordinate(z)},Y,{0,0},{0x527588,SEA});
  if(x==radius||z==radius)continue;
  u32 i=base+u32((z+radius)*n+x+radius),j=i+u32(n);
  m.idx.insert(m.idx.end(),{i,j,i+1,i+1,j,j+1});
 }
}
} // harbourWater
