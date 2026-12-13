#include "exploration.hpp"
#include <chrono>
#include <iomanip>

// Headless tests with real station IDs, the loaded service table and map
// features. No GL context or audio device needed.
namespace {
using namespace hk_sound;

void require(bool condition,const char*message){
 if(!condition)throw std::runtime_error(message);
}
Scene listen(Explore&g){
 Scene s;
 g.sound.update(g,presets[g.r.weather],nature::habitat(),mobility::detail::fleet);
 require(g.sound.mailbox.receive(s),"missing scene");
 return s;
}

void wav(const string&file,const vector<int16_t>&pcm){
 std::ofstream out(file,std::ios::binary);
 auto write=[&](auto x){out.write(reinterpret_cast<const char*>(&x),sizeof(x));};
 out.write("RIFF",4);write(u32(36+pcm.size()*2));out.write("WAVEfmt ",8);
 write(u32(16));write(u16(1));write(u16(2));write(u32(hz));write(u32(hz*4));write(u16(4));write(u16(16));
 out.write("data",4);write(u32(pcm.size()*2));out.write(reinterpret_cast<const char*>(pcm.data()),pcm.size()*2);
 require(bool(out),"write example WAV");
}

void walk(Explore&g,const string&file,vec3 start,float yaw){
 auto&sound=g.sound;
 vec3 pole{};float nearest=1e6f;int offset=0;
 // Match the normal game cache after the street meshes have been baked.
 for(auto&[k,t]:g.city.tiles){
  t->buildings=db.blocks.load(k);t->survey.load(k);
  for(auto&m:t->survey.marks)if(m.layer==streets::Signal&&m.type==2&&dist(start,m.p)<nearest){
   pole=m.p;nearest=dist(start,pole);offset=abs(cosf(m.angle))>abs(sinf(m.angle))?0:27;
  }
  t->survey.discardVectors();
 }
 require(nearest<170,"no surveyed pedestrian light");
 g.player.place(db.floorPoint(pole),0);
 // A stationary listener should hear a newly streamed light immediately.
 decltype(g.city.tiles) pending;
 pending.swap(g.city.tiles);
 ++g.city.revision;
 require(listen(g).crossing==0,"signal without a loaded tile");
 g.city.tiles=std::move(pending);++g.city.revision;
 auto before=std::chrono::steady_clock::now();
 for(int i=0;i<3;i++){
  g.r.time=float(54-offset+(i==0?40:i==1?24:12));
  auto signal=listen(g);
  require(signal.crossing>.99f&&signal.crossingLight==i,"signal timing does not match shader");
 }
 double first=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-before).count();
 std::set<int> paving;
 for(auto&[k,t]:g.city.tiles){
  auto&survey=t->survey;
  for(size_t i=0;i<survey.surface.size();i++){
   int code=survey.surface[i];
   if(!code||!paving.insert(code).second)continue;
   vec3 p=survey.origin+vec3((i%survey.grid+.5f)/survey.scale,0,(i/survey.grid+.5f)/survey.scale);
   auto floor=sound.listener.underfoot(g.city,p);
   if(code==1)require(floor==Floor::Asphalt,"road pavement");
   if(code==4||code==5)require(floor==Floor::Paver,"footpath pavers");
   if(code==6)require(floor==Floor::Tile,"granite");
  }
 }
 require(paving.count(1)&&(paving.count(4)||paving.count(5)),"missing pavement survey");
 g.player.place(g.city.surfacePoint(start),yaw);
 // Enable the same seeded vehicle sampling without City::populate's GPU
 // uploads. Its proximity hint is otherwise reset to 100 for headless use.
 // At this light phase a pair of vehicles passes the entrance before
 // braking on Argyle Street. Phase 23 now tests a quiet red light.
 g.city.nearestCar=30.999f;g.r.time=6.75f;g.r.weather=3;
 constexpr int frames=hz/30,blocks=14*30;
 vector<int16_t> pcm;
 if(!file.empty())pcm.reserve(2*frames*blocks);
 float people=0,car=0,peak=0,travel=0;
 auto timer=std::chrono::steady_clock::now();
 double cost=0,slowest=0;
 for(int i=0;i<blocks;i++){
  float t=i/30.f;
  Controls in{};in.fwd=(t>1&&t<5)||(t>8&&t<12);
  g.player.yaw=yaw+PI*smoothstep(5.5f,7.5f,t);
  auto p=g.player.p;
  for(int j=0;j<4;j++)g.tick(in,1.f/120);
  travel+=dist(p,g.player.p);
  g.player.setCamera(g.r.cam);
  auto now=std::chrono::steady_clock::now();
  sound.update(g,presets[g.r.weather],nature::habitat(),mobility::detail::fleet);
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-now).count();
  cost+=ms;slowest=std::max(slowest,ms);
  array<float,frames*2> b;
  sound.generate(b.data(),frames);
  auto&s=sound.mixer.target;
  people=max(people,s.people);car=max(car,s.car);
  for(auto x:b){
   require(std::isfinite(x),"walk non-finite");
   peak=max(peak,abs(x));
   if(!file.empty())pcm.push_back(int16_t(std::lround(32767*x)));
  }
 }
 double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-timer).count();
 std::cout<<"Walk "<<travel<<" m in "<<elapsed<<" s, peak "<<peak<<", shops "<<people<<", traffic "<<car
          <<", first signal "<<first<<" ms, updates mean "<<cost/blocks<<" ms, max "<<slowest<<" ms\n";
 require(travel>4&&peak>.15f&&peak<.95f&&people>.15f&&car>.1f,"street scene or amplitudes");
 if(!file.empty())wav(file,pcm);
}

