#pragma once
#include "wayfinding.hpp"
#include "entrances.hpp"
#include "places.hpp"
#include "profile.hpp"
#include "harbour_drives.hpp"

// A point on the map retains its identity when entered via search. A café,
// station entrance and address can be different stops at the same XY.
struct Destination{
 enum Type{None,Pin,Visit,Station,Exit,Building,Label,Car,Saved,Drive};
 Type type=None;
 vec3 at{};
 string title,subtitle,detail;
 int index=-1,match=-1;
 string code;
 explicit operator bool()const{return type!=None;}
 bool rail()const{return type==Station||type==Exit;}
 bool same(const Destination&other)const{
  return type==other.type&&index==other.index&&code==other.code&&match==other.match&&dist(at,other.at)<.04f;
 }
 static Destination place(int id){
  auto&p=places.at(id);vec3 q=db.floorPoint({p.x,0,p.z});
  if(p.code=="train")q=db.stations.at(db.ids.at("MOK")).street;
  return {Visit,q,p.name,p.zh,p.kind,id,-1,p.code};
 }
 static Destination station(int id,const Entrance*e=nullptr){
  auto&s=db.stations.at(id);
  string code=e?e->label:string();
  string title=s.en+(e?"  /  "+code:"");
  auto&door=e?*e:entrances.arrival(id);
  return {e?Exit:Station,door.door>=0?door.spawn:s.street,title,s.zh,e?"MTR exit "+code:s.code+"    /    MTR",id,-1,code};
 }
 static Destination drive(int id){
  auto&spec=motortrip::choices.at(id);
  auto&b=motortrip::bore(id);
  return {Drive,b.sample(motortrip::start(id)).p,motortrip::caption(id),
   spec.name,wayfinding::distanceText(b.length)+"    /    "+(id%2?"Southbound":"Northbound"),id,-1,spec.code};
 }
 static Destination pin(vec3 p,string label="Dropped pin"){
  return {Pin,p,label,"Hong Kong","Custom waypoint"};
 }
 bool airborne()const{return type==Visit&&code=="harbour";}
};
struct Guidance{
 wayfinding::Network network;
 wayfinding::Path path;
 Destination goal,via;
 bool motor=false,offshore=false,preferRail=false;
 int from=-1,to=-1;
 vec3 projected{},last{};
 float remaining=0,total=0,deviation=0,age=0;
 int head=0;
 bool active()const{return bool(goal);}
 bool connected()const{return bool(path);}
 const Destination&target()const{return via?via:goal;}
 void clear(){
  goal={};via={};path={};from=to=-1;preferRail=motor=offshore=false;remaining=total=age=deviation=0;head=0;
 }
 static Destination closestDoor(vec3 p,int station){
  float best=1e8f;const Entrance*result=nullptr;
  for(auto&e:entrances.rows(station)){
   if(e.grade<4)continue;
   // Prefer an ordinary pavement when approaching from a distance, but
   // recognise a player already on the connected bridge or tunnel apron.
   float gap=dist(p,e.spawn)+abs(p.y-e.spawn.y)*1.5f;
   float score=gap+clamp((gap-7.f)/46.f,0.f,1.f)*(e.walkway==4?68:e.walkway?38:0);
   if(score<best){result=&e;best=score;}
  }
  return Destination::station(station,result);
 }
 static int accessStation(vec3 p){
  int id=-1;float least=1e8f;
  for(int j=0;j<int(db.stations.size());j++){
   auto&a=db.stations[j];if(dist(p,a.street)>least+650.f)continue;
   auto door=closestDoor(p,j);
   float d=dist(door.at,p)+abs(door.at.y-p.y)*1.5f;
   if(d<least)least=d,id=j;
  }
  return id;
 }
 void plan(vec3 p,bool driving,vec3 heading,bool forceRail=false){
  if(!active())return;
  last=projected=p;head=0;age=0;motor=driving;via={};offshore=false;from=to=-1;
  preferRail=(forceRail||preferRail)&&!driving;
  path=preferRail?wayfinding::Path{}:network.plan(p,goal.at,motor,heading);
  if(!path&&(preferRail||dist(p,goal.at)>640)&&!goal.airborne()&&!driving){
   int a=accessStation(p),b=goal.rail()?goal.index:accessStation(goal.at);
   if(a>=0&&b>=0&&a!=b){
    auto start=closestDoor(p,a);
    auto steps=network.plan(p,start.at,driving,heading);
    if(steps||dist(start.at,p)<42){
     via=start;from=a;to=b;path=std::move(steps);
    }
   }
  }
  if(preferRail&&!via){
   preferRail=false;
   path=network.plan(p,goal.at,false,heading);
  }
  if(path){
   projected=path.points.front().p;deviation=dist(p,projected);
   remaining=total=path.total+deviation+dist(path.points.back().p,target().at);
  }else{
   remaining=total=dist(p,target().at);deviation=remaining;offshore=!via;
  }
 }
 void set(const Destination&d,vec3 p,bool drive,vec3 heading,bool forceRail=false){
  clear();goal=d;plan(p,drive,heading,forceRail);
 }
 float finish()const{return path?dist(path.points.back().p,target().at):0;}
 float seconds()const{
  if(!path)return 0;
  return max(0.f,remaining-finish()-deviation)*path.time/max(1.f,path.total)+
    (deviation+finish())/1.35f;
 }
 wayfinding::Cue cue()const{
  if(!path)return {wayfinding::Cue::Ahead,remaining,""};
  float along=remaining-finish()-deviation;
  if(deviation>(motor?23.f:14.f))return {wayfinding::Cue::Ahead,deviation,"Join the route"};
  for(auto&ins:path.instructions){
   auto next=ins.second;
   if(next.distance>along-1.6f)continue;
   next.distance=along-next.distance;
   if(next.distance>(motor?275.f:113.f))
    return {wayfinding::Cue::Ahead,next.distance,network.name(path.points[min(head+1,int(path.points.size())-1)].edge)};
   return next;
  }
  return {wayfinding::Cue::Arrive,remaining,""};
 }
 void advance(vec3 p,bool driving,vec3 heading,float dt){
  if(!active())return;
  age+=dt;
  if(driving!=motor||dist(last,p)>340||(!path&&age>3&&dist(last,p)>28)){plan(p,driving,heading);return;}
  if(!path){remaining=dist(p,target().at);return;}
  auto&line=path.points;
  float best=1e8f,along=0;
  int before=head;
  // Look ahead along the actual path, with a small allowance for walking
  // backwards. Avoid snapping onto the far side of the next hairpin.
  for(int i=max(0,before-5);i+1<int(line.size());i++){
   if(line[before].left-line[i].left>(motor?224.f:84.f))break;
   vec3 q=foot(p,line[i].p,line[i+1].p);
   float d=dist(p,q)+abs(q.y-p.y)*.86f;
   if(d<best){
    best=d;head=i;projected=q;along=line[i+1].left+distance(q,line[i+1].p);
   }
  }
  deviation=dist(projected,p);remaining=deviation+along+finish();
  if(age>1.3f&&dist(p,last)>6&&best>(motor?20:13)&&dist(p,target().at)>max(finish()+8,24.f))
    plan(p,driving,heading);
 }
};
