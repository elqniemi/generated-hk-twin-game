#pragma once
#include "ferry_pose.hpp"
#include "ferry_vessel.hpp"

namespace ferry {
// One pose per scheduled sailing. Reserve hull space before drawing ambient
// marine traffic, then replay these poses in the colour pass. No ship changes
// position between the reservation, passenger camera and wake history.
struct Fleet {
 Vessels boats;
 struct Sailing {const surface::Route*line;surface::State state;Pose frame;float elapsed;bool ridden;};
 array<Sailing,6> trips;
 int count=0;
 void prepare(const Renderer&r,int aboard){
  count=0;
  mobility::beginPassengerTraffic();
  for(int id=0;id<int(surface::routes.size());id++){
   auto&line=surface::routes[id];
   if(line.kind!=surface::Kind::Ferry)continue;
   line.runs(r.time,[&](float start,surface::State st){
    auto h=pose(line,st,r.visualTime(),presets[r.weather].rain);
    auto&v=spec(line.crossing);
    mobility::reserveFerry(h.centre,h.bow,v.length,v.beam);
    trips.at(count++)={&line,st,h,r.time-start,id==aboard};
   });
  }
 }
 void draw(Renderer&r,const Crowd&crowd){
  boats.crowd=&crowd;
  for(int i=0;i<count;i++){
   auto&trip=trips[i];
   auto&l=*trip.line;auto&st=trip.state;auto&h=trip.frame;
   auto&v=spec(l.crossing);
   float speed=dot(h.bow,l.dir(st.s))*st.speed;
   boats.draw(r,v,h.frame(),speed,doorSide(l,st),trip.ridden,[&](float age){
    return l.pos(l.state(trip.elapsed-age).s);
   });
   if(trip.ridden){
    auto local=h.local(r.cam.eye);
    local.y-=1.52f;
    if(abs(local.x)<v.beam*.5f&&abs(local.z)<v.length*.5f&&local.y<v.upper+1.f&&sheltered(v,local)){
     r.covered=true;r.streetRain=false;
    }
   }
  }
 }
};
}
