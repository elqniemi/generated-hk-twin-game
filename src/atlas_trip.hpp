#pragma once
#include "map_geometry.hpp"
#include "journey.hpp"

// A preview of the same services used by the platform guide. Only compute
// the two outdoor walks and timetable when the route changes or the atlas
// opens. Holding the map open pauses the train clock.
struct AtlasTrip{
 struct Section{
  vector<vec3> path;
  vector<vec3> stops;
  string line;
 };
 vector<Section> sections;
 Journey journey;
 Destination start,exit;
 wayfinding::Path onward;
 float seconds=0;
 bool underway=false;
 bool active()const{return journey.active();}
 void prepare(const Railway&rail,const Journey&current,Guidance&nav,int layer){
  *this={};
  if(!nav.active())return;
  underway=layer>=0||rail.riding>=0;
  if(underway)journey=current;
  else if(nav.via){
   start=nav.via;
   journey=Journey::plan(rail,nav.from,nav.to,start.at,true,nav.seconds());
  }
  if(!active())return;
  int final=journey.destination;
  exit=nav.goal.type==Destination::Exit&&nav.goal.index==final?
    nav.goal:Guidance::closestDoor(nav.goal.at,final);
  if(!nav.motor&&dist(exit.at,nav.goal.at)>8)
   onward=nav.network.plan(exit.at,nav.goal.at);
  seconds=float(journey.duration())+(underway?0:nav.seconds())+onward.time;
  for(auto&leg:journey.legs){
   auto&svc=rail.services.at(leg.from.line);
   Section s;s.line=svc.line;
   int first=leg.start(rail).point,last=leg.end(rail).point;
   if(sections.empty()&&rail.riding==leg.from.line){
    first=clamp(svc.segment(rail.onboard.s),first,last);
    s.path.push_back(svc.pos(rail.onboard.s));first=min(first+1,last);
   }
   for(int k=first;k<=last;k++)s.path.push_back(svc.path[k].p);
   for(int i=leg.from.index;i<=leg.last;++i){
    auto&stop=svc.stops[i];
    if(stop.point>=first)s.stops.push_back(svc.path[stop.point].p);
   }
   sections.emplace_back(std::move(s));
  }
 }
 template<class Fn>void bounds(Fn&&point)const{
  for(const auto&s:sections)for(vec3 p:s.path)point(flat(p));
  for(const auto&a:onward.points)point(flat(a.p));
  if(exit)point(flat(exit.at));
  if(start)point(flat(start.at));
 }
 string summary()const{
  if(journey.walking())return "Walk through concourse   ·   "+wayfinding::timeText(seconds);
  string s=to_string(journey.stops())+(journey.stops()==1?" stop":" stops");
  if(journey.changes())s+="   ·   "+to_string(journey.changes())+(journey.changes()==1?" change":" changes");
  return s+"   ·   "+wayfinding::timeText(seconds);
 }
 // Dots indicate the transfer between the street, concourse and platform.
 // Track runs and street walks follow the source linework, even around bays.
 void draw(Canvas&c,const chart::Projection&v,vec3 here,vec3 goal)const{
  if(!active())return;
  auto dotted=[&](vec2 a,vec2 b){
   float span=distance(a,b);
   if(span<3||!v.hits(a,b,3))return;
   for(float h=0;h<span;h+=7.5f){
    vec2 p=mix(a,b,h/span);if(!v.inside(p))continue;
    c.dot(p,2.7f,0x07252b);c.dot(p,1.9f,0xe5f2d6);
   }
  };
  vec2 prev=v(start?start.at:here);
  for(const auto&s:sections){
   if(s.path.empty())continue;
   dotted(prev,v(s.path.front()));
   u32 line=lineColor(s.line);
   for(int pass:{0,1,2}){
    auto a=v(s.path.front());float w=pass==0?10.f:pass==1?7.3f:4.7f;
    u32 colour=pass==0?0x061b2a:pass==1?0xe4f6ed:line;
    for(size_t i=1;i<s.path.size();i++){
     auto b=v(s.path[i]);
     if(distance(a,b)<2.9f&&i+1!=s.path.size())continue;
     if(v.hits(a,b,7)){
      c.line(a,b,w,colour);c.dot(a,w*.503f,colour);c.dot(b,w*.503f,colour);
     }
     a=b;
    }
   }
   for(size_t j=0;j<s.stops.size();++j){
    vec2 p=v(s.stops[j]);if(!v.inside(p,10))continue;
    float r=(j==0||j+1==s.stops.size())?6.8f:4.1f;
    c.dot(p,r+1.6f,0x071723);c.dot(p,r,paper);c.dot(p,r*.56f,line);
   }
   prev=v(s.path.back());
  }
  dotted(prev,v(exit.at));
  if(onward){
   dotted(v(exit.at),v(onward.points.front().p));
   for(int pass:{0,1}){
    auto a=v(onward.points.front().p);
    for(const auto&pt:onward.points){
     auto b=v(pt.p);
     if(v.hits(a,b,5)){
      float w=pass?4.1f:7.f;u32 colour=pass?0x50efd4:0x07252b;
      c.line(a,b,w,colour);c.dot(b,w*.51f,colour);
     }
     a=b;
    }
   }
   dotted(v(onward.points.back().p),v(goal));
  }
 }
};
