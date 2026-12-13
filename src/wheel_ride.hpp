#pragma once
#include "skyline_wheel.hpp"

// Ride camera follows the exact moving pin used by the wheel mesh. Booking
// the next cabin advances both the mechanical clock and the service clock.
struct WheelRide{
 int car=-1;bool fast=false;
 Walker landing;
 bool aboard()const{return car>=0;}
 static constexpr float revolution=300.f;
 static vec3 base(float side=-1){
  return db.floorPoint(HarbourWheel::hub+out(HarbourWheel::along())*(side*12.98f));
 }
 static bool atGate(const Walker&w){
  if(w.flying||w.mode!=-1||abs(w.p.x-HarbourWheel::hub.x)>20||abs(w.p.z-HarbourWheel::hub.z)>20)return false;
  return distance(base(),w.p)<6.31f||distance(base(1),w.p)<6.31f;
 }
 static vec3 feet(int slot,float time){
  return HarbourWheel::pivot(slot,mod(time,revolution)*(2*PI/revolution))-Y*2.65f;
 }
 static void skip(float dt,Renderer&r,Railway&rail){
  r.time+=dt;rail.tick(dt);r.temporal.reset();
 }
 void follow(Walker&w,float time)const{
  w.p=feet(car,time);w.v={};w.eyeH=1.214f;
 }
 void board(Walker&w,Renderer&r,Railway&rail,float elapsed=0){
  landing=w;landing.v={};landing.jump=landing.fall=0.f;
  float cycle=mod(r.time,revolution);
  float stamp=revolution/HarbourWheel::cabins;
  int arrival=int(ceil(cycle/stamp-.00001f));
  car=(HarbourWheel::cabins*2+HarbourWheel::cabins/2-arrival)%HarbourWheel::cabins;
  skip(max(0.f,arrival*stamp-cycle)+mod(elapsed,revolution),r,rail);
  skyline.wheel.inside=car;
  w.place(feet(car,r.time),.116f);w.pitch=-.11f;fast=false;follow(w,r.time);
 }
 void leave(Walker&w,Renderer&r,Railway&rail){
  auto phase=mod(r.time+revolution*(car/float(HarbourWheel::cabins)-.5f),revolution);
  if(phase>.02f)skip(revolution-phase,r,rail);
  w=landing;w.yaw=yawOf(unit(horiz(w.p-HarbourWheel::hub)));w.pitch=-.043f;
  car=skyline.wheel.inside=-1;fast=false;
 }
};
