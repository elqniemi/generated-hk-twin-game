#pragma once
#include "render.hpp"

// World-space meshes. Local coordinates are right, up, forward, in metres.
// Both entry points append to the caller's existing streaming mesh.
namespace mobility {
namespace detail {
inline const Paint tyre(0x191b1d),trim(0x101419),steel(0xb9c2c2,METAL),glass(0x10232e,GLASS,.024f);
inline const Paint pane(0x416579,47),warm(0xffe6ae,PLAIN,.84f),white(0xf6faff,PLAIN,1.35f);
inline const Paint red(0xf02415,PLAIN,1.15f),amber(0xff9a24,PLAIN,.8f);
inline constexpr float sides[]={-1.f,1.f};

// Transform only the newly appended geometry. Optional road grade and the
// small roll and pitch of near boats do not change the simulation path.
struct Span {
 size_t vertices,boxes,lights;
 explicit Span(const Mesh&m):vertices(m.v.size()),boxes(m.boxes.size()),lights(m.lights.size()){}
 void rotate(Mesh&m,vec3 pivot,const mat3&rotation)const{
  auto point=[&](vec3 p){return pivot+rotation*(p-pivot);};
  for(size_t i=vertices;i<m.v.size();i++){
   auto&v=m.v[i];
   v.pos=point(v.pos);
   v.normal=packSnorm4x8(vec4(rotation*vec3(unpackSnorm4x8(v.normal)),0));
  }
  for(size_t i=boxes;i<m.boxes.size();i++){
   auto&b=m.boxes[i];b.center=point(b.center);
   b.r=rotation*b.r;b.u=rotation*b.u;b.n=rotation*b.n;
  }
  for(size_t i=lights;i<m.lights.size();i++)m.lights[i].p=point(m.lights[i].p);
 }
};
struct Frame {
 Mesh&m;vec3 p,r,f;
 Frame(Mesh&mesh,vec3 base,vec3 facing):m(mesh),p(base),r(out(facing)),f(facing){}
 vec3 pt(float x,float y,float z)const{return p+r*x+Y*y+f*z;}
 void box(float x,float y,float z,float w,float h,float l,Paint c){
  m.box(pt(x,y,z),r,w,h,l,c);
 }
 void end(float s,float x,float y,float z,float w,float h,Paint c){
  m.rect(pt(x,y,s*z),-r*(s*w),Y*h,c);
 }
 void side(float s,float x,float y,float z,float l,float h,Paint c){
  m.rect(pt(s*x,y,z),f*(s*l),Y*h,c);
 }
 void window(vec3 a,vec3 b,vec3 c,vec3 d,bool clear){
  if(!clear){m.quad(a,b,c,d,glass);return;}
  // Mesh::pane is rectangular. All four edges of a windscreen can taper.
  m.quad(a,b,c,d,pane);
  m.transparent.insert(m.transparent.end(),m.idx.end()-6,m.idx.end());m.idx.resize(m.idx.size()-6);
 }
 // Join consecutive pairs of vertices along a strip. Used for curved skins
 // and wheels so adjacent faces share their normals and streamed vertices.
 void strip(vec3 a,vec3 b,vec3 na,vec3 nb,Paint col,bool first){
  u32 i=u32(m.v.size());
  m.vertex(a,na,{0,0},col);m.vertex(b,nb,{0,1},col);
  if(!first)m.idx.insert(m.idx.end(),{i-2,i-1,i,i,i-1,i+1});
 }
};
} // detail
} // mobility
#include "mobility_road.hpp"
#include "mobility_marine.hpp"
