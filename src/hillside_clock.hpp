#pragma once
#include "hillside_motion.hpp"
#include <ctime>

namespace hillside {
// The local service day is independent of the selected sky, the machine
// running the game and any accelerated public transport clock.
struct Timetable {
 enum Mode {Local,Up,Down,Stopped};
 Mode mode=Local;
 float countdown=0;
 int requested=1;
 static int minute(std::time_t utc){
  return int(((utc%86400)+86400+8*3600)%86400)/60;
 }
 int target(std::time_t utc)const{
  return mode==Up?1:mode==Down?-1:mode==Stopped?0:scheduled(minute(utc));
 }
 static Mode parse(const string&name){
  if(name=="auto")return Local;
  if(name=="up")return Up;
  if(name=="down")return Down;
  if(name=="off")return Stopped;
  throw std::runtime_error("Expected --escalator auto, up, down or off");
 }
 static const char* status(int speed){return speed>0?"Uphill":speed<0?"Downhill":"Closed";}
 string label()const{
  if(mode==Local)return string("Auto · ")+status(direction);
  return status(target(0));
 }
 void sync(bool aboard,std::time_t utc){
  // A reversal must never move the step beneath a stationary passenger.
  // Complete this ride before applying the new direction.
  requested=target(utc);
  if(!aboard)service(requested);
  countdown=5.f;
 }
 void select(Mode setting,bool aboard){
  mode=setting;sync(aboard,std::time(nullptr));
 }
 void update(float dt,vec3 p,int layer){
  if(mode==Local&&(countdown-=dt)<=0){
   requested=target(std::time(nullptr));countdown=5.f;
  }
  if(requested!=direction&&(layer!=-3||!underfoot(p)))service(requested);
 }
};
}
