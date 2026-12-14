#pragma once
#include "macchina_layout.hpp"
#include "pavement.hpp"
#include "hillside.hpp"
#include "traffic.hpp"
#include <atomic>

// Defined by navigation.hpp and ambient.hpp. Keep the audio-only entry
// point independent of the renderer and usable in standalone tests.
bool insidePoly(const vector<vec3>&poly,vec3 p);
vec3 along(const vector<vec3>&path,float offset,float total,vec3&dir);

namespace hk_sound {
// A value copy. Neither the SDL callback nor the browser mixer may follow
// pointers into streamed tiles, coach meshes, stations or the global RNG.
enum class Floor { Street, Tile, Deck, Earth, Carpet, Vinyl, Paver, Asphalt };
struct Scene {
 u32 world=852;
 Floor floor=Floor::Street;
 float rightX=1,rightZ=0;
 float rain=0,wet=0,day=1,inside=0,hill=0,water=0,wind=0;
 float boat=0,boatPan=0,boatHz=0,wake=0;
 float road=0,roadPan=0,car=0,carPan=0,carHz=0,bus=0;
 float people=0,peoplePan=0,crossing=0,crossPan=0;
 float station=0,pace=0,skid=0;
 float impact=0,clatter=0;
 float gate=0,gatePan=0,escalator=0,escalatorPan=0;
 float train=0,speed=0,accel=0,bend=0,trainPan=0,doorPan=0,open=0;
 float doorGain=1,trainPitch=1,trackSide=1,trackFront=0,alongCar=0;
 float bridge=0,pass=0,passPan=0,relativeSpeed=0;
 float remaining=0;
 int line=-1,run=0,stop=-1,next=-1,crossingLight=0;
 bool aboard=false,last=false,express=false;
};

// Single producer and single consumer. Each owns one slot, and only the
// third (the mailbox) changes hands. A fast producer can replace an unread
// update, but can never write the frame being read or block the callback.
class Mailbox {
 static_assert(std::atomic<unsigned>::is_always_lock_free);
 Scene slots[3]{};
 unsigned write=1,read=2;
 static constexpr unsigned fresh=4;
 std::atomic<unsigned> middle{0};
public:
 void publish(const Scene&s){
  slots[write]=s;
  write=middle.exchange(write|fresh,std::memory_order_acq_rel)&3u;
 }
 bool receive(Scene&s){
  if(!(middle.load(std::memory_order_acquire)&fresh))return false;
  read=middle.exchange(read,std::memory_order_acq_rel)&3u;
  s=slots[read];return true;
 }
};

inline float nearLevel(float metres,float radius){return clamp(1.f-metres/radius,0.f,1.f);}
inline float panOf(vec3 delta,vec3 right){return dot(horiz(delta),right)/max(1.5f,length(delta));}

// Runs only on the game thread, after City::populate and Railway::prepare.
// Walk the small set of loaded features rather than opening map chunks.
struct Listener {
 struct Signal {vec3 p;int offset;};
 std::map<Key,vector<Signal>> signals;
 vec3 previous{1e6f},signal{},lane{},shops{};
 float crossing=0,road=0,green=0,shore=0,busy=0;
 unsigned revision=0,damageRevision=0;
 int offset=-1;
 Floor surface=Floor::Street;

 // The city releases its vector artwork once each tile reaches the GPU.
 // Reuse the game's resident pack and parser on first approach. Keep just
 // pedestrian heads and the cycle offset from streets::Post::signal.
 const vector<Signal>&pedestrianLights(Key k){
  auto [it,first]=signals.try_emplace(k);
  if(first){
   streets::Map tile;tile.load(k);
   for(const auto&m:tile.marks)if(m.layer==streets::Signal&&m.type==2){
    bool alongX=abs(cosf(m.angle))>abs(sinf(m.angle));
    it->second.push_back({m.p,alongX?0:27});
   }
  }
  return it->second;
 }
 template<class CityType>
 Floor underfoot(const CityType&city,vec3 p)const{
  auto it=city.tiles.find(key(p));
  if(it==city.tiles.end())return surface;
  // Match tools/streetscape.py's Highways Department pavement classes.
  switch(it->second->survey.atPoint(p)){
   case 1:case 8:case 10:return Floor::Asphalt;
   case 4:case 5:case 7:return Floor::Paver;
   case 6:return Floor::Tile;
   case 2:case 3:case 9:return Floor::Street;
   default:return surface;
  }
 }

