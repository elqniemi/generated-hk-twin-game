#include "driving.hpp"
#include "road_tunnels.hpp"
#include "driving_audio.hpp"
#include "wayfinding.hpp"
#include <iostream>

namespace {
void require(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
using road_tunnels::Bore;

void survey(const Bore&b){
 using namespace road_tunnels;
 require(b.entry>75&&b.length-b.exit>75&&b.exit-b.entry>1700,"short crossing");
 require(b.sample(.5f*b.length).p.y< -23,"immersed tube");
 for(auto end:{b.sections.front(),b.sections.back()})
  require(abs(db.ground(end.p)+.064f-end.p.y)<.06f,"abutment mismatch");
 driving_detail::Streets map;
 for(float s=.3f;s<b.length;s+=1.f){
  auto q=b.sample(s);
  vec3 d=b.direction(s);
  for(float x:{0.f,1.72f,-1.72f}){
   auto p=q.point(x);
   auto t=locate(p);
   require(t.bore==&b&&abs(s-t.s)<.012f&&abs(t.offset-x)<.015f,"miter gap");
   auto h=map.support(p,d,true);
   require(h.valid&&h.deck&&abs(h.height-p.y)<(q.blend>0?.25f:.004f),"lost contact");
  }
  if(s<3||s>b.length-3)continue;
  if(s>b.entry+100&&s<b.exit-100){
   auto water=db.floorPoint(q.p);
   if(water.y<.72f)require(!map.support(water,d,false).valid,"snapped from sea");
  }
  if(int(s)%45==0){
   auto wall=map.contact(q.point(b.half-.54f),d,0,false,true);
   require(wall.depth>.28f&&dot(wall.normal,out(d))<-.8f,"side barrier");
   require(map.contact(q.p,d,0,false,true).depth==0,"centre blocked");
  }
 }
}

// An open approach can cross a tile edge while it is still visible.
// All four neighbouring viewpoints should cut the fill over the same slab.
void openings(const Bore&b){
 road_tunnels::Scene scene;
 vector<RectHole> cuts;
 for(size_t j=1;j<b.sections.size();j++){
  auto&a=b.sections[j-1];auto&z=b.sections[j];
  if(b.depth((a.s+z.s)*.5f)>0)continue;
  vec3 p=.5f*(a.p+z.p)+Y;
  for(vec3 axis:{X,-X,Z,-Z}){
   cuts.clear();scene.openings(p+axis*42.f,cuts);
   bool clear=false;
   for(auto&h:cuts){
    auto d=p-h.center;
    if(abs(dot(d,h.r))<h.hw&&abs(dot(d,out(h.r)))<h.hd&&p.y>h.lo&&p.y<h.hi)clear=true;
   }
   require(clear,"approach hidden at tile boundary");
  }
 }
}

void underground(const Bore&b){
 City city;Walker w;Driving car;
 float s=b.length*.5f;
 car.active=car.deck=true;car.p=b.sample(s).point(1.7f);
 car.yaw=car.trail=yawOf(b.direction(s));
 car.streets.collect(car.p);
 require(!car.exit(city,w),"walked out under water");
 require(car.reset(city,w)&&car.deck&&car.tunnelCover==1.f,"recovery left the tube");
 require(road_tunnels::locate(car.p).bore==&b,"recovery changed direction");
 for(int view=0;view<3;view++){
  car.view=view;
  for(int j=0;j<20;j++)for(float tilt:{-.99f,0.f,.21f}){
   car.offsetYaw=2*PI*j/20;car.offsetPitch=tilt;
   Camera cam;car.camera(cam);
   auto eye=road_tunnels::cameraPosition(cam.eye);
   require(eye.bore==&b&&eye.edge()>.08f&&cam.eye.y-eye.p.y<4.2f,"lens through lining");
   require(cam.interior>.99f,"underwater exterior view");
  }
 }
 // Surface rain must not reduce the grip of a car inside the bore.
 Driving dry;
 static_cast<driving_detail::CarState&>(dry)=car;
 Controls gas;gas.fwd=1;
 for(int k=0;k<52;k++){
  car.tick(city,w,gas,1.f/60.f,-1,1);
  dry.tick(city,w,gas,1.f/60.f,-1,0);
 }
 require(dry.p==car.p&&dry.speed==car.speed&&car.speed>5,"rain on covered road");
 // A hard turn must hit the lining before the centre leaves the slab.
 car.p=b.sample(s).p;car.speed=14;
 car.trail=car.yaw=yawOf(out(b.direction(s)));
 float impact=0;
 for(int k=0;k<36;k++){
  car.tick(city,w,{},1.f/60.f);
  auto hit=road_tunnels::locate(car.p);
  require(hit.bore==&b&&hit.edge()>1.95f,"escaped through wall");
  impact=max(impact,car.impact);
 }
 require(impact>.5f&&car.reset(city,w),"wall response and recovery");
 // Reversing towards the same entrance must stay on the physical ramp.
 car.view=0;car.offsetYaw=car.offsetPitch=0;
 car.p=b.sample(b.entry+6).p;car.trail=car.yaw=yawOf(b.direction(b.entry));car.speed=-5;car.gear=-1;
 Controls in;in.fwd=-1;
 for(int k=0;k<95;k++)car.tick(city,w,in,1.f/60.f);
 auto back=road_tunnels::locate(car.p);
 require(back.bore==&b&&back.depth()<0&&car.impact<.01f,"reverse through portal");
}
void acoustics(){
 DriveAudio outside,indoor,split;
 driving_detail::CarState car;
 car.active=true;car.rpm=8340;car.speed=26;car.throttle=.6f;
 vector<float> a(12000),b(a),c(a);
 outside.update(car);outside.mix(a.data(),6000);
 car.tunnelCover=1;
 indoor.update(car);indoor.mix(b.data(),6000);
 split.update(car);split.mix(c.data(),370);split.mix(c.data()+740,5630);
 require(b==c&&a!=b,"reflection timing");
 for(float v:b)require(std::isfinite(v)&&abs(v)<=1.f,"clipped engine reflections");
}
void routing(const Bore&b,wayfinding::Network&network){
 auto path=network.plan(b.sections.front().p,b.sections.back().p,true,b.direction(0));
 require(path&&abs(path.total-b.length)<3.f,"crossing route missing");
 for(auto&step:path.points){
  auto t=road_tunnels::locate(step.p);
  if(!t&&min(dist(step.p,b.sections.front().p),dist(step.p,b.sections.back().p))<.03f)continue;
  require(t.bore==&b&&t.level(step.p,.17f)&&abs(t.offset)<.04f,"routing profile mismatch");
 }
}

// Simple steering feedback drives through the ordinary input, transmission,
// suspension, collision and camera code. Never guide by updating the pose.
void driveAcross(const Bore&b,float lane,bool fork=false){
 City city;Walker w;Driving car;
 vec3 start=b.sections.front().point(lane),dir=b.direction(0);
 car.active=true;car.p=db.floorPoint(start-8.f*dir,.064f);
 car.yaw=car.trail=yawOf(dir);
 auto goal=[&](float at){
  auto q=b.sample(at);
  return q.point(lane-(fork?q.flare:0.f));
 };
 auto leave=unit(horiz(goal(b.length)-goal(b.length-7.f)));
 float s=-8.f,worst=0,grade=0;
 int sampled=0;
 for(int k=0;k<60*230;k++){
  auto t=road_tunnels::locate(car.p);
  if(t){
   require(t.bore==&b&&car.deck&&t.level(car.p,.015f),"wrong carriageway");
   s=t.s;worst=max(worst,abs(t.offset-lane+(fork?t.flare:0.f)));
   if(k%30==0){
    Camera c;car.camera(c);
    auto eye=road_tunnels::cameraPosition(c.eye);
    if(t.depth()>10)require(eye&&eye.bore==&b,"camera left tunnel");
    sampled++;
   }
  }else if(s<b.entry)s=dot(car.p-start,dir);
  else{
   require(!car.deck&&s>b.length-1.f,"left before end");
   s=b.length+dot(car.p-goal(b.length),leave);
   if(s>8.f){
    std::cout<<"bore "<<b.id<<(fork?" Kowloon fork ":" lane ")<<lane<<" metres "<<car.travel<<" steering error "<<worst<<" max step "<<grade<<"\n";
    require(worst<1.6f&&sampled>140,"poor line");
    return;
   }
  }
  float aim=s+13.f;
  auto target=goal(aim);
  if(aim>b.length)target+=leave*(aim-b.length);
  Controls in;
  in.strafe=clamp(3.3f*driving_detail::wrap(yawOf(target-car.p)-car.yaw),-1.f,1.f);
  in.fwd=clamp(.12f+.36f*(16.f-car.speed),.0f,1.f);
  auto prior=car.p;
  car.tick(city,w,in,1.f/60.f);
  grade=max(grade,abs(prior.y-car.p.y));
  if(car.impact>.02f||grade>.06f||(k>120&&car.speed<3)){
   std::cerr<<"blocked "<<b.id<<" s "<<s<<" x "<<car.p.x<<" y "<<car.p.y<<" z "<<car.p.z<<" lane "<<t.offset<<" speed "<<car.speed<<" step "<<grade<<" impact "<<car.impact<<"\n";
   throw std::runtime_error("interrupted drive");
  }
 }
 throw std::runtime_error("timeout");
}
}
int main(int argc,char**argv){
 try{
  db.init();acoustics();
  wayfinding::Network network;
  for(auto&b:road_tunnels::network().bores){
   std::cout<<"Testing "<<b.id<<"\n";
   survey(b);openings(b);underground(b);
   if(argc>1&&string(argv[1])=="--routes")routing(b,network);
   for(int i=0;i<b.lanes;i++)driveAcross(b,3.44f*(i-.5f*(b.lanes-1)));
   if(b.id==2)for(float lane:{-3.44f,0.f})driveAcross(b,lane,true);
  }
  std::cout<<"Harbour crossings passed\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