void terrain(Explore&g,const string&file){
 for(auto&place:places){
  if(place.altitude||place.floor!=-99||place.code=="train")continue;
  vec3 p=db.floorPoint({place.x,0,place.z});
  g.player.place(p,place.yaw);g.r.weather=place.weather;
  g.city.tiles.clear();
  auto c=key(p);
  for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
   Key k{c.first+x,c.second+z};
   auto t=std::make_unique<Tile>();t->k=k;t->lod=2;t->roads=db.streets.load(k);t->loops=db.traffic.load(k);
   g.city.tiles.emplace(k,std::move(t));
  }
  auto s=listen(g);
  std::cout<<place.code<<"  ground "<<p.y<<", hill "<<s.hill<<", surface "<<int(s.floor)
           <<", road "<<s.road<<", crossing "<<s.crossing<<", water "<<s.water<<'\n';
  if(place.code=="mong-kok")require(s.road>.03f&&s.rain>.6f&&s.floor==Floor::Street,"street classification");
  if(place.code=="cecil"||place.code=="braemar")require(s.hill>.45f,"mountain classification");
  if(place.code=="lugard")require(s.floor==Floor::Street,"paved viaduct");
  if(place.code=="peak")require(s.floor==Floor::Tile,"pavilion paving");
  if(place.code=="mong-kok"){
   g.player.setCamera(g.r.cam);g.city.nearestCar=1;
   float loudest=0;
   for(int i=0;i<60;i++){
    g.r.time=float(i);
    auto traffic=listen(g);
    if(traffic.car>0){
     require(traffic.carHz>43.f&&traffic.carHz<99.f,"motor frequency");
     loudest=max(loudest,traffic.car);
    }
   }
   require(loudest>.5f,"traffic missing");
   g.city.nearestCar=100;
   bool signal=false;
   for(auto&[k,t]:g.city.tiles)for(auto&f:t->roads){
    if(signal||f.k!=4||f.sub!=12||f.p.size()!=2)continue;
    auto dir=unit(horiz(f.p[1]-f.p[0]));
    auto pole=f.p[0]+out(dir)*(f.a*.5f+.45f)+dir*1.93f;
    g.player.place(db.floorPoint(pole-X*2.f),0);
    auto right=listen(g);
    g.player.yaw=PI;auto left=listen(g);
    require(right.crossing>.89f&&left.crossPan*right.crossPan<0,"crossing position or head rotation");
    signal=true;
   }
   require(signal,"no mapped signal");
   walk(g,file,p,place.yaw);
   g.city.nearestCar=100;
  }
 }
 g.player.mode=-3;
 require(listen(g).floor==Floor::Deck,"bridge");
 g.player.mode=-2;
 require(listen(g).floor==Floor::Tile,"subway");
 // Interior classification must override stale street/car information.
 for(auto&[k,t]:g.city.tiles)if(!t->roads.empty()){
  g.rooms.building=std::make_unique<Feature>(t->roads.front());break;
 }
 require(g.rooms.active(),"missing fixture");
 g.rooms.plan.use=indoor::Home;
 auto home=listen(g);g.rooms.plan.use=indoor::Mall;auto mall=listen(g);
 require(home.floor==Floor::Carpet&&home.inside==1&&mall.floor==Floor::Tile&&mall.people>home.people,"interior");
 g.rooms.reset();g.city.tiles.clear();
 const auto&ferry=mobility::detail::fleet().front();
 auto pose=ferry.sample(g.r.time+float(hash32(seed^852u)%3600));
 g.player.place(pose.p-X*3.f+Y*6.f,0);g.player.flying=true;
 auto harbour=listen(g);
 require(harbour.boat>.9f&&harbour.boatPan>0&&harbour.boatHz>0,"boat tracking");
}