 template<class CityType,class Habitat>
 void surroundings(const CityType&city,const Habitat&habitat,vec3 p){
  // A tile can finish streaming while the listener stands still.
  if(revision==city.revision&&damageRevision==city.damage.revision&&distance(previous,p)<.65f)return;
  damageRevision=city.damage.revision;
  revision=city.revision;
  previous=p;surface=Floor::Street;green=shore=road=crossing=busy=0;
  signal=lane=shops=p;offset=-1;
  float best=1e6f;
  bool earth=false;
  for(const auto&[k,t]:city.tiles){
   if(t->lod<1||dist(center(k),p)>151.f)continue;
   if(t->survey.counts[streets::Signal]&&dist(center(k),p)<134.f){
    for(auto light:pedestrianLights(k)){
     if(city.damage.broken(light.p,streets::Signal))continue;
     float gain=nearLevel(dist(light.p,p),20.f);
     if(gain>0&&(offset<0||gain>crossing)){
      crossing=gain;signal=light.p;offset=light.offset;
     }
    }
   }
   // The nearest drawn pedestrian can disappear on a turn of the head.
   // Leave a bed of chatter at mapped shopfronts, including those behind us.
   for(const auto&f:t->buildings)if(!f.shops.empty()&&abs(f.a-p.y)<6.f){
    for(const auto&shop:f.shops)if(shop.edge<f.p.size()){
     vec3 q=mix(f.p[shop.edge],f.p[(shop.edge+1)%f.p.size()],shop.t);
     float weight=nearLevel(dist(q,p),20.f);
     if(weight==0)continue;
     busy+=weight;
     shops=mix(shops,q,weight/busy);
    }
   }
   for(const auto&f:t->roads){
    if(offset<0&&f.k==4&&f.sub==12&&f.p.size()==2){
     // Same two poles as terrain.hpp's signalled pedestrian crossing.
     auto d=unit(horiz(f.p[1]-f.p[0]));
     vec3 offset=out(d)*(f.a*.5f+.45f)+d*1.93f;
     for(float side:{-1.f,1.f}){
      vec3 q=f.p[0]+offset*side;float gain=nearLevel(dist(q,p),20.f);
      if(gain>crossing){crossing=gain;signal=q;}
     }
    }
    if(f.k==4&&f.sub==10)green=max(green,.32f*nearLevel(dist(f.p[0],p),16.f));
    if(f.k==5&&f.sub==1&&insidePoly(f.p,p))green=1;
    if(f.k!=2||(f.flags&64))continue;
    auto trail=habitat.ways.find(f.id);
    bool mapped=trail!=habitat.ways.end()&&(f.sub==7||f.sub==8);
    if((f.flags&32)&&!mapped)continue;
    for(size_t j=1;j<f.p.size();j++){
     vec3 q=foot(p,f.p[j-1],f.p[j]);float d=dist(q,p);
     if(mapped)green=max(green,nearLevel(d,30.f));
     if(d<best&&d<max(.57f,f.a*.5f)){
      best=d;earth=mapped&&trail->second==1;
     }
     if(f.sub>6)continue;
     float gain=nearLevel(max(0.f,d-f.a*.5f),36.f)*(f.sub<=3?1.f:f.sub<=5?.7f:.32f);
     if(gain>road){lane=q;road=gain;}
    }
   }
  }
  if(earth||(best>1e5f&&(green>.74f||p.y>110.f)))surface=Floor::Earth;
  // The actual stone apron of the Lions Pavilion in nature_peak.hpp
  // is built at terrain height, separately from the footway network.
  if(p.x>-1436&&p.x<-1410&&p.z>5314.9f&&p.z<5325)surface=Floor::Tile;
  // Sample the already cached height grid only at ground level. The sea
  // plane is at y=.69. Deep station floors never enter this code path.
  if(p.y<12.f&&p.y>-.6f){
   for(auto d:{X,-X,Z,-Z})for(float r:{9.f,25.f,48.f}){
    if(db.ground(p+d*r)<.5f){shore+=.25f;break;}
   }
  }
 }

