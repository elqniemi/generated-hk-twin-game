#pragma once
#include "ferry_pose.hpp"
#include "ferry_deck.hpp"
#include "navigation.hpp"

namespace ferry {
struct Passenger {
 vec3 feet{},velocity{},standing{};
 Pose hull{};
 bool seated=false;
 float look=0,tilt=0;
 int nearest(const Spec&v)const{
  // Restrict access to a seat on the same deck. A person in an aisle
  // must not snap through several passengers to a far window.
  auto&list=seats(v);
  int result=-1;float best=1.28f;
  for(int i=0;i<int(list.size());i++){
   auto&seat=list[i];
   if(abs(seat.p.y-feet.y)>.045f||occupied(v,i))continue;
   float gap=length(seat.p-feet);
   if(gap<best){result=i;best=gap;}
  }
  return result;
 }
 void board(Walker&w,const surface::Route&l){
  feet=spawn(spec(l.crossing),l.side[0]);
  w.yaw-=l.side[0]*1.95f;w.pitch=-.085f;
 }
 bool sit(Walker&w,const Spec&v,float heading){
  if(seated){feet=standing;seated=false;w.eyeH=1.66f;}
  else{
   int i=nearest(v);if(i<0)return false;
   auto&seat=seats(v)[i];
   standing=feet;seated=true;feet=seat.p;w.eyeH=1.214f;
   w.yaw=heading+(seat.facing==1?0.f:PI);
  }
  velocity=w.v={};w.p=hull.point(feet);w.motion={};return true;
 }
 bool walk(Walker&w,const Spec&v,Controls in,float dt,float heading,float door){
  // The velocity is deck-relative. Leaving the controls alone cannot
  // make the player slide aft, even at fast-forward speed.
  if(seated){
   if(in.jump||abs(in.fwd)+abs(in.strafe)>.15f)sit(w,v,heading);
   else return false;
  }
  auto direction=forward(w.yaw-heading);
  vec3 wish=direction*in.fwd+out(direction)*in.strafe;
  wish.z=-wish.z; // +z is forward in the ship frame.
  if(length(wish)>1.f)wish=unit(wish);
  float pace=in.walk&&!in.sprint?1.60f:in.sprint?4.6f:3.85f;
  velocity=mix(velocity,wish*pace,1.f-exp(-(length(wish)<.1f?17.f:11.f)*dt));
  auto before=feet;
  auto step=[&](vec3 delta){
   vec3 q=feet+delta;
   if(!support(v,feet,q,q.y,door))return false;
   feet=q;return true;
  };
  if(!step(velocity*dt)){
   if(!step(X*velocity.x*dt))velocity.x=0;
   if(!step(Z*velocity.z*dt))velocity.z=0;
  }
  float rise=feet.y-before.y;
  if(w.motion.footfall(rise,length(horiz(feet-before)),true,dt))
   w.eyeH=clamp(w.eyeH-rise*.71f,1.48f,1.82f);
  w.eyeH=mix(w.eyeH,1.66f,1.f-exp(-15*dt));
  auto old=w.v;
  w.v=horiz(hull.right*velocity.x+hull.bow*velocity.z);
  w.motion.integrate(w.yaw,w.pitch,w.v,old,rise,dt);
  w.phase+=length(w.v)*dt*Motion::cadence(length(w.v),pace<2.f);
  w.lean=mix(w.lean,-dot(w.v,out(forward(w.yaw)))*.0028f,1.f-exp(-9*dt));
  return abs(door)>.82f&&sign(door)*feet.x>.5f*v.beam-.117f;
 }
 void camera(Camera&cam,const Walker&w,const Spec&v,int view,float bob)const{
  cam.nearPlane=.045f;cam.interior=0;
  if(view==2){
   vec3 aim=hull.point({0,v.upper*.78f,0});
   auto gaze=forward(w.yaw)*cos(w.pitch)+Y*sin(w.pitch);
   cam.eye=aim-gaze*(v.length*1.03f);
   cam.eye.y=max(waterline+1.6f,cam.eye.y);cam.dir=unit(aim-cam.eye);cam.roll=0;
  }else if(view==1){
   // Lean over the brass rail in the final open bay. A camera set back
   // in the aisle looks through the rounded aft wheelhouse on departure.
   bool star=deck::star(v);
   float rail=star?deck::sideWall(v,true)+.27f:0.f;
   cam.eye=hull.point({rail,v.upper+1.61f,deck::start(v,true)+(star?.67f:.83f)});
   cam.dir=forward(w.yaw)*cos(w.pitch)+Y*sin(w.pitch);cam.roll=0;
  }else{
   // Follow the physical deck with the feet while the eyes compensate
   // most of a slow roll, as they do on a small boat in a cross sea.
   cam.eye+=(hull.up-Y)*(w.eyeH*.38f);
   cam.roll-=dot(hull.up,out(forward(w.yaw)))*.35f*bob;
  }
 }
};
}
