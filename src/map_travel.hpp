#pragma once
// The same transitions serve native input, browser input and recorded play.
// Starting guidance never moves the player. A warp explicitly ends a trip.
inline void Explore::openAtlas(bool keep){
 auto&map=ui.atlas;
 map.parked=drive.parked?Destination{Destination::Car,drive.p,"McLaren","Parked","Vehicle"}:Destination{};
 map.open(profile,ui.directory,player.p,drive.active,keep);
 map.planHere=rooms.active()||player.mode>=0||entering();
 map.heading=forward(player.yaw);map.layer=player.mode;
 map.inBuilding=rooms.active();map.airborne=player.flying;
 map.trip.prepare(rail,ui.journey,map.nav,player.mode);
 if(map.nav.active()&&!keep)map.frameRoute(ui.w,ui.h);
}
inline bool Explore::warp(const Destination&d,bool interior){
 if(!d)return false;
 using D=Destination;
 auto&dir=ui.directory;
 if(d.type==D::Drive){
  if(!profile.discovered||d.index<0||d.index>=int(motortrip::choices.size()))return false;
  auto&b=motortrip::bore(d.index);auto&trip=motortrip::choices[d.index];
  reset(true);drive.startRoute(player,b,motortrip::start(d.index),r.time);
  publishTraffic();
  auto end=Destination::pin(b.sample(motortrip::finish(d.index)).p,trip.to);
  setWaypoint(end);ui.notify(string(trip.name)+"    /    "+trip.to);
  return true;
 }
 if(d.rail()){
  if(interior){
   auto&departures=rail.departures.at(d.index);
   if(departures.empty())return false;
   platform(departures.front());
  }else{
   auto*gate=d.code.empty()?&entrances.arrival(d.index):entrances.byName(d.index,d.code);
   if(!visitStreet(d.index,d.code,gate?gate->door:-1))return false;
  }
 }else if(d.type==D::Visit){
  visitPlace(d.index);
  if(interior&&d.code=="macchina"){
   player.place(macchina::place({macchina::door,0,1.31f}),-2.086f);
   player.pitch=-.15f;discover();
  }
 }else if(d.type==D::Car&&drive.parked){
  // Rejoin a parked car at its own coordinates, even if the player is in
  // a different district or still inside a building when the map opens.
  Walker driver;driver.place(drive.p,drive.yaw,drive.deck?-4:-1);
  city.update(driver.p,true);reload=true;
  if(!drive.start(city,driver,r.time))return false;
  reset(true);player=driver;publishTraffic();
 }else if(d.type==D::Building){
  dir.load(rooms.data);
  int index=d.index;
  if(index<0){
   u32 id=u32(strtoul(d.code.c_str(),nullptr,10));float score=1e8f;
   for(int j=0;j<int(dir.rows.size());j++)if(dir.rows[j].id==id){
    float gap=dist(dir.rows[j].p,d.at);
    if(gap<score)score=gap,index=j;
   }
  }
  if(index<0||index>=int(dir.rows.size()))return false;
  dir.results={{index,0,dist(dir.rows[index].p,player.p),d.match}};dir.selection=dir.top=0;
  if(!visitBuilding(!interior))return false;
  discover();
 }else{
  // Resolve free pins onto open pavement. A water or inaccessible pin
  // opens a drone view, retaining a valid return point for the player.
  if(d.at.x< -34900||d.at.x>28600||d.at.z< -27900||d.at.z>19900)return false;
  auto p=quays::mapPoint(d.at);
  // A fixed pier is above water, and Tsim Sha Tsui's public passage
  // runs through a cut in a survey footprint. Use the actual gangway
  // floor before resolving land or falling back to an aerial camera.
  for(auto&walk:ferry::pier::approaches()){
   float floor;
   if(!walk.floor(d.at,floor))continue;
   auto deck=at(d.at,floor);
   reset();player.place(deck,dist(deck,walk.stop.gate)>.65f?yawOf(walk.stop.gate-deck):
      yawOf(-out(walk.stop.axis)*walk.stop.side));
   ui.atlas.nav.clear();endJourney(false);navigationLayer=-100;return true;
  }
  Walker fallback;
  if(player.flying)fallback=anchor;
  else if(player.mode==-1&&!riding()&&!drive.active&&!gondola.aboard()&&!rooms.active())fallback=player;
  else fallback.place(pavementStart(mongKokStreet),mongKokStreet.yaw);
  float heading=player.yaw;
  reset();city.update(p,true);
  bool found=false;vec3 start{};
  for(float radius:{0.f,.85f,1.8f,3.8f,6.f,10.f,16.f,24.f}){
   float least=1e7f;int count=radius==0?1:24;
   for(int i=0;i<count;i++){
    auto q=city.surfacePoint(p+forward(i*(2*PI/count))*radius);
    if(q.y<.85f||player.insideBuilding(city,q,.33f)||FairCourt::blocked(q))continue;
    float slope=0;
    for(auto offset:{X,-X,Z,-Z})slope=max(slope,abs(city.surfaceHeight(q+offset*.66f)-q.y));
    if(slope>.48f)continue;
    Walker probe;probe.place(q,heading);int clear=0;
    for(auto offset:{X,-X,Z,-Z}){
     auto walk=probe;if(walk.move(city,offset*.38f))clear++;
    }
    if(clear<2)continue;
    float penalty=slope+.08f*abs(p.y-q.y)-clear*.1f;
    if(penalty<least)start=q,least=penalty,found=true;
   }
   if(found||p.y<.65f)break;
  }
  if(found)player.place(start,dist(start,p)>1.2f?yawOf(p-start):heading);
  else{
   anchor=fallback;player.place(at(p,max(22.f,p.y+18.f)),heading);player.pitch=-.37f;
   player.flying=true;ui.notify("Drone view    /    F to return to your last street");
  }
 }
 ui.atlas.nav.clear();endJourney(false);navigationLayer=-100;return true;
}
inline void Explore::setWaypoint(const Destination&point,bool byRail){
 if(!point)return;
 expectSurface();
 if(point.type==Destination::Drive){
  setWaypoint(Destination::pin(point.at,motortrip::choices.at(point.index).from),false);
  return;
 }
 auto&nav=ui.atlas.nav;endJourney(false);guide={};
 vec3 pos=player.p;
 if(rooms.active()||player.flying)pos=db.floorPoint(pos);
 nav.set(point,pos,drive.active,forward(player.yaw),byRail);
 navigationLayer=-100;updateWaypoint(0);
 ui.atlas.trip.prepare(rail,ui.journey,nav,player.mode);
 if(!nav.active())return;
 if(nav.via)ui.notify("Via "+nav.via.title+"    ·    MTR to "+db.stations[nav.to].en);
 else if(!nav.connected()&&!player.flying)ui.notify("No continuous path found    /    Bearing only");
 else ui.notify("Waypoint    /    "+nav.goal.title);
}
inline void Explore::updateWaypoint(float dt){
 auto&nav=ui.atlas.nav;
 if(!nav.active()||gondola.aboard()||crossing.active()||surfaceActive())return;
 int layer=rooms.active()?-11:player.flying?-12:riding()?-13:drive.active?-14:player.mode;
 bool changed=layer!=navigationLayer;
 navigationLayer=layer;
 if(player.flying)return;
 if(rooms.active()){
  if(changed)guide=rooms.route(player);
  return;
 }
 if(player.mode>=0||riding()){
  // An exit onto the next station's hall has no exterior street-mode
  // interval. A walk from that hall can also end at the threshold
  // without changing layer at all.
  if(!riding()&&nav.goal.type==Destination::Exit&&distance(player.p,nav.goal.at)<4.7f&&
     interchange::linked(player.mode,nav.goal.index)){
   ui.notify("Arrived    /    "+nav.goal.title);endJourney(false);nav.clear();guide={};sound.tone=1;return;
  }
  if(!changed)return;
  int origin=Journey::source(rail,player.mode,player.p);
  int dest=nav.goal.rail()?nav.goal.index:Guidance::accessStation(nav.goal.at);
  if(dest!=origin||riding()){
   if(!ui.journey.active()||ui.journey.destination!=dest)routeTo(dest);
   else if(!riding())walkToTrain();
   return;
  }
  if(auto*m=city.station(player.mode)){
   if(ui.journey.walking())endJourney(false);
   auto e=nav.goal.type==Destination::Exit?nav.goal:Guidance::closestDoor(nav.goal.at,origin);
   auto gate=entrances.byName(origin,e.code);
   WalkGraph graph(*m);
   if(gate){
    guide=graph.route(player.p,{{gate->at,"Exit "+gate->label}});
    if(!guide.points.empty())guideThroughDoor(city,origin,gate->at,gate->spawn,guide);
   }
   if(guide.points.empty())guide=graph.exit(*m,player.p);
   nav.via={};nav.preferRail=false;
  }
  return;
 }
 if(changed){
  if(ui.journey.active())endJourney(false);
  if(!guide.points.empty())guide={};
  if(dist(nav.last,player.p)>1.2f||drive.active!=nav.motor)nav.plan(player.p,drive.active,forward(player.yaw));
 }
 nav.advance(player.p,drive.active,forward(player.yaw),dt);
 float gap=dist(player.p,nav.goal.at);
 float radius=nav.goal.type==Destination::Building?9.5f:drive.active?7.f:4.7f;
 if(nav.goal.type==Destination::Car)radius=3.5f;
 if(gap<radius&&abs(player.p.y-nav.goal.at.y)<max(3.2f,radius*.7f)){
  ui.notify("Arrived    /    "+nav.goal.title);nav.clear();sound.tone=1;return;
 }
 if(!drive.active&&nav.via&&dist(player.p,nav.via.at)<13.f){
  auto gate=entrances.byName(nav.from,nav.via.code);
  if(gate){
   arrival=nav.from;approachPoint=gate->at;
   if(guide.points.empty()&&dist(gate->at,player.p)>1.5f){
    guide={{},0,"Enter "+nav.via.title,0};
    guideFromStreet(city,player,gate->at,guide);
   }
  }
 }
}

