#include "exploration.hpp"
#include <iostream>

static void check(bool valid,const char*reason){
 if(!valid)throw std::runtime_error(reason);
}

int main(){
 Explore game;game.init();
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
