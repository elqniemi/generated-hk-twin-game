#include "exploration.hpp"
#include "pedestrian_tiles.hpp"
#include <iostream>

// Exercise the actual transition from the street waypoint to platform
// guidance, boarding, any transfers, the named exit and the final pavement.
// Advance the headway between interactions so a test need not run for hours.
namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
struct Trip{
 Explore&g;
 Railway&rail;
 Walker&w;
 int walked=0,rides=0,stairs=0;
 Trip(Explore&app):g(app),rail(g.rail),w(g.player){}
 // Replay the 24 Hz, movement-only Sai Ying Pun take using 120 Hz
 // player physics. No scripted positions, routing or lift shortcuts.
 void throughStation(){
  int id=db.ids.at("SYP");
  auto entry=entrances.byName(id,"A1"),exit=entrances.byName(id,"A2");
  require(entry&&exit,"Missing Sai Ying Pun entrance");
  g.reset();g.city.tiles.clear();
  pedestrianTiles(g.city,entry->at);pedestrianTiles(g.city,exit->at);
  w.place(entry->spawn,yawOf(entry->at-entry->spawn));
  g.arrival=id;g.approachPoint=entry->at;
  std::ifstream input("tools/tracks/syp-a1-a2.txt");
  Controls in;float yaw,pitch,lens;string action;
  int frame=0;bool underground=false;
  while(input>>in.fwd>>in.strafe>>in.vertical>>yaw>>pitch>>action>>lens){
   require(action=="-"||action=="S","Unexpected walk control");
   in.sprint=action=="S";w.yaw+=yaw;w.pitch+=pitch;
   if(frame)for(int j=0;j<5;j++)g.tick(in,1.f/120.f);
   if(w.mode==id&&w.p.y<0)underground=true;
   if(frame>=504&&frame<=624)
    require(w.mode==id&&g.pavilionVisible(),"A2 street culled at frame "+to_string(frame));
   ++frame;
  }
  require(frame==744&&underground&&w.mode==-1&&distance(w.p,exit->spawn)<2.f,"Incomplete A1 to A2 walk");
  require(g.arrival==id&&distance(g.approachPoint,exit->at)<.12f,"Stale A1 floor-plan anchor");
 }
 void step(vec3 goal){
  vec3 start=w.p;
  if(w.mode>=0&&abs(goal.y-start.y)>.26f){
   auto*m=g.city.station(w.mode);
   for(auto lift:m->lifts)for(int j:{0,1}){
    if(distance(lift->p[j],start)<.81f&&distance(lift->p[1-j],goal)<.15f){
     g.guide.points={goal};g.interact();g.guide={};
     require(distance(w.p,goal)<.23f,"Lift did not arrive at indicated floor");return;
    }
   }
   ++stairs;
  }
  int n=max(1,int(ceil(dist(goal,start)/.066f)));
  for(int j=1;j<=n;j++){
   auto q=mix(start,goal,float(j)/n);
   bool moved=w.move(g.city,horiz(q-w.p));
   if(!moved||distance(q,w.p)>1.21f){
    std::cerr<<"Blocked near "<<w.p.x<<" "<<w.p.y<<" "<<w.p.z<<" on the way to "
       <<goal.x<<" "<<goal.y<<" "<<goal.z<<" layer "<<w.mode<<" step "<<j<<"/"<<n<<" moved "<<moved<<" gap "<<distance(q,w.p)<<"\n";
    throw std::runtime_error("Blocked walking segment");
   }
   ++walked;
  }
 }
 void walkGuide(){
  auto path=g.guide;
  for(vec3 q:path.points)step(q);
  g.trim();g.updateWaypoint(.1f);
 }
 void travel(string station,string gate,string dest,string exit){
  int from=db.ids.at(station),to=db.ids.at(dest);
  auto a=entrances.byName(from,gate),b=entrances.byName(to,exit);
  require(a&&b,"Unrecognised exit");
  std::cout<<station<<" "<<gate<<" to "<<dest<<" "<<exit<<"  "<<std::flush;
  g.reset();g.city.tiles.clear();
  pedestrianTiles(g.city,a->at);pedestrianTiles(g.city,b->at);
  w.place(a->spawn,yawOf(a->at-a->spawn),arrivalMode(*g.city.station(from),a->door));
  g.arrival=from;g.approachPoint=a->at;
  auto&nav=g.ui.atlas.nav;
  g.setWaypoint(Destination::station(to,b),true);
  require(nav.active()&&nav.from==from&&nav.to==to&&distance(nav.via.at,a->spawn)<.05f,"Unexpected MTR access "+nav.via.title);
  if(g.guide.points.empty()){step(a->at);g.trim();g.updateWaypoint(.1f);}
  else walkGuide();
  require(w.mode==from&&g.ui.journey.active(),"Did not start guidance inside");
  int count=0;
  while(w.mode!=to&&++count<=7){
   require(g.ui.journey.active(),"Guide lost at interchange");
   if(g.ui.journey.walking()){
    walkGuide();
    require(w.mode==to&&!g.riding(),"Did not walk to the adjoining station");
    break;
   }
   auto leg=g.ui.journey.legs.front();
   auto&service=rail.services[leg.from.line];
   walkGuide();
   require(g.onPlatform().line==leg.from.line,"Incorrect departure platform");
   g.wait();
   for(int j=0;j<3200&&g.ready(g.onPlatform()).line<0;j++)rail.tick(.25f);
   g.interact();
   if(g.crossing.active())g.tick({},1.71f);
   g.updateWaypoint(.1f);
   require(g.riding()&&rail.riding==leg.from.line,"Boarding failed");
   double arrive=double(service.offset)+double(rail.run)*service.period+service.stops[leg.last].arrive;
   g.tick({},float(arrive-rail.clock+3));
   require(rail.onboard.stop==leg.last&&rail.onboard.open>.65f,"Alighting stop");
   g.interact();if(g.crossing.active())g.tick({},1.71f);
   g.updateWaypoint(.1f);
   require(!g.riding()&&w.mode==leg.end(rail).station,"Wrong station");
   ++rides;
  }
  require(w.mode==to&&!g.guide.points.empty()&&g.guide.goal=="Exit "+exit,"Last exit "+g.guide.goal);
  require(distance(g.guide.points.back(),b->spawn)<.05f,"Guide does not reach pavement");
  int transfer=g.city.station(to)->doorways[b->door].transfer;
  walkGuide();require((transfer>=0?w.mode==transfer:w.mode<0)&&distance(w.p,b->spawn)<.57f&&!nav.active(),
   "Final pavement, mode "+to_string(w.mode)+", gap "+to_string(distance(w.p,b->spawn))+", nav "+to_string(nav.active()));
  std::cout<<count<<" rides\n";
 }
};
}
int main(int argc,char**argv){
 try{
  auto app=std::make_unique<Explore>();auto&g=*app;g.init();entrances.load();
  for(size_t id=0;id<db.stations.size();id++){
   auto m=std::make_unique<Metro>();m->load(int(id),false);m->furnish();
   m->rooms.parts.clear();g.city.stations.emplace_back(std::move(m));
  }
  Trip check(g);
  check.throughStation();
  if(argc>1&&string(argv[1])=="--all"){
   vector<pair<string,string>> gates;
   for(size_t id=0;id<db.stations.size();id++)
    for(auto&e:entrances.rows(int(id)))gates.emplace_back(db.stations[id].code,e.label);
   size_t failed=0;
   // Each named exit is both the start of one journey and the end of another.
   for(size_t i=0;i<gates.size();i++){
    auto&start=gates[i];auto&dest=gates[(i+127)%gates.size()];
    g.rail.clock=g.r.time=2.f;
    try{check.travel(start.first,start.second,dest.first,dest.second);}
    catch(std::exception&e){++failed;std::cout<<"FAILED "<<e.what()<<"\n";}
   }
   std::cout<<gates.size()-failed<<" / "<<gates.size()<<" complete journeys\n";
   require(failed==0,"Incomplete journeys");
  }else if(argc==5){
   check.travel(argv[1],argv[2],argv[3],argv[4]);
  }else{
   check.travel("SYP","A2","CEN","J3");
   check.travel("CEN","A","SYP","A1");
   check.travel("SYP","A1","MOK","A2");
   check.travel("MOK","A2","SYP","A2");
   check.travel("SYP","C","ADM","B");
  }
  std::cout<<check.walked<<" walking steps, "<<check.rides<<" train boardings, "
           <<check.stairs<<" changes of grade passed\n";
 }catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
