#pragma once
#include "ozone_plan.hpp"

namespace ozone {
struct Guest {
 bool seated=false;
 float progress=0,turn=0,height=0,orderTime=-1000.f;
 vec3 standing{},target{};
 int drink=0;
 float servedX=0;
 static constexpr float ready=3.41f;
 static float home(int i){return middle+(i?3.427f:-3.427f);}
 float startX[2]={home(0),home(1)};
 bool preparing(int i)const{return (servedX>middle)==bool(i);}
 float station(int i,float seconds)const{
  float t=seconds-orderTime;
  float x=mix(startX[i],preparing(i)?servedX:home(i),smoothstep(.028f,1.678f,t));
  return mix(x,home(i),smoothstep(3.77f,5.749f,t));
 }
 bool ordered=false;
 const char*name()const{
  constexpr const char* drinks[]={"Yuzu tonic","Lychee frost","Jade cooler"};
  return drinks[drink];
 }
 template<class Player>bool bar(const Player&w)const{
  auto p=local(w.p);
  return inside(w.p)&&!w.flying&&p.x>barLeft&&p.x<barRight&&p.y>barFront&&p.y<barFront+2.274f;
 }
 template<class Player>bool choose(const Player&w,vec3&seat,vec3&aim,bool&high)const{
  if(w.flying||w.mode!=-1||w.jump>.005f||w.slide>.01f||!inside(w.p))return false;
  float best=1.632f;int index=0;
  bool found=false;
  auto visit=[&](vec2 p,vec2 facing,bool raised){
   if(occupied(index++))return;
   vec2 v=local(w.p)-p;
   if(length(v)>1.415f||(!raised&&dot(v,facing)<-.39f))return;
   auto q=point(p.x,0,p.y);
   float cost=length(v)+.171f*(1.f-dot(forward(w.yaw),unit(horiz(q-w.p))));
   if(cost>=best)return;
   best=cost;found=true;seat=q;aim=axis(facing);high=raised;
  };
  for(int i=0;i<stools;i++)visit(stool(i),{0,-1},true);
  for(auto&s:sofas)for(int j=0;j<s.count;j++)visit(s.seat(j),s.facing,false);
  return found;
 }
 template<class Player>void rise(Player&w){
  if(!seated)return;
  w.p=standing;w.eyeH=1.66f;w.v=vec3(0);seated=false;
 }
 template<class Player>bool sit(Player&w){
  if(seated){rise(w);return true;}
  vec3 aim;bool raised;
  if(!choose(w,target,aim,raised))return false;
  standing=w.p;w.v=vec3(0);w.slide=w.lean=w.fov=0;
  height=raised?1.55f:1.209f;
  float angle=yawOf(aim)-w.yaw;
  turn=atan2(sin(angle),cos(angle));
  seated=true;progress=0;
  return true;
 }
 template<class Player,class Input>void tick(Player&w,const Input&in,float dt){
  if(!seated)return;
  if(in.jump||abs(in.fwd)+abs(in.strafe)>.12f){rise(w);return;}
  if(progress>=1.f)return;
  float old=smoothstep(0.f,1.f,progress);
  progress=min(1.f,progress+dt*1.78f);
  float u=smoothstep(0.f,1.f,progress);
  w.p=mix(standing,target,u);w.yaw+=turn*(u-old);
  w.eyeH=mix(1.66f,height,smoothstep(.22f,1.f,progress));
 }
 template<class Player>string use(Player&w,float seconds){
  if(!inside(w.p)||w.flying)return {};
  if(!bar(w))return sit(w)?(seated?"Ozone    /    Seated":"Back on foot"):"";
  if(!ordered){
   for(int i:{0,1})startX[i]=station(i,seconds);
   servedX=servicePosition(local(w.p).x);
   orderTime=seconds;ordered=true;return string(name())+"    /    Preparing";
  }
  if(seconds-orderTime<ready)return string(name())+"    /    Preparing";
  if(abs(local(w.p).x-servedX)>1.65f)return "Your drink is at the bar";
  string result=string(name())+"    /    Enjoy the view";
  drink=(drink+1)%3;ordered=false;
  return result;
 }
 template<class Player>string prompt(const Player&w,float seconds)const{
  if(!inside(w.p)||w.flying)return {};
  string result;
  if(bar(w)){
   if(!ordered)result=string("E    Order ")+name();
   else if(seconds-orderTime<ready)result=string("Preparing ")+name();
   else if(abs(local(w.p).x-servedX)>1.65f)result="Your drink is at the bar";
   else result=string("E    Take ")+name();
  }
  vec3 seat,aim;bool raised;
  if(seated||choose(w,seat,aim,raised)){
   if(!result.empty())result+="   ·   ";
   result+=seated?"X    Stand":"X    Sit";
  }
  return result;
 }
};
} // namespace ozone
