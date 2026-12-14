#pragma once
#include "driving_motion.hpp"
#include "macchina_car.hpp"

namespace driving_detail {
// Both mirrors take a reversed crop of one rear-facing panorama. Reuse
// resident opaque geometry, without streaming behind the player's back,
// changing the main camera or adding anything to the glass queue.
struct Mirrors {
 int width=0,height=0;
 GLuint target=0,colour=0,depth=0;
 GPU face,vehicles;
 vector<Traffic> nearby;
 Mesh moving;
 float last=-1e6f,heading=0;
 int weather=-1,quality=-1;
 vec3 atLast{};
 u32 signature=0;
 ~Mirrors(){release();}
 void release(){
  if(!target)return;
  glDeleteFramebuffers(1,&target);glDeleteTextures(1,&colour);glDeleteRenderbuffers(1,&depth);
  face.release();vehicles.release();
  target=colour=depth=0;last=-1e6f;
 }
 bool allocate(Renderer&r,int rows){
  release();height=rows;width=rows*3;
  glGenFramebuffers(1,&target);glBindFramebuffer(GL_FRAMEBUFFER,target);
  glGenTextures(1,&colour);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D_ARRAY,colour);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,width,height,1,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glFramebufferTextureLayer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,colour,0,0);
  glBindTexture(GL_TEXTURE_2D_ARRAY,r.tex[3]);
  glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);
  glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,width,height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
  glBindRenderbuffer(GL_RENDERBUFFER,0);
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){
   glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);release();height=-1;
   return false;
  }
  Mesh glass;
  for(float s:{-1.f,1.f}){
   vec3 c(-.415f,.627f,.304f*s),side=unit(s*Z+.21f*X),n=unit(X-.21f*s*Z);
   u32 start=glass.v.size();
   for(int i=0;i<24;i++){
    float angle=i*PI/12;
    float x=macchina::car_detail::softSquare(cos(angle)),y=macchina::car_detail::softSquare(sin(angle));
    vec3 pos=c+n*.0224f+side*(.0445f*x)+Y*(.0255f*y);
    glass.vertex(pos,n,{.5f+s*(.185f+.304f*x),.52f+.396f*y},{0xe2eff5,POSTER});
    if(i>1)glass.idx.insert(glass.idx.end(),{start,start+i-1,start+i});
   }
  }
  face.upload(glass);return true;
 }
 void refresh(Renderer&r,const CarState&s,const Streets&map,const City&city){
  last=r.time;atLast=s.p;heading=s.yaw;weather=r.weather;quality=r.quality;signature=seed;
  Camera c;
  c.eye=s.p+Y*(.91f+s.ride)-forward(s.yaw)*.56f;
  c.dir=unit(-forward(s.yaw)-Y*(.076f+s.pitch));c.roll=-s.bank;
  c.fov=38;c.nearPlane=.24f;c.halfViewport=vec2(width,height)*.5f;
  c.focal=.5f*height/tan(radians(.5f*c.fov));c.update(float(width)/height);
  glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,width,height);
  glClear(GL_DEPTH_BUFFER_BIT);
  r.world.use();r.global();r.world.set("vp",c.vp);r.world.set("invVP",c.inv);
  r.world.set("eye",c.eye);r.world.set("nearPlane",c.nearPlane);
  auto submit=[&](const GPU&gpu){
   r.triangles+=PacketList::enabled?gpu.drawVisible(r.inst,c):gpu.draw(r.inst);
   r.draws+=int(gpu.indices>0)+int(gpu.cubes>0);
  };
  auto groups=[&](const Groups&group,float range){
   for(auto&entry:group.parts)if(entry.second.visible(c,range))submit(entry.second.gpu);
  };
  bool high=r.quality>1;
  auto tunnel=road_tunnels::cameraPosition(c.eye);
  city.tunnels.reflect(c,submit);
  if(tunnel.depth()<12.f)for(auto&[key,tile]:city.tiles)if(dist(center(key),c.eye)<227.f){
   groups(tile->shells,high?109.f:76.f);groups(tile->roadsGeo,high?45.f:34.f);
   groups(tile->ground,high?78.f:58.f);groups(tile->bridges.elevated,53.f);
   if(r.quality>1){groups(tile->fixtures,18.f);groups(tile->posts.groups,18.f);}
  }
  if(!city.debris.idx.empty()||!city.debris.boxes.empty())submit(city.debrisGPU);
  if(r.quality>1&&tunnel.depth()<12.f)for(auto&item:city.faces){
   auto&front=item.second.geo;
   if(front.visible(c,16.f))submit(front.gpu);
  }
  // The main city culls traffic outside its forward field of view.
  // Request the same timetable at the same instant for following cars.
  moving.clear();nearby.clear();
  if(tunnel.depth()<12.f)map.sampleTraffic(nearby,s.p,r.time,62.f);
  for(auto&car:nearby){
   vec3 p=.5f*(car.a+car.b);
   if(dot(p-c.eye,c.dir)<-1.f)continue;
   auto d=unit(car.b-car.a);
   float range=max(21.f,dist(c.eye,p));
   if(car.service>=0){
    auto&line=surface::routes[car.service];
    float steer=surface::isBus(line.kind)?dot(out(d),line.dir(car.travel+4.4f))*.71f:0;
    surface::vehicle(moving,line,p,d,car.travel,range,0,car.doors,car.braking,false,steer);
   }else mobility::roadAtTravel(moving,p,d,car.type,car.id,range,car.travel,0);
  }
  if(!moving.v.empty()||!moving.boxes.empty()){vehicles.upload(moving,GL_STREAM_DRAW);submit(vehicles);}
  glDepthMask(GL_FALSE);r.uniforms(r.sky);r.sky.set("invVP",c.inv);r.sky.set("eye",c.eye);
  r.fullscreen();glDepthMask(GL_TRUE);
  glBindFramebuffer(GL_FRAMEBUFFER,r.fbo);glViewport(0,0,r.w,r.h);r.uniforms(r.world);
  if(tunnel.depth()>0){r.world.set("wet",.025f);r.world.set("rain",0.f);}
 }
 void draw(Renderer&r,const CarState&s,const Streets&map,const City&city,const mat4&basis){
  // About one texel per covered screen pixel. Quantize allocations when
  // resizing a window and keep the fast WebGL path to 144 by 48.
  constexpr int limit[]={48,64,96,128};
  int rows=clamp(16*((r.h+119)/120),48,limit[clamp(r.quality,0,3)]);
  if(height<0||((!target||height!=rows)&&!allocate(r,rows)))return;
  float interval=r.quality>1?.041f:.082f;
  if(abs(r.time-last)>=interval||weather!=r.weather||quality!=r.quality||signature!=seed||
     distance(atLast,s.p)>3.f||abs(wrap(s.yaw-heading))>.088f||r.temporal.still==1)
   refresh(r,s,map,city);
  // POSTER is the baked surface material in both world shaders. Restore
  // its atlas before the main transparent pass and the following frame.
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D_ARRAY,colour);
  r.model(basis);r.draw(face);glBindTexture(GL_TEXTURE_2D_ARRAY,r.tex[3]);
 }
};
} // namespace driving_detail
