#pragma once
#include "ozone_guest.hpp"
#include "ozone_shell.hpp"
#include "ozone_bar.hpp"
#include "ozone_seating.hpp"
#include "ozone_light.hpp"
#include "ozone_people.hpp"

namespace ozone {
inline Mesh build(int quality){
 Mesh m;
 design::shell(m,quality);
 design::cabinet(m,quality);design::island(m,quality);design::deck(m,quality);
 design::lounge(m,quality);
 return m;
}
struct Venue {
 Guest guest;
 LoungeLight light;
 GPU scene,people,entrance;
 int quality=-1;
 u32 built=0;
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
  Mesh figures;
  visitors(figures,crowd,guest,xyz(local(r.cam.eye),r.cam.eye.y-level),r.time,r.quality);
  people.upload(figures,GL_STREAM_DRAW);
  light.render(r,scene,people);
 }
};
} // namespace ozone
