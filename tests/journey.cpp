#include "journey.hpp"
#include <iostream>

static void check(bool valid,const char*message){
 if(!valid)throw std::runtime_error(message);
}
static void validate(const Railway&r,const Journey&trip){
 check(trip.active(),"No route between two MTR stations");
 int origin=trip.origin;
 double time=trip.startTime;
 auto pos=db.stations[origin].platform;
 for(auto&leg:trip.legs){
  auto&line=r.services.at(leg.from.line);
  int from=leg.start(r).station;
  if(from!=origin){
   check(interchange::linked(origin,from),"Discontinuous transfer");
   time+=Journey::passage(origin,from,pos,leg.start(r).pad);
  }
  check(leg.from.index>=0&&leg.last>leg.from.index,"Wrong direction");
  check(leg.depart>time+1.4&&leg.arrive>leg.depart,"Impossible timetable");
  auto door=line.state(leg.depart-2.,leg.run);
  check(door.stop==leg.from.index&&door.open>.65f,"No door at boarding");
  auto arrival=line.state(leg.arrive+2.,leg.run);
  check(arrival.stop==leg.last&&arrival.open>.65f,"No door at alighting");
  origin=leg.end(r).station;
  pos=leg.end(r).pad;
  time=leg.arrive;
 }
 if(trip.finalWalk>0){
  check(interchange::linked(origin,trip.destination)&&trip.finalWalk>60,"Invalid final concourse");
 }else check(origin==trip.destination,"Wrong final stop");
}
int main(){
 db.init();Railway rail;rail.load();
 int pairs=0,broken=0,rides=0,maxChange=0;
 for(unsigned int s:{852u,2137701u}){
  seed=s;rail.dispatch();rail.clock=s==852u?68.38:9473.1;
  for(int a=0;a<int(rail.departures.size());a++)for(int b=0;b<int(rail.departures.size());b++){
   if(a==b)continue;
   auto trip=Journey::plan(rail,a,b,db.stations[a].platform,true);
   if(!trip.active()){
    if(broken<10)std::cerr<<db.stations[a].code<<" to "<<db.stations[b].code<<" disconnected\n";
    broken++;continue;
   }
   validate(rail,trip);pairs++;maxChange=max(maxChange,trip.changes());
   if(s==852u&&db.stations[a].code=="MOK"&&(db.stations[b].code=="ADM"||db.stations[b].code=="AIR"||
         db.stations[b].code=="DIS"||db.stations[b].code=="OCP"||db.stations[b].code=="KET")){
    std::cout<<"MOK to "<<db.stations[b].code<<" in "<<int(trip.duration())<<" s";
    for(auto&leg:trip.legs)std::cout<<" "<<rail.services[leg.from.line].line<<"-"<<leg.start(rail).number<<" to "<<db.stations[leg.end(rail).station].code;
    std::cout<<"\n";
   }
  }
  for(auto&svc:rail.services)for(int i=1;i<int(svc.stops.size());++i){
   rail.clock=double(svc.offset)+(svc.stops[i-1].depart+svc.stops[i].arrive)*.5;
   rail.board(svc.state(rail.clock,0));
   auto plan=Journey::plan(rail,svc.stops[i].station,svc.stops[i].station,vec3(0));
   check(plan.active()&&plan.legs.size()==1&&plan.legs[0].from.line==svc.id&&plan.legs[0].last==i,
         "Next station not reachable from occupied train");
   rides++;rail.riding=-1;
  }
 }
 std::cout<<pairs<<" station pairs across two dispatch seeds, "<<rides<<" onboard routes, "<<maxChange<<" max changes, "<<broken<<" missing\n";
 return pairs==19012&&rides==556&&broken==0?0:1;
}
