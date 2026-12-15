#pragma once
#include "surface_landing.hpp"
#include "surface_planner.hpp"
#include "ferry_passenger.hpp"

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
 ferry::Passenger deck;
 bool ship()const{return active&&line().kind==Kind::Ferry;}
 bool canDisembark()const{
  return state.stop>=0&&state.doors>.64f&&(!ship()||state.remaining>=gangwayLead);
 }
 const ferry::Spec& vessel()const{return ferry::spec(line().crossing);}
 float rate()const{
  if(!express)return 1.f;
  if(!ship())return state.stop<0?4.f:1.f;
  if(state.stop>=0)return state.stop==0?6.f:1.f;
  // Ease down through the harbour approaches. The rate is a multiplier
  // on the timetable alone, so exterior weather and footsteps stay local.
  float d=min(state.s,line().length-state.s);
  if(line().crossing==2)return mix(6.f,12.f,smoothstep(52.f,125.f,d));
  return mix(5.f,48.f,smoothstep(198.f,895.f,d));
 }
 bool seat(Walker&w){
  return ship()&&!view&&deck.sit(w,vessel(),heading);
 }
 const Route& line()const{return routes.at(route);}
 void board(Walker&w,int id,int to,float origin,float now){
  *this={};active=true;route=id;start=origin;destination=to;
  state=line().state(now-start);
  heading=yawOf(line().heading(state.s));
  w.place(line().pos(state.s),heading);
  if(ship())deck.board(w,line());
  w.pitch=-.085f;follow(w,now);
 }
 bool follow(Walker&w,float now,Controls input={},float dt=0,float rain=0,float advance=0){
  state=line().state(now-start);
  auto d=line().heading(state.s);
  float angle=yawOf(d);
  w.yaw+=atan2(sin(angle-heading),cos(angle-heading));
  heading=angle;
  if(ship()){
   deck.hull=ferry::pose(line(),state,now-advance,rain);
   float door=canDisembark()?ferry::doorSide(line(),state):0.f;
   bool exit=dt>0&&!view&&deck.walk(w,vessel(),input,dt,heading,door);
   w.p=deck.hull.point(deck.feet);
   return exit;
  }
  w.p=line().pos(state.s);w.v=d*state.speed;return false;
 }
 void cycle(Walker&w){
  if(ship()){
   if(view==0){deck.look=w.yaw-heading;deck.tilt=w.pitch;}
   view=(view+1)%3;
   float rail=ferry::deck::star(vessel())?2.585f:PI;
   w.yaw=heading+(view==1?rail:view==2?-.67f:deck.look);
   w.pitch=view==2?-.205f:view==1?-.068f:deck.tilt;
   w.v=deck.velocity={};w.motion={};return;
  }
  view=(view+1)%3;w.yaw=heading+(view==1?-1.28f:0.f);w.pitch=view==2?-.23f:-.085f;
 }
 void camera(Camera&cam,const Walker&w,float bob)const{
  if(ship()){deck.camera(cam,w,vessel(),view,bob);return;}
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
 void cabin(Optics::Cabin&pane,const Camera&cam)const{
  if(!active||ship()||view==2)return;
  auto&l=line();
  auto d=l.dir(state.s),r=out(unit(horiz(d))),up=unit(cross(r,d));
  auto size=dimensions(l.kind);
  // Upper deck sill, side and forward corner in the very same frame as
  // the rendered vehicle. Leave opaque pillars and people to the Z pass.
  pane.place(r,up,d,cam.eye-l.pos(state.s),size.halfWidth-.012f,
             size.halfLength-(l.kind==Kind::Tram?.058f:0.f),size.height);
 }
 string prompt()const{
  if(ship()){
   string text=canDisembark()?"E    Disembark    ·    ":"";
   if(!view&&(deck.seated||deck.nearest(vessel())>=0))text+=deck.seated?"X    Stand    ·    ":"X    Sit    ·    ";
   return text+(express?"T    Normal speed":"T    Speed up")+"    ·    C    View";
  }
  if(canDisembark())return "E    Leave at "+line().stops[state.stop].name+"    ·    C    View";
  return string("E    ")+(requested?"Cancel stop":"Get off next")+"    ·    T    "+
         (express?"Normal speed":"Speed up")+"    ·    C    View";
 }
 void hud(Canvas&c)const{
  auto&l=line();int j=state.next;
  float x=c.w-344,y=23;
  auto tint=colour(l.kind);
  bool stopped=state.stop>=0;
  auto&next=l.stops[j];
#ifdef __EMSCRIPTEN__
  if(c.touch){
   // Use device text at phone sizes. Transfer only visible changes, even
   // when a slow crossing runs at a much higher display refresh rate.
   static std::array<int,7> previous{};
   int speed=express?int(round(rate())):0,progress=int(round(300.f*state.s/l.length));
   int exit=requested?j:destination;
   std::array<int,7> now{route,j,exit,state.stop,int(ceil(state.remaining)),speed,progress};
   if(now!=previous){
    previous=now;
    string label=ship()?string(vessel().name):l.code+"    ·    Exit at "+concise(l.stops[exit].name);
    string clock=(stopped?"Departs in ":"")+duration(state.remaining);
    EM_ASM({
     Module['touchRide'](UTF8ToString($0),UTF8ToString($1),UTF8ToString($2),$3,$4);
    },next.name.c_str(),label.c_str(),clock.c_str(),speed,progress);
   }
   return;
  }
#endif
  c.round(x,y,321,131,9,ink,.94f);
  c.text(x+17,y+20,13,l.code+"    →    "+direction(l),tint,245);
  if(express)c.text(x+302,y+20,14,"×"+to_string(int(round(rate()))),amber,42,1);
  c.text(x+17,y+45,13,ship()?(stopped?"AT PIER":"NEXT PIER"):stopped?"AT STOP":"NEXT STOP",muted);
  c.text(x+301,y+45,14,(stopped?"Departs in ":"")+duration(state.remaining),paper,142,1);
  c.text(x+17,y+68,19,next.name,paper,287);
  c.rect(x+17,y+87,283,3,0x40525e);
  c.rect(x+17,y+87,283*state.s/l.length,3,tint);
  c.dot({x+17+283*state.s/l.length,y+88.5f},4.6f,tint);
  string exit=concise(l.stops[requested?j:destination].name);
  c.text(x+17,y+109,14,ship()?string(vessel().name):"Exit   "+exit,amber,287);
 }
};
}