 // Resolve the closest sounding vehicle independently of the view frustum.
 // Match the seeded clocks in City::populate. Duplicate tiles can only
 // yield an equal distance and never add another engine to the mix.
 template<class Game>
 void traffic(Scene&s,const Game&game,vec3 right)const{
  if(game.city.nearestCar>=31)return;
  auto eye=game.r.cam.eye;
  float best=31.f;
  for(const auto&[k,t]:game.city.tiles){
   if(t->lod!=2||dist(center(k),eye)>=231)continue;
   for(const auto&loop:t->loops){
    if(loop.a<=0||loop.p.size()<2)continue;
    roadflow::vehicles(loop,game.r.time,[&](const roadflow::Car &car,roadflow::Motion motion,float at){
     vec3 dir=X;
     const float speed=motion.speed;
     auto p=along(loop.p,at,loop.a,dir);
     if(dist(p,eye)>=best)return;
     vec3 delta=db.floorPoint(p,.074f)-eye;
     float d=length(delta);
     if(d>=best)return;
     best=d;
     s.car=nearLevel(d,31.f);s.carPan=panOf(delta,right);
     s.bus=car.type==2?1.f:car.type==3?.58f:0.f;
     float radial=dot(dir,unit(delta))*speed;
     s.carHz=(49.f+speed*3.1f+float(car.id%17)-s.bus*19.f)*343.f/(343.f+radial);
    });
    if(best<=game.city.nearestCar)return;
   }
  }
 }

 template<class Game,class Fleet>
 void harbour(Scene&s,const Game&game,Fleet fleet)const{
  vec3 p=game.player.p;
  if(p.y>92||p.y<-.9f||game.rooms.active()||s.aboard||game.player.indoors())return;
  float clock=std::fmod(game.r.time,3600.f)+float(hash32(s.world^852u)%3600);
  vec3 right=forward(game.player.yaw+PI*.5f);
  for(const auto&v:fleet()){
   if(len2(p-clamp(p,v.lo,v.hi))>sq(320.f))continue;
   auto pose=v.sample(clock);
   float d=distance(pose.p,p);
   float level=nearLevel(d,320.f)*nearLevel(d,420.f);
   if(level<=s.boat)continue;
   s.boat=level;s.boatPan=panOf(pose.p-p,right);
   s.wake=min(1.f,abs(pose.speed)*.105f);
   s.boatHz=37+int(v.kind)*2.5f+abs(pose.speed)*2.28f;
  }
 }

 // Match the same surveyed openings and escalators as Metro::fittings
 // and fitout::flight. Suppress sources one floor directly above the player.
 template<class CityType>
 void concourse(Scene&s,const CityType&city,int id,vec3 p,vec3 right)const{
  for(auto&m:city.stations)if(m->id==id){
   for(const auto&f:m->survey.fixtures)if(f.sub==2&&f.p.size()>=2){
    auto delta=foot(p,f.p[0],f.p[1])-p;
    float level=nearLevel(length(delta)+abs(delta.y)*5,17.f);
    if(level>s.gate){s.gate=level;s.gatePan=panOf(delta,right);}
   }
   for(auto f:m->ramps)if(f->sub==8&&f->p.size()>=2){
    auto delta=foot(p,f->p[0],f->p[1])-p;
    float level=nearLevel(length(delta)+abs(delta.y)*3,12.f);
    if(level>s.escalator){s.escalator=level;s.escalatorPan=panOf(delta,right);}
    if(abs(delta.y)<.31f&&length(horiz(delta))<f->a*.48f)s.floor=Floor::Deck;
   }
   return;
  }
 }

 template<class Line>
 float nearestArc(const Line&svc,float s,vec3 p)const{
  // The head of a long train can be far beyond the listener. Project the
  // listener onto the consist and test a nearby point on the curved track.
  return s+clamp(dot(p-svc.pos(s),svc.dir(s)),float(-svc.cars/2*22-10),
                 float((svc.cars-1-svc.cars/2)*22+10));
 }

