#include "exploration.hpp"
#include "pedestrian_tiles.hpp"
#include <iostream>

static void check(bool valid,const char*reason){
 if(!valid)throw std::runtime_error(reason);
}

static void promenade(Explore&game){
 City city;
 for(int i:{db.ids.at("TST"),db.ids.at("ETS")}){
  city.stations.emplace_back(std::make_unique<Metro>());
  city.stations.back()->load(i,false);
 }
 for(auto&[k,dir]:quays::data().index){
  quays::Strip strip;strip.load(k);
  if(!strip.decks.empty())pedestrianTiles(city,center(k));
  for(auto&f:strip.segments)if(f.k==92)for(auto p:f.p)pedestrianTiles(city,p);
 }
 for(float x=580;x<1430;x+=140)for(float z=2350;z<3100;z+=140)
  pedestrianTiles(city,{x,0,z});
 map<u32,Feature> paths;
 map<u32,Feature> spans;
 for(auto&[k,t]:city.tiles){
  t->roads=highways::load(k);t->bank.filter(t->roads);t->bridges.compose(k);
  for(auto&f:t->paths)paths.emplace(f.id,f);
  for(auto&f:t->bank.segments)if(f.k==92)spans.emplace(f.id,f);
 }

 int steps=0;float worst=0;double metres=0;
 auto walk=[&](string name,const vector<vec3>&path,bool bridge=false){
  Walker w;w.place(bridge?path.front():city.surfacePoint(path.front()),0,bridge?-3:-1);
  for(size_t j=1;j<path.size();j++){
   auto a=path[j-1],b=path[j];int n=max(1,int(ceil(dist(a,b)/.135f)));
   for(int i=1;i<=n;i++){
    vec3 q=mix(a,b,float(i)/n),before=w.p;
    if(!w.move(city,horiz(q-w.p))||(w.mode!=-2&&w.p.y<1.6f)||dist(q,w.p)>.01f)
     throw std::runtime_error("Blocked or submerged on "+name+" at "+to_string(q.x)+", "+to_string(q.z));
    ++steps;metres+=dist(before,w.p);worst=max(worst,abs(w.p.y-before.y));
   }
  }
 };
 // Traverse the source survey for every mapped link, including the
 // existing bridges. Keep each span in its surveyed vertical layer.
 int links=0;
 for(auto&[id,span]:spans){
  auto line=paths.at(id).p;
  check(line==span.p,"map centreline differs from pedestrian survey");
  walk(to_string(id),line,span.flags!=0);
  std::reverse(line.begin(),line.end());walk(to_string(id)+" return",line,span.flags!=0);
  ++links;
 }
 check(links>=78&&metres>7300,"missing surveyed boardwalks");

 // Test the transitions in both directions without resetting the walker.
 // The Avenue used to end in water 22 metres after leaving the museum.
 auto traverse=[&](string name,std::initializer_list<int> ids){
  vector<vec3> points;
  for(auto id:ids){
   auto p=paths.at(id).p;
   if(!points.empty()&&dist(points.back(),p.front())>dist(points.back(),p.back()))std::reverse(p.begin(),p.end());
   check(points.empty()||distance(points.back(),p.front())<.05f,"unmatched waterfront joint");
   points.insert(points.end(),p.begin(),p.end());
  }
  walk(name,points);std::reverse(points.begin(),points.end());walk(name+" return",points);
 };
 traverse("Avenue of Stars",{240018806,290022411,290022412,290022497,240019913,240019912,240019911});
 traverse("East Coast pier west",{290048730,290048736,290048737,290048734});
 traverse("East Coast pier east",{290048730,290048736,290048737,290048735});
 traverse("North Point stair and ramp",{290068327,290068328,290068329,290068330,290068331,290068333});
 traverse("North Point to Quarry Bay",{290063628,290063629,290063630,290063631,290063634,290068332,290063635,
          290063636,290063637,290063638,290064594,290063642,290064596,290063643,290064601,290064602,
          290064603,290063652,290063648,290063656,290063660});
 traverse("East Coast bridge landing",{290063645,290063640,290063639,290064595,290063642,290064596,290063643});
 auto&atlas=game.ui.atlas;
 atlas.open(game.profile,game.ui.directory,{},false);
 atlas.query="Avenue of Stars";atlas.search(game.ui.directory);
 auto goal=atlas.selected.at;
 check(atlas.selected.title==atlas.query&&goal.y>3.7f,"missing waterfront pin");
 auto approach=[&](string name,vec3 p){
  auto route=atlas.nav.network.plan(p,goal);
  check(route&&route.total>250&&route.total<850,"missing waterfront directions");
  vector<vec3> points{p};
  for(auto&step:route.points){
   if(!(atlas.nav.network.kind[step.edge]&128))check(step.p.y>1.6f,"route guidance below water");
   points.push_back(step.p);
  }
  points.push_back(goal);walk(name,points);
 };
 for(auto [code,label]:{std::pair{"TST","C1"},{"ETS","K"},{"ETS","L1"}}){
  auto e=entrances.byName(db.ids.at(code),label);
  check(e,"missing waterfront exit");approach(string(code)+" "+label,e->spawn);
 }
 approach("Salisbury Road",{820,4,2694});
 approach("western promenade",{597,4,2862});
 approach("eastern promenade",{1239.9f,4.8f,2588.0f});
 Walker w;w.place(city.surfacePoint({980,4.8f,2881}),0);
 check(w.p.y>4&&w.move(city,Z)&&!w.move(city,Z*1.35f),"unguarded harbour edge");
 check(worst<.28f,"abrupt step on shore approach");
 // Crossing the waterfront garden on the east approach includes a steep
 // public stair split by a short landing inside the podium footprint.
 approach("TST East Waterfront Podium Garden",{1207,4,2542});
 check(worst<.53f,"abrupt step on podium approach");
 std::cout<<links<<" links in both directions, "<<metres<<" m across "<<steps<<" strides, largest step "<<worst<<" m\n";
}

