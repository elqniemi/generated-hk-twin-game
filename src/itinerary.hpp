#pragma once
#include "atlas_trip.hpp"
#include "surface_directions.hpp"

// A preview has its own instructions and pin. The real route and the train
// clock are untouched until the player chooses Start. The large graph is
// borrowed for the query, so previewing a second route costs only its path.
struct Itinerary{
 using D=Destination;
 struct Leg{
  vec3 at{};
  string title,detail,symbol;
  u32 tint=0;
 };
 vector<Leg> steps;
 Guidance path;
 AtlasTrip trip;
 surface::Connection connection;
 int first=0,visible=7,selected=-1;
 bool train=false,motor=false,choice=false,station=false;
 string summary;
 bool open()const{return path.active();}
 void clear(){
  path.clear();trip={};connection={};steps.clear();summary.clear();
  first=0;selected=-1;train=motor=choice=station=false;
 }
 void scroll(int delta){first=clamp(first+delta,0,max(0,int(steps.size())-visible));}
 void choose(int i,vec2&focus,float&zoom){
  if(steps.empty())return;
  selected=clamp(i,0,int(steps.size())-1);
  first=clamp(first,selected-visible+1,selected);scroll(0);
  auto&s=steps[selected];focus=flat(s.at);zoom=s.tint==mint?(motor?1.31f:2.26f):.89f;
 }
 void roads(const wayfinding::Path&line){
  if(!line)return;
  using Cue=wayfinding::Cue;
  float previous=line.total;
  for(auto&[index,item]:line.instructions){
   if(item.direction==Cue::Arrive)break;
   string label=item.text(),detail=wayfinding::distanceText(previous-item.distance);
   auto arrow=item.direction==Cue::Left||item.direction==Cue::KeepLeft?"←":
              item.direction==Cue::Right||item.direction==Cue::KeepRight?"→":
              item.direction==Cue::StepsDown||item.direction==Cue::Reverse?"↓":"↑";
   if(!item.road.empty())detail+="   /   "+item.road;
   steps.push_back({line.points.at(index).p,label,detail,arrow,mint});
   previous=item.distance;
  }
 }
 void build(Guidance&live,const Railway&rail,int layer,vec3 p,vec3 heading,
            const D&goal,bool byRail,bool driving,bool building){
  clear();
  if(!goal||goal.type==D::Drive||goal.airborne())return;
  motor=driving;
  station=layer>=0||rail.riding>=0;
  choice=!station&&!motor;
  if(building)p=db.floorPoint(p);
  using wayfinding::distanceText;
  using wayfinding::timeText;
  Journey journey;
  std::swap(path.network,live.network);
  if(station){
   path.goal=goal;
   int here=Journey::source(rail,layer,p);
   int there=goal.rail()?goal.index:Guidance::accessStation(goal.at);
   if(here!=there||rail.riding>=0)journey=Journey::plan(rail,here,there,p);
  }else path.set(goal,p,motor,heading,byRail);
  trip.prepare(rail,journey,path,layer);
  if(!motor&&!station)connection=surface::suggest(path.network,p,goal,rail.clock);
  std::swap(path.network,live.network);
  train=trip.active()||station;
  if(choice&&trip.active()&&!byRail)choice=false; // water gap, no walking connection
  if(!station){
   string how=building?"Leave building":motor?"Start driving":"Start walking";
   string note=path.connected()?distanceText(path.remaining)+"   ·   "+timeText(path.seconds()):"";
   if(!path.connected()&&!trip.active()){how="Follow bearing";note="No linked route";}
   if(path.remaining<3.f&&trip.active())how="At station",note=trip.start.title;
   steps.push_back({p,how,note,"A",mint});
   roads(path.path);
  }
  if(trip.active()){
   summary=trip.summary();
   if(trip.start)steps.push_back({trip.start.at,"Enter "+db.stations.at(path.from).en,
     "Exit "+trip.start.code,"M",0xff726e});
   auto passage=[&](int to){
    auto&station=db.stations.at(to);
    steps.push_back({station.platform,"Walk to "+station.en,"Connecting concourse","↑",mint});
   };
   for(size_t j=0;j<trip.journey.legs.size();++j){
    auto&leg=trip.journey.legs[j];auto&svc=rail.services.at(leg.from.line);
    auto&origin=leg.start(rail);auto&dest=leg.end(rail);
    if((rail.riding<0||j)&&trip.journey.before(rail,int(j))!=origin.station)passage(origin.station);
    auto colour=lineColor(svc.line);
    string start=rail.riding>=0&&j==0?"Stay aboard":db.stations.at(origin.station).en;
    string platform=origin.number.empty()?svc.line:"Platform "+origin.number;
    string direction=svc.terminal();int count=leg.last-leg.from.index;
    steps.push_back({origin.pad,start,platform+"  /  "+direction,svc.line,colour});
    steps.push_back({dest.pad,db.stations.at(dest.station).en,
      to_string(count)+(count==1?" stop":" stops")+(j+1<trip.sections.size()?"  /  Change trains":"  /  Alight"),"↓",colour});
   }
   if(trip.journey.finalWalk>0)passage(trip.journey.destination);
   if(trip.exit){
    auto note=trip.onward?"Walk "+distanceText(trip.onward.total):"Back to street level";
    steps.push_back({trip.exit.at,"Exit "+trip.exit.code,note,"E",0x71c8f4});
    roads(trip.onward);
   }
  }else if(station&&layer>=0){
   auto exit=goal.type==D::Exit?goal:Guidance::closestDoor(goal.at,layer);
   summary="Inside "+db.stations.at(layer).en;
   steps.push_back({p,"Follow station signs","Use the floor plan","A",mint});
   steps.push_back({exit.at,"Exit "+exit.code,"Leave the station","E",0x71c8f4});
  }else{
   summary=distanceText(path.remaining)+(path.connected()?"   ·   "+timeText(path.seconds()):"   ·   Bearing only");
  }
  steps.push_back({goal.at,goal.title,goal.type==D::Exit?"Station exit":"Destination","B",amber});
 }
};
