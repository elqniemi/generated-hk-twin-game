#pragma once
#include "render.hpp"
#include "road_tunnel_mesh.hpp"

namespace road_tunnels {
struct Scene {
 struct Chunk {
  GPU gpu;
  vector<Light> lights;
  vec3 center{};
  float radius=0;
  bool detailed=false,closed=false;
  unsigned touched=0;
 };
 map<Key,Chunk> chunks;
 unsigned frame=0;
 GPU aperture;
 // Preserve the main depth convention while moving only the city pass's
 // near plane to the visible mouth. This clips the infinite sea and fill
 // beyond the 53 m local cut range, including on a rising exit grade.
 struct PortalClip {
  mat4 vp{1};
  int location=-1;
  float start=0;
  static void range(float z){
#ifdef __EMSCRIPTEN__
   glDepthRangef(z,1.f);
#else
   glDepthRange(z,1.);
#endif
  }
  void prepare(Renderer&r,float distance){
   constexpr float farPlane=sight::farPlane;
   float n=r.cam.nearPlane;
   start=(1.f-n/distance)/(1.f-n/farPlane);
   location=r.world.loc("vp");
   vp=r.cam.vp;
   float scale=(farPlane+distance)/(farPlane-distance);
   for(int i=0;i<3;i++)vp[i].z=vp[i].w*scale;
   vp[3].z=-2.f*farPlane*distance/(farPlane-distance);
   // Apply the same near clip to underground rail geometry submitted
   // before the street opening pass. The local Tuen Ma alignment crosses
   // the road near Hung Hom and has its own independent height model.
   r.world.set("vp",vp);
  }
  void begin()const{
   if(location<0)return;
   glUniformMatrix4fv(location,1,GL_FALSE,value_ptr(vp));range(start);
  }
  void finish(Renderer&r){
   if(location<0)return;
   range(0);r.world.set("vp",r.cam.vp);location=-1;
  }
 } clip;
 vector<Light> lights;
 // Only remove fill in the immediate clearance envelope. Keep overhead
 // bridges, surface roads, adjacent tunnels and station entrances intact.
 void openings(vec3 eye,vector<RectHole>&holes)const{
  clip.begin();
  for(auto&seg:network().nearby(eye)){
   auto&a=seg.a();auto&b=seg.b();
   if(seg.bore->depth(a.s)>178.f&&seg.bore->depth(b.s)>178.f)continue;
   auto c=(a.p+b.p)*.5f;
   if(distance(c,eye)>52.f)continue;
   vec3 d=unit(horiz(b.p-a.p));
   float extra=min(a.flare,b.flare);
   c-=out(d)*(.5f*extra);
   float width=seg.bore->half+.43f+.5f*extra;
   float miter=max(abs(dot(a.across,d)),abs(dot(b.across,d)))*width;
   holes.push_back({c,out(d),width,(b.s-a.s)*.5f+miter+.026f,
     min(a.p.y,b.p.y)-.12f,max(a.p.y,b.p.y)+clearance});
  }
 }
 void select(vec3 eye,const Position&camera){
  frame++;lights.clear();
  for(auto&b:network().bores){
   if(camera.depth()>10&&camera.bore!=&b)continue;
   if(camera.bore!=&b&&min(dist(eye,b.sample(b.entry).p),dist(eye,b.sample(b.exit).p))>540.f)continue;
   int index=0;
   auto span=[&](float start,float end,bool closed){
    int n=int(ceil((end-start)/80.f));
    for(int j=0;j<n;j++,index++){
     float first=mix(start,end,float(j)/n),last=j+1==n?end:mix(start,end,float(j+1)/n);
     vec3 middle=b.sample(.5f*(first+last)).p;
     float radius=(last-first)*.5f+9.f;
     float gap=distance(eye,middle)-radius;
     if(gap>(camera.bore==&b?495.f:212.f))continue;
     // Keep the deep sections out of the street and sea views.
     if(camera.bore!=&b&&closed&&b.depth(.5f*(first+last))>125.f)continue;
     auto&chunk=chunks[{b.id,index}];
     chunk.touched=frame;
     bool detail=gap<142.f;
     if(!chunk.gpu.vao||chunk.detailed!=detail){
      Mesh m;Builder(b,m,detail).build(first,last,closed);
      chunk.gpu.upload(m);chunk.lights=std::move(m.lights);
      chunk.center=middle;chunk.radius=radius;chunk.detailed=detail;chunk.closed=closed;
     }
     if(gap<64.f)lights.insert(lights.end(),chunk.lights.begin(),chunk.lights.end());
    }
   };
   span(0,b.entry,false);span(b.entry,b.exit,true);span(b.exit,b.length,false);
  }
  for(auto it=chunks.begin();it!=chunks.end();){
   if(it->second.touched!=frame)it=chunks.erase(it);
   else ++it;
  }
 }
 static bool visible(const Chunk&chunk,const Camera&c){
  for(auto plane:c.planes)
   if(dot(vec3(plane),chunk.center-c.eye)+plane.w< -chunk.radius)return false;
  return true;
 }
 // Clear just the projected mouth in the existing depth attachment.
 // The open-cut walls and road are submitted immediately afterwards.
 // The car stays in ordinary depth space throughout the transition.
 void reveal(Renderer&r,const Position&camera){
  if(!camera||camera.depth()>0)return;
  auto&b=*camera.bore;
  auto q=b.sample(camera.s<b.entry?b.entry:b.exit);
  if(dot(q.p-r.cam.eye,r.cam.dir)<-7.f)return;
  Mesh m;
  float w=b.half+.49f;
  m.quad(q.point(-w),q.point(w),q.point(w,clearance),q.point(-w,clearance),0x111111);
  aperture.upload(m,GL_STREAM_DRAW);
  glColorMask(GL_FALSE,GL_FALSE,GL_FALSE,GL_FALSE);
  glDepthFunc(GL_ALWAYS);PortalClip::range(1.f);r.draw(aperture);
  PortalClip::range(0.f);glDepthFunc(GL_LEQUAL);
  glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
 }
 void submit(Renderer&r,const Position&camera){
  select(r.cam.eye,camera);
  if(chunks.empty())return;
  r.global();reveal(r,camera);
  float day=presets[r.weather].day;
  if(camera&&camera.depth()>-24.f&&camera.depth()<48.f){
   auto&b=*camera.bore;
   float s=camera.s<(b.entry+b.exit)*.5f?b.entry:b.exit;
   lights.push_back({b.sample(s).p+Y*3.32f,vec3(3.9f,4.23f,4.7f)*day,17.4f});
  }
  for(bool closed:{false,true}){
   r.environment(closed,lights);
   if(closed){r.world.set("wet",.025f);r.world.set("rain",0.f);}
   for(auto&[id,chunk]:chunks)if(chunk.closed==closed&&visible(chunk,r.cam))r.draw(chunk.gpu);
  }
  if(camera.depth()>=0.f){
   r.streetRain=false;r.covered=true;
  }else{
   r.environment(false,lights);r.world.set("wet",presets[r.weather].wet);r.world.set("rain",presets[r.weather].rain);
  }
 }
 // The opaque bore occludes the city. Avoid a street shadow pass and
 // full-city draw when the eye is well beyond the open portal.
 bool drawEnclosed(Renderer&r){
  auto camera=cameraPosition(r.cam.eye);
  clip.location=-1;
  if(camera.depth()<0.f)return false;
  // Driving keeps the city streaming within 225 m of the portals.
  // Fully underground cameras here belong to the separate metro layer.
  if(camera.depth()<225.f&&r.cam.interior>.99f)return false;
  auto&b=*camera.bore;
  auto mouth=b.sample(camera.s<(b.entry+b.exit)*.5f?b.entry:b.exit);
  float plane=dot(mouth.p-r.cam.eye,r.cam.dir);
  if(camera.depth()<225.f&&plane> -7.f){
   if(plane>3.f)clip.prepare(r,plane+10.f);
   return false;
  }
  r.world.set("doorCount",0);r.world.set("shaded",0);
  r.skyPending=plane>0;
  submit(r,camera);
  return true;
 }
 void draw(Renderer&r){
  clip.finish(r);
  submit(r,cameraPosition(r.cam.eye));
 }
 template<class Draw>void reflect(const Camera&c,Draw draw)const{
  for(auto&[id,chunk]:chunks)
   if(visible(chunk,c)&&dist(c.eye,chunk.center)<chunk.radius+128.f)draw(chunk.gpu);
 }
};
} // namespace road_tunnels