void concourse(Explore&g){
 auto id=db.ids.at("MOK");
 auto&m=g.city.stations.emplace_back(std::make_unique<Metro>());
 m->load(id,false);
 int gates=0,escalators=0;
 for(auto&f:m->survey.fixtures)if(f.sub==2){
  g.player.place((f.p.at(0)+f.p.at(1))*.5f,0,id);
  require(listen(g).gate>.99f,"fare gate not located");
  ++gates;
 }
 for(auto f:m->ramps)if(f->sub==8){
  g.player.place((f->p.at(0)+f->p.at(1))*.5f,0,id);
  auto s=listen(g);
  require(s.floor==Floor::Deck&&s.escalator>.99f,"escalator location or tread");
  ++escalators;
 }
 std::cout<<"Mong Kok, "<<gates<<" gate rows and "<<escalators<<" escalators\n";
 require(gates>0&&escalators>0,"missing surveyed fixtures");
 g.city.stations.clear();
}

// Use the schedule culling from Railway::prepare without drawing any meshes.
void traffic(Railway&rail,vec3 p){
 rail.active.clear();
 for(auto&line:rail.services){
  int first=int(ceil((rail.clock-line.offset-line.total)/line.period));
  int last=int(floor((rail.clock-line.offset)/line.period));
  for(int n=first;n<=last;n++){
   auto t=line.state(rail.clock,n);
   if(t.line<0)continue;
   auto q=line.pos(t.s);
   if(dist(q,p)<325&&abs(q.y-p.y)<64)rail.active.push_back(t);
  }
 }
}

void stations(Explore&g){
 int legs=0,terminals=0,viaducts=0,passes=0,curves=0;
 std::set<int> ids;
 auto&rail=g.rail;
 for(auto&svc:rail.services){
  for(int j=0;j<int(svc.stops.size());j++){
   auto&a=svc.stops[j];
   rail.riding=-1;rail.meet({svc.id,j},-10);
   auto t=svc.state(rail.clock,0);
   g.player.place(a.pad,0,a.station);
   rail.active={t};
   auto platform=listen(g);
   require(platform.line==svc.id&&platform.stop==j&&platform.train>.6f,"missed platform train");
   g.ride(t);
   auto at=listen(g);g.sound.mixer.update(at,g.sound.speech);
   require(at.next==a.station&&at.floor==Floor::Vinyl&&at.open>.99f,"wrong onboard scene");
   // The door stays on its real platform side when we turn around.
   g.player.yaw=yawOf(svc.dir(t.s));
   rail.alongCar=0;rail.lateral=t.side*.6f;
   auto facing=listen(g);
   g.player.yaw+=PI;auto reverse=listen(g);
   require(facing.doorPan*t.side>.6f&&reverse.doorPan*t.side<-.6f,"door bearing");
   rail.alongCar=6.48f;rail.lateral=t.side*-.65f;
   auto seat=listen(g);
   require(seat.doorGain<facing.doorGain&&seat.alongCar>.6f,"coach location");
   ids.insert(a.station);
   bool last=j+1==int(svc.stops.size());
   require(g.sound.mixer.saidDoors!=last,"door warning at terminus or missing at station");
   if(last){
    rail.tick(40);
    auto held=listen(g);
    require(held.last&&held.open>.99f,"closed at terminus");
    ++terminals;continue;
   }
   auto&next=svc.stops[j+1];
   rail.clock=svc.offset+a.depart+4;
   rail.tick(0);auto after=listen(g);
   require(after.next==next.station&&after.stop==-1&&after.accel>.55f&&after.trainPitch==at.trainPitch,
           "wrong departing station, acceleration or motor identity");
   g.sound.mixer.update(after,g.sound.speech);
   auto&pa=g.sound.mixer.pa;
   require(pa.playing()&&!pa.warning&&pa.parts[1].offset==g.sound.speech.names[next.station].hk.offset,"wrong PA announcement");
   pa.tick(g.sound.speech);int delay=pa.wait;
   g.sound.mixer.update(after,g.sound.speech);
   require(pa.wait==delay,"repeated announcement");
   rail.clock=svc.offset+(a.depart+next.arrive)*.5;
   rail.tick(0);g.coach({},0);traffic(rail,g.player.p);
   auto mid=listen(g);
   viaducts+=mid.bridge>.5f;curves+=abs(mid.bend)>.06f;
   if(mid.pass>.04f){
    ++passes;
    require(mid.relativeSpeed>3&&abs(mid.passPan)<=1.0001f,"passing train motion");
   }
   rail.clock=svc.offset+next.arrive-3;
   rail.tick(0);auto approach=listen(g);
   require(approach.accel<-.55f&&approach.next==next.station,"missing brake");
   ++legs;
  }
 }
 require(ids.size()==db.stations.size(),"missing station IDs");
 std::cout<<ids.size()<<" stations, "<<legs<<" departures, "<<terminals<<" held termini\n";
 std::cout<<"Midpoints, "<<viaducts<<" viaducts, "<<curves<<" curves, "<<passes<<" passing trains\n";
 require(viaducts&&curves&&passes,"track features or adjacent trains missing");
}

