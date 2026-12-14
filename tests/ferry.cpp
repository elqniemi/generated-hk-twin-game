#include "exploration.hpp"
namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
constexpr float dt=1.f/120;
void clocks(){
 Renderer r;
 r.time=1800;
 double simulated=r.time,observed=r.time;
 // Mix normal exploration with fast island trips. Rain, droplet age and
 // deck motion should resolve to exactly the same presentation duration.
 for(int i=0;i<120*90*4;++i){
  float rate=i%10800<5460?1.f:48.f;
  r.tickClocks(dt,rate,true);
  simulated+=double(dt)*rate;observed+=dt;
  require(abs(r.time-simulated)<.001&&abs(r.visualTime()-observed)<.00025,"long crossing drift");
 }
}
void course(const surface::Route&l){
 using namespace ferry;
 const auto&ship=spec(l.crossing);
 const auto&back=surface::routes[l.reverse];
 require(l.reverse>=0&&l.id!=back.id&&l.inbound!=back.inbound&&l.duration()==back.duration(),l.id+" pairing");
 const auto&pier=l.pier(0);
 require(length(l.path.front()-pier.berth)<.001f&&length(l.path.back()-back.path.front())<.001f,l.id+" berth");
 require(length(l.heading(0)-pier.axis)<.001f&&length(l.heading(l.length)-back.heading(0))<.001f,l.id+" mooring orientation");
 require(length(pier.boardingPoint(ship)-pier.gate)<4.2f,l.id+" boarding gap");
 float gap=1.e6f;
 for(float t=0;t<l.interval;t+=.25f){
  auto st=l.state(t);auto other=back.state(t);
  gap=min(gap,dist(l.pos(st.s),back.pos(other.s)));
  auto h=pose(l,st,t,1);
  auto p=spawn(ship,pier.side);
  require(length(h.local(h.point(p))-p)<.003f,l.id+" deck frame");
  require(abs(st.speed-l.state(t+.25f).speed)<.064f,l.id+" throttle");
  require(st.doors==0||length(h.up-Y)<.0001f,l.id+" ramp not level");
 }
 require(gap>31.f,l.id+" head-on track separation");
 // Include both outer corners and the hull sides. Test the displaced track
 // (not the unshifted survey centreline) against the shipping channel.
 for(float s=0;s<l.length;s+=.5f){
  auto d=l.heading(s);
  for(float z:{-.5f*ship.length,0.f,.5f*ship.length})for(float x:{-.5f*ship.beam-.5f,0.f,.5f*ship.beam+.5f}){
   auto p=toWorld(l.pos(s),d,{x,0,z});
   if(db.ground(p)>.65f)throw std::runtime_error(l.id+" grounded near "+to_string(s));
  }
 }
 std::cout<<l.id<<"  "<<l.length<<" m  closest pass "<<gap<<" m\n";
}
void journey(Explore&g,int index){
 auto&l=surface::routes[index];
 auto&ride=g.surfaceRide;auto&player=g.player;auto&planner=g.ui.services;
 g.home();g.r.weather=5;
 auto gatePoint=Destination::pin(at(l.pier(0).gate,0),l.pier(0).name);
 require(g.warp(gatePoint,false)&&!player.flying&&distance(player.p,l.pier(0).gate)<.004f,"pier map pin");
 planner.select(index);
 require(planner.services().size()==3,"planner groups six directions");
 planner.reverse();require(planner.route==l.reverse,"reverse selection");
 planner.reverse();require(planner.route==index,"selection round trip");
 require(surface::land(g.city,player,l,0),"pier landing");
 g.expectSurface({index,0});
 require(g.surfaceStop().route==index,"gate detection");
 g.wait();
 for(int i=0;i<8*120&&!g.surfaceStop().open(g.r.time);i++)g.tick({},dt);
 require(g.surfaceStop().open(g.r.time),l.id+" boarding");
 auto gate=player.p;
 g.interact();require(ride.ship()&&ride.route==index&&g.crossing.active(),"ship boarding");
 require(distance(player.p,gate)<.01f,"teleported off the pier");
 for(int k=0;k<220&&g.crossing.active();k++){
  auto from=player.p;g.tick({},dt);require(distance(from,player.p)<.052f,"gangway discontinuity");
 }
 require(!g.crossing.active()&&distance(player.p,ride.deck.hull.point(ride.deck.feet))<.003f,"gangway endpoint");
 auto&v=ride.vessel();auto&feet=ride.deck.feet;
 auto step=[&](vec3 at,float angle,float seconds){
  feet=at;ride.deck.velocity=player.v={};player.yaw=ride.heading+angle;
  for(int j=0;j<int(seconds*120);j++)g.tick({1},dt);
 };
 // Reach the opposite end of the boarding lobby, walk around the stair,
 // climb both flights and sit beside the aisle while under way.
 step(feet,-l.side[0]*PI*.5f,.91f);
 require(abs(feet.x)<2.1f,"boarding aisle");
 step({1.232f,v.deck,9.5f},PI,3.98f);
 require(feet.z< -4.95f,l.id+" clear aisle");
 step({0,v.deck,-5.1f},0,1.58f);
 require(abs(feet.y-v.upper)<.002f&&feet.z>0,"stair ascent");
 step({0,v.upper,.5f},PI,1.6f);
 require(abs(feet.y-v.deck)<.002f&&feet.z< -4.6f,"stair descent");
 step({1.25f,v.deck,2.f},PI*.5f,.35f);
 require(feet.x<1.7f,"seat obstruction");
 g.sit();require(ride.deck.seated&&player.eyeH<1.3f,"seating");
 auto saved=feet;
 g.wait();require(ride.express,"accelerated timetable");
 float now=g.r.visualTime();
 for(int j=0;j<600;j++)g.tick({},dt);
 require(abs(g.r.visualTime()-now-5.f)<.13f,l.id+" accelerated visual clock");
 require(ride.state.speed>.04f&&ride.deck.seated&&feet==saved,"drifting seat");
 g.sit();require(!ride.deck.seated,"rise");
 float facing=player.yaw;
 for(int k=0;k<3;k++){
  Camera camera;player.setCamera(camera);ride.camera(camera,player,1);
  require(abs(length(camera.dir)-1.f)<.001f&&length(camera.eye-player.p)<68.f,"ship camera");
  if(k==1&&ferry::deck::star(v)){
   using Cabin=ferry::vessel::Topside;
   auto eye=ride.deck.hull.local(camera.eye);
   require(eye.x>Cabin::edge&&eye.x<ferry::deck::sideWall(v,true)+.4f&&
           eye.z> -Cabin::join+.35f&&eye.z< -9.48f,"rail camera outside open gallery bay");
   // The centre of each shot and the nearby shore must clear the actual
   // wheelhouse. Include heel, trim and a few degrees of panning room.
   for(float angle:{2.585f,2.677f,2.864f,2.23f})for(float pan:{-.14f,0.f,.14f}){
    auto direction=forward(ride.heading+angle+pan);
    auto ray=ride.deck.hull.local(camera.eye+direction)-eye;
    require(ray.z<0&&ray.x>0&&eye.x+(-Cabin::join-eye.z)*ray.x/ray.z>Cabin::edge+.09f,
            "wheelhouse obscures the aft rail");
   }
  }
  ride.cycle(player);
 }
 require(abs(player.yaw-facing)<.001f,"deck view not restored");
 int ticks=0;
 while(ride.active&&ticks++<150*120)g.tick({},dt);
 require(!ride.active&&distance(player.p,l.stops[1].p)<.01f,l.id+" did not reach the other pier");
 require(g.surfaceStop().route==l.reverse,"return pickup");
 std::cout<<"    dock to dock "<<ticks*dt+5<<" s at accelerated speed, return pickup "<<l.pier(1).name<<"\n";
}
}
int main(){
 clocks();
 try{
  auto game=std::make_unique<Explore>();game->init();
  int count=0;
  for(int i=0;i<int(surface::routes.size());i++)if(surface::routes[i].kind==surface::Kind::Ferry){
   course(surface::routes[i]);journey(*game,i);count++;
  }
  require(count==6,"missing ferry direction");
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