int main(){
 Explore game;game.init();
 promenade(game);
 int p=0;while(places.at(p).code!="wheel")++p;
 int walked=0;
 for(int i=0;i<42;i++){
  game.visitPlace(p);auto&v=game.player;auto original=v.p;
  game.r.time=i*300.f/42.f+.56f;
  check(WheelRide::atGate(v),"not at landing");
  game.interact();
  check(game.gondola.aboard(),"cannot board");
  check(abs(v.p.y-9.60f)<.004f,"bottom support");
  int car=game.gondola.car;
  check(car==skyline.wheel.inside,"unselected coach");
  game.wait();
  check(game.gondola.fast,"accelerated ride");
  float last=v.p.y;
  for(int j=0;j<1500;j++){
   game.tick({},1.f/120);
   check(abs(length(v.p+Y*2.65f-HarbourWheel::hub)-HarbourWheel::radius)<.002f,"bad trajectory");
   check(abs(last-v.p.y)<.058f,"step greater than 12x wheel speed");
   ++walked;last=v.p.y;
  }
  check(abs(v.p.y-64.3f)<.015f,"wheel apex");
  game.drone();check(!v.flying,"mid-air stand");
  game.interact();check(!game.gondola.aboard()&&skyline.wheel.inside<0,"failed alight");
  check(distance(original,v.p)<.001f&&std::isfinite(v.yaw),"return location");
 }
 int booths=0;
 FairCourt::stalls([&](vec3 p,vec3,float,float,float,int){
  auto q=db.floorPoint(p);
  check(std::isfinite(q.y)&&q.y>1.3f&&FairCourt::blocked(q),"stall placement");
  booths++;
 });
 int count=0;
 for(int lod:{0,1,2})for(auto world:{852u,1479u}){
  seed=world;
  Mesh m;FairCourt::build(m,lod,.42f);
  for(u32 index:m.idx)check(index<m.v.size(),"mesh index");
  for(auto&v:m.v)check(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y),"non-finite vertex");
  for(auto&b:m.boxes)check(std::isfinite(length(b.center)+length(b.u)+length(b.r)+length(b.n)),"invalid instance");
  count+=m.idx.size()/3+m.boxes.size()*12;
 }
 std::cout<<walked<<" cabin positions, all 42 gondolas. "<<booths<<" booths and "<<count<<" triangles across six festival meshes\n";
}
