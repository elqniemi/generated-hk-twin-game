#include "exploration.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
void feed(){
 using surface::Kind;
 array<int,5> count{};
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
   require(dist(s.p,l.pos(s.s))<(l.kind==Kind::Ferry?16.f:7.f)&&dist(s.p,l.pos(s.s))>1.5f,"boarding distance "+key);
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
   require(step>.01f&&step<(l.kind==Kind::Ferry?8.2f:3.f),"path step "+key);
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
 require(count==array<int,5>{12,20,6,6,6},"missing transport directions");
 require(grade<.091f,"rail slope exceeds ramp envelope");
 require(calls==1068&&km>430,"incomplete service feed");
 std::cout<<surface::routes.size()<<" directions, "<<calls<<" stop calls, "<<km<<" km, max rail grade "<<grade<<"\n";
}
void infrastructure(){
 auto&tracks=surface::trackMap();
 auto&walks=walkway::network();
 int count=0;float narrow=10,vertical=0;
 std::set<u32> crossings;
 for(auto&line:surface::routes){
  if(!surface::isRail(line.kind))continue;
  auto car=surface::dimensions(line.kind);
  for(size_t j=0;j<line.path.size();j++){
   auto p=line.path[j];
   auto&profiles=surface::railProfiles();
   float error=1e6f;
   for(auto&e:profiles.cells.at(profiles.cell(p))){
    auto rail=foot(p,e.a,e.b);
    if(dist(rail,p)<.02f)error=min(error,abs(rail.y-p.y));
   }
   vertical=max(vertical,error);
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
// Sweep both the rail furniture and the intersecting streets, independent
// of the renderer's streaming order. A centreline crossing can occur at a
// sampled vertex on either way, so include both ends of each segment.
void railStreets(){
 const auto&profiles=surface::railProfiles();
 struct Edge{vec3 a,b;u32 id;bool paved;};
 struct Post{vec3 p;float margin;};
 map<Key,vector<Edge>> edges;
 map<Key,vector<Post>> posts;
 std::set<Key> tiles;
 int viaducts=0,overpasses=0,footways=0,level=0,yuenLong=0,eastern=0,shauKeiWan=0;
 for(auto&[ref,track]:profiles.tracks){
  float start=0;
  for(size_t j=1;j<track.path.size();j++){
   auto a=track.path[j-1],b=track.path[j];float step=dist(a,b);if(step<.001f)continue;
   edges[key((a+b)*.5f)].push_back({a,b,ref.first,bool(track.flags[j-1]&1)});
   for(bool mast:{false,true})for(float s:mast?track.masts:track.piers){
    if(abs(s)<=start||abs(s)>start+step)continue;
    auto q=mix(a,b,(abs(s)-start)/step);
    if(mast){
     if(q.y-db.ground(q)>2.49f)continue;
     q+=out(unit(horiz(b-a)))*(s>0?1.72f:-1.72f);
    }
    posts[key(q)].push_back({q,mast?.27f:.62f});
   }
   start+=step;
  }
 }
 for(auto&[k,rows]:edges)for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++)
  tiles.emplace(k.first+x,k.second+z);
 for(auto k:tiles)for(auto&f:highways::load(k)){
  if(f.k!=2||(f.flags&64)||(!(f.flags&32)&&f.sub>6))continue;
  for(int x=k.first-1;x<=k.first+1;x++)for(int z=k.second-1;z<=k.second+1;z++){
   auto near=edges.find({x,z});if(near==edges.end())continue;
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j],u=b-a;
    if(!(f.flags&32))for(auto&post:posts[near->first])
     if(dist(post.p,foot(post.p,a,b))<f.a*.5f+post.margin)
      throw std::runtime_error("rail support on road "+to_string(f.id));
    for(auto&e:near->second){
     if(e.a.x<min(a.x,b.x)-3||e.a.x>max(a.x,b.x)+3||
        e.a.z<min(a.z,b.z)-3||e.a.z>max(a.z,b.z)+3)continue;
     auto v=e.b-e.a;
     float det=dot(out(u),v);if(abs(det)<.01f)continue;
     float s=dot(out(e.a-a),v)/det,t=dot(out(e.a-a),u)/det;
     if(s<0||s>1||t<0||t>1)continue;
     auto p=mix(e.a,e.b,t);float rise=p.y-db.ground(p);
     auto where=to_string(f.id)+" over track "+to_string(e.id);
     if(f.flags&32){
      float gap=mix(a.y,b.y,s)-p.y;
      if(f.sub>6&&surface::openCrossing(f,int(j))){
       require(gap<.015f&&gap>-.32f,"unlevel pedestrian crossing "+where);
       level++;
      }else{
       require(gap>6.36f,"insufficient wire clearance "+where);
       if(f.sub>6)footways++;else overpasses++;
      }
     }else if(f.id==135328005u||f.id==761735346u||f.id==187241870u){
      require(e.paved&&rise>.05f&&rise<.18f,"raised level crossing at Yuen Long "+where);
      yuenLong++;
     }else if(f.id==89141518u||f.id==152494818u||f.id==292511168u){
      require(rise>.05f&&rise<.23f,"tram track lifted from street at "+where);
      if(f.id==89141518u)eastern++;else shauKeiWan++;
     }else if(rise>.36f){
      require(rise>5.4f,"low rail viaduct on "+where);viaducts++;
     }else{
      require(rise>.04f,"rail buried at "+where);
     }
    }
   }
  }
 }
 require(footways>20&&overpasses>50&&viaducts>24&&level>=6&&yuenLong>=6&&eastern>=2&&shauKeiWan>=3,
         "missing rail crossings");
 // The Castle Peak Road sign was inside the train. A pole at the same
 // horizontal position on a flyover is outside this clearance volume.
 auto p=db.floorPoint({-13580.5f,0,-13963.4f});
 streets::Map map;map.load(key(p));streets::Layout layout{map,{}};
 layout.reserveApproaches();
 require(layout.railConflict(p,p,.1f,2.83f)&&!layout.railConflict(p+Y*8.f,p+Y*8.f,.1f,2.83f),
         "rail fixture height filtering");
 vector<streets::Post> fixtures;layout.posts(highways::load(key(p)),fixtures);
 for(auto&post:fixtures)
  require(dist(p,post.p)>.24f,"street sign in Yuen Long track");
 std::cout<<overpasses<<" highway, "<<footways<<" pedestrian, "<<viaducts<<" rail spans, "
          <<level<<" open pedestrian crossings, "<<yuenLong<<" Yuen Long track samples\n";
}

