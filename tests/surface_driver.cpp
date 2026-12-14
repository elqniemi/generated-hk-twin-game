#include "surface_driver.hpp"
#include "surface_audio.hpp"
#include "surface_ride.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
struct Run {
 City city;
 Walker walker;
 SurfaceDriver driver;
 float time=4;
 Run(const string&id,int from=0){
  int i=surface::index(id);require(i>=0,"missing "+id);
  driver.start(i,from,walker);
 }
 ~Run(){roadflow::clearPlayer();}
 void step(float fwd,float turn=0,float dt=.1f,bool hold=false){
  Controls keys;keys.fwd=fwd;keys.strafe=turn;keys.jump=hold;
  time+=dt;driver.tick(city,walker,keys,dt,time);
  require(driver.p==walker.p&&abs(driver.speed)<24.f,"invalid driver pose");
 }
};
void drive(const string&id){
 Run run(id);
 auto&d=run.driver;auto&line=d.line();
 require(d.active&&d.atStop()==0&&d.speed==0&&d.next==0,id+" initial state");
 require(d.toggleDoors(),id+" at boarding point");
 for(int i=0;i<12;i++)run.step(1);
 require(d.doors==1&&d.speed==0&&d.s==0,id+" open door interlock");
 require(d.toggleDoors(),id+" close doors");
 for(int i=0;i<5;i++)run.step(1);
 require(d.doors>0&&d.speed==0,id+" closing interlock");
 for(int i=0;i<33;i++)run.step(1);
 require(d.speed>2.f&&d.s>3&&d.next==1&&!d.toggleDoors(),id+" launch and lock");
 auto hull=d.body();
 auto traffic=roadflow::response::world.car;
 require(traffic.halfLength==hull.halfLength&&traffic.halfWidth==hull.halfWidth,id+" player traffic dimensions");
 if(!d.bus()){
  for(int i=0;i<5;i++)run.step(1,1);
  require(!d.manual&&distance(d.p,line.pos(d.s))<.001f&&dot(d.dir,line.dir(d.s))>.999f,id+" rails constrain steering");
 }
 // Brake with ordinary driver inputs, open the doors and then depart.
 float target=line.stops[1].s;
 // Allow for a complete signal cycle behind each of the first two
 // queues on the Star Ferry departure, as well as the actual drive.
 for(int i=0;i<2600;i++){
  float remain=target-d.s;
  if(remain<3.f&&d.speed<.12f)break;
  float goal=min(10.f,sqrt(max(0.f,1.31f*d.brakeRate()*(remain-1.6f))));
  run.step(clamp((goal-d.speed)*1.8f,-1.f,1.f));
 }
 require(d.atStop()==1&&abs(d.speed)<.13f&&d.toggleDoors(),id+" stop using service brake");
 for(int i=0;i<10;i++)run.step(0);
 require(d.doors==1&&d.speed==0,id+" at stop");
 Camera camera;
 for(int i=0;i<3;i++){
  d.look(.08f,.041f);d.camera(camera);
  require(abs(length(camera.dir)-1.f)<.002f&&camera.eye.y>d.p.y+.6f&&d.view==i,id+" view");
  d.cycleView();
 }
 Mesh open,closed,cab;
 surface::vehicle(open,line,d.p,d.dir,d.s,0,2,1,true);
 surface::vehicle(closed,line,d.p,d.dir,d.s,0,2);
 surface::vehicle(cab,line,d.p,d.dir,d.s,0,2,0,false,true);
 surface::controls(cab,line.kind,d.p,d.dir,d.speed,d.steer,d.power,d.doors);
 require(!open.transparent.empty()&&open.v.size()>900&&open.boxes.size()>40,id+" detailed geometry");
 bool changed=open.boxes.size()!=closed.boxes.size();
 for(size_t i=0;i<min(open.boxes.size(),closed.boxes.size());++i)
  if(distance(open.boxes[i].center,closed.boxes[i].center)>.012f)changed=true;
 require(changed&&cab.v.size()!=closed.v.size(),id+" doors or cab static");
 for(auto*m:{&cab,&open,&closed}){
  for(auto&v:m->v)require(distance(v.pos,d.p)<hull.halfLength+7,id+" invalid vertex");
  for(auto&b:m->boxes)require(distance(b.center,d.p)<hull.halfLength+7,id+" invalid box");
 }
 require(d.exit(run.city,run.walker)&&!d.active&&dist(run.walker.p,line.pos(target))>hull.halfWidth,id+" leave vehicle");
 run.driver.start(surface::index(id),int(line.stops.size())-1,run.walker);
 require(d.terminal(),id+" terminus");
 d.recover(run.walker);
 require(d.next==0&&d.s==0&&d.route==(line.reverse<0?surface::index(id):line.reverse),id+" reverse service");
}
void manual(const string&id){
 Run run(id,2);auto&d=run.driver;
 for(int i=0;i<45;i++)run.step(1);
 require(d.speed>4.f,"bus did not reach speed");
 auto v=d.dir;
 for(int i=0;i<12;i++)run.step(1,.83f,.025f);
 require(d.manual&&dot(out(v),d.dir)>.014f,id+" turn under power");
 for(int i=0;i<34;i++)run.step(0,0,.1f,true);
 require(d.speed==0,id+" parking brake");
 d.recover(run.walker);
 require(!d.manual&&d.p==d.line().pos(d.s)&&d.speed==0,id+" rejoin");
}
void queueStart(){
 // At this clock a car would normally queue inside each of these
 // stop positions. Starting a shift must first clear the bus bay.
 // At the last location a second 5B is already serving the same bay.
 for(int i:{0,1,2}){
  string id=i?"bus-5b-short-2":"gmb-13-1";
  int stop=i==2?17:2;
  Run run(id,stop);run.time=8;
  auto&d=run.driver;
  auto start=d.p,dir=d.dir;
  for(int i=0;i<90;i++)run.step(-1,i<12?.117f:0.f,1.f/60);
  require(d.manual&&d.speed<-.1f&&dot(start-d.p,dir)>.08f,id+" pinned in queue");
  require(!d.toggleDoors(),id+" unlocked doors in reverse");
  for(int i=0;i<60;i++)run.step(0,0,1.f/60,true);
  require(d.speed==0&&d.toggleDoors(),id+" cannot open after reversing");
  d.recover(run.walker);
  require(d.atStop()==stop&&!d.manual,id+" failed to recover at queue");
 }
}
void traverse(const string&id){
 Run run(id);
 auto&d=run.driver;
 auto&rt=d.line();
 // Hold the accelerator through all intermediate stops. The controller
 // alone must slow for turns and bring the vehicle to rest at the end.
 const float dt=1.f/60;
 Controls in;in.fwd=1;
 float peak=0;
 for(int i=0;i<int(rt.length*60)&&d.s<rt.length;i++){
  float start=d.speed;
  d.traction(in,dt);
  peak=max(peak,d.speed);
  require(d.speed<=d.guideSpeed()+.001f&&d.speed>=0,id+" exceeded curve limit");
  require(start-d.speed<d.brakeRate()*dt*1.35f+.016f,id+" abrupt braking");
  d.followLine(.5f*(start+d.speed)*dt,dt);
 }
 require(d.s==rt.length&&d.speed==0&&peak>4.f,id+" did not reach terminus");
 if(!d.bus())return;
 // Match the rounded footprint and the deck selection used when the
 // player takes over, including the stations above Nathan Road.
 auto body=d.body();
 for(float s=0;s<rt.length;s+=.5f){
  auto p=rt.pos(s),dir=unit(horiz(rt.dir(s)));
  d.streets.collect(p,27);
  bool deck=p.y>db.ground(p)+.31f;
  if(!d.streets.support(p,dir,deck,.56f).valid||d.streets.occupied(p,body.height)||
     d.streets.contact(p,dir,0,false,deck,body).depth>0)
   throw std::runtime_error(id+" blocked at "+to_string(s)+" m");
 }
}
void impact(){
 Run run("gmb-27m-1");
 auto&d=run.driver;
 vec3 lamp{1487.74f,0,4253.7f};
 d.manual=true;d.dir=forward(1.16f);d.p=lamp-d.dir*7.9f;
 d.streets.collect(d.p,27);d.p.y=d.streets.ground(d.p);
 d.deck=false;d.speed=16;
 for(int i=0;i<60&&!run.city.damage.broken(lamp,streets::Lamp);i++)run.step(0,0,1.f/60.f);
 require(run.city.damage.broken(lamp,streets::Lamp)&&d.impact>.02f&&d.clatter>0&&d.speed>1.f,"manual minibus failed to break a lamp");
 for(int i=0;i<42;i++)run.step(0,0,.1f,true);
 require(run.city.damage.moving.empty(),"minibus debris did not settle");
}
void following(){
 Run run("bus-2-1");
 auto&d=run.driver;
 auto&rt=d.line();
 float target=48.f;
 auto tail=rt.pos(target),ahead=rt.dir(target);
 auto&cars=d.streets.cars;
 cars.push_back({tail+ahead,tail+ahead*4.f,vec3(0),1.f,1,1,0});
 float blocked=d.followingSpeed();
 require(blocked>0&&blocked<18,"queue on route");
 cars.front().velocity=ahead*8.f;
 require(d.followingSpeed()>blocked,"moving leader");
 cars.front().velocity={};
 std::swap(cars.front().a,cars.front().b);
 require(d.followingSpeed()>20,"yielded to opposing traffic");
 std::swap(cars.front().a,cars.front().b);
 for(auto offset:{Y*5.f,out(ahead)*3.3f}){
  auto saved=cars.front();
  cars.front().a+=offset;cars.front().b+=offset;
  require(d.followingSpeed()>20,"yielded to a different lane or deck");
  cars.front()=saved;
 }
 Controls in;in.fwd=1;
 d.speed=9;
 for(int i=0;i<1200;i++){
  if(i%12==0)d.trafficLimit=d.followingSpeed();
  float start=d.speed;d.traction(in,1.f/120);
  d.followLine((d.speed+start)/240,1.f/120);
 }
 float gap=target-d.s-d.body().halfLength;
 require(d.speed<.01f&&gap>1&&gap<2.1f,"guided bus failed to stop behind traffic");
}
void services(){
 require(surface::overlap(-10.f*X,10.f*X,-6.f*Z,6.f*Z,2.4f),"crossing vehicles");
 require(!surface::overlap(-10.f*X,10.f*X,6.f*Y-6.f*Z,6.f*Y+6.f*Z,2.4f),"grade separation");
 for(string id:{"tram-kt-skw-1","lrt-761p-1","gmb-27m-1","bus-2-1"}){
  int i=surface::index(id);auto&line=surface::routes[i];
  driving_detail::Streets world;
  bool checked=false;
  for(float elapsed=20.f;elapsed<line.duration();elapsed+=9.f){
   auto st=line.state(elapsed);if(st.speed<2.f)continue;
   auto p=line.pos(st.s),d=unit(horiz(line.dir(st.s)));
   float t=line.phase+elapsed;
   world.traffic(p,t);
   auto match=[&](auto&car){return car.service==i&&abs(car.travel-st.s)<.04f;};
   auto it=std::find_if(world.cars.begin(),world.cars.end(),match);
   if(it==world.cars.end())continue;
   auto hit=world.contact(p,d);
   require(hit.depth>0&&abs(length(hit.velocity)-st.speed)<.02f,id+" timetable contact velocity");
   require(world.contact(p+Y*6.f,d).velocity==vec3(0),id+" contact at wrong level");
   vector<driving_detail::Traffic> reflected;
   world.sampleTraffic(reflected,p,t,62.f);
   require(std::any_of(reflected.begin(),reflected.end(),match),id+" mirror missing service");
   world.traffic(p,t,22.f,i);
   require(std::none_of(world.cars.begin(),world.cars.end(),match),id+" driver's duplicate");
   checked=true;break;
  }
  require(checked,id+" missing service in traffic");
 }
}
void sound(){
 Run run("tram-kt-skw-1");
 hk_sound::SurfaceAudio audio;
 surface::Passenger ride;
 vector<float> dst(48000);
 run.driver.speed=3;run.driver.power=1;
 audio.update(run.driver,ride);audio.mix(dst.data(),24000);
 float peak=0;
 for(auto v:dst){
  require(std::isfinite(v)&&abs(v)<=1,"non-finite sample");peak=max(peak,abs(v));
 }
 require(peak>.048f,"tram sound");
 ride.active=true;ride.route=surface::index("bus-2-1");ride.state.speed=9;
 run.driver.clear();audio.update(run.driver,ride);
 std::fill(dst.begin(),dst.end(),0);
 audio.mix(dst.data(),24000);
 require(*std::max_element(dst.begin(),dst.end())>.031f,"passenger bus engine");
}
void wipe(){
 using surface::Kind;
 for(auto k:{Kind::Tram,Kind::LightRail,Kind::Minibus,Kind::DoubleDecker}){
  auto w=surface::Windscreen::of(k);
  require(w.phase(13,0)==0&&w.angle(0)==w.angle(1),"dry wiper rest");
  float top=0,bottom=1e6f;
  for(int sample=0;sample<=360;++sample)for(float s:{-1.f,1.f}){
   auto a=w.angle(sample/360.f);
   auto tip=w.point(s,a,w.reach);
   require(abs(tip.x)<w.span&&tip.y<w.sill+w.height&&tip.y>w.sill,"wiper over trim");
   require(abs(tip.z-w.surface(tip.x,tip.y)-.015f)<1e-5f,"wiper lip depth");
   top=max(top,tip.y);bottom=min(bottom,tip.y);
  }
  require(top-bottom>.61f&&top>surface::dimensions(k).cabHeight,"short wipe");
  Mesh m;
  w.blades(m,{},Z,6.42f,1.f);
  require(m.boxes.size()==16,"missing blade segments");
 }
}
void grouped(){
 Run a("bus-2-1"),b("bus-2-1");
 for(int j=0;j<32;j++){
  a.step(1);
  for(int k=0;k<12;k++)b.step(1,0,1.f/120);
 }
 require(abs(a.driver.s-b.driver.s)<.003f&&abs(a.driver.speed-b.driver.speed)<.0001f,"grouped driver inputs");
}
}
int main(int argc,char**argv){
 try{
  db.init();surface::load();wipe();
  if(argc>1&&string(argv[1])=="--all"){
   int drivable=0;
   for(auto&line:surface::routes)if(line.kind!=surface::Kind::Ferry){drive(line.id);traverse(line.id);drivable++;}
   require(drivable==44,"street vehicle directions");
   std::cout<<drivable<<" directions checked\n";
  }else for(string id:{"tram-kt-skw-1","lrt-761p-1","gmb-27m-1","bus-2-1"})drive(id);
  manual("gmb-27m-1");manual("bus-2-1");queueStart();impact();following();sound();grouped();services();
  std::cout<<"Surface driving passed\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
