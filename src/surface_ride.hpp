#pragma once
#include "surface_landing.hpp"
#include "surface_planner.hpp"

namespace surface {
inline void departures(Canvas&c,vec3 p,Call selected,float time){
 auto calls=alternatives(p,selected);
 if(calls.empty())return;
 // The highlighted direction stays first. The remaining rows are in
 // departure order, using the same clock as vehicles in the street.
 std::stable_sort(calls.begin()+1,calls.end(),[&](Call a,Call b){
  return a.line().wait(a.stop,time)<b.line().wait(b.stop,time);
 });
 int count=min(3,int(calls.size()));
 float x=c.w-344,y=23,height=68+count*29;
 c.round(x,y,321,height,9,ink,.94f);
 c.text(x+16,y+20,16,selected.platform().name,paper,194);
 c.text(x+305,y+20,14,selected.platform().zh,muted,96,1);
 for(int j=0;j<count;j++){
  float row=y+49+j*29;auto call=calls[j];auto&l=call.line();
  if(j==0)c.round(x+7,row-13,307,26,4,0x263e50);
  auto tint=colour(l.kind);
  c.text(x+16,row,14,l.code,tint,45);
  c.text(x+65,row,14,direction(l),j==0?paper:muted,162);
  auto wait=l.wait(call.stop,time);
  c.text(x+305,row,14,call.open(time)?"Board":wait<1?"Arriving":duration(wait),j==0?tint:paper,69,1);
 }
 c.text(x+16,y+height-16,12,"SIMULATED",muted);
 string change=c.touch?"More   /   Change line":"X    Change line";
 c.text(x+305,y+height-16,13,calls.size()>1?change:c.touch?"More   /   Transit":"Y    Directions",mint,178,1);
}
struct Passenger {
 int route=-1,destination=-1,view=0;
 bool active=false,express=false,requested=false;
 float start=0,heading=0;
 State state;
 Destination onward;
 const Route& line()const{return routes.at(route);}
 void board(Walker&w,int id,int to,float origin,float now){
  *this={};active=true;route=id;start=origin;destination=to;
  state=line().state(now-start);
  heading=yawOf(line().dir(state.s));
  w.place(line().pos(state.s),heading);
  w.pitch=-.085f;follow(w,now);
 }
 void follow(Walker&w,float now){
  state=line().state(now-start);
  auto d=line().dir(state.s);
  float angle=yawOf(d);
  w.yaw+=atan2(sin(angle-heading),cos(angle-heading));
  heading=angle;
  w.p=line().pos(state.s);w.v=d*state.speed;
 }
 void cycle(Walker&w){
  view=(view+1)%3;w.yaw=heading+(view==1?-1.28f:0.f);w.pitch=view==2?-.23f:-.085f;
 }
 void camera(Camera&cam,const Walker&w,float bob)const{
  auto&l=line();
  auto p=l.pos(state.s),d=l.dir(state.s),r=out(unit(horiz(d))),up=unit(cross(r,d));
  auto size=dimensions(l.kind);
  // Passenger seats are on the top deck when there is one. The second
  // view looks across the left-hand pavement. The chase camera can orbit.
  float eye=l.kind==Kind::LightRail?2.18f:l.kind==Kind::Minibus?1.72f:3.54f;
  float front=size.halfLength-(l.kind==Kind::LightRail?1.58f:1.04f);
  if(view==2){
   auto aim=p+up*(size.height*.6f);
   // Offset the orbit so a tram's contact wire never obscures its roof.
   auto gaze=forward(w.yaw+(isBus(l.kind)?0.f:.157f))*cos(w.pitch)+Y*sin(w.pitch);
   cam.eye=aim-gaze*(size.halfLength+8.8f);
   if(!isBus(l.kind))cam.eye.y=min(cam.eye.y,p.y+5.23f);
   cam.eye.y=max(cam.eye.y,db.ground(cam.eye)+1.2f);
   cam.dir=unit(aim-cam.eye);
   return;
  }
  float heave=bob*smoothstep(.03f,8.f,state.speed);
  float wave=sin(state.s*.74f)+sin(state.s*1.52f)*.18f;
  cam.eye=p+d*front+up*(eye+.005f*heave*wave)-r*(view==1?.68f:.43f);
  float relative=w.yaw-heading;
  cam.dir=unit((d*cos(relative)+r*sin(relative))*cos(w.pitch)+up*sin(w.pitch));
  cam.roll=heave*.0031f*wave;cam.nearPlane=.046f;
 }
 string prompt()const{
  if(state.stop>=0&&state.doors>.64f)return "E    Leave at "+line().stops[state.stop].name+"    ·    C    View";
  return string("E    ")+(requested?"Cancel stop":"Get off next")+"    ·    T    "+
         (express?"Normal speed":"Speed up")+"    ·    C    View";
 }
 void hud(Canvas&c)const{
  auto&l=line();int j=state.next;
  float x=c.w-344,y=23;
  auto tint=colour(l.kind);
  bool stopped=state.stop>=0;
  auto&next=l.stops[j];
  c.round(x,y,321,131,9,ink,.94f);
  c.text(x+17,y+20,13,l.code+"    →    "+direction(l),tint,245);
  if(express)c.text(x+302,y+20,14,"×4",amber,42,1);
  c.text(x+17,y+45,13,stopped?"AT STOP":"NEXT STOP",muted);
  c.text(x+301,y+45,14,(stopped?"Departs in ":"")+duration(state.remaining),paper,142,1);
  c.text(x+17,y+68,19,next.name,paper,287);
  c.rect(x+17,y+87,283,3,0x40525e);
  c.rect(x+17,y+87,283*state.s/l.length,3,tint);
  c.dot({x+17+283*state.s/l.length,y+88.5f},4.6f,tint);
  string exit=concise(l.stops[requested?j:destination].name);
  c.text(x+17,y+109,14,"Exit   "+exit,amber,287);
 }
};
}