 template<class RailwayType>
 void passing(Scene&s,const RailwayType&rail,vec3 p,vec3 right,float arc)const{
  const auto&own=rail.services[s.line];
  auto velocity=own.dir(arc)*s.speed;
  // A train on a neighbouring viaduct or running beside us in the open
  // is much louder than one behind the wall of an adjacent bore.
  for(const auto&t:rail.active){
   if(t.line==s.line&&t.run==s.run)continue;
   const auto&svc=rail.services[t.line];
   vec3 mid=svc.pos(t.s);
   if(abs(mid.y-p.y)>7||dist(mid,p)>svc.cars*11+35)continue;
   float at=nearestArc(svc,t.s,p);
   auto delta=svc.pos(at)-p;
   float speed=length(velocity-svc.dir(at)*t.speed);
   float level=nearLevel(length(delta)+abs(delta.y)*3,29.f)*smoothstep(3.f,15.f,speed);
   if(s.stop<0&&(own.inTunnel(arc)||svc.inTunnel(at)))level*=.19f;
   if(level>s.pass){
    s.pass=level;s.passPan=panOf(delta,right);s.relativeSpeed=speed;
   }
  }
 }

 template<class Game,class TrainType>
 void train(Scene&s,const Game&game,const TrainType&t,float arc,vec3 right,vec3 delta){
  const auto&svc=game.rail.services[t.line];
  s.line=t.line;s.run=t.run;s.stop=t.stop;s.remaining=t.remaining;
  s.next=svc.stops[t.next].station;
  s.last=t.stop==int(svc.stops.size())-1;
  s.speed=t.speed;s.open=t.open;
  const auto&sample=svc.path[svc.segment(arc)];
  s.bridge=sample.has(sample.Bridge)&&!svc.inTunnel(arc)?1.f:0.f;
  if(t.stop<0&&t.next>0){
   // The timetable also decelerates at speed restrictions between stops.
   float before=svc.state(game.rail.clock-.25f,t.run).speed;
   float after=svc.state(game.rail.clock+.25f,t.run).speed;
   s.accel=clamp((after-before)/(.5f*svc.acceleration),-1.f,1.f);
  }
  // Estimate signed curvature over a bogie-to-bogie baseline. Suppress
  // small digitisation kinks and the clipped tangents at each end.
  if(arc>13.f&&arc<svc.path.back().s-13.f){
   auto a=svc.dir(arc-11),b=svc.dir(arc+11);
   float turn=dot(out(a),b);
   s.bend=smoothstep(.018f,.114f,abs(turn))*(turn<0?-1.f:1.f);
  }
  auto axis=svc.dir(arc),side=out(axis);
  s.trackSide=dot(side,right);s.trackFront=dot(axis,right);
  // Small stable differences between sets, with a Doppler shift heard
  // from outside. The movement rate still controls the axle spacing.
  u32 id=hash32(u32(t.line))^hash32(u32(t.run)+718u);
  s.trainPitch=.975f+.05f*float(id&255u)/255.f;
  if(s.aboard){
   // Five door pairs per car, with the same offsets as Railway::prepare.
   float z=game.rail.alongCar;
   float door=clamp(round(z/4.32f),-2.f,2.f)*4.32f;
   vec3 d=side*(1.72f*t.side-game.rail.lateral)+axis*(door-z);
   s.doorPan=panOf(d,right);
   s.doorGain=.69f+.47f*nearLevel(length(d),4.2f);
   s.alongCar=clamp(z/9.f,-1.f,1.f);
  }else{
   s.trainPan=panOf(delta,right);
   s.doorPan=panOf(delta+side*(1.72f*t.side),right);
   float radial=t.speed*dot(axis,unit(delta));
   s.trainPitch*=343.f/(343.f+radial);
  }
 }

