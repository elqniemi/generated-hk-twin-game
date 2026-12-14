#pragma once
#ifdef HARBOUR_FILM_MASTER
#include "night_walker.hpp"
#include "keepsake.hpp"

// These cues run only on the opt-in recording build. Camera operators
// stand in the same world and follow the same timed ships as passengers.
struct OneFrame {
 string shot;
 night_walker::Shot actor=night_walker::Shot::None;
 keepsake::Shot print=keepsake::Shot::None;
 float seconds=0;
 mat4 deck{1};
 OneFrame(){
  if(auto*name=std::getenv("HARBOUR_TAKE"))shot=name;
  using Shot=night_walker::Shot;
  if(shot=="register")actor=Shot::Register;
  if(shot=="notice")actor=Shot::Notice;
  if(shot=="crossing")actor=Shot::Crossing;
  if(shot=="portrait")actor=Shot::Portrait;
  if(shot=="reverse")actor=Shot::Reverse;
  if(shot=="strip"){actor=Shot::Strip;print=keepsake::Shot::Checkout;}
  if(shot=="proof")print=keepsake::Shot::Ferry;
 }
 void start(int frame,int fps){
  seconds=float(frame)/fps;
  night_walker::take(actor,seconds);
 }
 void operate(Camera&cam,const surface::Passenger&ride){
  if(shot.empty())return;
  deck=ride.ship()?ride.deck.hull.frame():mat4(1);
  night_walker::camera(cam,deck);
  if(print!=keepsake::Shot::None){
   float t=smoothstep(.04f,print==keepsake::Shot::Checkout?4.25f:5.11f,seconds);
   keepsake::camera(cam,print,deck,t);
   return;
  }
  // Motor, operator breathing and shoulder torque have different
  // frequencies. Never rotate a rendered image or introduce edge bars.
  float t=seconds,amount=.0041f,bias=0;
  if(shot=="minibus"||shot=="nathan"||shot=="island"||shot=="tram"){
   amount=.012f;bias=shot=="nathan"?.047f:shot=="minibus"?-.063f:-.033f;
  }else if(shot=="tail"||shot=="crossing"||shot=="gate"||shot=="rail"){
   amount=.0158f;bias=shot=="tail"?-.059f:.041f;
  }else if(shot=="register"||shot=="notice"||shot=="windows"){
   amount=.009f;bias=shot=="notice"?-.025f:.017f;
  }else if(shot=="near"||shot=="wake")amount=.0015f;
  if(shot=="window"&&ride.ship()){
   // Match the preceding portrait and the reverse. Keep the tracked
   // pan, but see the shore from the clerk's eyes at the lower rail.
   auto eye=night_walker::marker()+vec3(.158f+.022f*smoothstep(0.f,3.8f,t),1.632f,0);
   cam.eye=vec3(deck*vec4(eye,1));
  }
  if(shot=="wake"){
   // Lose ground on the ferry. Follow the propeller wash down as the
   // illuminated cabin recedes, leaving the skyline above the transom.
   cam.eye-=cam.dir*(2.44f*t);
   cam.dir=unit(cam.dir-Y*.089f*smoothstep(0.f,4.4f,t));
  }
  float sway=sin(1.957f*t)+.32f*sin(4.6f*t)+.14f*sin(6.7f*t);
  cam.roll+=bias+amount*sway;
  cam.dir=unit(cam.dir+amount*(Y*(.37f*sin(2.07f*t)+.071f*sin(7.7f*t))+
               unit(cross(cam.dir,Y))*(.5f*sin(1.28f*t)+.116f*sin(5.2f*t))));
 }
 void draw(Renderer&r){
  // The same strip is already resting beyond the scanner during the
  // over-shoulder shot. Only the next take uses the macro camera.
  if(actor==night_walker::Shot::Register)keepsake::draw(r,keepsake::Shot::Checkout);
  else if(print!=keepsake::Shot::None)keepsake::draw(r,print,deck);
 }
};
#endif
