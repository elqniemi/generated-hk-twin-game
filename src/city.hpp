#pragma once
#include "passages.hpp"
#include "ambient.hpp"
#include "traffic.hpp"
#include "rail.hpp"
#include "skyline.hpp"
#include "distant.hpp"
#include "horizon.hpp"
#include "streetscape.hpp"
#include "roadside_damage.hpp"
#include "parks.hpp"
#include "gardens.hpp"
#include "estates.hpp"
#include "concourse_mask.hpp"
#include "macchina.hpp"
#include "fair.hpp"
#include "night.hpp"
#include "ultra_street.hpp"
#include "road_tunnels.hpp"
#include "choi_hung.hpp"
#include "lkf.hpp"
#include "times_square.hpp"
#include "temple_street.hpp"
#include "surface_world.hpp"
#include "ferry_piers.hpp"
#include "ferry_walks.hpp"
#include "ferry_fleet.hpp"
#include "harbour_water.hpp"
#include "harbour_shingle.hpp"
#include "ozone.hpp"
#include "street_light.hpp"
#include "shop_street.hpp"
#include "pedestrian_clearance.hpp"
#include "rain_shadow.hpp"
struct Tile{
 Key k;int lod=-1;vector<Feature> buildings,roads,paths,loops;
 Groups shells,ground,fixtures,roadsGeo,nearby,rooftop; Passages bridges;
 streets::Map survey;quays::Strip bank;
 streets::PostBatch posts;
 vector<retail::Obstruction> shopLimits;
 streets::FootwayCollision footway;
 nature::HillSteps hiking;
 unordered_map<size_t,vector<retail::Lot>> rentals;
 bool topsBuilt=false;
 unordered_map<size_t,roofs::Front> fronts;
 frontage::Elevations elevations;
 const roofs::Front* facade(const Feature&f)const{
  if(fronts.empty())return nullptr;
  auto it=fronts.find(size_t(&f-buildings.data()));
  return it==fronts.end()?nullptr:&it->second;
 }
 void dressRoofs(int quality){
  if(topsBuilt||!quality||lod<1)return;
  topsBuilt=true;
  const auto tags=roofs::annotations(k);
  for(auto&f:buildings){
   if(f.id==choi_hung::garage||skyline.has(f.id)||f.sub>=10||f.sub==3||f.b-f.a<6.4f)continue;
   roofs::Profile profile(f,tags);
   if(profile.rise>.09f||!profile.fixtures.empty())continue;
   roofs::Plant plant(f,scenery::roofSpace);
   if(plant.pads.empty())continue;
   Architecture t(f);
   auto&g=rooftop.get(at(f.p[0],round(f.b/28.f)*3.f),57.f);
   plant.detail(g,f,mix(t.paint,vec3(.53f),.42f),t.curtain,lod==2&&quality>=2);
  }
  rooftop.bake();
 }
 void init(Key kk,int level,int quality=2,const streets::Damage&damage={}){
  k=kk;lod=level;
  const auto amenities=parks::block(k);
  const auto roofTags=roofs::annotations(k);
  parks::Grove grove{amenities};
  buildings=highways::streetBlocks(k);
  buildings.erase(std::remove_if(buildings.begin(),buildings.end(),natureOpenBay),buildings.end());
  vec3 mid=center(k);
  bool harbour=quality>0&&mid.z>1730&&mid.z<4780&&abs(mid.x-125)<1860;
  bank.load(k);
  bank.fit(buildings);
  if(lod>=1||harbour){
   roads=highways::load(k);
   bank.filter(roads);
  }
  if(lod>=2){paths=db.paths.load(k);loops=db.traffic.load(k);bridges.build(k);if(!std::getenv("HARBOUR_NO_SURVEY"))survey.load(k);}
  if(lod==2)elevations.rows.reserve(buildings.size());
  for(auto&f:buildings){
   if(skyline.has(f.id))continue;
   if(level==0&&f.b-f.a<13)continue;
   if(level==2&&f.id==choi_hung::garage)continue;
   auto&g=shells.get(at(f.p[0],0),lod>=2?38.f:96.f);
   if(surface::stationBase(f.id))surface::stationSoffit(g,f,lod);
   if(f.id==highways::longPing){
    auto soffit=f.p;
    for(auto&q:soffit)q.y=f.a-.295f;
    g.polygon(soffit,{},Paint(0x918e85,CONCRETE));
   }
   roofs::Profile profile(f,roofTags);
   size_t parcel=size_t(&f-buildings.data());
   const roofs::Front*front=nullptr;
   if((profile.rise>.09f||profile.house)&&f.sub<10)
    front=&fronts.try_emplace(parcel,f,profile).first->second;
   const auto&wall=front?front->wall:f;
   Architecture t(wall);
   if(front)front->style(t);
   auto hints=lod==2?elevations.record(parcel,wall,t):nullptr;
   shell(g,wall,t,lod<2,quality==0,&profile,&f,front,hints);
   if(f.sub<10&&profile.rise<.1f)profile.equipment(g);
  }
  if(lod>=1){
   auto&cuts=frontage::transit().portals;
   auto found=cuts.find(k);
   if(found!=cuts.end())for(auto&item:shells.parts)fitout::trim(item.second.m,found->second);
  }
  auto&g=ground.get(center(k),160.f);
  Surface::terrain(g,k,buildings.size()>=4||roads.size()>8,lod,&bank);
  if(lod>=1){
   auto start=g.v.size();
   harbourWater::Shore shore{k,bank};shore.build(g);
   if(lod>=2)harbourWater::Shingle{shore,quality}.build(g,start,nearby);
  }
  ferry::pierMesh(g,k,lod);
  if(harbour&&lod==0)for(auto&f:roads){
   if(f.k==2&&f.sub<=5)Surface::road(g,f,0);
   if(f.k==5&&!naturePark(f))Surface::park(g,f);
  }
  if(harbour&&lod<2){
   streets::Map outer;outer.load(k);
   for(auto&t:outer.marks)if(t.layer==streets::Tree){
    vec3 p=db.floorPoint(t.p);if(p.y<1.25f)continue;
    float h=clamp(t.type*.25f,1.72f,28.f);
    nature::Tree canopy(p,t.id,h);canopy.width=clamp(t.spread*1.05f,.97f,h*1.47f);
    canopy.radius=clamp(t.radius,.041f,.66f);
    if(t.species==4)canopy.width=min(h*.59f,canopy.width);
    if(t.species==2)canopy.fork=p+Y*(h*.64f);
    if(canopy.fit(true))canopy.crown(g,0);
   }
  }
  if(lod>0)for(auto&f:roads){
   auto&g=roadsGeo.get(at((f.p.front()+f.p.back())*.5f,0),lod==2?38.f:125.f);
   if(f.k==2&&!natureRoad(g,fixtures,f,lod,lod==2?&survey:nullptr))Surface::road(g,f,lod-1,lod==2?&survey:nullptr);
   if(f.k==5&&!naturePark(f)){
    Surface::park(g,f);
    if(f.sub==1&&lod>1){
     int i=0;
     for(auto q:f.p)if((hash32(f.id+i++)%8)==0&&!grove.hasTree(q,7.5f))tree(fixtures.get(q),db.floorPoint(q),f.id+i,5.6f,false);
    }
   }
   if(f.k==3&&f.sub<=2&&lod>1)surface::tracks(g,f,quality);
  }
  if(lod>=2){
   surface::stops(fixtures,k,quality);
   props(grove);
   streets::Build{survey,roadsGeo,fixtures,nearby,quality}.create(roads,&posts.items,&shopLimits);
   posts.sync(damage,quality,true);
   bearings::survey().collision(k,[&](vec3 a,vec3 b,float radius,float height){
    shopLimits.push_back({a,b,radius,height});
   });
   footway.build(posts.items,shopLimits);
   survey.discardVectors();
  }
  natureTile(g,fixtures,k,lod,&hiking);
  parks::facilities(amenities,g,roadsGeo,nearby,lod,quality);
  gardens::draw(g,nearby,k,lod,quality);
  estates::draw(g,nearby,k,lod,quality);
  if(lod>=2){
   choi_hung::build(fixtures,k,quality);
   lkf::build(fixtures,k,quality);
   times_square::build(fixtures,k,quality);
   temple_street::build(fixtures,k,quality);
  }
  shells.bake(PacketList::Block);ground.bake(PacketList::Ground);roadsGeo.bake();fixtures.bake();nearby.bake();
 }
 void props(const parks::Grove&grove){
  const auto stops=db.stops.load(k);
  for(auto&f:roads){
   vec3 p=f.p[0];auto&m=fixtures.get(p,48);
   if(f.k==4){
    if(f.sub==11||f.sub==3||f.sub==6)continue;
    if((f.sub==1||f.sub==2||f.sub==12)&&f.p.size()==2){
     if(!survey.nearLayer(p,streets::Crossing,8.f)&&!survey.nearLayer(p,streets::Signal,12.f))
      crossing(m,p,unit(horiz(f.p[1]-p)),f.a,f.sub);
     continue;
    }
    vec3 d=X;float best=1e6;
    for(auto&rd:roads)if(rd.k==2&&rd.sub<=6&&!(rd.flags&96))for(size_t i=1;i<rd.p.size();i++){
     auto a=rd.p[i-1],b=rd.p[i];float l=dist(p,foot(p,a,b));
     if(l<best){
      best=l;d=unit(horiz(b-a));
      if(dot(out(d),foot(p,a,b)-p)<0)d=-d;
     }
    }
    auto q=db.floorPoint(p,streets::top(survey.atPoint(p)));
    if(f.sub==4){
     const Feature* info=nullptr;
     for(auto&stop:stops)if(stop.id==f.id){info=&stop;break;}
     bus::build(m,nearby.get(p,11),q,d,f,info);
    }
    if(f.sub==5&&scenery::bench(q,d))bench(m,q,d);
    if(f.sub==10&&!survey.nearLayer(p,streets::Tree,2.4f)&&!grove.hasTree(p))tree(m,q,f.id,5.4f,true,true);
   }
  }
 }
};
struct Facing{
 vec3 a,b;int level;Cluster geo;unsigned seen=0;
 vector<u32> walkIns;
};
struct City{
 streets::Damage damage;
 Mesh debris;
 GPU debrisGPU;
 road_tunnels::Scene tunnels;
 macchina::Gallery gallery;FairCourt fair;NightLighting night;
 ozone::Venue ozoneBar;
 ConcourseMask stationMask;
 retail::Street stores;
 map<Key,std::unique_ptr<Tile>> tiles;
 map<pair<u32,int>,Facing> faces;
 // One CPU staging mesh for the whole city. Bound retained capacity after
 // each batch so a single long shopping arcade cannot pin its buffers.
 Mesh facadeWork;
 void trimFacadeWork(){
  const auto&m=facadeWork;
  size_t bytes=m.v.capacity()*sizeof(Vertex)+m.boxes.capacity()*sizeof(Instance)+
               (m.idx.capacity()+m.transparent.capacity())*sizeof(u32)+m.lights.capacity()*sizeof(Light);
  if(bytes>(quality>=2?2048u:512u)*1024u)facadeWork=Mesh();
 }
 vector<std::unique_ptr<Metro>> stations;
 Distant distant;Horizon far;GPU sea;vec3 origin=vec3(1e6),focus=vec3(1e6);
 int quality=2;
 bool below=false,streaming=false;
 unsigned revision=0;
 Metro* station(int id){for(auto&m:stations)if(m->id==id)return m.get();return nullptr;}
 void ensureStation(int id){
  if(station(id))return;
  auto m=std::make_unique<Metro>();m->load(id);
  auto at=std::lower_bound(stations.begin(),stations.end(),id,[](auto&s,int k){return s->id<k;});
  stations.insert(at,std::move(m));
 }
 void reset(){skyline.reset();tiles.clear();faces.clear();facadeWork=Mesh();stores.clear();stations.clear();origin=focus=vec3(1e6);}
 static vec3 focusOf(vec3 p){return round(p/vec3(4,16,4))*vec3(4,16,4);}
 static constexpr float stationRadius=interchange::radius;
 static int tileLevel(float d,int quality){
  return d<(quality==0?219:248)?2:d<(quality==0?294:420)?1:0;
 }
 void update(vec3 eye,bool full=false,bool underground=false){
  // LOD and coverage depend only on a fixed world grid. Never use the
  // previous camera as the origin of a new neighbourhood. Otherwise walking
  // in from another side leaves extra detail and stale shadows behind.
  auto viewpoint=eye;
  eye=focusOf(eye);
  if(!full&&!streaming&&eye==focus&&underground==below&&
     (underground||!stores.changed(viewpoint,quality)))return;
  streaming=false;focus=eye;below=underground;
  skyline.init();
  auto horizonCenter=round(horiz(eye)/80.f)*80.f;
  if(origin!=horizonCenter&&!underground){
   origin=horizonCenter;far.upload(origin,quality);
   Mesh m;harbourWater::surface(m,origin,quality);sea.upload(m);
  }
  stations.erase(std::remove_if(stations.begin(),stations.end(),[&](auto&m){
   return dist(m->s.platform,eye)>=stationRadius;
  }),stations.end());
  for(int i=0;i<int(db.stations.size());i++)if(dist(eye,db.stations[i].platform)<stationRadius)ensureStation(i);
  if(underground){stores.clear();return;}
  ++revision;
  int radius=quality>=2?5:quality==1?4:3;
  Key k=key(eye);
  vector<pair<float,Key>> pending;
  for(int i=-radius;i<=radius;i++)for(int j=-radius;j<=radius;j++){
   Key a(k.first+i,k.second+j);float d=dist(center(a),eye);
   if(d<radius*T+30.f)pending.push_back({d,a});
  }
  for(auto it=tiles.begin();it!=tiles.end();)if(dist(center(it->first),eye)>=radius*T+30.f)it=tiles.erase(it);else ++it;
  std::sort(pending.begin(),pending.end());
  int made=0;
  for(auto [d,a]:pending){
   int l=tileLevel(d,quality);
   auto it=tiles.find(a);
   if(it!=tiles.end()&&it->second->lod==l)continue;
   if(!full&&made++>1){streaming=true;break;}
   auto tile=std::make_unique<Tile>();tile->init(a,l,quality,damage);tiles[a]=std::move(tile);
  }
  if(quality>0&&eye.y>db.ground(eye)+6.f){
   for(auto [d,a]:pending){
    if(d>(quality==3?408.f:quality==2?352.f:292.f))break;
    auto it=tiles.find(a);if(it==tiles.end())continue;
    auto&tile=*it->second;
    if(tile.topsBuilt||tile.lod<1)continue;
    if(!full&&made++>2){streaming=true;break;}
    tile.dressRoofs(quality);
   }
  }
  stores.collect(*this,eye,viewpoint);
  const float range=quality==3?139:quality==2?112:quality==1?85:44;
  using Band=frontage::Elevations::Band;
  for(auto&[key,tile]:tiles)if(tile->lod==2&&dist(center(key),eye)<280){
   for(const auto&host:tile->elevations.rows){
    if(!host.near(eye,range))continue;
    auto&survey=tile->buildings[host.parcel];
    auto front=tile->facade(survey);
    auto&f=front?front->wall:survey;
    if(f.b<eye.y-8||f.a>eye.y+40)continue;
    const auto&type=host.style;
    for(int i=0;i<int(f.p.size());i++){
     auto band=tile->elevations.hints[host.first+i];
     if(band==Band::Skip||times_square::front(f.id,i))continue;
     vec3 a=f.p[i],b=f.p[(i+1)%f.p.size()];
     float d=dist(foot(eye,a,b),eye);
     if(d>range||(band==Band::Party&&d>36))continue;
     int lod=d<(quality==3?43.f:quality>1?37.f:quality==1?26.f:10.f)?2:d<(quality==3?80.f:quality>1?66.f:quality==1?48.f:22.f)?1:0;
     if(lod==0&&band!=Band::Shops)continue;
     auto index=std::make_pair(f.id,i);auto it=faces.find(index);
     const auto&walkIns=stores.fronts(f.id,i);
     bool changed=it==faces.end()?!walkIns.empty():it->second.walkIns!=walkIns;
     if(it!=faces.end()){
      it->second.seen=revision;
      if(!changed&&it->second.level==lod)continue;
     }
     // Swap the room and its opening atomically even if this frame's
     // streaming budget for ordinary facade detail is exhausted.
     if(!full&&!changed&&made++>14){streaming=true;continue;}
     Edge e(f,i,type);
     auto&face=faces[index];face.seen=revision;face.a=e.a;face.b=e.b;face.level=lod;
     face.walkIns=walkIns;
     auto&m=facadeWork;
     if(f.id==macchina::block&&i==0)e.shop=false;
     if(e.shop)shopRow(m,f,i,e,type,max(1,lod),walkIns);
     if(quality==3&&lod==2&&e.shop)ultraStreet(m,f,i,e,type,walkIns);
     if(front&&lod>=1)front->lower(m,i,e,type,true);
     if(lod>=1)detailBays(m,f,i,e,type,lod,quality==0);
     face.geo.bake(m);
    }
   }
  }
  trimFacadeWork();
  for(auto it=faces.begin();it!=faces.end();){
   if(it->second.seen!=revision)it=faces.erase(it);
   else ++it;
  }
 }
 float surfaceHeight(vec3 p)const{
  auto it=tiles.find(key(p));
  float y=db.ground(p);if(it==tiles.end())return ferry::pierFloor(p,y);
  auto&tile=*it->second;
  float floor=tile.bank.pedestrian(p,y,streets::top(tile.survey.atPoint(p)));
  return ferry::pierFloor(p,tile.hiking.support(p,floor));
 }
 vec3 surfacePoint(vec3 p)const{return at(p,surfaceHeight(p));}
 Railway rail;
 surface::Fleet surfaceFleet;
 ferry::Fleet ferries;
 Crowd crowd;
 GPU peopleGPU,carsGPU;
 Mesh peopleMesh,carsMesh;
 ferry::pier::GateDrive ticketGates;
 float nearestCar=100,nearestPerson=100;
 // Soften the contact between moving objects and the road without updating
 // the cached light maps. Clip the decal to the same triangles as the road.
 static void contact(Mesh&m,vec3 p,vec3 d,float width,float depth){
  vec3 r=out(d);
  vec3 u=r*width*.5f,v=d*depth*.5f;
  bool car=width>1.5f;
  Paint paint(0x040808,SHADOW,car?2:1);
  size_t end=m.idx.size(),first=m.v.size();
  Surface::groundPoly(m,{p-u-v,p+u-v,p+u+v,p-u+v},paint,car?.098f:p.y-db.ground(p)+.01f,1);
  for(size_t j=first;j<m.v.size();j++){
   vec3 q=m.v[j].pos-p;m.v[j].uv=vec2(dot(q,r)/width,dot(q,d)/depth)+.5f;
  }
  m.transparent.insert(m.transparent.end(),m.idx.begin()+end,m.idx.end());m.idx.resize(end);
 }
 // Project the headlamp and brake-light return onto the same triangulated
 // road surface as the car, with the brighter end next to each lamp.
 static void lightPool(Mesh&m,vec3 start,vec3 direction,float w,float length,Paint color){
  auto r=out(direction);auto s=start+r*w*.36f,t=start-r*w*.36f;
  vec3 end=start+direction*length;
  size_t endIdx=m.idx.size(),first=m.v.size();
  Surface::groundPoly(m,{s,t,end-r*w,end+r*w},color,.102f,1);
  for(size_t j=first;j<m.v.size();j++){
   vec3 q=m.v[j].pos-start;
   m.v[j].uv=vec2(dot(q,r)/w,dot(q,direction)/length);
  }
  m.transparent.insert(m.transparent.end(),m.idx.begin()+endIdx,m.idx.end());m.idx.resize(endIdx);
 }
 // Outdoor path lines can continue beneath a station floor or through
 // its lift lobby. Only the indoor network owns pedestrians in that
 // volume. A street passing underneath a high deck stays populated.
 static bool stationPedestrian(const Metro&station,vec3 p){
  for(auto&t:station.doorways)
   if(t.along(p)>-max(1.f,t.depth)&&t.along(p)<t.run+.44f&&
      abs(t.lateral(p))<max(t.width,t.shaftWidth)*.5f+.47f&&
      abs(t.height(p)-p.y)<2.13f)return true;
  for(auto floor:station.floors){
   float delta=floor->p.front().y-p.y;
   if(delta>-.91f&&delta<1.92f&&contains(*floor,p))return true;
  }
  return false;
 }
 void populate(Renderer&r){
  auto&c=r.cam;auto eye=c.eye;auto time=r.time;
  peopleMesh.clear();carsMesh.clear();
  nearestCar=100;nearestPerson=100;
  struct Ped{
   vec3 p,d;float phase,dist;u32 id;bool wet,inside,idle=false;float turn=0;
   Crowd::Outfit outfit{};
  };
  vector<Ped> people;
  auto walks=[&](const Feature&f,bool inside){
   if(f.sub!=1&&f.sub!=23)return;
   RNG random(f.id+uint(f.p.front().x*10+321000)*35401u+uint(f.p.front().z*10+333000));
   if(abs(f.p.front().y-eye.y)>3.35f||dist(f.p.front(),eye)>125)return;
   const auto&line=inside?f.p:ferry::pier::crowdPath(f);
   float l=0;for(size_t j=1;j<line.size();j++)l+=distance(line[j-1],line[j]);
   if(l<2.8f)return;
   int count=min(9,int(l/(inside?15.f:12.f)+random.f()));
   for(int i=0;i<count;i++){
    auto id=random.next();float speed=random.range(1.02f,1.53f);
    float t=fmod(time*speed+random.f()*l*2,l*2);
    pedestrians::Step step(t,l,id);
    vec3 d=X;vec3 p=along(line,clamp(step.station,.001f,l-.001f),l,d);
    p+=out(d)*random.range(-.41f,.41f);
    if(step.returning)d=-d;
    float phase=time*speed/2.6f+random.f();
    if(!inside){
     float y=ferry::pier::crowdFloor(f,p,surfaceHeight(p));if(abs(y-p.y)>1.34f)continue;p.y=y+.013f;
     if(!surface::trackMap().pedestrian(p,d))continue;
    }else p.y+=.018f;
    float dis=distance(eye,p);
    if(dis>(quality>0?52:26)||dis<.83f||dot(p-eye,c.dir)<dis*.24f||
       !c.intersects(p-vec3(.8f,.2f,.8f),p+vec3(.8f,2.4f,.8f)))continue;
    if(!inside&&std::any_of(stations.begin(),stations.end(),
       [&](const auto&m){return stationPedestrian(*m,p);}))continue;
    people.push_back({p,d,phase,dis,id,!inside&&presets[r.weather].rain>.3f,inside,false,step.turn});
   }
  };
  for(auto&m:stations){
   bool hall=c.interior>.05f||std::any_of(m->doorways.begin(),m->doorways.end(),
    [&](const Threshold&t){return distance(eye,t.p)<(quality>0?24.f:13.f);});
   if(hall)for(auto f:m->links)walks(*f,true);
  }
  struct Body{vec3 a,b;float width;};
  std::set<u32> seen;vector<Body> cars;
  if(c.interior<.99f)surfaceFleet.draw(carsMesh,c,time,quality,cars);
  if(c.interior<.99f)for(auto&[k,t]:tiles)if(t->lod==2&&dist(center(k),eye)<231){
   for(auto&f:t->paths)if(!(f.flags&8))walks(f,false);
   for(auto&f:t->loops)if(seen.insert(f.id).second){
    roadflow::vehicles(f,time,[&](const roadflow::Car&vehicle,roadflow::Motion motion,float t){
     auto id=vehicle.id;
     auto type=vehicle.type;
     float width=vehicle.width,depth=vehicle.length;
     vec3 d=X;
     auto p=along(f.p,t,f.a,d);float dis=dist(p,eye);
     if(dis>108)return;
     vec3 ahead=along(f.p,t+2.6f,f.a,d),behind=along(f.p,t+f.a-2.6f,f.a,d);d=unit(horiz(ahead-behind));
     p=db.floorPoint(p,.074f);
     auto grade=unit(db.floorPoint(ahead)-db.floorPoint(behind),d);
     nearestCar=min(nearestCar,distance(p,eye));
     if(dot(p-eye,c.dir)<-5||!c.intersects(p-vec3(6.1f,1,6.1f),p+vec3(6.1f,4.9f,6.1f)))return;
     vec3 axis=d*((depth-width)*.5f);
     Body body{p-axis,p+axis,width};
     bool overlap=false;
     for(auto&other:cars)if(surface::overlap(body.a,body.b,other.a,other.b,.5f*(width+other.width)+.44f)){
      overlap=true;break;
     }
     if(overlap)return;
     cars.push_back(body);
     bool braking=motion.speed<.18f||motion.accel<-.5f;
     vec3 turnDir;
     along(f.p,t+min(11.f,5.5f+.63f*motion.speed),f.a,turnDir);
     float turn=dot(turnDir,out(d));
     int indicator=abs(turn)>.459f&&fract(time*1.48f+float(id%11)*.091f)<.487f?(turn>0?1:-1):0;
     float steer=.58f*dot(out(d),unit(horiz(ahead-p),d));
     mobility::roadAtTravel(carsMesh,p,grade,type,id,dis,motion.travel,quality,braking,indicator,steer);
     contact(carsMesh,p,d,width*1.41f,depth+1.15f);
     if(quality>0&&dis<48&&presets[r.weather].day<.94f)for(int side:{-1,1}){
      vec3 offset=out(d)*((width*.5f-.25f)*side);
      lightPool(carsMesh,p+offset+d*(depth*.5f-.2f),d,1.56f,7.5f,{0xffedcc,61,.19f});
      lightPool(carsMesh,p+offset-d*(depth*.5f-.16f),-d,.58f,braking?3.7f:2.6f,
         {side==indicator?0xff9113u:0xff2210u,61,braking?.44f:.184f});
     }
    });
   }
  }
  if(c.interior<.01f)temple_street::shoppers(people,c,time,quality);
  if(c.interior<.01f)lkf::nightlife(people,c,time,quality,*this);
  std::sort(people.begin(),people.end(),[](auto&a,auto&b){return a.dist<b.dist;});
  vector<vec3> drawn;
  // Defer skinning until both sides of each pass have been accepted.
  // Compact in place to preserve the same order, budget and poses.
  const anatomy::Ground pavement=[this](vec3 p){return surfaceHeight(p);};
  for(auto&w:people){
#ifdef HARBOUR_FILM_MASTER
   if(night_walker::reserved(w.p))continue;
#endif
   if(drawn.size()>=size_t(quality==0?6:quality==1?13:quality==3?34:24))break;
   if(!w.inside){
    if(!pedestrians::place(*this,cars,w)||hillside::inMachinery(w.p))continue;
    w.dist=distance(eye,w.p);
    if(w.dist<.78f)continue;
   }
   bool overlap=false;for(auto q:drawn)if(dist(w.p,q)<.86f)overlap=true;
   if(overlap)continue;
   if(!w.idle){
    bool sheltered=w.wet&&w.p.y<16.f&&ferry::arcade::underRoof(w.p);
    w.outfit=Crowd::Outfit(w.id,w.wet&&!sheltered);
   }
   people[drawn.size()]=w;
   drawn.push_back(w.p);nearestPerson=min(nearestPerson,w.dist);
  }
  const anatomy::CanopySpace space=[&](vec3 p,vec3 rim,float width){
   pedestrians::Canopy area(p,rim,width);
   if(abs(eye.y-rim.y)<.51f)area.available=min(area.available,dist(eye,rim)-.18f);
   for(size_t i=0;i<drawn.size();i++)area.person(drawn[i],people[i].outfit.clip==Cycle::Rain);
   for(auto&entry:stores.live)area.shop(entry.second->plan);
   auto&net=walkway::network();
   for(auto i:net.near(key(p)))area.deck(net.strips[i]);
   for(auto&walk:ferry::pier::approaches())if(walk.near(p)){
    for(size_t i=walk.shelterStart();i<walk.line.size();i++){
     auto q=foot(p,walk.line[i-1],walk.line[i]);
     if(abs(p.y-q.y)<.64f)area.roof(dist(p,q)-ferry::pier::half);
    }
   }
   return area.opening();
  };
  for(size_t i=0;i<drawn.size();i++){
   auto&w=people[i];
   w.d=pedestrians::Step::facing(w.d,w.turn);
   if(w.idle)crowd.idle(peopleMesh,w.p,w.d,w.dist,time,w.id,false);
   else crowd.walker(peopleMesh,w.p,w.d,w.dist*(quality==0?1.92f:quality==3?.78f:1.f),w.phase,w.id,w.outfit,w.inside?nullptr:&pavement,&space);
   if(w.inside)peopleMesh.pane(w.p+Y*.013f,out(w.d)*.872f,w.d*1.204f,{0x0b1216,SHADOW,1});
   else contact(peopleMesh,w.p,w.d,.87f,1.304f);
  }
  if(c.interior<.01f){
   hillside::moving(peopleMesh,crowd,c,double(time)+r.timeError,quality);
   ticketGates.draw(peopleMesh,c,time);
   times_square::plaza(peopleMesh,crowd,c,time,quality);
   choi_hung::practice(peopleMesh,crowd,c,time,quality);
  }
  if(c.interior>.05f&&rail.riding<0){
   int queue=quality+1;
   for(auto&station:stations)
    queue-=crowd.platform(peopleMesh,*station,c,time,drawn,queue);
  }
  int budget=quality==0?6:quality==1?11:quality==3?23:16;
  for(int grade:{2,1})for(auto&car:rail.fleet.cars)if(car.grade==grade)
   budget-=crowd.passengers(peopleMesh,car.frame,c,time,car.id,quality,budget,car.grade);
  if(c.interior<.99f)mobility::marine(carsMesh,c,time,quality);
#ifdef HARBOUR_FILM_MASTER
  night_walker::walk(peopleMesh,crowd,pavement);
  if(night_walker::shot==night_walker::Shot::Crossing)
   contact(peopleMesh,night_walker::position(),night_walker::track(),.924f,1.392f);
#endif
  peopleGPU.upload(peopleMesh,GL_STREAM_DRAW);carsGPU.upload(carsMesh,GL_STREAM_DRAW);
 }
 void draw(Renderer&r){
  auto&c=r.cam;
  if(tunnels.drawEnclosed(r))return;
  if(stores.renderEnclosed(r,crowd)){r.mark("shop");return;}
  if(ozoneBar.renderEnclosed(r,crowd)){r.mark("ozone");return;}
  if(damage.revision)for(auto&[k,t]:tiles)
   if(t->lod==2&&t->posts.sync(damage,quality))r.sunlight.dirty=true;
  debris.clear();
  damage.geometry(debris,quality);
  if(!debris.idx.empty()||!debris.boxes.empty())debrisGPU.upload(debris,GL_STREAM_DRAW);
  if(c.interior<.01f&&c.eye.y<db.ground(c.eye)+60&&!std::getenv("HARBOUR_NO_OCCLUSION")){
   c.coverage.start(c.eye,c.vp);
   vector<const Threshold*> openings;
   for(auto&m:stations)for(auto&t:m->doorways)
    if(distance(t.p,c.eye)<37.f+t.run)openings.push_back(&t);
   for(auto&[key,t]:tiles)if(t->lod==2&&dist(center(key),c.eye)<232){
    for(auto&f:t->buildings){
     if(skyline.has(f.id)||f.id==macchina::block||stores.host(f.id)||f.sub>=10||f.b<c.eye.y-25)continue;
     auto a=f.p.back();
     for(auto b:f.p){
      if(dot(c.eye-a,out(horiz(a-b)))<-.01f&&dist(a,c.eye)<144&&
         std::none_of(openings.begin(),openings.end(),[&](auto t){return t->cutsFacade(a,b);}))
       c.coverage.add(a,b,f.a+.35f,f.b-.35f);
      a=b;
     }
    }
   }
  }
  bool aerial=quality>0&&focus.y>db.ground(focus)+6.f;
  r.sunlight.prepare(r.world,r.fbo,r.w,r.h,c.eye,c.interior<.99f,r.weather,quality,streaming,[&](auto add,auto lamp){
   auto groups=[&](Groups&g){for(auto&[key,part]:g.parts)add(part.lo,part.hi,part.gpu);};
   for(auto&[key,t]:tiles){
    if(aerial&&dist(center(key),focus)<=(quality==3?408.f:quality==2?352.f:292.f))groups(t->rooftop);
    groups(t->shells);groups(t->ground);groups(t->roadsGeo);groups(t->fixtures);groups(t->posts.groups);groups(t->bridges.elevated);
    if(r.sunlight.nightSize>1&&t->lod==2)
     for(auto&part:t->posts.groups.parts)for(auto&l:part.second.lights)lamp(l);
   }
   for(auto&[key,f]:faces)add(f.geo.lo,f.geo.hi,f.geo.gpu);
   for(auto&m:stations)groups(m->street);
   glActiveTexture(GL_TEXTURE11);
   for(auto&[i,s]:skyline.landmarks)if(distance(c.eye,clamp(c.eye,s.lo,s.hi))<468){
    if(s.building==ozone::tower&&ozone::inside(c.eye))continue;
    s.ensure(skyline.models,focusOf(c.eye),quality);
    add(s.lo,s.hi,s.mesh);
   }
  });
  r.mark("shadow");
  r.indirect.update(r,streaming,damage.down.size(),[&](Irradiance&v,float day){streetLight(v,*this,day);});
  r.mark("irradiance");rail.prepare(r.cam,quality);r.mark("rail_build");
  ferries.prepare(r,surfaceFleet.aboard);populate(r);r.mark("crowd");
  r.world.set("doorCount",int(rail.portals.size()));r.world.list("doors",rail.portals);
  vector<GPU*> draws;vector<Light> lights;vector<RectHole> holes;
  bool inShaft=rail.riding>=0&&rail.services[rail.riding].inTunnel(rail.carS(rail.services[rail.riding],rail.onboard,rail.currentCar));
  if(!inShaft){
   for(auto&m:stations)if(dist(c.eye,m->s.platform)<stationRadius){
    float range=quality==0?71:quality==1?114:quality==3?188:155;
    if(c.interior<.01f&&m->s.platform.y<db.ground(m->s.platform)-4.35f)range=34;
    m->rooms.select(c,range,draws,lights,quality==0?3.1f:5.2f);
   }
   for(auto&[k,t]:tiles)t->bridges.subways.select(c,c.interior<.01f?31:124,draws,lights,5);
  }
  lights.insert(lights.end(),rail.fleet.lights.begin(),rail.fleet.lights.end());
  r.environment(true,lights);rail.fleet.draw(r);r.mark("train");for(auto g:rail.trackDraws)r.draw(*g);r.mark("railtrack");if(c.interior>.05f)r.draw(peopleGPU);for(auto g:draws)r.draw(*g);
  r.mark("stations");if(c.interior>.99f)return;
  draws.clear();lights.clear();vector<GPU*> portals;
  for(auto&m:stations){
   m->street.select(c,245,portals,lights);
   holes.insert(holes.end(),m->holes.begin(),m->holes.end());
  }
  for(auto&[k,f]:faces){
   if(dot(c.eye-f.a,out(unit(f.a-f.b)))<=-2.25f)continue;
   if(f.geo.visible(c,quality==0?45:quality==3?151:124))draws.push_back(&f.geo.gpu);
   // A storefront just behind the walker can still light the visible
   // pavement. Cull the illuminated radius, independently of the mesh.
   for(auto&l:f.geo.lights){
    if(len2(l.p-c.eye)>sq(39.f))continue;
    auto d=vec3(l.radius)+abs(xyz(l.halfSpan,0));
    if(c.intersects(l.p-d,l.p+d))lights.push_back(l);
   }
  }
  // The cut removes wall cladding around the landing. The adjacent treads
  // and rail ends must survive it, just like station entrance fittings.
  for(auto&[k,t]:tiles){t->bridges.elevated.select(c,218,portals,lights,80);holes.insert(holes.end(),t->bridges.cuts.begin(),t->bridges.cuts.end());}
  for(auto&[k,t]:tiles){
   float range=quality==0?48:quality==3?184:142;
   t->fixtures.select(c,range,draws,lights,95);
   t->posts.groups.select(c,range,draws,lights,95);
   float nearRange=quality==0?9:quality==1?23:quality==3?53:43;
   t->nearby.select(c,nearRange,draws,lights,40);
   t->posts.detail.select(c,nearRange,draws,lights,40);
  }
  if(!debris.idx.empty()||!debris.boxes.empty())draws.push_back(&debrisGPU);
  lights.insert(lights.end(),carsMesh.lights.begin(),carsMesh.lights.end());
  ozone::lobbyLights(lights,c.eye);
  rail.carClearance(holes);
  tunnels.openings(c.eye,holes);
  std::sort(holes.begin(),holes.end(),[&](auto&a,auto&b){
   return len2(a.center-c.eye)<len2(b.center-c.eye);
  });
  // Opening volumes cut static fill, never commuters or moving vehicles.
  gallery.render(r,crowd);
  stores.render(r,crowd,holes);
  r.environment(false,lights);fair.render(r);r.draw(carsGPU);if(c.interior<=.05f)r.draw(peopleGPU);
  if(!holes.empty())r.environment(false,lights,holes);
  stationMask.bind(r,stations);
  r.mark("cars");for(auto g:draws)r.draw(*g);r.mark("fronts");
  vector<pair<float,Tile*>> order;
  for(auto&[k,t]:tiles)order.emplace_back(len2(center(k)-c.eye),t.get());
  std::stable_sort(order.begin(),order.end(),[](auto&a,auto&b){return a.first<b.first;});
  auto submit=[&](Groups Tile::*member,float distance,const char*stage){
   draws.clear();
   for(auto&[d,t]:order){
    if(member==&Tile::rooftop&&dist(center(t->k),focus)>(quality==3?408.f:quality==2?352.f:292.f))continue;
    (t->*member).select(c,distance,draws,lights,1200);
   }
   for(auto g:draws)r.draw(*g);
   r.mark(stage);
  };
  if(aerial)submit(&Tile::rooftop,quality==3?373:quality==2?301:197,"roofs");
  submit(&Tile::shells,quality==0?264:quality==1?590:900,"blocks");
  submit(&Tile::roadsGeo,quality==0?88:quality==1?241:quality==3?525:430,"streets");
  submit(&Tile::ground,quality==0?286:quality==1?505:900,"surface");
  // The harbour plane extends under the whole city. Cut it with the
  // same stair and tunnel apertures as the terrain, before the distant
  // skyline pass clears the local opening uniforms.
  r.draw(sea);
  r.mark("bulk");
  bool cached=PacketList::enabled&&!std::getenv("HARBOUR_NO_DISTANT")&&
      c.interior<.01f&&abs(c.dir.y)<.958f&&c.fov<95.f&&abs(c.roll)<.071f;
  if(cached){
   skyline.drawNear(r,origin);
   distant.draw(r,origin,[&]{skyline.drawFar(r,origin);far.draw(r);});r.skyPending=false;
   // The distant pass clears local light uniforms on a cache miss. Restore
   // them on every frame so a still camera and a returning one agree.
   r.environment(false,lights);
  }else{
   skyline.draw(r);r.mark("skyline");far.draw(r);
  }
  // Door lintels and steps occupy the openings we cut into street geometry.
  r.world.set("hasStationMask",0);r.world.set("numHoles",0);
  r.mark("land");
  if(!below)night.render(r,&damage);
  r.streetRain=!macchina::inside(c.eye);
  r.covered=rail.riding>=0||r.optics.cabin.active()||(presets[r.weather].rain>.0f&&rainShadow::covered(c.eye));
  if(auto*shop=stores.inside(c.eye)){
   auto&v=shop->plan;
   r.rainFront=vec3(flat(v.n),dot(c.eye-v.p,v.n));
  }
  for(auto g:portals)r.draw(*g);
  tunnels.draw(r);
  if(!below){
   ferries.draw(r,crowd);
   ozoneBar.render(r,crowd);
   if(ozone::inside(c.eye)){
    r.streetRain=ozone::terrace(c.eye);
    r.covered=ozone::sheltered(c.eye);
   }
  }
 }
};
