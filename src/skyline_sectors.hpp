#pragma once
#include "render.hpp"

// At long range keep the actual roof polygon, facade grid and occupancy.
// Nine 480 m source cells can share one buffer, transform and draw. A
// clockwise turn is then just a bounds check on already resident districts.
namespace skyline_sectors {
inline Key parent(Key k){
 auto divide=[](int v){return v/3-int(v%3<0);};
 return {divide(k.first),divide(k.second)};
}
inline vec3 midpoint(Key k){return center(k)*9.f;}
inline bool remote(Key k,vec3 p){
 // Nearest possible child centre is still outside the 2,930 m detail ring.
 return dist(midpoint(k),p)>3620.f;
}
using Index=map<Key,vector<Key>>;
inline void partition(Index&out,const Pack&data){
 out.clear();
 for(auto&entry:data.index)out[parent(entry.first)].push_back(entry.first);
}

// 1/16 m on the ground, at most 5.42 cm Euclidean error. Snapping to a
// common world grid makes the same corner identical in neighbouring sectors.
// Wall UVs are *integer* building, storey and window addresses. Tops use
// world position for the aerial texture. Avoid half floats: above 2048 they
// silently discard odd window numbers.
struct Vertex16 {
 int16_t position[3],grid[2],light;
 u32 normal,colour;
 static constexpr float step=1.f/16;
 Vertex16(const Vertex&v,vec3 origin):light(int16_t(v.emit)),normal(v.normal),colour(v.color){
  vec3 t=round((v.pos-origin)/step);
  for(int j=0;j<3;j++){
   if(abs(t[j])>=32768.f)throw std::runtime_error("Skyline outside sector");
   position[j]=int16_t(t[j]);
  }
  grid[0]=int16_t(round(v.uv.x));grid[1]=int16_t(round(v.uv.y));
 }
};
static_assert(sizeof(Vertex16)==20);
struct Batch {
 GLuint vao=0,vbo=0,ibo=0;
 int count=0;
 GLenum type=GL_UNSIGNED_SHORT;
 vec3 lo{1e6},hi{-1e6};
 mat4 transform{1};
 Batch()=default;
 Batch(const Batch&)=delete;
 Batch&operator=(const Batch&)=delete;
 ~Batch(){
  if(vao){glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);glDeleteVertexArrays(1,&vao);}
 }
 void upload(const Mesh&mesh,vec3 origin){
  count=int(mesh.idx.size());if(!count)return;
  transform=scale(translate(mat4(1),origin),vec3(Vertex16::step));
  vector<Vertex16> vertices;vertices.reserve(mesh.v.size());
  for(auto&v:mesh.v){
   vertices.emplace_back(v,origin);
   lo=min(lo,v.pos);hi=max(hi,v.pos);
  }
  lo-=vec3(Vertex16::step);hi+=vec3(Vertex16::step);
  glGenVertexArrays(1,&vao);glBindVertexArray(vao);
  glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex16),vertices.data(),GL_STATIC_DRAW);
  auto attr=[](int location,int n,GLenum type,bool normalized,size_t offset){
   glEnableVertexAttribArray(location);
   glVertexAttribPointer(location,n,type,normalized,sizeof(Vertex16),reinterpret_cast<void*>(offset));
  };
  attr(0,3,GL_SHORT,false,offsetof(Vertex16,position));
  attr(1,2,GL_SHORT,false,offsetof(Vertex16,grid));
  attr(2,4,GL_BYTE,true,offsetof(Vertex16,normal));
  attr(3,4,GL_UNSIGNED_BYTE,true,offsetof(Vertex16,colour));
  attr(4,1,GL_SHORT,false,offsetof(Vertex16,light));
  glGenBuffers(1,&ibo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
  // WebGL reserves 0xffff for primitive restart.
  if(mesh.v.size()<=65535){
   vector<u16> indices(mesh.idx.begin(),mesh.idx.end());
   glBufferData(GL_ELEMENT_ARRAY_BUFFER,count*sizeof(u16),indices.data(),GL_STATIC_DRAW);
  }else{
   type=GL_UNSIGNED_INT;
   glBufferData(GL_ELEMENT_ARRAY_BUFFER,count*sizeof(u32),mesh.idx.data(),GL_STATIC_DRAW);
  }
  glBindVertexArray(0);
 }
 void draw(Renderer&r,float range)const{
  if(!count||dist(r.cam.eye,clamp(r.cam.eye,lo,hi))>range||!r.cam.intersects(lo,hi))return;
  r.model(transform);
  glBindVertexArray(vao);glDrawElements(GL_TRIANGLES,count,type,nullptr);
  r.triangles+=count/3;r.draws++;
 }
};
}
