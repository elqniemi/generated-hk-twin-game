// End-to-end discovery through Explore, with no window, GL context or save
// file. Exercise the same profile bytes used by native and web persistence.
#include "exploration.hpp"

namespace {
void require(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}
void discovery(){
 auto game=std::make_unique<Explore>();auto&g=*game;
 g.init();g.home();g.r.time=g.rail.clock=2;
 auto&walker=g.player;
 auto place=walker.p;
 require(!g.profile.persistent&&!g.profile.discovered,"empty in-memory profile");
 require(!g.takeCar()&&walker.p==place&&!g.drive.active,"locked street call");
 // Stand immediately outside the glass, opposite the bodywork. Being
 // near the exhibit through a window must not count as a visit.
 walker.place(macchina::place({12.52f,0,-.45f}),yawOf(macchina::depth));
 g.discover();
 require(!g.profile.discovered&&!g.takeCar(),"showroom glass");
 walker.place(g.city.surfacePoint(macchina::place({macchina::door,0,-2.62f})),yawOf(macchina::depth));
 Controls forward;forward.fwd=1;
 for(int frame=0;frame<132;frame++){
  g.tick(forward,1.f/120);
  if(!macchina::inside(walker.p))require(!g.profile.discovered,"discovery outside");
 }
 require(g.exhibit()&&g.profile.discovered&&!g.drive.active,"walk through the open door");
 require(!macchina::blocked(macchina::local(walker.p)),"accessible exhibition aisle");
 auto saved=g.profile.encode();
 g.interact();
 require(g.drive.active&&g.drive.p==walker.p&&!macchina::forecourt(walker.p),"enter on a street");
 for(int frame=0;frame<320;frame++)g.tick(forward,1.f/120);
 require(g.drive.speed>18&&g.drive.p==walker.p,"drive away");
 g.interact();
 require(g.drive.active,"no exit at speed");
 require(g.takeCar(true)&&g.drive.speed==0,"recover");
 g.interact();
 require(!g.drive.active&&g.drive.near(walker.p),"park and leave");
 g.interact();
 require(g.drive.active&&!g.drive.parked,"walk-up re-entry");
 g.home();
 require(!g.drive.active&&!g.drive.parked&&g.profile.discovered,"warp retains discovery");
 g.profile={};
 require(!g.takeCar(),"a separate profile starts locked");
 require(g.profile.decode(saved)&&g.profile.discovered,"restore unlock from profile");
 auto&station=db.stations.at(db.ids.at("MOK"));
 walker.place(station.street,station.yaw);
 walker.flying=true;
 require(!g.takeCar()&&!g.drive.active,"no call in flight");
 walker.flying=false;
 require(g.takeCar()&&dist(g.drive.p,station.street)<210,"recall at Mong Kok");
}
}
int main(){
 try{
  discovery();
  std::cout<<"Driving discovery passed\n";
 }catch(const std::exception&e){
  std::cerr<<"Driving discovery failed at "<<e.what()<<"\n";return 1;
 }
}
