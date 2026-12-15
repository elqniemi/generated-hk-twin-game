#pragma once
#include "interface.hpp"
#include "sound.hpp"
#include "approach.hpp"
#include "door_step.hpp"
#include "macchina_guest.hpp"
#include "wheel_ride.hpp"
#include "driving.hpp"
#include "surface_driver.hpp"
#include "surface_ride.hpp"
#include "profile.hpp"
#include "render_scale.hpp"
#include "hillside_clock.hpp"

// Simulation and interactions are independent of input and rendering. Test
// runs can drive the same state transitions as a player with a keyboard.
struct Explore{
 City city;
 Interiors rooms;
 Directory::DoorChoice selectedDoor;
 Railway&rail=city.rail;
 Walker player,anchor;
 DoorStep crossing;
 macchina::Guest guest;
 WheelRide gondola;
 Driving drive;
 SurfaceDriver surfaceDriver;
 surface::Passenger surfaceRide;
 surface::Call waitingFor;
 int waitingTo=-1;
 Destination waitingGoal;
 void expectSurface(surface::Call call={},int to=-1,Destination goal={}){
  waitingFor=call;waitingTo=to;waitingGoal=std::move(goal);
 }
 HarbourProfile profile;
 Interface ui;
 Path guide;
 Sound sound;
 Renderer r;
 RenderScale scaling;
 hillside::Timetable escalator;
 ServiceRef chosen;
 int arrival=-1;vec3 approachPoint{};
 int lens=0;
 bool walking=false;
 bool automaticDoors=true;
 int lobbyWeather=5;
 float view=66,bob=1;
 bool reload=true;
 int navigationLayer=-100;
 void openAtlas(bool keep=false);
 bool openFloorPlan();
 bool useFloorPlan(bool travel);
 bool warp(const Destination&d,bool interior);
 void setWaypoint(const Destination&d,bool byRail=false);
 void updateWaypoint(float dt);
 bool riding()const{return rail.riding>=0;}
 bool surfaceActive()const{return surfaceDriver.active||surfaceRide.active;}
 surface::Call surfaceStop()const;
 bool takeSurface(Action action);
 void waitSurface(surface::Call call);
 void boardSurface(surface::Call call);
 void startSurfaceRide(surface::Call call,int to,Destination onward);
 void leaveSurface();
 retail::Shop* streetShop()const;
 bool visitShop(retail::Lot site,bool outside);
 bool findShop(u32 id,const Directory::Label&match,bool outside);
 bool shopUse();
 bool leaveShop();
 void shopPrompt(retail::Shop&shop,string&prompt,string&sub)const;
 void init(){
  db.init();surface::load();ui.services.select(0);city.crowd.load();rail.load();rooms.init();ui.seedInput=to_string(seed);
  ui.atlas.nav.network.walkways=&walkway::network();
 }
 void publishTraffic(){
  if(surfaceDriver.active)return;
  if(drive.active||drive.parked)
   roadflow::player(r.time,drive.p,forward(drive.yaw),drive.streets.loops);
  else roadflow::clearPlayer();
 }
 void reset(bool keepVehicle=false){
  r.temporal.reset();r.advance=0;r.timeError=r.advanceError=0;
  if(surfaceDriver.active)surfaceDriver.clear();
  surfaceRide={};expectSurface();city.surfaceFleet={};
  // Parked vehicles stay on their street during a train ride or fast travel.
  // Calling the car elsewhere moves this same instance.
  if(!keepVehicle&&!drive.parked){drive.clear();roadflow::clearPlayer();}
  selectedDoor={};city.ozoneBar.guest={};
  gondola={};skyline.wheel.inside=-1;guest={};crossing={};rooms.reset();guide={};ui.journey={};rail.riding=-1;rail.express=false;
  chosen={};arrival=-1;player.flying=false;reload=true;
 }
 vec3 pavementStart(const Place&t){
  vec3 p=db.floorPoint({t.x,0,t.z});
  auto k=key(p);auto it=city.tiles.find(k);
  if(it!=city.tiles.end()&&it->second->lod==2)return city.surfacePoint(p);
  // At cold start the camera has not streamed the pavement yet.
  // Read just the ground grid so the first step stays on the kerb.
  streets::Map pavement;pavement.load(k,false,true);
  return p+Y*streets::top(pavement.atPoint(p));
 }
 void home(){
  reset();player.place(pavementStart(mongKokStreet),mongKokStreet.yaw);
  player.pitch=mongKokStreet.pitch;rail.clock=r.time=68.38f;publishTraffic();
 }
 void visitEscalator(){
  reset();
  escalator.select(escalator.mode,false);
  player.place(hillside::start(),hillside::yaw(),-3);
  player.pitch=hillside::direction<0?-.12f:-.08f;
  ui.notify(string("Mid-Levels    /    ")+escalator.label()+"    ·    Esc to change");
 }
 bool lowerLift()const{
  return player.mode==-1&&!player.flying&&ozone::atStreetLift(player.p);
 }
 void visitOzone(bool street=false,bool transfer=false){
  city.ozoneBar.guest.rise(player);
  reset();
  if(street){
   player.place(ozone::street(),ozone::streetYaw());
   if(transfer){r.weather=lobbyWeather;player.yaw+=PI;}
  }else{
   lobbyWeather=r.weather;r.weather=0;
   player.place(ozone::arrival(),ozone::yaw());player.pitch=-.042f;
  }
  if(transfer){sound.tone=1;ui.notify(street?"ICC    /    West Kowloon":"Ozone    /    The Ritz-Carlton    ·    Level 118");}
 }
 void visitPlace(int index){visitPlace(places.at(index));}
 void visitPlace(const Place&t){
  reset();r.weather=t.weather;r.time=rail.clock=t.code=="mong-kok"?68.38f:2.f;publishTraffic();
  if(t.code=="wheel"){
   auto p=WheelRide::base();player.place(p,yawOf(unit(horiz(HarbourWheel::hub-p))));
   player.pitch=.591f;return;
  }
  if(t.code=="train"){
   int id=db.ids.at("MOK");
   for(auto ref:rail.departures[id]){
    auto&svc=rail.services[ref.line];auto&stop=svc.stops[ref.index];
    if(svc.line=="TWL"&&stop.number=="2"){
     platform(ref,-5);ride(svc.state(rail.clock,0));player.yaw+=t.yaw;player.pitch=t.pitch;
     return;
    }
   }
  }
  vec3 p=db.floorPoint({t.x,0,t.z});
  if(t.code=="choi-hung")p.y=choi_hung::level;
  if(t.code==sevenEleven.code||t.code==mongKokStreet.code)p=pavementStart(t);
  if(t.code=="macchina")p=macchina::place({macchina::door,0,-2.62f}),p=city.surfacePoint(p);
  player.place(p,t.yaw,t.code=="choi-hung"?-3:-1);player.pitch=t.pitch;
  if(t.altitude>0){
   player.p.y=t.altitude;player.flying=true;
   anchor.place(pavementStart(mongKokStreet),mongKokStreet.yaw);
  }
  if(t.floor!=-99){
   city.update(p,true);
   if(rooms.interact(city,player)){
    if(t.floor)floorStep(t.floor);
    std::cerr<<rooms.title()<<"  "<<rooms.plan.mapped<<" mapped rooms, "<<rooms.plan.units.size()<<" total\n";
   }else ui.notify("Approach the entrance and press E");
  }
 }
 bool openSelected(Interiors::Target target,const Directory::Label*match){
  if(!rooms.enter(city,player,target)){
   ui.notify("No free landing on this floor");return false;
  }
  guide={};reload=true;
  if(match&&match->kind!=Directory::Alternative){
   bool found=Directory::atShop(rooms,player,*match);
   ui.notify(found?indoor::english(match->name)+"   ·   "+indoor::floorName(rooms.plan.level):
                  "At the floor entrance   ·   Shop door unavailable");
  }
  return true;
 }
 bool visitBuilding(bool outside,bool allowStreetRoom=true){
  auto&dir=ui.directory;auto*row=dir.current();if(!row)return false;
  auto&v=*row;
  if(v.id==ozone::tower){visitOzone(outside);return true;}
  if(dir.escalator()){visitEscalator();return true;}
  auto blocks=db.blocks.load(v.tile);
  if(v.part>=blocks.size()||blocks[v.part].id!=v.id)return false;
  auto&f=blocks[v.part];
  reset();
  if(v.cafe){
   auto p=macchina::place({macchina::door,0,outside?-2.62f:1.31f});
   city.update(p,true);
   player.place(outside?city.surfacePoint(p):p,outside?2.84155f:-2.086f);
   if(!outside)player.pitch=-.15f;
   return true;
  }
  auto*match=dir.selected();
  if(allowStreetRoom&&match&&match->kind==Directory::Frontage&&findShop(v.id,*match,outside))return true;
  city.update(db.floorPoint(v.p),true);
  auto start=Directory::arrival(city,f,v,match);
  if(start.good)player.place(start.street,yawOf(-start.normal));
  else{
   visitStreet(db.nearest(v.p));
   // Preserve the known public return position for this exceptional case.
   if(!outside)city.update(db.floorPoint(v.p),true);
  }
  selectedDoor.remember(v,f,start,match);
  if(outside){
   if(!start.nearby)ui.notify(start.good?"Nearest clear ground by the building":"Nearest station entrance");
   return true;
  }
  return openSelected({&f,v.tile,start.door,start.normal},match);
 }
 void setQuality(int q){
  r.temporal.reset();
  city.quality=r.quality=clamp(q,0,3);
#ifndef __EMSCRIPTEN__
  PacketList::enabled=q==0&&!std::getenv("HARBOUR_NO_PACKETS");
#endif
  scaling.reset();r.ratio=RenderScale::preset(r.quality);
  reload=true;
 }
 // A street pavilion can be visible all the way from the bottom of an
 // escalator, long before the eye clears the terrain. Use the surveyed
 // entrance axis to limit exterior rendering to its approach.
 bool pavilionVisible(){
  if(auto*m=city.station(player.mode))for(auto&t:m->doorways){
   if(t.walkway||abs(t.p.y-player.p.y)>11.f)continue;
   float along=t.along(player.p);
   if(along < -max(21.f,t.depth+4.f)||along>t.run+2.f)continue;
   if(abs(t.lateral(player.p))<=max(5.f,t.width*.5f+1.5f))return true;
  }
  return false;
 }
 void camera(){
  r.optics.cabin={};
  city.stores.automaticDoors=automaticDoors;
  if(rooms.active())rooms.update(city,player);
  bool mounted=(surfaceActive()&&(!surfaceRide.ship()||surfaceRide.view!=0))||drive.active||gondola.aboard()||rail.seated;
  player.setCamera(r.cam,bob,view,mounted?cameraMode::Eyes:lens);r.cam.nearPlane=.075f;
  r.readout=mounted||player.flying?vec2(0):player.motion.turn*vec2(.0016f,.0023f)*bob;
  if(rooms.active()){rooms.camera(r.cam);r.lens=lens;return;}
  city.surfaceFleet={surfaceRide.route,surfaceDriver.active?surfaceDriver.route:-1,
                     surfaceRide.start,surfaceDriver.p,surfaceDriver.dir,surfaceStop()};
  if(surfaceDriver.active){
   surfaceDriver.camera(r.cam);surfaceDriver.glass(r);
  }else if(surfaceRide.active){
   surfaceRide.camera(r.cam,player,bob);
   surfaceRide.cabin(r.optics.cabin,r.cam);
  }else if(drive.active){
   drive.camera(r.cam);r.cam.fov=clamp(r.cam.fov+view-66.f,35.f,114.f);
  }else if(gondola.aboard()){
   r.cam.nearPlane=.045f;r.cam.roll=sin(r.time*.714f)*.0069f*bob;
  }else if(riding()){
   auto&svc=rail.services[rail.riding];auto&tr=rail.onboard;
   bool below=db.ground(player.p)-player.p.y>3.1f;
   auto arclength=rail.carS(svc,tr,rail.currentCar);
   auto pose=coaches::Pose(svc,arclength);
   r.cam.interior=svc.inTunnel(arclength)||below?1.f:0.f;
   if(rail.seated)r.cam.eye=player.p+pose.up*1.202f;
   else r.cam.eye+=(pose.up-Y)*1.656f;
   r.cam.dir=unit(r.cam.dir+Y*pose.dir.y*dot(r.cam.dir,pose.dir));
   float wobble=sin(tr.s*.29f)+.36f*sin(tr.s*1.72f);
   float effect=smoothstep(.4f,18.f,tr.speed)*bob;
   r.cam.eye+=Y*.0035f*wobble*effect;
   r.cam.roll+=wobble*effect*.0027f;
  }else if(player.flying){
   r.cam.interior=smoothstep(1.7f,4.2f,db.ground(player.p)-player.p.y);
  }else if(player.mode>=0&&r.cam.interior>.98f&&pavilionVisible()){
   // Keep the sky and city visible, with station lighting and no rain.
   r.cam.interior=.98f;
  }
  r.lens=lens;
  // Public underpasses live in the detailed street tiles. Keep streaming
  // them even when a deep descent has completely hidden the world above.
  city.update(r.cam.eye,reload,r.cam.interior>.99f&&player.mode!=-2);
  if(player.flying){
   // Aerial lenses don't need to resolve the last few centimetres unless
   // close to a facade. Spend the 24-bit precision on distant roads and
   // coastline. Discrete bands also allow the far-depth cache to persist.
   float height=r.cam.eye.y-db.ground(r.cam.eye);
   float near=height>140?4.f:height>60?1.7f:height>24?.63f:height>8?.21f:.075f;
   if(near>.075f&&!player.insideBuilding(city,r.cam.eye-Y*.75f,near*2.35f))
    r.cam.nearPlane=near;
  }
  reload=false;
 }
 bool visitStreet(int id,const string&label={},int requested=-1){
  auto&s=db.stations.at(id);
  city.ensureStation(id);auto&m=*city.station(id);
  // A station exit may be a shopping centre concourse, footbridge, or a
  // public street door. Rank real surface openings by an unobstructed
  // approach rather than proximity to the platform centre.
  vec3 focus=s.platform;
  if(!label.empty()||requested>=0){
   bool match=false;
   for(int i=0;i<int(m.doorways.size());i++){
    const auto&t=m.doorways[i];
    if((requested<0||i==requested)&&(label.empty()||m.matchesExit(t,label))){
     focus=t.p;match=true;break;
    }
   }
   if(!match)return false;
  }
  city.update(db.floorPoint(focus),true);
  auto [spawn,target,door,cost]=approach(city,m,player,label,requested);
  if((requested>=0||!label.empty())&&door<0){reload=true;return false;}
  reset();
  player.place(spawn,yawOf(unit(horiz(target-spawn),forward(s.yaw))),arrivalMode(m,door));
  if(door>=0){arrival=id;approachPoint=target;}
  if(door>=0&&m.doorways[door].walkway){
   auto&t=m.doorways[door];
   ui.notify((t.walkway==4?"Subway":t.walkway==2?"Footbridge":"Concourse")+string("   /   ")+s.en+"   "+t.label);
  }
  player.pitch=clamp(std::atan2(target.y-spawn.y+.055f,max(3.f,dist(target,spawn))),-.19f,.17f);
  reload=true;
  return true;
 }
 void platform(ServiceRef ref,float eta=6){
  reset();chosen=ref;
  auto&line=rail.services.at(ref.line);auto&s=line.stops.at(ref.index);
  city.ensureStation(s.station);auto&m=*city.station(s.station);
  vec3 dir=line.dir(s.s),to=unit(horiz(line.pos(s.s)-s.pad));
  vec3 spawn=s.pad;
  bool found=false;
  for(float back:{3.f,1.f,0.f,-2.f})for(float away:{1.f,.48f,0.f}){
   if(found)continue;
   vec3 p=s.pad-dir*back-to*away;
   bool ok=false;
   for(auto f:m.floors)if(abs(f->p.front().y-p.y)<.2f&&contains(*f,p))ok=true;
   for(auto col:m.columns)if(distance(p,col)<1.14f)ok=false;
   if(ok){spawn=p;found=true;}
  }
  player.place(spawn,yawOf(dir+to*.48f),s.station);
  rail.meet(ref,eta);
 }
 void ride(Train tr){
  rail.board(tr);guide={};chosen={};arrival=-1;
  player.place(rail.services[tr.line].pos(tr.s),rail.viewYaw);
  coach({},0.f);boardGuide();
 }
 void sit(){
  if(ozone::inside(player.p)&&!player.flying){
   if(!city.ozoneBar.guest.sit(player))ui.notify("Stand beside an empty stool or sofa");
   return;
  }
  if(surfaceRide.ship()){
   if(crossing.active())return;
   if(!surfaceRide.seat(player))ui.notify("Stand beside an empty seat on the passenger deck");
   return;
  }
  if(!riding()){
   if(auto call=surfaceStop();call.valid()){
    auto list=surface::alternatives(player.p,call);
    if(list.size()>1){
     expectSurface(list[1]);
     ui.services.select(waitingFor.route,waitingFor.stop);
     return;
    }
   }
   if(!rooms.active()&&guest.sit(player))ui.notify(guest.seated?"Macchina    /    Seated":"Back on foot");
   return;
  }
  if(crossing.active())return;
  rail.seated=!rail.seated;
  if(rail.seated){
   float side=rail.lateral<0?-1.f:1.f;
   rail.lateral=side*1.169f;
   rail.alongCar=clamp((floor(rail.alongCar/4.32f)+.5f)*4.32f,-6.48f,6.48f);
   auto&line=rail.services[rail.riding];
   auto s=rail.carS(line,rail.onboard,rail.currentCar);
   player.yaw=yawOf(-line.right(s)*side);player.pitch=0;player.v={};
  }else rail.lateral=rail.lateral<0?-.41f:.41f;
  coach({},0);
 }
 void coach(Controls in,float dt){
  auto&line=rail.services[rail.riding];auto&tr=rail.onboard;
  float s=rail.carS(line,tr,rail.currentCar);
  auto frame=coaches::Pose(line,s);
  vec3 dir=unit(horiz(frame.dir)),side=frame.right;
  float angle=yawOf(dir);
  player.yaw+=atan2(sin(angle-rail.viewYaw),cos(angle-rail.viewYaw));
  rail.viewYaw=angle;
  vec3 wish=forward(player.yaw)*in.fwd+forward(player.yaw+PI*.5f)*in.strafe;
  if(length(wish)>1)wish=normalize(wish);
  if(rail.seated&&(length(wish)>.01f||in.jump)){rail.seated=false;rail.lateral=rail.lateral<0?-.43f:.43f;}
  if(!rail.seated){
   vec3 initial=player.v;
   player.v=mix(player.v,wish*(in.sprint?4.7f:in.walk?1.6f:2.7f),1-exp(-12.f*dt));
   float x=clamp(rail.lateral+dot(player.v,side)*dt,-.83f,.83f);
   float z=rail.alongCar+dot(player.v,dir)*dt;
   // The end passage is narrower than the saloon. Prevent diagonal motion
   // through its wall and continue in the neighbouring car's own frame.
   if(abs(z)>10.05f){
    float limit=abs(x)>.613f?10.05f:((z>0&&rail.currentCar==line.cars-1)||(z<0&&rail.currentCar==0))?10.02f:12.f;
    z=clamp(z,-limit,limit);
   }
   if(z>11.f){rail.currentCar++;z-=22.f;}
   if(z< -11.f){rail.currentCar--;z+=22.f;}
   float dz=z-round(z/4.32f)*4.32f;
   if(abs(dz)<.21f&&abs(x)<.21f&&abs(z)<9.2f)x=rail.lateral>0?.21f:-.21f;
   if(abs(dz)>1.988f&&abs(x)>.523f&&abs(z)<8.f)x=x>0?.523f:-.523f;
   player.motion.integrate(player.yaw,player.pitch,player.v,initial,0.f,dt);
   rail.lateral=x;rail.alongCar=z;player.phase+=length(player.v)*dt*(in.walk&&!in.sprint?Motion::cadence(length(player.v),true):2.25f);
  }
  s=rail.carS(line,tr,rail.currentCar);frame=coaches::Pose(line,s);
  player.p=frame.p+frame.right*rail.lateral+frame.axis*rail.alongCar;
 }
 ServiceRef onPlatform()const{
  if(riding()||player.mode<0||player.flying)return {};
  auto ref=rail.closest(player.mode,player.p);
  if(chosen.line>=0){
   auto&svc=rail.services[chosen.line];auto&s=svc.stops[chosen.index];
   if(s.station==player.mode&&chosen.index+1<int(svc.stops.size())&&abs(s.pad.y-player.p.y)<1.25f
     &&(ref.line<0||s.platformDistance(player.p)<=rail.services[ref.line].stops[ref.index].platformDistance(player.p)+1.85f))ref=chosen;
  }
  if(ref.line<0)return {};
  auto&svc=rail.services[ref.line];auto&stop=svc.stops[ref.index];
  auto v=player.p-stop.pad;
  if(abs(v.y)>1.18f||stop.platformDistance(player.p)>8.f)return {};
  if(ui.journey.active()&&chosen.line>=0&&ref.line!=chosen.line)return {};
  return ref;
 }
 Train ready(ServiceRef ref)const{
  if(ref.line<0)return {};
  const auto&svc=rail.services[ref.line];auto&s=svc.stops[ref.index];
  int run=int(floor((rail.clock-svc.offset-s.arrive)/svc.period));
  auto t=svc.state(rail.clock,run);
  if(t.stop!=ref.index||t.open<.65f||t.remaining<1.4f)return {};
  return t;
 }
 bool lift(vec3&target){
  auto m=city.station(player.mode);if(!m)return false;
  float best=2.8f;
  for(auto f:m->lifts)for(int i=0;i<2;i++){
   vec3 p=f->p[i],q=f->p[1-i];float d=distance(p,player.p)+2.f*abs(p.y-player.p.y);
   if(d>=2.8f)continue;
   for(int j=0;j<min(5,int(guide.points.size()));j++)
    if(distance(q,guide.points[j])<.17f){target=q;return true;}
   if(d<best){target=q;best=d;}
  }
  return best<2.8f;
 }
 void wait(){
  if(surfaceDriver.active)return;
  if(surfaceRide.active){surfaceRide.express=!surfaceRide.express;return;}
  if(auto call=surfaceStop();call.valid()){waitSurface(call);return;}
  if(gondola.aboard()){gondola.fast=!gondola.fast;ui.notify(gondola.fast?"Observation Wheel    /    12×":"Observation Wheel    /    Normal speed");return;}
  if(rooms.active())return;
  if(riding()){
   rail.express=!rail.express;ui.notify(rail.express?"Travel speed   ×4":"Travel speed   ×1");return;
  }
  auto ref=onPlatform();
  if(ref.line<0){ui.notify(ui.journey.active()?"Follow the dots to your departure platform":"Stand on a departure platform to wait");return;}
  if(ready(ref).line>=0)return;
  float dt=max(0.f,rail.wait(ref)-5);
  rail.tick(dt);r.time+=dt;publishTraffic();
  ui.notify("Train approaching",2.5f);
 }
 void floorStep(int delta){
  if(!rooms.active())return;
  rooms.floor(city,player,delta);guide={};
 }
 void leaveBuilding(){
  rooms.leave(city,player);guide={};reload=true;
 }
 // The E action also works from the back of a platform or a seat.
 // At a door, match the real vehicle and cross its open sill at walking speed.
 bool embark(Train tr,DoorStep::Door door){
  if(door.car<0)return false;
  auto source=player;
  ride(tr);
  rail.currentCar=door.car;rail.alongCar=door.z+.325f;rail.lateral=door.side*.51f;
  auto&line=rail.services[tr.line];
  coaches::Pose pose(line,rail.carS(line,tr,door.car));
  rail.viewYaw=yawOf(pose.dir);
  player.yaw=source.yaw;player.pitch=source.pitch;player.phase=source.phase;
  crossing.startWalk(player,source.p,door.at(2.21f),door.at(1.02f),door.at(.51f));
  return true;
 }
 bool alight(Train tr,DoorStep::Door door,bool assisted){
  auto&svc=rail.services[tr.line];auto&stop=svc.stops[tr.stop];
  city.ensureStation(stop.station);
  auto source=player;
  bool step=door.car>=0&&!rail.seated&&DoorStep::landing(*city.station(stop.station),door.lobby());
  if(!step&&!assisted)return false;
  vec3 p=step?door.lobby():stop.pad;
  auto face=unit(horiz(p-svc.pos(tr.s)));
  int target=ui.journey.active()?ui.journey.destination:-1;
  reset();player.place(p,step?source.yaw:yawOf(face+svc.dir(tr.s)*.75f),stop.station);
  if(target==stop.station){
   directions();
   ui.notify("Arrived at "+db.stations[target].en+"   /   "+db.stations[target].zh);
  }else if(target>=0)routeTo(target);
  if(step){
   player.pitch=source.pitch;player.phase=source.phase;
   crossing.startWalk(player,source.p,door.at(.79f),door.at(2.19f),p);
  }
  return true;
 }
 bool walkThrough(Controls in){
  bool aboard=riding();
  if(aboard?rail.seated:player.mode<0||player.flying)return false;
  if(player.jump>.08f||player.slide>0||abs(in.fwd)+abs(in.strafe)<.12f)return false;
  // Avoid a route search on every simulation step of a long concourse.
  if(!aboard){
   bool close=false;
   for(auto ref:rail.departures[player.mode]){
    const auto&stop=rail.services[ref.line].stops[ref.index];
    if(abs(player.p.y-stop.pad.y)<.51f&&stop.platformDistance(player.p)<2.13f){close=true;break;}
   }
   if(!close)return false;
  }
  auto tr=aboard?rail.onboard:ready(onPlatform());
  auto door=DoorStep::nearest(rail,tr,player.p,aboard,false);
  if(door.car<0)return false;
  vec3 direction=forward(player.yaw)*in.fwd+forward(player.yaw+PI*.5f)*in.strafe;
  if(dot(unit(direction),door.normal)*(aboard?1.f:-1.f)<.72f)return false;
  return aboard?alight(tr,door,false):embark(tr,door);
 }
 bool exhibit()const{
  if(player.mode!=-1||player.flying||rooms.active()||riding()||drive.active||guest.seated||
     !macchina::inside(player.p))return false;
  auto p=macchina::local(player.p);
  return length(vec2(p.x,p.z)-clamp(vec2(p.x,p.z),vec2(10.14f,.47f),vec2(14.9f,2.60f)))<2.6f;
 }
 void discover(){
  if(profile.discovered||!exhibit())return;
  profile.discovered=true;
  bool saved=profile.write();
  if(profile.persistent)ui.notify(saved?"McLaren unlocked    /    U to call your car":"McLaren unlocked    /    This session only",4.f);
  sound.tone=1;
 }
 bool takeCar(bool recover=false){
  if(ozone::inside(player.p)){ui.notify("Take the lift to street level first");return false;}
  if(surfaceActive()){ui.notify("Leave the service before calling your car");return false;}
  discover();
  if(!profile.discovered){ui.notify("Visit the racing car inside Macchina in Wan Chai");return false;}
  if(player.flying||rooms.active()||riding()||gondola.aboard()||guest.seated||player.mode>=0||
     player.mode==-2||player.mode==-3||crossing.active()){
   ui.notify("Step onto a street to call the McLaren");return false;
  }
  if(!(recover?drive.reset(city,player,r.time):drive.start(city,player,r.time))){
   ui.notify("No clear lane here    /    Move closer to a road");return false;
  }
  publishTraffic();endJourney(false);guide={};arrival=-1;selectedDoor={};reload=true;r.temporal.reset();
  if(profile.persistent)ui.notify(ui.touch?"McLaren    /    Steer left or right    Hold brake for reverse":"McLaren    /    W accelerate    S brake or reverse    A D steer",4.f);
  return true;
 }
 bool tunnelDriving()const{return drive.active&&drive.deck&&road_tunnels::locate(drive.p).level(drive.p);}
 void park(){
  if(tunnelDriving()){ui.notify("Continue to the tunnel exit before parking");return;}
  if(!drive.exit(city,player)){
   ui.notify(abs(drive.speed)>.85f?"Stop before leaving the car":"Move to a clear space to park");return;
  }
  publishTraffic();r.temporal.reset();reload=true;ui.notify("Parked    /    E to drive again");
 }
 void interact(){
  if(crossing.active())return;
  if(surfaceRide.active){leaveSurface();return;}
  if(surfaceDriver.active){if(!surfaceDriver.toggleDoors())ui.notify("Stop at a route stop before opening the doors");return;}
  if(drive.active){park();return;}
  if(player.mode==-1&&!player.flying&&!riding()&&!rooms.active()&&!gondola.aboard()){
   if(lowerLift()){visitOzone(false,true);return;}
   if(ozone::inside(player.p)){
    if(ozone::atLift(player.p))visitOzone(true,true);
    else{
     auto message=city.ozoneBar.guest.use(player,r.time);
     if(!message.empty())ui.notify(message);
    }
    return;
   }
  }
  if(exhibit()||(!player.flying&&!riding()&&!rooms.active()&&player.mode<0&&drive.near(player.p))){takeCar();return;}
  if(gondola.aboard()){gondola.leave(player,r,rail);publishTraffic();reload=true;return;}
  if(!rooms.active()&&!riding()&&WheelRide::atGate(player)){
   guide={};gondola.board(player,r,rail);publishTraffic();reload=true;return;
  }
  if(rooms.active()){
   if(rooms.interact(city,player)){guide={};reload=true;sound.tone=1;}
   else ui.notify("G    Guide to exit      /      R    Leave building");
   return;
  }
  if(auto call=surfaceStop();call.valid()&&call.open(r.time)){boardSurface(call);return;}
  if(!riding()&&selectedDoor.facing(player)){
   openSelected(selectedDoor.target(),selectedDoor.shop?&*selectedDoor.shop:nullptr);
   return;
  }
  if(shopUse())return;
  if(!riding()&&player.mode==-1&&macchina::forecourt(player.p)){
   ui.notify("Macchina    /    Shop 4, Centre Point    ·    Walk through the open door");return;
  }
  if(player.mode<0&&!riding()&&rooms.interact(city,player)){guide={};return;}
  if(riding()){
   auto tr=rail.onboard;
   if(tr.stop<0||tr.open<.65f){ui.notify("Wait for the doors to open");return;}
   alight(tr,DoorStep::nearest(rail,tr,player.p,true),true);
   return;
  }
  vec3 dest;
  if(lift(dest)){player.place(dest,player.yaw,player.mode);sound.tone=1;return;}
  auto ref=onPlatform();auto tr=ready(ref);
  if(tr.line<0){wait();return;}
  if(!embark(tr,DoorStep::nearest(rail,tr,player.p,false)))ride(tr);
 }
 void drone(){
  if(surfaceActive()){ui.notify("Leave the vehicle before flying");return;}
  if(drive.active){ui.notify("Park with E before flying");return;}
  guest.rise(player);city.ozoneBar.guest.rise(player);
  if(gondola.aboard()){ui.notify("E    Return to the pier before flying");return;}
  if(rooms.active()||(!player.flying&&city.stores.inside(player.p))){ui.notify("Leave the building to fly");return;}
  if(riding()){ui.notify("Leave the train to fly");return;}
  if(!player.flying){
   anchor=player;player.place(player.p,player.yaw);player.pitch=anchor.pitch;player.flying=true;guide={};
   ui.notify("Drone    /    Space to rise    ·    Ctrl to descend    ·    F to return");
  }else{player=anchor;reload=true;ui.notify("Back on foot");}
 }
 bool entering()const{
  if(arrival<0||riding()||rooms.active()||player.flying)return false;
  if(player.mode==arrival)return onPlatform().line<0;
  return player.mode<0&&distance(player.p,approachPoint)<24;
 }
 void endJourney(bool announce=true){
  if(!ui.journey.active())return;
  ui.journey={};guide={};chosen={};
  if(announce)ui.notify("Trip guidance ended");
 }
 void walkToTrain(){
  if(!ui.journey.active()||riding()||rooms.active()||player.flying)return;
  auto&trip=ui.journey;
  chosen=trip.walking()?ServiceRef{}:trip.legs.front().from;
  bool outside=player.mode<0;
  int from=outside?arrival:player.mode;
  int to=trip.walking()?trip.destination:trip.legs.front().start(rail).station;
  auto m=city.station(from);if(!m)return;
  if(from!=to&&!interchange::linked(from,to))return;
  vec3 start=outside?approachPoint:player.p;
  guide={};
  WalkGraph path(*m);
  // An entrance at the far end of a long hall can be outside the other
  // station's render radius. Only its indoor paths are needed to plan.
  Metro survey;
  auto target=city.station(to);
  if(!target){survey.load(to,false);target=&survey;}
  if(from!=to)path.extend(*target);
  string title=db.stations[to].en;
  if(trip.walking()){
   // Select the passage leading to the requested exit. Heading for a
   // train first can send a through walk to the far end of the hall.
   auto&nav=ui.atlas.nav;
   if(nav.active()&&(nav.goal.rail()?nav.goal.index:Guidance::accessStation(nav.goal.at))==to){
    auto e=nav.goal.type==Destination::Exit?nav.goal:Guidance::closestDoor(nav.goal.at,to);
    if(auto gate=entrances.byName(to,e.code))
     guide=path.route(start,{{gate->at,"Exit "+gate->label}});
   }
   if(guide.points.empty())guide=path.departure(*target,start);
   if(!guide.points.empty())guide.goal=title+"   /   "+guide.goal;
  }else{
   auto&svc=rail.services[chosen.line];auto&stop=svc.stops[chosen.index];
   if(!outside&&from==to&&stop.platformDistance(start)<2.1f&&abs(start.y-stop.pad.y)<1.17f)return;
   title=(from==to?"":title+"    /    ")+svc.line+
         (stop.number.empty()?string():"    /    Platform "+stop.number);
   guide=path.toTrain(start,stop,title);
  }
  if(guide.points.empty()){ui.notify("Follow signs for "+title);return;}
  if(outside)guideFromStreet(city,player,start,guide);
  if(guide.lifts)ui.notify("Use E at the lift");
 }
 // An off-network trip starts by the nearest station's selected entrance,
 // exactly as advertised in the map. Once inside a station, guidance always
 // begins at the player's current floor. It never advances the rail clock.
 bool routeTo(int dest){
  int from=Journey::source(rail,player.mode,player.p);
  if(player.mode<0&&!riding()&&entering())from=arrival;
  if(from==dest&&!riding()){ui.notify("Already at "+db.stations[dest].en);return false;}
  if(player.mode<0&&!riding()&&!entering())visitStreet(from);
  auto plan=Journey::plan(rail,from,dest,player.p,player.mode<0);
  if(!plan.active()){ui.notify("No connected service");return false;}
  ui.journey=std::move(plan);guide={};chosen={};
  walkToTrain();
  return true;
 }
 void boardGuide(){
  auto&trip=ui.journey;
  if(!trip.active()||!riding())return;
  if(trip.walking()){routeTo(trip.destination);return;}
  auto&t=rail.onboard;
  auto&leg=trip.legs.front();
  if(leg.from.line!=t.line||t.next>leg.last){
   routeTo(trip.destination);
   ui.notify("Updated route via "+db.stations[rail.services[t.line].stops[t.next].station].en);
  }else if(t.stop==leg.last&&t.open>.65f&&rail.express)rail.express=false;
 }
 void directions(){
  if(surfaceActive()){ui.notify("Y    Open transit directions");return;}
  if(!guide.points.empty()){guide={};return;}
  if(ui.atlas.nav.active()&&player.mode<0&&!rooms.active()&&!riding()){
   navigationLayer=-100;ui.atlas.nav.plan(player.p,drive.active,forward(player.yaw));
   ui.notify("Directions updated");return;
  }
  if(riding()||player.flying)return;
  if(rooms.active()){
   guide=rooms.route(player);
   if(guide.points.empty())ui.notify("R    Return to street");
   return;
  }
  if(ui.journey.active()){walkToTrain();return;}
  if(entering()){
   if(auto m=city.station(arrival)){
    WalkGraph network(*m);
    guide=network.departure(*m,player.mode==arrival?player.p:approachPoint);
    if(!guide.points.empty()){
     if(player.mode!=arrival)guideFromStreet(city,player,approachPoint,guide);
     if(guide.lifts)ui.notify("Use E at the lift");
     return;
    }
   }
  }
  if(auto m=city.station(player.mode)){
   WalkGraph graph(*m);guide=graph.exit(*m,player.p);
   if(!guide.points.empty()){
    guide.goal=label(guide.goal);
    if(guide.lifts)ui.notify("Use E at the lift");
   }
  }else{
   WalkGraph graph;
   vector<pair<vec3,string>> goals;
   for(auto&[k,t]:city.tiles)if(t->lod==2)for(auto&f:t->paths)graph.add(f);
   for(auto&m:city.stations)for(auto f:m->entries){
    if(abs(db.ground(f->p[0])-f->p[0].y)<2.35f)goals.push_back({f->p[0],m->s.en+"   "+label(f->name)});
   }
   guide=graph.route(player.p,goals);
  }
  if(guide.points.empty())ui.notify("No connected exit nearby    /    M for the network map");
 }
 void trim(){
  if(guide.points.empty())return;
  size_t count=0;
  for(size_t i=0;i<guide.points.size();i++)if(distance(guide.points[i],player.p)<1.52f)count=i+1;
  if(count>0)guide.points.erase(guide.points.begin(),guide.points.begin()+count);
  if(guide.points.empty()){
   ui.notify("Reached "+guide.goal);
   if(ui.journey.walking()&&player.mode==ui.journey.destination)endJourney(false);
  }
 }
 void tick(Controls in,float dt){
  in.walk=walking;
  escalator.update(dt,player.p,player.mode);
  float speed=gondola.aboard()&&gondola.fast?12.f:rail.express&&riding()&&rail.onboard.stop<0?4.f:1.f;
  if(surfaceRide.active&&!crossing.active())speed=surfaceRide.rate();
  float phase=player.phase;
  float wasAirborne=player.jump;
  r.tickClocks(dt,speed,surfaceRide.ship());rail.tick(dt*speed);
  if(surfaceDriver.active){surfaceDriver.tick(city,player,in,dt,r.time);return;}
  if(surfaceRide.active){
   if(crossing.active()){
    surfaceRide.state=surfaceRide.line().state(r.time-surfaceRide.start);
    crossing.advance(player,dt);
    if(int(phase/PI)!=int(player.phase/PI))sound.step=1;
    return;
   }
   if(surfaceRide.follow(player,r.time,in,dt,presets[r.weather].rain,r.advance)){leaveSurface();return;}
   if(surfaceRide.ship()&&int(phase/PI)!=int(player.phase/PI))sound.step=1;
   auto&state=surfaceRide.state;
   if(state.stop>=0&&state.doors>.68f&&(state.stop>=surfaceRide.destination||surfaceRide.requested))leaveSurface();
   return;
  }
  if(drive.active){drive.tick(city,player,in,dt,r.time,presets[r.weather].rain);publishTraffic();return;}
  if(drive.parked)publishTraffic();
  if(gondola.aboard()){gondola.follow(player,r.time);return;}
  if(city.ozoneBar.guest.seated)city.ozoneBar.guest.tick(player,in,dt);
  else if(guest.seated)guest.tick(player,in,dt);
  else if(crossing.active()||walkThrough(in)){
   crossing.advance(player,dt);
   if(!crossing.active()&&riding())coach({},0);
  }else if(riding()){
   coach(in,dt);boardGuide();
  }else if(rooms.active())rooms.tick(city,player,in,dt);
  else{
   int previous=player.mode;
   city.stores.automaticDoors=automaticDoors;
   if(!player.flying&&player.mode==-1&&city.stores.tick(player.p,dt))sound.tone=1;
   player.conveyor.time=double(r.time)+r.timeError-dt;
   drive.walk(city,player,in,dt);discover();
   if(player.mode==-1&&!player.flying&&in.fwd>.12f){
    // Crossing the open boarding line is also a physical way aboard.
    // Wait and Use remain available from the protected gate.
    if(auto c=surface::nearby(player.p,r.time,1.8f,{},int(surface::Kind::Ferry));c.valid()&&c.open(r.time)){
     auto&pier=c.line().pier(0);
     if(dot(player.p-pier.gate,-pier.side*out(pier.axis))>.52f&&abs(dot(player.p-pier.gate,pier.axis))<.805f)
      boardSurface(c);
    }
   }
   // Walking through a different exit changes the street-side guide
   // and the floor-plan anchor, including when we arrived by train.
   if(previous>=0&&player.mode<0&&!player.flying){
    float best=3.f;
    if(auto*m=city.station(previous))for(auto&t:m->doorways){
     float d=distance(foot(player.p,t.p,t.outer()),player.p);
     if(d<best){best=d;arrival=previous;approachPoint=t.p;}
    }
   }
  }
  if(!player.flying&&player.jump==0&&player.slide<=0){
   if(wasAirborne>0)sound.step=1.55f;
   else if(int(phase/PI)!=int(player.phase/PI))sound.step=1;
  }
 }
 void display(){
  string prompt,sub=skies[r.weather]+"   /   "+(player.flying?"Drone":player.mode==-2?"Subway":player.mode==-3?"Footbridge":player.mode==-4?"Bridge":lens?cameraMode::name[lens]:walking?"Walk":"Street");
  if(riding()){
   auto&t=rail.onboard;
   if(t.open>.65f)prompt="E    Leave at "+db.stations[rail.services[t.line].stops[t.stop].station].en;
   else if(t.stop<0)prompt=rail.express?"T    Normal speed":"T    Speed up ride";
   prompt+=(prompt.empty()?"":"     ·     ")+string(rail.seated?"X    Stand":"X    Sit");
  }else if(player.mode>=0){
   auto ref=onPlatform();
   sub=ui.journey.active()?"Concourse    /    G for platform":"Concourse    /    G for exit";
   if(ref.line>=0){
    auto&svc=rail.services[ref.line];auto&stop=svc.stops[ref.index];
    sub=svc.line+"    /    Platform "+stop.number+"    /    "+svc.terminal();
    if(ready(ref).line>=0)prompt="E    Board for "+svc.terminal();
    else prompt="T    Wait for train     "+duration(rail.wait(ref));
   }
   vec3 target;if(lift(target))prompt="E    Take lift "+string(target.y>player.p.y?"up":"down");
  }
  if(surfaceDriver.active){
   auto&line=surfaceDriver.line();
   sub=string(surface::mode(line.kind))+"    /    "+line.code+"   ·   "+surface::direction(line);
   if(abs(surfaceDriver.speed)<1.f)
    prompt=surfaceDriver.terminal()?"R    Return trip    ·    U    Leave    ·    C    View":
      surfaceDriver.atStop()>=0?"E    Doors    ·    U    Leave    ·    C    View":"R    Recover    ·    U    Leave    ·    C    View";
  }else if(surfaceRide.active){
   auto&line=surfaceRide.line();
   sub=string(surface::mode(line.kind))+"    /    "+line.code+"    ·    "+integer(int(surfaceRide.state.speed*3.6f+.5f))+" km/h";
   prompt=surfaceRide.prompt();
  }else if(auto*m=player.mode==-3&&!player.flying?hillside::underfoot(player.p):nullptr){
   auto heading=m->hollywood()&&m->sign()?(m->sign()>0?"Shelley Street":"Hollywood Road"):hillside::Timetable::status(m->sign());
   sub=string("Mid-Levels    /    ")+to_string(m->number)+(m->travelator()?"T":"E")+"   ·   "+heading;
   prompt=m->sign()?"Stand to ride    ·    W to walk":"Esc    Mid-Levels service";
  }else if(!drive.active&&!player.flying&&!rooms.active()&&!riding()&&ozone::inside(player.p)){
   sub=string("Ozone    /    Level 118    ·    ")+(ozone::terrace(player.p)?"Terrace":"The Ritz-Carlton");
   prompt=ozone::atLift(player.p)?"E    Take lift to West Kowloon":city.ozoneBar.guest.prompt(player,r.time);
  }else if(!drive.active&&!riding()&&!rooms.active()&&lowerLift()){
   prompt="E    Take lift to Ozone    ·    Level 118";
  }else if(drive.active){
   sub=string("McLaren    /    ")+(drive.view==0?"Chase":drive.view==1?"Cockpit":"Nose");
   if(abs(drive.speed)<2.f)prompt=tunnelDriving()?"C   Camera     R   Recover     No parking in tunnel":"Space   Handbrake     C   Camera     R   Recover     E   Park";
  }else if(exhibit()||(!player.flying&&!riding()&&!rooms.active()&&player.mode<0&&drive.near(player.p))){
   prompt="E    Drive the McLaren";
   if(exhibit())sub="Macchina    /    Wan Chai";
  }else if(gondola.aboard()){
   sub="Hong Kong Observation Wheel    /    "+integer(int(player.p.y+.5f))+" m";
   prompt=string("E    Return to pier      ·      T    ")+(gondola.fast?"Normal speed":"Speed up ride");
  }else if(crossing.active())prompt.clear();
  else if(!riding()&&!rooms.active()&&WheelRide::atGate(player)){
   sub="Central Harbourfront    /    Observation Wheel";prompt="E    Ride the Observation Wheel";
  }else if(auto shop=streetShop();shop&&!selectedDoor.facing(player)){
   shopPrompt(*shop,prompt,sub);
  }else if(entering()&&ui.panel==PLAY){
   const Threshold*nearby=nullptr;
   float best=15.f;
   if(auto*m=city.station(arrival))for(auto&t:m->doorways){
    if(player.mode<0){if(distance(t.p,approachPoint)<.12f){nearby=&t;break;}}
    else if(float d=distance(t.p,player.p);d<best&&abs(t.p.y-player.p.y)<6.f){
     nearby=&t;best=d;
    }
   }
   if(player.mode<0){
    sub="Entrance";
    if(nearby)sub+=" "+nearby->label;
    sub+="    /    "+(player.mode==-3?string("Footbridge"):player.mode==-2?string("Subway"):string("Street"));
   }else{
    sub="Concourse";
    if(nearby)sub+="    /    Exit "+nearby->label;
   }
   if(prompt.empty()&&guide.points.empty()&&!ui.atlas.nav.active())prompt="G    Guide to a departure platform";
  }else if(!riding()&&!rooms.active()&&selectedDoor.facing(player)){
   prompt=selectedDoor.prompt();
  }else if(!riding()&&player.mode==-1&&!player.flying&&!rooms.active()&&macchina::forecourt(player.p)){
   sub="Macchina    /    Centre Point    ·    Wan Chai";
   if(!macchina::inside(player.p))prompt="Shop 4    ·    Walk in";
   else if(guest.seated)prompt="X    Stand";
   else if(guest.possible(player))prompt="X    Sit";
  }else if(!riding()&&player.mode<0&&ui.panel==PLAY)prompt=rooms.prompt(city,player);
  auto pickup=surfaceStop();
  if(ui.panel==PLAY)if(auto call=pickup;call.valid()&&(prompt.empty()||call.open(r.time))){
   auto&l=call.line();
   sub=l.code+"    /    "+call.platform().name;
   prompt=(call.open(r.time)?"E    Board ":"T    Wait for ")+l.code+"    →    "+surface::direction(l);
   if(!call.open(r.time))prompt+="    "+duration(l.wait(call.stop,r.time));
  }
#ifdef __EMSCRIPTEN__
  if(ui.touch&&ui.panel==PLAY){
   static int previous=-1;
   static string hint;
   int state=(drive.active||surfaceDriver.active?1:player.flying?2:0)|(riding()||surfaceRide.active?4:0)|(rooms.active()?8:0)|(surfaceDriver.active?16:0)|(surfaceRide.active?32:0)|(pickup.valid()&&surface::alternatives(player.p,pickup).size()>1?64:0);
   // Passenger views replace jump and slide with camera and speed. Only
   // the ferry has a walkable deck and seats that disable the stick.
   if(surfaceRide.active)state|=(surfaceRide.ship()?128:0)|(surfaceRide.view<<8)|(surfaceRide.express?1024:0)|
                               (surfaceRide.deck.seated?2048:0)|(ui.hidden?4096:0);
   if(previous!=state||prompt!=hint){
    previous=state;hint=prompt;
    EM_ASM({Module['touchHud']($0,UTF8ToString($1));},state,prompt.c_str());
   }
  }
#endif
  ui.driving=drive.active||(surfaceActive()&&ui.panel==PLAY);ui.atlas.profile=&profile;
  ui.compass.service=surfaceDriver.active?surfaceDriver.route:surfaceRide.route;
  ui.compass.travelled=surfaceDriver.active?surfaceDriver.s:surfaceRide.state.s;
  if(drive.parked)ui.atlas.parked={Destination::Car,drive.p,"McLaren","Parked","Vehicle"};
  else ui.atlas.parked={};
  if(ui.panel==SURFACE){
   r.openAtlas();ui.action=ui.services.draw(ui,ui.atlas.geo,player.p,r.time);
  }else if(ui.panel==ATLAS){
   r.openAtlas();ui.action=ui.atlas.draw(ui,rail,player.yaw,ui.now,ui.directory,drive.active,&r);
  }else if(ui.panel==FLOORPLAN){
   ui.action=ui.indoorMap.draw(ui,rail,player.yaw,ui.now);
  }else if(ui.panel==MENU)ui.menu(r.quality,r.weather,!sound.enabled,lens,view,bob,player.flying,r.ratio,scaling.automatic,automaticDoors,r.optics.filters[lens],surfaceDriver.active,surfaceRide.active,escalator.label(),surfaceRide.ship());
  else ui.hud(city,player,r,guide,prompt,sub,rooms,entering()?arrival:-1);
  if(ui.panel==PLAY&&!ui.hidden){
   if(drive.active)ui.dash(drive);
   if(surfaceDriver.active)surfaceDriver.hud(ui);
   if(surfaceRide.active)surfaceRide.hud(ui);
   else if(pickup.valid()&&guide.points.empty()&&!ui.journey.active()&&!ui.atlas.nav.active()&&!ui.debug&&r.lens==0)
    surface::departures(ui,player.p,pickup,r.time);
  }
  r.hud(ui.m,{ui.w,ui.h});
 }
};
#include "map_travel.hpp"
#include "surface_travel.hpp"
#include "shop_visits.hpp"