 template<class Game,class WeatherType,class Habitat>
 Scene map(const Game&game,const WeatherType&w,const Habitat&habitat){
  Scene s;
  const auto&pl=game.player;const auto&rail=game.rail;
  auto p=pl.p,right=forward(pl.yaw+PI*.5f);
  s.rightX=right.x;s.rightZ=right.z;
  s.world=seed;s.day=w.day;s.aboard=game.riding();
  s.inside=game.r.cam.interior;
  s.pace=pl.flying?0.f:length(pl.v);
  s.skid=pl.slide>0?min(1.f,s.pace*.16f):0.f;
  if(!s.aboard&&!game.rooms.active()&&pl.mode==-1&&(macchina::inside(pl.p)||game.city.stores.inside(pl.p))){
   s.inside=.89f;s.floor=Floor::Tile;s.people=.39f;s.rain=w.rain*.112f;
   return s;
  }
  if(game.rooms.active()){
   s.inside=1;
   // indoor::Plan stores its Use as int. Keep this header independent of GL scenes.
   enum {Home=1, Office=2, Mall=3, Hotel=4, Store=8};
   int use=game.rooms.plan.use;
   s.floor=(use==Office||use==Hotel||use==Home)
           ?Floor::Carpet:Floor::Tile;
   s.people=(use==Mall?.57f:use==Store?.28f:.04f);
   s.rain=w.rain*.055f;
   return s;
  }
  if(s.aboard){
   const auto&t=rail.onboard;
   s.express=rail.express;s.train=1;s.floor=Floor::Vinyl;
   float arc=rail.carS(rail.services[t.line],t,rail.currentCar);
   train(s,game,t,arc,right,{});
   passing(s,rail,p,right,arc);
   s.station=t.open*.57f;s.people=.15f+.32f*t.open;
   s.rain=w.rain*(1-s.inside)*.17f;
   return s;
  }
  if(pl.flying){
   s.wind=1;s.rain=w.rain*(1-s.inside);
   if(p.y<85.f&&db.ground(p)<.5f)s.water=nearLevel(p.y,85.f);
   return s;
  }
  s.station=pl.mode>=0?1.f:pl.mode==-2?.34f:0.f;
  s.rain=w.rain*(1-s.inside)*(1-.68f*s.station);
  s.wet=w.wet*(1-s.inside)*(1-s.station);
  s.people=nearLevel(game.city.nearestPerson,18.f);
  if(pl.indoors()){
   s.floor=Floor::Tile;
   s.people=max(s.people*.67f,s.station*.41f);
   if(pl.mode>=0)concourse(s,game.city,pl.mode,p,right);
  }else{
   surroundings(game.city,habitat,p);
   if(hillside::direction&&hillside::nearby(p))for(auto&m:hillside::line().machines){
    auto delta=m.point(clamp(m.along(p),0.f,m.run))-p;
    float level=nearLevel(length(delta)+abs(delta.y)*3,12.f);
    if(level>s.escalator){s.escalator=level;s.escalatorPan=panOf(delta,right);}
   }
   s.floor=pl.mode==-3?Floor::Deck:pl.mode==-4?Floor::Asphalt:underfoot(game.city,p);
   s.hill=max(green,smoothstep(42.f,165.f,p.y))*(1-.63f*road);
   s.water=shore;
   s.wind=smoothstep(28.f,295.f,p.y);
   float activity=min(.63f,busy*.16f)*(.52f+.48f*smoothstep(.03f,.17f,s.day));
   s.people=max(s.people,activity);
   s.peoplePan=panOf(horiz(shops-p),right)*activity;
   s.crossing=pl.mode==-1?crossing:0;s.crossPan=panOf(horiz(signal-p),right);
   if(offset>=0){
    // Both lite.frag and world.frag use the same illustrative 54 s cycle.
    float t=mod(game.r.time+float(offset),54.f);
    s.crossingLight=t<23.f?2:t<26.f?1:0;
   }
   s.roadPan=panOf(horiz(lane-p),right);
   traffic(s,game,right);
   s.road=max(s.car,max(road*.47f,nearLevel(game.city.nearestCar,31.f)));
  }
  if(pl.mode==-2)return s;
  for(const auto&t:rail.active){
   const auto&svc=rail.services[t.line];
   vec3 mid=svc.pos(t.s);
   if(abs(mid.y-p.y)>19||dist(mid,p)>svc.cars*11+96)continue;
   float arc=nearestArc(svc,t.s,p);
   auto delta=svc.pos(arc)-p;
   if(abs(delta.y)>(pl.mode>=0?4.7f:15.f))continue;
   if(pl.mode<0&&svc.inTunnel(arc))continue;
   float gain=nearLevel(length(delta)+abs(delta.y)*2,pl.mode>=0?62.f:88.f);
   gain*=gain;
   if(gain<=s.train)continue;
   s.train=gain;s.bend=s.accel=0;train(s,game,t,arc,right,delta);
  }
  return s;
 }
};
} // namespace hk_sound
