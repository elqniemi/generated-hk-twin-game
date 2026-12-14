#pragma once
#include "ozone_guest.hpp"
#include "ozone_shell.hpp"
#include "ozone_bar.hpp"
#include "ozone_seating.hpp"
#include "ozone_terrace.hpp"
#include "ozone_light.hpp"
#include "ozone_people.hpp"

namespace ozone {
inline Geometry build(int quality){
 Geometry scene;
 auto&g=scene.groups;
 design::shell(g[Interior],quality);
 design::cabinet(g[Bar],quality);design::island(g[Bar],quality);
 design::deck(g[Music],quality);
 design::lounge(g[Salon],quality,false);design::lounge(g[Patio],quality,true);
 design::outer(g[Outside]);design::terraceDetails(g[Outside]);
 for(int i=0;i<terraceSeats/2;i++)design::skyCounter(g[FirstCounter+i],i,quality);
 scene.collect();return scene;
}
inline void lobbyLights(vector<Light>&lights,vec3 eye){
 if(dist(eye,origin)>98.f||eye.y>32.f)return;
 auto p=threshold(),n=-forward(streetYaw()),r=rightOf(n);
 if(distance(p,eye)>35.f)return;
 lights.push_back({p+n*.91f+Y*2.984f,{.966f,.579f,.31f},5.7f,flat(r)*1.48f});
 for(float side:{-1.f,1.f})lights.push_back({p+n*.317f+r*(side*3.13f)+Y*2.471f,
                             {.366f,.259f,.187f},3.72f,flat(r)*.953f});
}
struct Venue {
 Guest guest;
 LoungeLight light;
 Batches scene;
 GPU people,entrance;
 int quality=-1;
 u32 built=0;
 bool renderEnclosed(Renderer&r,const Crowd&crowd){
  if(!inside(r.cam.eye)||!Views(r).enclosed())return false;
  r.streetRain=false;r.covered=true;r.skyPending=false;
  r.world.set("doorCount",0);r.world.set("numHoles",0);
  render(r,crowd);return true;
 }
 void render(Renderer&r,const Crowd&crowd){
  if(!inside(r.cam.eye)){
   if(quality>=0){
    quality=-1;scene.release();people.release();light.release();
   }
   if(dist(r.cam.eye,origin)>146.f||r.cam.eye.y>92.f)return;
   if(distance(r.cam.eye,street())>74.f)return;
   if(!entrance.vao)entrance.upload(design::lobby());
   r.draw(entrance);
   return;
  }
  if(quality!=r.quality||built!=seed){
   auto mesh=build(r.quality);scene.upload(mesh);
   light.init(mesh.lights,r.quality);quality=r.quality;built=seed;
  }
  Mesh figures;Views views(r);
  visitors(figures,crowd,guest,views,r.time,r.quality);
  people.upload(figures,GL_STREAM_DRAW);
  light.render(r,scene,people,views);
 }
};
} // namespace ozone
