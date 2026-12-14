#include "exploration.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
void feed(){
 using surface::Kind;
 array<int,4> count{};
 int calls=0;float km=0,grade=0;
 for(int i=0;i<int(surface::routes.size());i++){
  auto&l=surface::routes[i];auto&key=l.id;
  count[int(l.kind)]++;calls+=int(l.stops.size());km+=l.length*.001f;
  require(surface::index(key)==i,"duplicate service "+key);
  require(l.origin==l.stops.front().name&&l.destination==l.stops.back().name,"wrong headsign "+key);
  if(l.reverse>=0){
   auto&r=surface::routes[l.reverse];
   require(r.reverse==i&&r.kind==l.kind&&l.code==r.code,"reverse "+key);
  }
  require(l.stops.front().s==0&&l.stops.back().s==l.length,"endpoint "+key);
  for(int j=0;j<int(l.stops.size());j++){
   auto&s=l.stops[j];
   require(s.departure>s.arrival&&s.arrival>=0&&!s.zh.empty(),"stop "+key+" "+s.name);
   if(j)require(s.arrival>l.stops[j-1].departure&&s.s>l.stops[j-1].s+20,"order "+key);
   auto state=l.state(s.arrival+.8f);
   require(state.stop==j&&state.next==j&&state.speed==0&&abs(state.s-s.s)<.01f&&state.doors>.6f,"door "+key);
   require(dist(s.p,l.pos(s.s))<7.f&&dist(s.p,l.pos(s.s))>1.5f,"boarding distance "+key);
   if(j+1==int(l.stops.size()))continue;
   for(float t:{0.f,12.5f,900.f,8321.f}){
    float trip=l.tripAt(j,t);
    float wait=l.wait(j,t);
    require(wait>=0&&wait<=l.interval+.01f,"wait "+key);
    float open=max(t,trip+s.arrival+1.23f);
    require(surface::Call{i,j}.open(open),"board "+key);
    require(abs(l.tripAt(j,open)-trip)<.01f,"trip identity "+key);
    bool drawn=false;
    l.runs(open,[&](float start,auto sample){if(abs(start-trip)<.01f&&sample.stop==j&&sample.doors>.64f)drawn=true;});
    require(drawn,"not present on street at boarding "+key);
   }
  }
  float prev=0,velocity=0;
  for(int j=1;j<int(l.path.size());j++){
   float step=l.chain[j]-l.chain[j-1];
   require(step>.01f&&step<3.f,"path step "+key);
   if(l.kind==Kind::LightRail||l.kind==Kind::Tram)
    grade=max(grade,abs(l.path[j].y-l.path[j-1].y)/step);
  }
  for(float t=0;t<l.duration();t+=.25f){
   auto state=l.state(t);
   require(state.s>=prev-.01f&&state.s-prev<4.32f,"teleport "+key);
   require(std::isfinite(state.speed)&&state.speed>=0&&abs(state.speed-velocity)<.57f,"acceleration "+key);
   require(state.doors==0||state.speed==0,"moving doors "+key);
   require(abs(length(l.dir(state.s))-1)<.001f&&l.pos(state.s).y>.25f,"pose "+key);
   velocity=state.speed;prev=state.s;
  }
 }
 require(count==array<int,4>{12,20,6,6},"missing transport directions");
 require(grade<.091f,"rail slope exceeds ramp envelope");
 require(calls==1056&&km>360,"incomplete service feed");
 std::cout<<surface::routes.size()<<" directions, "<<calls<<" stop calls, "<<km<<" km, max rail grade "<<grade<<"\n";
}
void infrastructure(){
 auto&tracks=surface::trackMap();
 auto&walks=walkway::network();
 int count=0;float narrow=10,vertical=0;
 std::set<u32> crossings;
 for(auto&line:surface::routes){
  if(surface::isBus(line.kind))continue;
  auto car=surface::dimensions(line.kind);
  for(size_t j=0;j<line.path.size();j++){
   auto p=line.path[j];
   auto rail=tracks.rail(p,p.y-db.ground(p)>2.7f,line.kind==surface::Kind::LightRail);
   vertical=max(vertical,abs(rail.y-p.y));
   if(j+1==line.path.size())continue;
   auto q=line.path[j+1];
   for(auto i:walks.near(key(p))){
    auto&s=walks.strips[i];if(s.portal()||s.tube())continue;
    if(p.x<min(s.a.x,s.b.x)-6||p.x>max(s.a.x,s.b.x)+6||
       p.z<min(s.a.z,s.b.z)-6||p.z>max(s.a.z,s.b.z)+6)continue;
    float x,y,lo,hi;
    bool body=s.interval(p,q,car.halfWidth+.21f,.19f,-car.height-.46f,1.f,x,y);
    bool overhead=s.interval(p,q,.125f,.14f,-5.94f,.7f,lo,hi);
    if(!(body||overhead))continue;
    auto point=mix(p,q,.5f*(body?x+y:lo+hi));
    require((s.flags&walkway::levelCrossing)&&!s.flight()&&!s.covered()&&
            foot(point,s.a,s.b).y<point.y,
            "walkway "+to_string(s.id)+" crosses "+line.id);
    crossings.insert(s.id);
   }
  }
 }
 for(auto&[k,islands]:tracks.platforms){
  auto blocks=highways::streetBlocks(k);
  for(auto&island:islands){
   auto&point=island.call.platform();
   auto&line=island.call.line();
   narrow=min(narrow,island.width());count++;
   require(island.width()>.90f&&island.lo<0&&island.hi>0,"narrow rail platform at "+point.name);
   auto p=line.pos(point.s);
   for(auto&f:blocks)if(insidePoly(f.p,p)&&f.b>p.y){
    require(f.a-p.y>6.f,"roof blocks contact wire at "+point.name);
   }
  }
 }
 require(count>260&&crossings.size()==2,"missing rail platforms or level crossings");
 require(vertical<.15f,"visible rail profile differs from running line");
 std::cout<<count<<" rail platforms, minimum width "<<narrow<<" m, max profile error "<<vertical<<" m\n";
}
// Stream the collision data, without requiring an OpenGL context. This
// checks both access under the NT station podiums and street-side pickup
// with actual kerbs, shops and posts in place.
void landings(Explore&g){
 auto&city=g.city;
 map<Key,vector<surface::Call>> positions;
 for(int i=0;i<int(surface::routes.size());i++)for(int j=0;j<int(surface::routes[i].stops.size());j++){
  auto&s=surface::routes[i].stops[j];positions[key(s.p)].push_back({i,j});
 }
 int count=0,shared=0;float worst=0;
 struct Body {vec3 a,b;float width;};
 Camera camera;
 Mesh batch;vector<Body> vehicles;
 for(auto&[index,calls]:positions){
  for(auto it=city.tiles.begin();it!=city.tiles.end();){
   if(dist(center(index),center(it->first))>249)it=city.tiles.erase(it);
   else ++it;
  }
  for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){
   auto k=index;k.first+=dx;k.second+=dz;
   if(city.tiles.count(k))continue;
   auto tile=std::make_unique<Tile>();tile->k=k;tile->lod=2;
   tile->buildings=highways::streetBlocks(k);tile->bank.load(k);tile->survey.load(k);
   streets::Layout layout{tile->survey,{}};
   layout.reserveApproaches();layout.posts(highways::load(k),tile->posts.items);
   tile->survey.discardVectors();
   city.tiles[k]=std::move(tile);
  }
  for(auto call:calls){
   auto p=call.platform().p;auto&line=call.line();
   auto detail=line.id+" "+call.platform().name;
   require(surface::land(city,g.player,line,call.stop),"no landing at "+detail);
   auto q=g.player.p;worst=max(worst,dist(q,p));
   require(db.ground(q)>.15f&&!g.player.insideBuilding(city,q,.35f),"obstructed landing at "+detail);
   count++;
   if(call.stop+1==int(line.stops.size()))continue;
   g.waitingFor=call;auto near=g.surfaceStop();
   require(near.route==call.route&&near.stop==call.stop,"out of range at "+detail);
   auto choices=surface::alternatives(q,call);
   if(choices.size()>1){
    shared++;g.sit();
    require(g.surfaceStop().route==choices[1].route&&g.surfaceStop().stop==choices[1].stop,"change line at "+detail);
   }
   auto&platform=call.platform();
   auto centre=line.pos(platform.s);
   camera.eye=q+Y*1.65f;camera.dir=unit(centre+Y*1.7f-camera.eye);camera.update(1.6f);
   float now=line.phase+platform.arrival+1.23f;
   batch.clear();vehicles.clear();
   surface::Fleet schedule;schedule.pickup=call;
   schedule.draw(batch,camera,now,1,vehicles);
   require(!vehicles.empty()&&!batch.v.empty()&&
           distance((vehicles[0].a+vehicles[0].b)*.5f,centre)<.03f,"missing vehicle at "+detail);
  }
 }
 city.tiles.clear();g.expectSurface();
 require(shared>250,"missing shared platforms");
 std::cout<<count<<" street landings, "<<shared<<" shared pickups, max platform offset "<<worst<<" m\n";
}
void plan(Explore&g){
 auto&planner=g.ui.services;
 for(int kind=0;kind<4;kind++){
  planner.switchMode(kind);
  require(int(planner.line().kind)==kind,"mode tabs");
  int index=planner.route;
  planner.reverse();
  require(planner.line().reverse==index&&planner.from==0,"reverse");
  planner.reverse();planner.pick(2);planner.choosingTo=true;planner.pick(4);
  require(planner.from==2&&planner.to==4,"choose stops");
  planner.pick(1);require(planner.to==4,"backtracking");
  planner.nearMe(planner.line().stops[3].p,g.r.time);
  require(planner.boarding().valid()&&planner.to>planner.from,"nearest");
  planner.change(-1);planner.change(1);
  require(planner.to>planner.from,"service selection");
 }
 auto&ui=g.ui;
 planner.switchMode(1);
 ui.start(1060,683,{52,102},true);
 planner.draw(ui,ui.atlas.geo,g.player.p,g.r.time);
 require(planner.finding,"focus stop search");
 planner.query="元朗";planner.search();
 require(!planner.hits.empty()&&planner.hits.front().platform().name=="Yuen Long","Chinese pickup search");
 planner.query="761p";planner.search();
 require(planner.hits.size()==2,"directional route code search");
 planner.moveHit(1);planner.chooseHit(planner.cursor);
 require(!planner.finding&&planner.line().id=="lrt-761p-2","choose return direction");
 planner.toggleEnd(true);planner.finding=true;planner.query="Yuen Long";planner.search();
 require(!planner.hits.empty(),"English destination search");
 planner.chooseHit(0);
 require(planner.line().stops[planner.to].name=="Yuen Long","selected destination");
 planner.finding=true;planner.query=planner.line().origin;planner.search();
 require(planner.hits.empty(),"search suggests a stop before pickup");
 planner.endSearch();
 ui.start(1060,683,{},false);
 for(int j=0;j<4;j++){
  planner.switchMode(j);
  for(auto&entry:vector<pair<float,Action>>{{679,WALKSURFACE},{787,VISITSURFACE},{891,DRIVESURFACE},{994,RIDESURFACE}}){
   ui.start(1060,683,{entry.first,614},true);
   require(planner.draw(ui,ui.atlas.geo,g.player.p,g.r.time)==entry.second,"planner button");
   require(!ui.m.v.empty(),"empty planner");
  }
 }
}
void directions(Explore&g){
 auto&ui=g.ui;auto&atlas=ui.atlas;
 for(auto id:{"tram-kt-skw-1","lrt-761p-1","gmb-27m-1","bus-2-1"}){
  g.home();atlas.nav.clear();
  auto&line=surface::routes.at(surface::index(id));
  auto origin=db.floorPoint(line.stops.front().p+X*28.f);
  auto goal=Destination::pin(db.floorPoint(line.stops.back().p-Z*36.f),"Final walk");
  string detail=" in "+line.id;
  g.player.place(origin,0);
  ui.start(1060,683,{102,569},true);
  g.openAtlas();atlas.selected=goal;
  atlas.directions(g.rail,false,false,ui.w,ui.h);
  auto&link=atlas.itinerary.connection;
  require(link&&surface::routes[link.route].kind==line.kind,"unexpected transit suggestion"+detail);
  require(atlas.directionsPanel(ui,g.rail,false,NONE)==ROUTESURFACE,"unreachable directions card"+detail);
  require(!atlas.nav.active()&&origin==g.player.p,"preview moved the player"+detail);
  ui.services.propose(link);
  require(ui.services.linked()&&ui.services.to>ui.services.from,"incorrect stops"+detail);
  ui.start(1060,683,{679,614},true);
  require(ui.services.draw(ui,atlas.geo,g.player.p,g.r.time)==WALKSURFACE,"guide button"+detail);
  g.takeSurface(WALKSURFACE);
  auto call=g.waitingFor;
  require(call.valid()&&atlas.nav.active()&&atlas.nav.connected()&&g.waitingGoal.same(goal),"access walk"+detail);
  ui.services.change(1); // Browsing another line must not change this ticket.
  g.player.place(db.floorPoint(call.platform().p),0);
  g.updateWaypoint(.16f);
  g.wait();
  for(int k=0;k<8*120&&!call.open(g.r.time);k++)g.tick({},1.f/120);
  require(call.open(g.r.time),"missed scheduled pickup"+detail);
  g.interact();
  require(g.surfaceRide.active&&g.surfaceRide.route==link.route&&
          g.surfaceRide.destination==link.to&&g.surfaceRide.onward.same(goal),"lost destination"+detail);
  for(int j=0;j<60000&&g.surfaceRide.active;j++)g.tick({},.12f);
  require(!g.surfaceActive()&&atlas.nav.goal.same(goal)&&atlas.nav.connected(),"onward walk"+detail);
 }
 auto central=Destination::station(db.ids.at("CEN"));
 auto mongKok=Destination::station(db.ids.at("MOK"));
 require(!surface::suggest(atlas.nav.network,central.at,mongKok,g.r.time),"service across the harbour");
 require(!surface::suggest(atlas.nav.network,central.at,central,g.r.time),"needless short service");
 atlas.nav.clear();ui.services.connection={};atlas.itinerary.clear();
}
void ride(Explore&g){
 for(auto id:{"tram-kt-skw-1","lrt-761p-1","gmb-27m-1","bus-2-1"}){
  g.home();auto&planner=g.ui.services;int i=surface::index(id);
  require(i>=0,"missing route");
  auto&line=surface::routes.at(i);
  planner.select(i,0,1);
  g.player.place(db.floorPoint(line.stops[0].p),0);
  g.waitingFor={i,0};
  g.wait();
  require(g.surfaceStop().route==i,"platform mismatch");
  for(int k=0;k<8*120&&!g.surfaceStop().open(g.r.time);k++)g.tick({},1.f/120);
  require(g.surfaceStop().open(g.r.time),"still waiting");
  g.interact();
  require(g.surfaceRide.active&&g.surfaceRide.route==i&&!g.surfaceDriver.active&&!g.riding(),"board street service");
  require(!g.takeCar(),"vehicle conflict");
  g.wait();require(g.surfaceRide.express,"fast ride");
  for(int j=0;j<3;j++){
   Camera cam;g.surfaceRide.camera(cam,g.player,1);
   require(abs(length(cam.dir)-1)<.0001f&&distance(cam.eye,g.player.p)<23.f,"passenger camera");
   g.surfaceRide.cycle(g.player);
  }
  for(int k=0;k<120*90&&g.surfaceRide.active;k++)g.tick({},1.f/120);
  require(!g.surfaceRide.active&&dist(g.player.p,line.stops[1].p)<8.f,"destination");
  planner.select(i,1);
  require(g.takeSurface(RIDESURFACE),"direct ride");
  g.tick({},25);
  require(g.surfaceRide.active&&g.surfaceRide.state.speed>0,"advancing ride");
  g.interact();require(g.surfaceRide.requested,"request stop");
  g.interact();require(!g.surfaceRide.requested,"cancel stop");
  g.interact();
  for(int k=0;k<120*200&&g.surfaceRide.active;k++)g.tick({},1.f/120);
  require(!g.surfaceActive()&&dist(g.player.p,line.stops[2].p)<8,"stop request ignored");
  g.takeSurface(RIDESURFACE);g.home();
  require(!g.surfaceActive()&&!g.waitingFor.valid(),"reset");
 }
}
}
int main(){
 try{
  auto game=std::make_unique<Explore>();game->init();game->home();
  feed();infrastructure();landings(*game);plan(*game);directions(*game);ride(*game);
  std::cout<<"Surface schedules, route planner, boarding and alighting passed\n";
 }catch(const std::exception&e){
  std::cerr<<"Surface transit failed at "<<e.what()<<"\n";return 1;
 }
}
