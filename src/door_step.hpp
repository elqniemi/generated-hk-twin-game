#pragma once
#include "navigation.hpp"

// A platform door is tied to one particular car, even on a curved track.
// Work in the same car frame as the coach builder and the moving screen mask.
struct DoorStep {
 vec3 start{},end{},outer{},inner{};
 float elapsed=0,duration=0,before=0,via=0,lengthMetres=0;
 bool active()const{return elapsed<duration;}
 void startWalk(Walker&w,vec3 from,vec3 viaA,vec3 viaB,vec3 to){
  start=from;end=to;outer=viaA;inner=viaB;
  before=distance(from,viaA);via=before+distance(viaA,viaB);
  lengthMetres=via+distance(viaB,to);
  duration=clamp(.19f+lengthMetres*.33f,.49f,1.66f);elapsed=0;
  w.p=from;w.v={};
 }
 void advance(Walker&w,float dt){
  elapsed=min(elapsed+dt,duration);
  // A short acceleration and braking interval keeps the stride continuous.
  float t=elapsed/duration;
  constexpr float a=.16f;
  float fraction=(t<a?t*t/(2*a):t>1-a?1-a-sq(1-t)/(2*a):t-a*.5f)/(1-a);
  float d=lengthMetres*fraction;
  vec3 p=d<before?mix(start,outer,d/before):
         d<via?mix(outer,inner,(d-before)/(via-before)):
         d<lengthMetres?mix(inner,end,(d-via)/(lengthMetres-via)):end;
  if(!active())p=end;
  w.phase+=distance(p,w.p)*2.34f;
  w.v=active()?(p-w.p)/max(.00001f,dt):vec3(0);
  w.p=p;
 }
 struct Door {
  int car=-1;
  float z=0,side=1;
  vec3 centre{},normal{},axis{};
  vec3 at(float across,float along=.325f)const{return centre+normal*across+axis*along;}
  vec3 lobby()const{return at(2.97f,0);}
 };
 // Automatic walk-up requires the player to already be at a clear door.
 // An assisted E crossing can start a step or two further from the glass.
 static Door nearest(const Railway&r,const Train&tr,vec3 p,bool aboard,bool assisted=true){
  Door pick;
  if(tr.line<0||tr.stop<0||tr.open<.68f||tr.remaining<1.53f)return pick;
  const auto&s=r.services[tr.line];
  float best=1e8f;
  for(int car=0;car<s.cars;car++){
   if(aboard&&car!=r.currentCar)continue;
   coaches::Pose pose(s,r.carS(s,tr,car));
   vec3 normal=pose.right*tr.side;
   float x=dot(p-pose.p,normal);
   if(aboard?(x<-.88f||x>.93f):(x<1.49f||x>4.65f))continue;
   if(!assisted&&(aboard?x<.717f:x>2.42f))continue;
   float along=dot(p-pose.p,pose.axis)/max(.01f,len2(pose.axis));
   float z=4.32f*clamp(round(along/4.32f),-2.f,2.f);
   float dz=abs(along-z);
   if(dz>(assisted?2.36f:.51f))continue;
   vec3 centre=pose.p+pose.axis*z;
   if(abs(p.y-centre.y)>.28f)continue;
   float cost=sq(x-1.6f)+sq(dz);
   if(cost<best){best=cost;pick={car,z,tr.side,centre,normal,pose.axis};}
  }
  return pick;
 }
 static bool landing(const Metro&m,vec3 p){
  if(!m.support(p)||!m.clearHead(p,.21f))return false;
  for(auto q:m.columns)if(abs(q.y-p.y)<1.9f&&dist(q,p)<.78f)return false;
  return true;
 }
};
