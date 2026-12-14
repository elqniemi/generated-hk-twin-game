#pragma once
#include "rail.hpp"

// Earliest arrival in the *simulated* timetable. A state is a particular
// service stop, not just a station. Arriving on the opposite platform can
// change the next train one can catch. The graph only permits alighting
// downstream of boarding, including on branches sharing a platform.
struct Journey {
 struct Leg{
  ServiceRef from{};
  int last=-1,run=0;
  double depart=0,arrive=0;
  const Stop&start(const Railway&r)const{return r.services[from.line].stops[from.index];}
  const Stop&end(const Railway&r)const{return r.services[from.line].stops[last];}
 };
 int origin=-1,destination=-1;
 double startTime=0,finalWalk=0;
 vector<Leg> legs;
 bool walking()const{return legs.empty()&&finalWalk>0;}
 bool active()const{return !legs.empty()||walking();}
 int changes()const{return max(0,int(legs.size())-1);}
 double duration()const{return finalWalk+(legs.empty()?0:max(0.,legs.back().arrive-startTime));}
 int stops()const{int n=0;for(auto&step:legs)n+=step.last-step.from.index;return n;}
 int before(const Railway&r,int leg)const{return leg?legs[leg-1].end(r).station:origin;}
 // Use the physical concourse joins for the timetable estimate, allowing
 // for bends, level changes and fare gates. The active guide follows the
 // individual survey vertices once the walker reaches this interchange.
 static double passage(int station,int to,vec3 p,vec3 q){
  double best=1e30;
  for(auto&join:interchange::joins(station))if(join.other==to){
   auto route=distance(join.p,p)+distance(join.p,q);
   best=min(best,19.+route*.96+3.2*(abs(join.p.y-p.y)+abs(join.p.y-q.y)));
  }
  return best;
 }
 static float access(vec3 a,const Stop&b,bool interchange){
  // Include a transfer margin and extra time per level. The actual guide
  // uses indoor walking geometry once its station is streamed.
  float walk=b.platformDistance(a);
  if(walk<3.f&&abs(a.y-b.pad.y)<1.15f)return interchange?6.f:0.f;
  return (interchange?25.f:4.f)+walk*.715f+abs(a.y-b.pad.y)*3.2f;
 }
 static int source(const Railway&r,int mode,vec3 p){
  if(r.riding>=0)return r.services[r.riding].stops[r.onboard.next].station;
  return mode>=0?mode:db.nearest(p);
 }
 static Journey plan(const Railway&r,int origin,int dest,vec3 p,bool atEntrance=false,double approachSeconds=0){
  Journey trip;trip.origin=origin;trip.destination=dest;
  trip.startTime=r.clock+(r.riding<0?max(0.,approachSeconds):0.);
  if(origin<0||dest<0||origin>=int(r.departures.size())||dest>=int(r.departures.size())||
     (origin==dest&&r.riding<0))return trip;
  if(r.riding<0&&interchange::linked(origin,dest)){
   trip.finalWalk=passage(origin,dest,p,db.stations[dest].platform);
   return trip;
  }
  vector<int> offsets;
  int count=0;
  for(auto&line:r.services){offsets.push_back(count);count+=int(line.stops.size());}
  struct Visit{
   Leg step;
   double time=1e30;
   int prev=-1,hops=1000;
  };
  using Event=std::tuple<double,int,int>;
  vector<Visit> visited(count);
  std::priority_queue<Event,vector<Event>,std::greater<Event>> queue;
  auto visit=[&](Leg leg,int prev,int hops){
   int id=offsets[leg.from.line]+leg.last;
   auto&state=visited[id];
   if(leg.arrive>state.time||(leg.arrive==state.time&&hops>=state.hops))return;
   state={leg,leg.arrive,prev,hops};
   queue.emplace(leg.arrive,hops,id);
  };
  auto board=[&](int station,int boarding,vec3 pos,double time,int prev,int transfers){
   for(auto ref:r.departures[boarding]){
    auto&svc=r.services[ref.line];auto&stop=svc.stops[ref.index];
    if(ref.index+1>=int(svc.stops.size()))continue;
    if(prev>=0&&ref.line==visited[prev].step.from.line)continue;
    double accessTime=station!=boarding?passage(station,boarding,pos,stop.pad):
                      (prev<0&&atEntrance)?60.:access(pos,stop,prev>=0);
    int run=int(ceil((time+accessTime+1.6-svc.offset-stop.depart)/svc.period));
    double start=double(svc.offset)+double(run)*svc.period;
    for(int k=ref.index+1;k<int(svc.stops.size());k++){
     visit({ref,k,run,start+stop.depart,start+svc.stops[k].arrive},prev,transfers+1);
    }
   }
  };
  auto leave=[&](int station,vec3 pos,double time,int prev,int transfers){
   board(station,station,pos,time,prev,transfers);
   int peer=-1;
   for(auto&j:interchange::joins(station))if(j.other!=peer){
    peer=j.other;board(station,peer,pos,time,prev,transfers);
   }
  };
  if(r.riding>=0){
   auto&svc=r.services[r.riding];auto&t=r.onboard;
   int first=t.stop>=0?t.stop:max(0,t.next-1);
   double start=double(svc.offset)+double(t.run)*svc.period;
   int earliest=t.next;
   if(t.stop>=0&&t.remaining<1.6f&&t.stop+1<int(svc.stops.size()))earliest++;
   for(int k=earliest;k<int(svc.stops.size());++k)
    visit({{t.line,first},k,t.run,r.clock,max(r.clock,start+svc.stops[k].arrive)},-1,1);
  }else leave(origin,p,trip.startTime,-1,0);
  int finish=-1;
  double best=1e30;
  while(!queue.empty()){
   auto [time,hops,id]=queue.top();queue.pop();
   auto&state=visited[id];
   if(time!=state.time||hops!=state.hops)continue;
   auto&stop=state.step.end(r);
   if(time>=best)break;
   double walk=stop.station==dest?0:passage(stop.station,dest,stop.pad,db.stations[dest].platform);
   if(time+walk<best){
    finish=id;best=time+walk;trip.finalWalk=walk;
    if(walk==0)break;
   }
   leave(stop.station,stop.pad,time,id,hops);
  }
  for(int k=finish;k>=0;k=visited[k].prev)trip.legs.push_back(visited[k].step);
  std::reverse(trip.legs.begin(),trip.legs.end());
  return trip;
 }
};