void platformStairs(City&city,const surface::TrackMap::Island&v){
 auto description=v.call.line().id+" "+v.call.platform().name;
 auto&stop=v.call.platform();
 require(abs(v.p.y-stop.p.y-.921f)<.02f,"door sill height "+description);
 auto base=db.floorPoint(v.p);
 if(v.p.y-base.y<2.f){
  auto along=base;
  require(surface::trackMap().pedestrian(along,v.axis)&&abs(along.y-v.p.y)<.03f,
          "pedestrian below platform "+description);
  require(!surface::trackMap().pedestrian(base,out(v.axis)),"pedestrian through guard "+description);
 }
 int walked=0;
 for(int i:{0,1}){
  auto&flight=v.ends[i];if(!flight.steps)continue;
  auto axis=i?v.axis:-v.axis;
  auto toe=city.surfacePoint(v.p+axis*(v.depth*.5f+flight.run+.55f));
  Walker w;w.place(toe,0);
  for(auto target:{v.p,toe}){
   auto from=w.p;
   int count=int(ceil(dist(from,target)/.12f));
   for(int step=1;step<=count;step++){
    auto q=mix(from,target,float(step)/count);
    if(!w.move(city,horiz(q-w.p)))throw std::runtime_error("blocked platform stair "+description);
    float floor=v.floor(q);
    if(floor>0&&abs(w.p.y-floor)>.21f)throw std::runtime_error("missed tread "+description);
   }
   require(distance(w.p,target)<.23f,"wrong platform layer "+description);
  }
  walked++;
 }
 require(walked>0,"no street approach "+description);
}
void roadContact(){
 driving_detail::Streets streets;
 auto&line=surface::routes.at(surface::index("lrt-761p-1"));
 bool ground=false,elevated=false;
 for(auto&stop:line.stops){
  if(stop.name!="Yuen Long"&&stop.name!="Chung Fu")continue;
  auto v=surface::trackMap().platform(stop.p);require(v,"missing boarding island");
  auto base=db.floorPoint(v->p,.074f);
  streets.collect(base);
  auto hit=streets.contact(base,v->axis,0,false);
  if(stop.name=="Yuen Long"){
   require(hit.depth>.4f,"car crosses solid Light Rail platform");
   ground=true;
  }else{
   require(hit.depth==0,"car stopped below high platform");
   for(int i:{0,1}){
    auto&e=v->ends[i];if(!e.steps)continue;
    auto dir=i?v->axis:-v->axis;
    auto toe=db.floorPoint(v->p+dir*(v->depth*.5f+e.run-1.f),.074f);
    streets.collect(toe);
    require(streets.contact(toe,dir,0,false).depth>.2f,"car passes through platform stair");
   }
   elevated=true;
  }
 }
 require(ground&&elevated,"missing ground or elevated platform test");
}
// Stream the collision data, without requiring an OpenGL context. This
// checks both access under the NT station podiums and street-side pickup
// with actual kerbs, shops and posts in place.
void landings(Explore&g){
 auto&city=g.city;
 map<Key,vector<surface::Call>> positions;
 for(int i=0;i<int(surface::routes.size());i++)for(int j=0;j<int(surface::routes[i].stops.size());j++){
  if(surface::routes[i].kind==surface::Kind::Ferry)continue; // Pier access is tested with the vessel decks.
  auto&s=surface::routes[i].stops[j];positions[key(s.p)].push_back({i,j});
 }
 int count=0,shared=0,islands=0;float worst=0;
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
   tile->roads=highways::load(k);
   layout.reserveApproaches();layout.posts(tile->roads,tile->posts.items);
   tile->survey.discardVectors();
   city.tiles[k]=std::move(tile);
  }
  auto&platforms=surface::trackMap().platforms;
  if(auto found=platforms.find(index);found!=platforms.end())for(auto&v:found->second)
   if(v.light()){platformStairs(city,v);islands++;}
  for(auto call:calls){
   auto p=call.platform().p;auto&line=call.line();
   auto detail=line.id+" "+call.platform().name;
   require(surface::land(city,g.player,line,call.stop),"no landing at "+detail);
   auto q=g.player.p;worst=max(worst,dist(q,p));
   if(line.kind==surface::Kind::LightRail){
    auto platform=surface::trackMap().platform(p);
    require(platform&&distance(q,platform->p)<.12f,"missed Light Rail platform "+detail);
   }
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
 require(islands==144,"missing or duplicate Light Rail platforms");
 std::cout<<islands<<" Light Rail platforms walked in both directions\n";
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
  feed();infrastructure();railStreets();roadContact();landings(*game);plan(*game);directions(*game);ride(*game);
  std::cout<<"Surface schedules, route planner, boarding and alighting passed\n";
 }catch(const std::exception&e){
  std::cerr<<"Surface transit failed at "<<e.what()<<"\n";return 1;
 }
}
