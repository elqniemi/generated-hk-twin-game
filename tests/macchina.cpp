#include "macchina_guest.hpp"
#include <iostream>
#include <queue>

static void check(bool valid,const char*error){if(!valid)throw std::runtime_error(error);}
int main(){
 db.init();City city;
 namespace m=macchina;
 Walker w;
 // Use real streets, kerbs, entrances and buildings in the eight adjacent
 // tiles as well as Centre Point. The CPU test requires no GL context.
 auto k=key(m::place({m::door,0,0}));bool linked=false;
 for(int x=k.first-1;x<=k.first+1;x++)for(int z=k.second-1;z<=k.second+1;z++){
  auto tile=std::make_unique<Tile>();tile->k={x,z};tile->lod=2;
  tile->buildings=db.blocks.load(tile->k);tile->roads=db.streets.load(tile->k);
  tile->paths=db.paths.load(tile->k);tile->survey.load(tile->k);tile->survey.discardVectors();
  for(auto&b:tile->buildings)if(b.id==m::block){
   linked=true;check(dist(b.p[0],m::a)<.08f,"Centre Point changed");
   check(dot(unit(horiz(b.p[1]-b.p[0])),m::side)>.998f,"frontage changed");
  }
  city.tiles.emplace(tile->k,std::move(tile));
 }
 check(linked,"building missing");
 vec3 start=city.surfacePoint(m::place({m::door,0,-2.62f}));
 auto walk=[&](vec3 goal){
  vec3 from=w.p;
  int n=int(ceil(dist(goal,from)/.045f));
  for(int i=1;i<=n;++i){
   vec3 to=mix(from,goal,float(i)/n),before=w.p;
   check(w.move(city,horiz(to-w.p))&&w.mode==-1,"obstructed passage");
   check(abs(before.y-w.p.y)<.105f,"excessive floor step");
  }
 };
 for(auto number:{852u,321u,340150815u,0u}){
  seed=number;
  w.place(start,yawOf(m::depth));
  check(!m::inside(start),"outside spawn");
  auto door=m::place({m::door,0,1.31f});
  walk(door);
  check(m::inside(w.p)&&!w.insideBuilding(city,w.p),"cafe inside building solid");
  check(abs(w.p.y-m::floorHeight)<.002f,"room elevation");
  walk(m::place({m::door,0,6.70f}));walk(m::place({12.45f,0,6.70f}));
  walk(m::place({m::door,0,6.70f}));walk(door);walk(start);
  check(!m::inside(w.p),"outside return");
 }
 m::Guest guest;
 int seats=0;
 std::set<pair<int,int>> locations;
 for(float x=9.6f;x<24.54f;x+=.222f)for(float z=.28f;z<9.5f;z+=.214f){
  vec3 point=m::place({x,0,z});
  if(m::blocked(m::local(point)))continue;
  w.place(point,0);
  if(!guest.sit(w))continue;
  guest.tick(w,{},.6f);
  vec3 q=m::local(w.p);
  locations.insert({int(round(q.x*100)),int(round(q.z*100))});
  check(m::inside(w.p)&&w.eyeH>.96f&&w.eyeH<1.6f,"seat eye height");
  check(dist(q,vec3(14.72f,0,7.28f))>.26f,"occupied stool");
  guest.rise(w);
  check(!guest.seated&&distance(point,w.p)<.002f&&w.eyeH==1.66f,"return to aisle");
  seats++;
 }
 std::cout<<seats<<" seat approaches to "<<locations.size()<<" unoccupied seats\n";
 check(locations.size()==19,"an unoccupied seat is inaccessible");
 for(auto s:m::fixed)check(m::blocked({s.x,0,s.z}),"fixed fitting");
 for(auto s:m::diningSeats)check(m::blocked({s.x,0,s.z}),"dining furniture");
 check(!m::blocked({m::door,0,0})&&m::blocked({m::door+1,0,0}),"doorframe");
 // Flood the room in 5 cm steps from the street side. No isolated table,
 // lounge or display aisle should become an inaccessible pocket.
 using Cell=pair<int,int>;
 std::set<Cell> floor,visited;
 std::queue<Cell> trail;
 for(int x=184;x<=495;x++)for(int z=0;z<205;++z)
  if(!m::blocked({x*.05f,0,z*.05f}))floor.insert({x,z});
 trail.emplace(344,0);
 while(!trail.empty()){
  auto t=trail.front();trail.pop();
  if(!floor.count(t)||!visited.insert(t).second)continue;
  auto [x,z]=t;
  trail.emplace(x-1,z);trail.emplace(x+1,z);trail.emplace(x,z-1);trail.emplace(x,z+1);
 }
 for(auto t:{Cell{203,70},Cell{310,25},Cell{346,134},Cell{265,134},Cell{400,62},Cell{472,134}})
  check(visited.count(t),"unreachable exhibit");
 std::cout<<visited.size()<<" of "<<floor.size()<<" open 5 cm cells, four return walks from Gloucester Road\n";
 check(visited.size()>.97*floor.size(),"excess inaccessible space");
}
