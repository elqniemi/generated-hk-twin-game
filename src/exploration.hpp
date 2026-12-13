#pragma once
#include "interface.hpp"
#include "sound.hpp"

// Simulation and interactions are independent of input and rendering. Test
// runs can drive the same state transitions as a player with a keyboard.
struct Explore{
 City city;
 Interiors rooms;
 Railway&rail=city.rail;
 Walker player,anchor;
 Interface ui;
 Path guide;
 Sound sound;
 Renderer r;
 ServiceRef chosen;
 int lens=0;
 float view=66,bob=1;
 bool reload=true;
 bool riding()const{return rail.riding>=0;}
 void init(){
  db.init();city.crowd.load();rail.load();rooms.init();ui.seedInput=to_string(seed);
 }
 void reset(){
  rooms.reset();guide={};rail.riding=-1;rail.express=false;
  chosen={};player.flying=false;reload=true;
 }
 void home(){
  reset();player.place(db.floorPoint({549.8f,0,-104}),3.f);
  player.pitch=.089f;rail.clock=2;r.time=2;
 }
 void visitPlace(int index){
  const auto&t=places.at(index);
  reset();r.weather=t.weather;r.time=rail.clock=2;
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
  player.place(p,t.yaw);player.pitch=t.pitch;
  if(t.altitude>0){
   player.p.y=t.altitude;player.flying=true;
   anchor.place(db.floorPoint({549.8f,0,-104}),3.f);
  }
  if(t.floor!=-99){
   city.update(p,true);
   if(rooms.interact(city,player)){
    if(t.floor)floorStep(t.floor);
    std::cerr<<rooms.title()<<"  "<<rooms.plan.mapped<<" mapped rooms, "<<rooms.plan.units.size()<<" total\n";
   }else ui.notify("Approach the entrance and press E");
  }
 }
 void setQuality(int q){
  city.quality=r.quality=clamp(q,0,2);
  r.ratio=q==0?.58f:q==1?.84f:1.f;
  reload=true;
 }
 void camera(){
  if(rooms.active())rooms.update(city,player);
  player.setCamera(r.cam,bob,view);
  if(rooms.active()){rooms.camera(r.cam);r.lens=lens;return;}
  if(riding()){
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
  }
  r.lens=lens;
  city.update(r.cam.eye,reload,r.cam.interior>.99f);
  reload=false;
 }
 void visitStreet(int id){
  reset();auto&s=db.stations.at(id);
  city.ensureStation(id);auto&m=*city.station(id);
  vec3 target=db.floorPoint(s.street);
  float near=1e8;
  for(auto f:m.entries){
   vec3 q=f->p[0];float d=dist(q,s.platform)+42.f*abs(db.ground(q)-q.y);
   if(d<near){target=db.floorPoint(q);near=d;}
  }
  city.update(target,true);
  // Public footways make a better landing than the centre of a road,
  // station void, ramp, mall or high-rise entrance canopy.
  float best=1e9;vec3 spawn=target;
  auto visit=[&](vec3 q,float penalty){
   float d=distance(q,target);
   if(d>130||abs(d-7.f)+penalty>=best)return;
   vec3 g=db.floorPoint(q);
   if(abs(q.y-g.y)>1.65f||player.insideBuilding(city,g,.63f))return;
   for(auto&h:m.holes)if(dist(g,h.center)<1.9f+min(h.hd,3.f))return;
   for(auto&[key,t]:city.tiles)if(t->lod==2&&dist(center(key),g)<176)
    for(auto&f:t->roads)if(f.k==2&&f.sub<=6&&!(f.flags&96))
     for(size_t j=1;j<f.p.size();j++)if(dist(g,foot(g,f.p[j-1],f.p[j]))<f.a*.5f+.18f)penalty+=8;
   float score=abs(d-7.f)+penalty;
   if(score<best){best=score;spawn=g;}
  };
  for(auto&[k,t]:city.tiles)if(t->lod==2)for(auto&f:t->paths)if((f.sub==1||f.sub==23)&&!(f.flags&8))
   for(auto p:f.p)visit(p,0.f);
  if(best>12)for(float radius=4;radius<=56;radius+=2)for(int j=0;j<20;j++)
   visit(db.floorPoint(target+forward(j*PI*.1f)*radius),3.f);
  player.place(spawn,yawOf(unit(horiz(target-spawn),forward(s.yaw))));
  player.pitch=.06f;reload=false;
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
  rail.board(tr);guide={};chosen={};
  player.place(rail.services[tr.line].pos(tr.s),rail.viewYaw);
  coach({},0.f);
 }
 void sit(){
  if(!riding())return;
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
   player.v=mix(player.v,wish*(in.sprint?4.7f:2.7f),1-exp(-12.f*dt));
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
   rail.lateral=x;rail.alongCar=z;player.phase+=length(player.v)*dt*2.25f;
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
     &&(ref.line<0||distance(s.pad,player.p)<=distance(rail.services[ref.line].stops[ref.index].pad,player.p)+1.85f))ref=chosen;
  }
  if(ref.line<0)return {};
  auto&svc=rail.services[ref.line];auto&stop=svc.stops[ref.index];
  auto v=player.p-stop.pad;
  if(abs(v.y)>1.18f||abs(dot(v,svc.right(stop.s)))>8.f||abs(dot(v,svc.dir(stop.s)))>10.9f*svc.cars+4)return {};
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
  if(rooms.active())return;
  if(riding()){
   rail.express=!rail.express;ui.notify(rail.express?"Travel speed   ×4":"Travel speed   ×1");return;
  }
  auto ref=onPlatform();
  if(ref.line<0){ui.notify("Stand on a departure platform to wait");return;}
  if(ready(ref).line>=0)return;
  float dt=max(0.f,rail.wait(ref)-5);
  rail.tick(dt);r.time+=dt;
  ui.notify("Train approaching",2.5f);
 }
 void floorStep(int delta){
  if(!rooms.active())return;
  rooms.floor(city,player,delta);guide={};
 }
 void leaveBuilding(){
  rooms.leave(city,player);guide={};reload=true;
 }
 void interact(){
  if(rooms.active()){
   if(rooms.interact(city,player)){guide={};reload=true;sound.tone=1;}
   else ui.notify("G    Guide to exit      /      R    Leave building");
   return;
  }
  if(player.mode<0&&!riding()&&rooms.interact(city,player)){guide={};return;}
  if(riding()){
   auto tr=rail.onboard;
   if(tr.stop<0||tr.open<.65f){ui.notify("Wait for the doors to open");return;}
   auto&svc=rail.services[tr.line];auto&stop=svc.stops[tr.stop];
   city.ensureStation(stop.station);
   auto p=stop.pad;
   auto face=unit(horiz(p-svc.pos(tr.s)));
   reset();player.place(p,yawOf(face+svc.dir(tr.s)*.75f),stop.station);
   return;
  }
  vec3 dest;
  if(lift(dest)){player.place(dest,player.yaw,player.mode);sound.tone=1;return;}
  auto ref=onPlatform();auto tr=ready(ref);
  if(tr.line<0){wait();return;}
  ride(tr);sound.tone=1;
 }
 void drone(){
  if(rooms.active()){ui.notify("Leave the building to fly");return;}
  if(riding()){ui.notify("Leave the train to fly");return;}
  if(!player.flying){
   anchor=player;player.place(player.p,player.yaw);player.pitch=anchor.pitch;player.flying=true;guide={};
   ui.notify("Drone    /    Space to rise    ·    Ctrl to descend    ·    F to return");
  }else{player=anchor;reload=true;ui.notify("Back on foot");}
 }
 void directions(){
  if(!guide.points.empty()){guide={};return;}
  if(riding()||player.flying)return;
  if(rooms.active()){
   guide=rooms.route(player);
   if(guide.points.empty())ui.notify("R    Return to street");
   return;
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
  if(guide.points.empty())ui.notify("Reached "+guide.goal);
 }
 void tick(Controls in,float dt){
  float speed=rail.express&&riding()&&rail.onboard.stop<0?4.f:1.f;
  float phase=player.phase;
  bool doors=riding()&&rail.onboard.open>.5f;
  r.time+=dt*speed;rail.tick(dt*speed);
  if(riding()){
   coach(in,dt);
   if(doors!=(rail.onboard.open>.5f))sound.tone=1;
  }else if(rooms.active())rooms.tick(city,player,in,dt);
  else player.tick(city,in,dt);
  if(int(phase/PI)!=int(player.phase/PI)&&player.jump==0)sound.step=1;
 }
 void display(){
  string prompt,sub=skies[r.weather]+"   /   "+(player.flying?"Drone":player.mode==-2?"Subway":player.mode==-3?"Footbridge":player.mode==-4?"Bridge":lens==1?"Camcorder":"Street");
  if(riding()){
   auto&t=rail.onboard;
   if(t.open>.65f)prompt="E    Leave at "+db.stations[rail.services[t.line].stops[t.stop].station].en;
   else if(t.stop<0)prompt=rail.express?"T    Normal speed":"T    Speed up ride";
   prompt+=(prompt.empty()?"":"     ·     ")+string(rail.seated?"X    Stand":"X    Sit");
  }else if(player.mode>=0){
   auto ref=onPlatform();
   sub="Concourse    /    G for exit";
   if(ref.line>=0){
    auto&svc=rail.services[ref.line];auto&stop=svc.stops[ref.index];
    sub=svc.line+"    /    Platform "+stop.number+"    /    "+svc.terminal();
    if(ready(ref).line>=0)prompt="E    Board for "+svc.terminal();
    else prompt="T    Wait for train     "+duration(rail.wait(ref));
   }
   vec3 target;if(lift(target))prompt="E    Take lift "+string(target.y>player.p.y?"up":"down");
  }
  if(!riding()&&player.mode<0&&ui.panel==PLAY)prompt=rooms.prompt(city,player);
  if(ui.panel==MENU)ui.menu(r.quality,r.weather,!sound.enabled,lens,view,bob,player.flying);
  else ui.hud(city,player,r,guide,prompt,sub,rooms);
  r.hud(ui.m,{ui.w,ui.h});
 }
};
