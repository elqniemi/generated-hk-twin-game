#include "exploration.hpp"
#include "pedestrian_tiles.hpp"
#include <iostream>

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
struct Replay{
 Explore game;
 City&city=game.city;
 Railway&rail=game.rail;
 Walker&w=game.player;
 int samples=0,probes=0,transfers=0,through=0,entries=0;
 Replay(){game.init();entrances.load();}
 void load(int a,int b){
  game.reset();city.stations.clear();city.tiles.clear();
  for(int id:{a,b}){
   auto m=std::make_unique<Metro>();m->load(id,false);m->compose();
   for(auto&item:m->rooms.parts){
    auto&part=item.second;
    auto&mesh=part.m;
    for(auto&v:mesh.v)part.include(v.pos);
    for(auto&box:mesh.boxes){
     auto half=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
     part.include(box.center-half);part.include(box.center+half);
    }
    // Include glass and other transparent panels at the openings.
    mesh.idx.insert(mesh.idx.end(),mesh.transparent.begin(),mesh.transparent.end());
   }
   city.stations.push_back(std::move(m));
  }
 }
 void clear(vec3 a,vec3 b){
  fitout::Passage lane(a,b);
  for(auto&m:city.stations)for(auto&item:m->rooms.parts){
   auto&part=item.second;
   if(lane.overlaps(part.lo,part.hi)&&lane.obstructed(part.m)){
    std::cerr<<m->s.code<<" obstructs "<<a.x<<" "<<a.y<<" "<<a.z<<" to "<<b.x<<" "<<b.y<<" "<<b.z<<"\n";
    require(false,"Geometry across walking route");
   }
  }
  ++probes;
 }
 void walk(vec3 goal,float stride,bool inspect=false){
  auto a=w.p;
  if(auto*m=city.station(w.mode))for(auto lift:m->lifts)for(int e:{0,1}){
   if(distance(a,lift->p[e])>.81f||distance(goal,lift->p[1-e])>.15f)continue;
   auto save=game.guide;
   game.guide.points={goal};game.interact();game.guide=std::move(save);
   require(distance(w.p,goal)<.19f,"Lift did not arrive on the target level");return;
  }
  if(inspect&&dist(a,goal)>.095f)clear(a,goal);
  int n=max(1,int(ceil(dist(goal,a)/stride)));
  for(int i=1;i<=n;i++){
   auto q=mix(a,goal,float(i)/n),before=w.p;
   if(!w.move(city,horiz(q-w.p))||distance(q,w.p)>1.11f||abs(w.p.y-before.y)>.54f){
    std::cerr<<"Stopped on layer "<<w.mode<<" at "<<w.p.x<<" "<<w.p.y<<" "<<w.p.z
             <<" towards "<<goal.x<<" "<<goal.y<<" "<<goal.z<<"\n";
    require(false,"Discontinuous walking surface");
   }
   if(inspect)require(w.mode>=0,"Interchange fell out of station mode");
   ++samples;
  }
 }
 void guide(){
  auto path=game.guide;
  require(!path.points.empty(),"No guide to walk");
  for(auto q:path.points)walk(q,.074f);
  game.trim();game.updateWaypoint(.1f);
 }
 // Force each physical connection, including the longer of two halls.
 // Test the generated rooms on both sides, then board the selected train.
 void platforms(int from,const interchange::Join&join){
  int to=join.other;
  auto&a=*city.station(from),&b=*city.station(to);
  WalkGraph first(a),second(b);
  for(auto&arrival:a.survey.boards)for(auto&departure:b.survey.boards){
   if(!departure.departing())continue;
   auto start=first.route(arrival.pad,{{join.p,"Interchange"}});
   ServiceRef target{departure.service,departure.index};
   auto&stop=rail.services.at(target.line).stops.at(target.index);
   auto finish=second.toTrain(join.p,stop,b.s.en);
   require(!start.points.empty()&&!finish.points.empty()&&
           distance(start.points.back(),join.p)<.02f&&distance(finish.points.front(),join.p)<.02f,
           "Survey route stops short of interchange");
   game.reset();w.place(arrival.pad,0,from);
   for(auto p:start.points)walk(p,.113f,true);
   for(auto p:finish.points)walk(p,.113f,true);
   require(w.mode==to&&distance(w.p,stop.pad)<.17f,"Missed transfer platform");
   rail.meet(target,-4);game.chosen=target;
   require(game.ready(game.onPlatform()).line==target.line,"Wrong boarding face after transfer");
   game.interact();require(rail.riding==target.line,"Could not board at interchange");
   ++transfers;
  }
  // The K planner must choose a walk, including after a fresh start
  // from a real platform spawn displaced from the train's stop pad.
  game.platform(rail.departures[from].front());
  require(game.routeTo(to)&&game.ui.journey.walking(),"Unexpected train detour");
  guide();
  require(w.mode==to&&!game.riding()&&game.onPlatform().line>=0&&!game.ui.journey.active(),
          "Direct concourse guide did not reach a platform");
 }
 void streets(int from,string entrance,int to,string exit){
  auto a=entrances.byName(from,entrance),b=entrances.byName(to,exit);
  require(a&&b&&a->walkway==0&&b->walkway==0,"Missing street endpoints");
  game.reset();city.tiles.clear();pedestrianTiles(city,a->at);pedestrianTiles(city,b->at);
  w.place(a->spawn,yawOf(a->at-a->spawn));
  game.arrival=from;game.approachPoint=a->at;
  game.setWaypoint(Destination::station(to,b),true);
  if(game.guide.points.empty()){walk(a->at,.064f);game.updateWaypoint(.1f);}
  else guide();
  require(w.mode==from&&game.ui.journey.walking(),"Missing through guide at first entrance");
  require(!game.guide.points.empty()&&distance(game.guide.points.back(),b->at)<.52f,
          "Through guide detours onto platform");
  guide();
  require(w.mode==to&&!game.riding()&&game.guide.goal=="Exit "+exit,"Wrong connecting exit");
  guide();
  require(w.mode==-1&&distance(w.p,b->spawn)<.52f&&!game.ui.atlas.nav.active(),"Did not reach final pavement");
  ++through;
 }
 // Replay the street entrances, the public subway and the neighbouring
 // station concourse. They all reach the same platforms at different
 // starting grades. Check both the geometry and the playable support.
 void atrium(int id,const string&label){
  auto&m=*city.station(id);
  auto gate=entrances.byName(id,label);require(gate,"Missing exit "+label);
  auto&t=m.doorways.at(gate->door);
  game.reset();city.tiles.clear();pedestrianTiles(city,gate->at);
  int mode=arrivalMode(m,gate->door);
  if(t.transfer>=0){
   w.place(gate->spawn,yawOf(t.n),mode);walk(gate->spawn+t.n*2.f,.08f);
   require(w.mode==t.transfer,"Did not enter adjoining hall from "+label);
   game.platform(rail.departures.at(t.transfer).front());
   game.setWaypoint(Destination::station(id,gate),true);
   require(game.ui.journey.walking(),"Unexpected train to connecting exit");
   guide();
   require(!game.ui.atlas.nav.active()&&!game.ui.journey.active()&&
           distance(w.p,gate->at)<.52f,"Connecting exit guide did not finish");
   game.reset();
  }
  for(auto&board:m.survey.boards)if(board.departing()){
   auto&stop=rail.services.at(board.service).stops.at(board.index);
   auto path=WalkGraph(m).toTrain(gate->at,stop,m.s.en);
   require(!path.points.empty(),"No platform guide at "+label);
   w.place(gate->spawn,yawOf(gate->at-gate->spawn),mode);
   clear(w.p,gate->at);walk(gate->at,.064f);
   require(w.mode==id,"Did not enter through "+label);
   for(auto p:path.points)walk(p,.103f,true);
   require(w.mode==id&&distance(w.p,stop.pad)<.17f,"Missed platform from "+label);
   std::reverse(path.points.begin(),path.points.end());
   for(auto p:path.points)walk(p,.103f,true);
   walk(gate->at,.064f);walk(gate->spawn,.064f);
   require(w.mode==(t.transfer>=0?t.transfer:mode)&&distance(w.p,gate->spawn)<.26f,
           "Wrong outside level at "+label);
   ++entries;
  }
 }
 void run(){
  int count=0;
  for(auto pair:{std::make_pair("TST","ETS"),std::make_pair("CEN","HOK")}){
   int a=db.ids.at(pair.first),b=db.ids.at(pair.second);
   load(a,b);
   for(int id:{a,b})for(auto&j:interchange::joins(id)){
    require(j.other==(id==a?b:a),"Unexpected station match");
    platforms(id,j);count++;
    // Check an oblique approach and both shoulders at the actual joint.
    auto&peer=*city.station(j.other);
    for(float side:{-.42f,.42f}){
     auto mid=j.p+out(j.axis)*side;
     auto start=mid-j.axis*1.41f,end=mid+j.axis*1.41f;
     auto first=floorAt(*city.station(id),start,1.21f),last=floorAt(peer,end,1.21f);
     require(first.mode==id&&last.mode==peer.id,"Missing transfer landing");
     start.y=first.height;end.y=last.height;
     clear(start,mid);clear(mid,end);
     game.reset();w.place(start,yawOf(j.axis),id);
     walk(mid,.048f);walk(end,.048f);
     require(w.mode==j.other,"Station did not change on foot");
    }
   }
   if(string(pair.first)=="TST"){
    streets(a,"A1",b,"K");streets(b,"L1",a,"A2");
    streets(a,"C1",b,"L3");streets(b,"L3",a,"C1");
    for(auto label:{"L1","L3","L4","L"})atrium(b,label);
   }else{
    streets(a,"J3",b,"C");streets(b,"C",a,"J3");
   }
  }
  require(count==6&&transfers>=36&&through==6&&entries>=8,"Incomplete coverage of physical passages");
  std::cout<<transfers<<" platform walks and boardings, "<<through<<" street-to-street walks, "
           <<entries<<" entrance round trips, "<<probes<<" mesh probes, "<<samples<<" movement steps\n";
 }
};
}
int main(){
 try{std::make_unique<Replay>()->run();}
 catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
