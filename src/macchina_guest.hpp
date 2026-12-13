#pragma once
#include "macchina_seating_layout.hpp"
#include "macchina_layout.hpp"
#include "macchina_bar_fittings.hpp"
#include "navigation.hpp"

namespace macchina {
// Empty seats use the same local anchors as the upholstered meshes. A guest
// stands where they began. This keeps the return point in the public aisle.
struct Guest {
 bool seated=false;
 Walker standing;
 float progress=0,turn=0;
 vec3 target{};
 float height=0;
 bool choose(const Walker&w,vec3&position,vec3&orientation)const{
  if(w.flying||w.mode!=-1||w.jump>.005f||w.slide>.01f||!inside(w.p))return false;
  auto p=local(w.p);
  float best=1.383f;
  bool found=false;
  auto visit=[&](vec3 at,vec3 aim){
   float d=dist(at,p);
   if(d>1.31f)return;
   vec3 dir=unit(horiz(place(at)-w.p));
   d+=.122f*(1.f-dot(forward(w.yaw),dir));
   if(d>=best)return;
   best=d;position=at;orientation=aim;found=true;
  };
  mat3 flip(-X,Y,-Z);
  for(unsigned i=0;i<barSeats.size();i++)if(i!=2)
    visit(vec3(low+4.3f,.006f,back)+flip*barSeats[i],Z);
  for(auto seat:loungePlaces)
    visit(vec3(13.64f,.006f,4.97f)+flip*seat.p,flip*seat.facing);
  int id=0;
  for(auto table:diningSeats)for(auto seat:diningPlaces){
   if(id!=0&&id!=1&&id!=7&&id!=10)
    visit(vec3(table.x,.006f,table.z)+seat.p,seat.facing);
   ++id;
  }
  return found;
 }
 bool possible(const Walker&w)const{vec3 p,d;return choose(w,p,d);}
 bool sit(Walker&w){
  if(seated){rise(w);return true;}
  vec3 seat,orientation;
  if(!choose(w,seat,orientation))return false;
  standing=w;
  w.v=standing.v=vec3(0);w.slide=w.lean=w.fov=0;
  standing.eyeH=1.66f;
  target=place(at(seat,0)+orientation*.036f);
  height=seat.y+.737f;
  float angle=yawOf(side*orientation.x+depth*orientation.z)-w.yaw;
  turn=atan2(sin(angle),cos(angle));
  seated=true;progress=0;
  return true;
 }
 void rise(Walker&w){
  if(!seated)return;
  float yaw=w.yaw,pitch=w.pitch;
  w=standing;w.yaw=yaw;w.pitch=pitch;seated=false;
 }
 void tick(Walker&w,Controls in,float dt){
  if(in.jump||abs(in.fwd)+abs(in.strafe)>.12f){rise(w);return;}
  if(progress>=1.f)return;
  float old=smoothstep(0.f,1.f,progress);
  progress=min(1.f,progress+dt*1.83f);
  float u=smoothstep(0.f,1.f,progress);
  w.p=mix(standing.p,target,u);
  w.eyeH=mix(standing.eyeH,height,smoothstep(.22f,1.f,progress));
  w.yaw+=turn*(u-old);
 }
};
} // namespace macchina
