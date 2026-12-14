#pragma once
// Surface service actions are shared by the planner, platform prompts,
// keyboard/touch controls, and command-line captures.
inline surface::Call Explore::surfaceStop()const{
 if(player.mode!=-1||player.flying||drive.active||surfaceActive()||riding()||
    gondola.aboard()||guest.seated||rooms.active()||crossing.active())return {};
 return surface::nearby(player.p,r.time,7.8f,waitingFor);
}
inline bool Explore::takeSurface(Action action){
 auto&planner=ui.services;
 auto call=planner.boarding();auto&line=call.line();auto&stop=call.platform();
 auto goal=planner.linked()?planner.connection.goal:Destination{};
 if(!goal&&call.route==waitingFor.route&&call.stop==waitingFor.stop&&planner.to==waitingTo)goal=waitingGoal;
 if(action==WALKSURFACE){
  if(surfaceActive()){ui.notify("Leave the vehicle before starting a walk");return true;}
  setWaypoint(Destination::pin(surface::streetAccess(line,stop,player.p),line.code+"    /    "+stop.name));
  expectSurface(call,planner.to,goal);return true;
 }
 if(action==VISITSURFACE){
  city.update(stop.p,true);
  Walker target;
  if(!surface::land(city,target,line,call.stop)){
   reload=true;ui.notify("No clear pavement beside this stop");return false;
  }
  reset();ui.atlas.nav.clear();player=target;expectSurface(call,planner.to,goal);
  ui.notify(line.code+"    /    "+stop.name+"    ·    T   Wait for service");
  return true;
 }
 if(action==DRIVESURFACE&&line.kind!=surface::Kind::Ferry){
  reset();ui.atlas.nav.clear();
  surfaceDriver.start(call.route,call.stop,player);
  ui.notify(line.code+"    /    "+surface::direction(line)+"    ·    W   Accelerate     S   Brake",3.f);
  publishTraffic();
 }else startSurfaceRide(call,planner.to,goal);
 return true;
}
inline void Explore::startSurfaceRide(surface::Call call,int to,Destination onward){
 reset();ui.atlas.nav.clear();
 auto&line=call.line();
 float trip=line.tripAt(call.stop,r.time);
 float seconds=max(0.f,trip+call.platform().arrival+1.25f-r.time);
 if(seconds>0){r.time+=seconds;rail.tick(seconds);}
 surfaceRide.board(player,call.route,to,trip,r.time);
 surfaceRide.onward=std::move(onward);
 ui.notify(surface::mode(line.kind)+string("    /    ")+line.code+"    ·    "+surface::direction(line),2.f);
 publishTraffic();
}
inline void Explore::waitSurface(surface::Call call){
 auto&l=call.line();
 if(call.route!=waitingFor.route||call.stop!=waitingFor.stop)expectSurface(call);
 float trip=l.tripAt(call.stop,r.time);
 float seconds=max(0.f,trip+call.platform().arrival-4.5f-r.time);
 if(seconds>0){r.time+=seconds;rail.tick(seconds);publishTraffic();}
 ui.notify(l.code+"    /    "+surface::direction(l)+(call.open(r.time)?"    ·    E   Board":"    ·    Arriving"),2.f);
}
inline void Explore::boardSurface(surface::Call call){
 if(!call.open(r.time)){waitSurface(call);return;}
 auto&planner=ui.services;
 bool planned=call.route==waitingFor.route&&call.stop==waitingFor.stop&&waitingTo>call.stop;
 if(planned)planner.select(call.route,call.stop,waitingTo);
 else if(planner.route!=call.route||planner.from!=call.stop)planner.select(call.route,call.stop);
 auto from=player;
 startSurfaceRide(call,planner.to,planned?waitingGoal:Destination{});
 if(surfaceRide.ship()&&surfaceRide.state.remaining>2.88f){
  auto&pier=call.line().pier(0);
  auto edge=pier.boardingPoint(surfaceRide.vessel());
  auto gate=pier.gate;
  if(distance(from.p,gate)<2.78f){
   auto approach=gate+unit(edge-gate)*max(0.f,dot(from.p-gate,unit(edge-gate)));
   player.yaw=from.yaw;player.pitch=from.pitch;player.phase=from.phase;
   crossing.startWalk(player,from.p,approach,edge,player.p);
  }
 }
}
inline void Explore::leaveSurface(){
 if(crossing.active())return;
 if(surfaceDriver.active){
  if(!surfaceDriver.exit(city,player)){ui.notify("Stop in a clear place before leaving");return;}
  publishTraffic();reload=true;r.temporal.reset();return;
 }
 if(!surfaceRide.active)return;
 auto&ride=surfaceRide;auto&state=ride.state;
 if(state.stop<0||state.doors<.64f){
  if(ride.ship()){ui.notify("Disembark at "+ride.line().destination+"    ·    T   Change speed");return;}
  ride.requested=!ride.requested;
  ui.notify(ride.requested?"Exit requested at "+ride.line().stops[state.next].name:"Stop request cancelled");
  return;
 }
 auto&line=ride.line();auto&stop=line.stops[state.stop];
 auto onward=state.stop==ride.destination?ride.onward:Destination{};
 Walker target;
 if(!surface::land(city,target,line,state.stop)){
  // An inaccessible island platform must not strand the player on a
  // completed service. Use the same clear arrival search as the atlas.
  auto point=Destination::pin(stop.p,stop.name);
  if(!warp(point,false))return;
 }else{
  if(line.kind==surface::Kind::Ferry){
   auto&pier=line.pier(state.stop);
   // On arrival face down the public pier, not into the receding vessel.
   target.yaw=yawOf(pier.axis*(line.inbound==bool(state.stop)?-1.f:1.f));
  }
  reset();player=target;
 }
 if(onward){
  setWaypoint(onward);
  if(ui.atlas.nav.active())ui.notify("Walk to "+onward.title+"    /    "+wayfinding::distanceText(ui.atlas.nav.remaining));
 }else ui.notify("Arrived at "+stop.name+"    /    "+stop.zh);
}