inline bool Explore::openFloorPlan(){
 auto&map=ui.indoorMap;
 bool selected=ui.panel==ATLAS&&ui.atlas.selected.rail();
 int station=selected?ui.atlas.selected.index:ui.panel==MAP?ui.selected:
  player.mode>=0?player.mode:entering()?arrival:-1;
 bool opened=false;
 if(station>=0){
  string label=selected?ui.atlas.selected.code:ui.panel==MAP?ui.exitChoice:"";
  auto ref=ui.panel==MAP?rail.departures.at(station).at(ui.departure):chosen;
  if(ref.line<0&&player.mode==station)ref=onPlatform();
  opened=map.openStation(station,rail,player,entering()?arrival:-1,approachPoint,label,ui.w,ui.h,ref);
 }else if(rooms.active())opened=map.openBuilding(rooms,player,rail,ui.w,ui.h);
 map.previous=ui.panel;
 if(!opened)ui.notify("Select an MTR station on the map or enter a building");
 return opened;
}
inline bool Explore::useFloorPlan(bool travel){
 auto&map=ui.indoorMap;
 if(!map.valid())return false;
 auto&p=map.points[map.item];
 if(!map.building()){
  if(travel){
   if(p.kind==FloorMap::Platform){ui.atlas.nav.clear();platform(p.service);return true;}
   auto gate=entrances.byName(map.station,p.badge);
   return gate&&warp(Destination::station(map.station,gate),false);
  }
  if(!map.here){
   auto gate=p.kind==FloorMap::Gate?entrances.byName(map.station,p.badge):nullptr;
   setWaypoint(Destination::station(map.station,gate),!drive.active);return true;
  }
 }
 if(!map.canGuide())return false;
 ui.atlas.nav.clear();endJourney(false);chosen=p.service;guide=map.route;
 if(map.fromStreet)guideFromStreet(city,player,map.origin,guide);
 if(p.kind==FloorMap::Gate){
  if(auto gate=entrances.byName(map.station,p.badge))guideThroughDoor(city,map.station,gate->at,gate->spawn,guide);
 }
 ui.notify(guide.lifts?"Use E at the lift":"Follow the dots    /    "+p.title);
 return true;
}
