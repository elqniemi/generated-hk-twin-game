#pragma once
#include "ozone_guest.hpp"
#include "citizens.hpp"
#include "render.hpp"

namespace ozone {
struct Venue {
 Guest guest;
 GPU scene;
 bool built=false;
 void render(Renderer&r,const Crowd&){
  if(!inside(r.cam.eye))return;
  if(!built){
   Mesh m;
   m.box(point(0,-.165f,(back+front)*.5f),east,width*2,.329f,front-back,{0x342d37,SLAB});
   m.box(point(liftX,-.165f,(liftZ+back)*.5f),east,3.722f,.329f,back-liftZ,{0x342d37,SLAB});
   vector<vec3> outline;
   for(vec2 q:{vec2(-width,front),vec2(width,front),vec2(width,corner-width),
               vec2(corner-rim,rim),vec2(rim-corner,rim),vec2(-width,corner-width)})
    outline.push_back(point(q.x,0,q.y));
   m.polygon(outline,{},{0x635751,SLAB});
   for(size_t i=1;i<outline.size();i++){
    auto a=outline[i],b=outline[(i+1)%outline.size()];
    m.pane((a+b)*.5f+Y*1.82f,b-a,Y*3.64f,{0x71899c,47});
    m.rod(a+Y*1.1f,b+Y*1.1f,.041f,{0xa49679,METAL});
   }
   scene.upload(m);built=true;
  }
  r.draw(scene);
 }
};
} // namespace ozone