void rideExample(Explore&g,const string&file){
 auto&rail=g.rail;
 int id=db.ids.at("MOK");
 for(auto ref:rail.departures[id]){
  auto&line=rail.services[ref.line];auto&stop=line.stops[ref.index];
  if(line.line!="TWL"||stop.number!="2")continue;
  Sound sound;
  require(sound.speech.load("data/sound.hk",db.stations),"missing PA");
  rail.meet(ref,6);rail.riding=-1;g.player.place(stop.pad,0,id);g.r.cam.interior=1;
  g.r.weather=0;
  constexpr int frames=hz/30;
  int blocks=int((line.stops.at(ref.index+1).arrive-stop.arrive+10)*30);
  double sum=0;float peak=0;int warnings=0,announcements=0;
  vector<int16_t> pcm;
  if(!file.empty())pcm.reserve(2*frames*blocks);
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<blocks;i++){
   auto t=line.state(rail.clock,0);
   if(i==9*30)g.ride(t);
   if(g.riding())g.coach({},0);
   traffic(rail,g.player.p);
   sound.update(g,presets[0],nature::habitat());
   bool warning=sound.mixer.saidDoors,announced=sound.mixer.saidNext;
   array<float,frames*2> b;
   sound.generate(b.data(),frames);
   if(sound.mixer.saidDoors&&!warning)++warnings;
   if(sound.mixer.saidNext&&!announced)++announcements;
   for(float v:b){
    require(std::isfinite(v),"non-finite sample");
    sum+=v*v;peak=max(peak,abs(v));
    if(!file.empty())pcm.push_back(int16_t(std::lround(32767*v)));
   }
   rail.tick(1.f/30);
  }
  auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  std::cout<<"MOK to "<<db.stations[line.stops[ref.index+1].station].en<<", "<<blocks/30.f<<" s in "<<elapsed
           <<" s, peak "<<peak<<", RMS "<<std::sqrt(sum/(frames*2*blocks))<<", door warnings "<<warnings
           <<", announcements "<<announcements<<'\n';
  require(warnings==1&&announcements==1&&peak<.95f,"ride timing or headroom");
  if(!file.empty())wav(file,pcm);
  return;
 }
 throw std::runtime_error("MOK TWL 2 missing");
}
} // namespace

int main(int argc,char**argv){
 try{
  std::cout<<std::fixed<<std::setprecision(4);
  Explore g;g.init();
  auto&bank=g.sound.speech;
  require(bank.load("data/sound.hk",db.stations),"PA pack failed");
  terrain(g,argc>1?string(argv[1])+"walk.wav":"");
  concourse(g);
  auto wrong=db.stations;std::swap(wrong[0],wrong[1]);
  SpeechBank other;
  require(!other.load("data/sound.hk",wrong)&&!other.load("data/missing-sound.hk",db.stations),"unsafe fallback");
  stations(g);
  rideExample(g,argc>1?string(argv[1])+"ride.wav":"");
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
