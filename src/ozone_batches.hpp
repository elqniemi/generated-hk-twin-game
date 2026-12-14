#pragma once
#include "ozone_plan.hpp"
#include "render.hpp"

namespace ozone {
// Windows and the central path are inexpensive. Keep the thousand small
// bottle and seat parts in room-sized groups so a view over the skyline
// does not submit an entire lounge behind the lens, even on WebGL.
enum Part {Interior,Bar,Music,Salon,Outside,Patio,FirstCounter,Parts=FirstCounter+terraceSeats/2};
struct Geometry {
 array<Mesh,Parts> groups;
 vector<Light> lights;
 void collect(){
  for(auto&m:groups)lights.insert(lights.end(),m.lights.begin(),m.lights.end());
 }
};
struct Lens {
 mat4 vp;
 vec3 eye,dir;
 vec2 halfViewport{};
 float focal;
 struct {bool used=false;} coverage;
 array<vec4,6> planes;
 Lens(vec3 p,const mat4&matrix,float size):vp(matrix),eye(p),focal(size){
  auto m=transpose(vp);dir=unit(vec3(m[3]));
  int i=0;
  for(int j=0;j<3;j++)for(float s:{-1.f,1.f}){
   auto v=m[3]+s*m[j];
   planes[i++]=v/max(.000001f,length(vec3(v)));
  }
 }
 bool intersects(vec3 a,vec3 b)const{
  auto c=(a+b)*.5f-eye,size=(b-a)*.5f;
  for(auto v:planes)if(dot(vec3(v),c)+v.w+dot(abs(vec3(v)),size)<-.023f)return false;
  return true;
 }
};
struct Views {
 Lens main,reflected;
 bool floor;
 static float scale(int quality){return quality==3?.672f:quality==2?.512f:.331f;}
 explicit Views(const Renderer&r):
  main(transpose(mat3(east,Y,south))*(r.cam.eye-origin),r.cam.vp*mat4(mat3(east,Y,south)),r.cam.focal),
  reflected(vec3(main.eye.x,-main.eye.y,main.eye.z),main.vp*mat4(mat3(X,-Y,Z)),main.focal*scale(r.quality)),
  floor(r.quality&&(main.eye.z<front+2.34f||main.dir.z<.48f)){}
 // Reject the city only when an entire expanded window wall misses
 // the actual projection. Retain the reflected view, too. Roll, camera
 // height, body lens widening and subpixel jitter are already in vp.
 static bool windows(const Lens&lens){
  constexpr float pad=.264f;
  if(lens.intersects({-width-pad,-pad,front-pad},{width+pad,4.31f+pad,front+pad}))return true;
  for(float x:{-width,width})if(lens.intersects({x-pad,-pad,back-pad},{x+pad,4.31f+pad,front+pad}))return true;
  return false;
 }
 bool enclosed()const{
  auto p=main.eye;
  if(p.y<.3f||p.y>3.04f||p.z<liftZ+.282f||p.z>front-.431f||abs(p.x)>width-.446f)return false;
  if(p.z<back+.196f&&abs(p.x-liftX)>1.546f)return false;
  return !windows(main)&&(!floor||!windows(reflected));
 }
 bool visible(vec3 p)const{
  // Occupants, shakers, an outstretched arm and the served drink fit
  // inside this generous bound. A reflection can see a guest offscreen.
  auto a=p-vec3(1.16f,.059f,1.16f),b=p+vec3(1.16f,2.238f,1.16f);
  return main.intersects(a,b)||(floor&&reflected.intersects(a,b));
 }
};
struct Batches {
 struct Group {
  GPU gpu;
  vec3 lo,hi;
  void upload(const Mesh&m){
   lo=vec3(1e6f);hi=-lo;
   for(auto&v:m.v){lo=min(lo,v.pos);hi=max(hi,v.pos);}
   for(auto&b:m.boxes){
    vec3 e=.5f*(abs(b.r)+abs(b.u)+abs(b.n));
    lo=min(lo,b.center-e);hi=max(hi,b.center+e);
   }
   gpu.upload(m);
  }
 };
 array<Group,Parts> groups;
 void upload(const Geometry&source){
  for(int i=0;i<Parts;i++)groups[i].upload(source.groups[i]);
 }
 void release(){
  for(auto&g:groups){g.gpu.release();g.gpu.packets={};}
 }
 void draw(const Lens&c,int inst,Renderer*count=nullptr)const{
  for(auto&g:groups){
   if(!c.intersects(g.lo,g.hi))continue;
   auto&gpu=g.gpu;
   if(!count){gpu.draw(inst);continue;}
   count->triangles+=PacketList::enabled?gpu.drawVisible(inst,c):gpu.draw(inst);
   count->draws+=int(gpu.indices>0)+int(gpu.cubes>0);
  }
 }
 void glass(Renderer&r,const Lens&c,const mat4&frame)const{
  for(auto&g:groups)if(g.gpu.panes&&c.intersects(g.lo,g.hi))
   r.glassQueue.push_back({&g.gpu,frame,true});
 }
};
} // namespace ozone
