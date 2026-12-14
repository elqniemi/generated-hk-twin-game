#include "driving.hpp"
#include "driving_audio.hpp"

namespace {
constexpr float dt=1.f/120;
void require(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
bool finite3(vec3 p){
 return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
Walker cafe(){
 // Match the native --place macchina --enter position on the public aisle.
 Walker w;
 w.place(macchina::place({macchina::door,0,1.31f}),-2.086f);
 return w;
}
void transmission(){
 driving_detail::CarState car;
 Controls in;in.fwd=1;
 for(int k=0;k<120*15;k++)car.dynamics(in,dt,0);
 require(car.speed>56&&car.speed<72&&car.gear==6,"full-throttle gearing");
 in.fwd=-1;
 for(int k=0;k<600&&car.speed>.01f;k++)car.dynamics(in,dt,0);
 require(car.speed==0&&car.gear==1,"brake to a stop before reverse");
 for(int k=0;k<18;k++)car.dynamics(in,dt,0);
 require(car.speed==0&&car.gear==1,"reverse delay");
 for(int k=0;k<240;k++)car.dynamics(in,dt,0);
 require(car.speed<-6.f&&car.speed>=-10.f&&car.gear==-1,"held reverse");
 in.strafe=1;
 for(int k=0;k<48;k++)car.dynamics(in,dt,0);
 require(car.yaw<-.1f,"reverse steering sign");
 in.fwd=1;
 for(int k=0;k<180;k++)car.dynamics(in,dt,0);
 require(car.speed>3.f&&car.gear==1,"forward after reverse");
}
void handling(){
 driving_detail::CarState dry,wet;
 Controls in;in.fwd=1;
 for(int k=0;k<170;k++){dry.dynamics(in,dt,0);wet.dynamics(in,dt,1);}
 require(dry.speed>wet.speed+1&&wet.speed>8,"wet traction");
 auto a=dry,b=dry;
 float sliding=0;
 for(int k=0;k<70;k++){
  in.strafe=1;in.vertical=0;
  a.dynamics(in,dt,0);in.vertical=1;b.dynamics(in,dt,0);
  sliding=max(sliding,b.slip);
 }
 require(a.yaw>.22f&&a.lateral<3&&abs(a.steer)>.9f,"grip and steering");
 require(sliding>.5f&&b.speed<a.speed&&b.yaw>a.yaw,"handbrake rotation");
 in.strafe=0;in.vertical=0;
 for(int k=0;k<240;k++)b.dynamics(in,dt,0);
 require(abs(b.lateral)<.04f&&b.slip<.01f&&abs(b.yawRate)<.01f,"recovery from slide");
 driving_detail::CarState broadside;
 broadside.lateral=13;broadside.speed=.1f;broadside.dynamics({},dt,0);
 require(abs(broadside.speed)<.25f,"no propulsion from side impact");
}
void streetsAndDecks(){
 driving_detail::Streets street;
 vec3 door=macchina::place({macchina::door,0,0});
 street.collect(door,90);
 require(street.occupied(macchina::place({macchina::door,0,1.5f})),"cafe excluded");
 require(street.contact(door,macchina::depth).depth>.5f,"cafe wall");
 auto rail=macchina::place({17.f,0,-11.f});
 require(street.contact(rail,macchina::side).depth>.55f,"mapped rail");
 bool elevated=false;
 for(auto*r:street.roads){
  if(!r->deck()||r->span<3.2f||r->half<1.6f)continue;
  vec3 q=(r->a+r->b)*.5f+Y*r->lift();
  float y=street.ground(q);
  if(q.y-y<4)continue;
  auto top=street.support(q,r->d,true),under=street.support(at(q,y),r->d,false);
  require(top.valid&&top.deck&&abs(top.height-q.y)<.06f,"elevated road");
  require(!under.deck||abs(under.height-y)<.3f,"no snap to crossing flyover");
  elevated=true;break;
 }
 require(elevated,"found a real road deck");
 auto water=db.floorPoint({0,0,3000});
 street.collect(water);
 require(!street.support(water,X,false).valid,"harbour drop guard");
}
void trafficContacts(){
 driving_detail::Streets street;
 for(auto&station:db.stations){
  street.collect(station.street,64);
  street.traffic(station.street,2,58);
  for(auto&car:street.cars){
   if(length(car.velocity)<1)continue;
   vec3 d=unit(car.b-car.a),nose=car.a-d*(car.radius+2.18f);
   if(street.contact(nose,d,0,false).depth>0)continue;
   auto strike=street.contact(nose,d);
   if(distance(strike.velocity,car.velocity)>.01f)continue;
   require(strike.depth>.1f&&dot(strike.normal,d)<-.9f,"following traffic contact");
   require(street.contact(nose+Y*6.f,d).velocity==vec3(0),"traffic stays on its own level");
   vector<driving_detail::Traffic> reflected;
   street.sampleTraffic(reflected,station.street,2,58);
   require(reflected.size()==street.cars.size(),"traffic query preserves contact list");
   for(size_t j=0;j<reflected.size();j++)
    require(reflected[j].a==street.cars[j].a&&reflected[j].id==street.cars[j].id,"traffic time and identity");
   return;
  }
 }
 throw std::runtime_error("No moving city traffic");
}
void gameplay(){
 City city;
 Driving d;auto w=cafe();
 require(macchina::inside(w.p)&&!macchina::blocked(macchina::local(w.p)),"accessible exhibition aisle");
 require(d.start(city,w,2),"cafe call");
 vec3 origin=d.p;float bearing=d.yaw;
 require(dist(origin,cafe().p)<19&&dot(forward(bearing),-macchina::side)>.998f,"westbound Gloucester Road");
 bool marked=false;
 for(auto*r:d.streets.roads)
  if((r->flags&31)==17&&dot(r->d,forward(bearing))>.999f&&dist(origin,foot(origin,r->a,r->b))<.08f)marked=true;
 require(marked,"centred between the marked edges of the westbound lane");
 require(w.p==origin&&w.mode==-1&&!macchina::forecourt(w.p)&&!d.streets.occupied(origin),"street contact");
 require(d.active&&!d.parked&&d.speed==0,"initial state");
 Camera cam;
 vec3 previous{};
 for(int i=0;i<3;i++){
  d.camera(cam);
  require(d.view==i&&distance(previous,cam.eye)>.65f&&abs(length(cam.dir)-1)<.0001f,"camera switch");
  require(finite3(cam.eye)&&cam.eye.y>d.p.y+.56f&&cam.fov<95&&cam.nearPlane>0&&cam.interior==0,"camera bounds");
  if(i==1)for(float aspect:{1.f,4.f/3,1.5f,1.6f,16.f/9}){
   cam.halfViewport=vec2(540*aspect,540);d.camera(cam);cam.update(aspect);
   auto frame=d.frame();frame[3]-=vec4(cam.eye,0);
   // The HUD scales to a 1060 by 683 minimum canvas. Check the outside
   // bottom corner of each glass against the minimap and speed display.
   vec2 size(max(1060.f,683.f*aspect),max(683.f,1060.f/aspect));
   for(float side:{-1.f,1.f}){
    auto corner=cam.vp*frame*vec4(-.384f,.601f,.344f*side,1);
    vec2 screen=size*(vec2(.5f)+vec2(.5f,-.5f)*vec2(corner)/corner.w);
    require(corner.w>0&&abs(corner.x)<corner.w&&screen.y<size.y-130&&
            distance(screen,vec2(128,size.y-132))>116,
            "cockpit mirrors clear of the lower HUD corners");
   }
  }
  previous=cam.eye;vec3 dir=cam.dir;
  d.look(.35f,-.21f);d.camera(cam);
  require(dot(cam.dir,dir)<.99f,"look around");d.cycleView();
 }
 require(d.exit(city,w)&&d.parked&&!d.active&&d.near(w.p),"park and exit");
 require(dist(w.p,origin)>1.4f&&!d.streets.occupied(w.p),"clear footing");
 auto walking=w;Controls step;step.fwd=1;
 for(int i=0;i<140;i++){
  d.walk(city,walking,step,dt);
  require(dist(walking.p,d.p)>.95f&&dot(walking.p-origin,w.p-origin)>0,"parked car blocks walker");
 }
 require(dist(walking.p,origin)+.16f<dist(w.p,origin),"approach parked car");
 step.fwd=0;step.strafe=1;
 for(int i=0;i<120;i++)d.walk(city,walking,step,dt);
 require(dist(walking.p,origin)>2.8f,"walk around parked car");
 require(d.start(city,w,2)&&d.p==origin&&w.p==origin,"re-enter");
 Controls in;in.fwd=1;
 for(int k=1;k<=480;k++){
  d.tick(city,w,in,dt,2+k*dt);
  require(d.p==w.p&&finite3(d.velocity())&&d.impact==0,"streaming position and free launch");
  require(!macchina::forecourt(d.p)&&abs(d.p.y-d.streets.ground(d.p))<.08f,"road height");
 }
 require(dist(d.p,origin)>63&&d.speed>32&&d.gear>=3,"straight acceleration");
 require(!d.exit(city,w)&&d.active,"no exit at speed");
 auto checkpoint=d.p;
 Controls lock;lock.vertical=1;
 for(int k=0;k<55;k++)d.tick(city,w,lock,dt);
 require(d.skids.count>4&&d.slip>.4f&&d.clock>6.4f,"wheel lock and local clock");
 auto stopped=d.p;
 require(d.reset(city,w,6)&&d.speed==0&&dist(d.p,stopped)<54,"local recovery");
 d.clear();w=cafe();require(d.start(city,w,2),"second call");
 for(int k=1;k<=240;k++)d.tick(city,w,in,2*dt,2+k*2*dt);
 require(dist(checkpoint,d.p)<.002f,"repeatable grouped simulation steps");
 d.clear();w=cafe();require(d.start(city,w,2),"barrier run");
 in.strafe=-1;
 float impact=0;
 for(int k=1;k<=240;k++){
  d.tick(city,w,in,dt,2+k*dt);
  impact=max(impact,d.impact);
  require(!macchina::forecourt(d.p)&&!macchina::inside(d.p),"no drive through showroom");
 }
 require(impact>.05f,"kerbside impact");
 d.clear();require(!d.active&&!d.parked&&!d.near(w.p),"despawn");
 w.place({0,1,3000},0);vec3 before=w.p;
 require(!d.start(city,w,2)&&before==w.p&&!d.active,"failed call preserves walker");
}
void orbit(){
 City city;Driving d;Camera cam;auto w=cafe();
 require(d.start(city,w,2),"orbit setup");
 auto origin=d.p;
 for(float offset:{0.f,-2.7f,5.6f}){
  d.p=origin+macchina::depth*offset;d.p.y=d.streets.ground(d.p);
  for(float aspect:{16.f/9,4.f/3,1.f,9.f/16})for(int i=0;i<36;i++)for(int j=0;j<=13;j++){
   d.offsetYaw=driving_detail::wrap(i*PI/18);d.offsetPitch=clamp(.24f-.1f*j,-1.03f,.24f);
   cam.halfViewport=vec2(540*aspect,540);d.camera(cam);cam.update(aspect);
   mat4 frame=d.frame();frame[3]-=vec4(cam.eye,0);
   auto vp=cam.vp*frame;
   for(float side:{-1.f,1.f})for(vec3 corner:{vec3(-2.22f,.03f,side*.69f),
     vec3(-1.28f,.33f,side*1.01f),vec3(1.78f,.33f,side*1.01f),vec3(2.32f,.99f,side*.5f)}){
    auto clip=vp*vec4(corner,1);
    require(clip.w>0&&max(abs(clip.x),abs(clip.y))<clip.w,"car within orbit frame");
   }
  }
 }
 // An orbit below a crossing road must keep the eye below its concrete
 // soffit, even if the driver looks down as far as the camera allows.
 driving_detail::Road crossing{origin-16.f*X+5.4f*Y,origin+16.f*X+5.4f*Y,X,6,32,32,1,0};
 d.p=origin;d.streets.roads.push_back(&crossing);
 d.offsetPitch=-1.03f;d.offsetYaw=.3f;d.camera(cam);
 require(cam.eye.y<origin.y+4.62f&&distance(cam.eye,origin)>4.4f,"orbit under flyover");
}
void reversing(){
 City city;Driving d;Camera cam;auto w=cafe();
 require(d.start(city,w,2),"reverse setup");
 Controls in;in.fwd=-1;
 for(int i=0;i<215;i++)d.tick(city,w,in,dt);
 require(d.gear==-1&&d.speed< -5.f&&d.impact==0,"reverse out on open road");
 d.camera(cam);cam.update(16.f/9);
 vec3 axis=forward(d.yaw);
 for(float offset:{-4.65f,2.32f}){
  auto clip=cam.vp*vec4(d.p+axis*offset-cam.eye,1.f);
  require(clip.w>0&&abs(clip.y)<clip.w,"rear clearance and nose visible in reverse");
 }
 require(dot(cam.dir,axis)>.52f,"steering reference in reverse");
}
void lensClearance(){
 driving_detail::Streets street;
 vec3 start(0,.74f,0),eye(0,2.95f,5.46f);
 auto reach=[&]{return street.cameraRange(start,eye);};
 driving_detail::Barrier post{eye,eye,.115f,0,4};
 street.walls.push_back(&post);
 require(reach()<.96f&&reach()>.86f,"lens clears a roadside post");
 post.a=post.b=eye*.52f;
 require(reach()==1,"distant thin post leaves the chase boom steady");
 driving_detail::Barrier wall{{-3,0,5.56f},{3,0,5.56f},.08f,0,4};
 street.walls={&wall};
 require(reach()<.99f&&reach()>.95f,"camera near plane stays clear of a wall");
 street.walls.clear();
 street.cars.push_back({{-3,0,4.7f},{3,0,4.7f},{},1.25f,1,2,0});
 require(reach()<.65f&&reach()>.54f,"chase boom clears a double-decker");
 street.cars[0].type=0;
 require(reach()==1,"high camera sees over a saloon");
}
const char* circuitKeys(bool wet){
 // Recorded key states sampled at 10 Hz. Read the digits as a numeric
 // keypad, with 8 for W, 4 for A, 7 for W+A, 5 for coasting and so on.
 // All poses, shifts, steering and contacts are integrated by Driving.
 static constexpr char dryKeys[]=
  "888888888888888888888756585558555855558554865585555855855558555584595555"
  "855855558556575585555855855555865755585552253222285558545444777777778989"
  "895868545222252128658544447447777777789899986554855485558555955585455855"
  "685557555856585458555855549555855585555855855555855855558556755558558555"
  "585555855585567555522522225285585444474777777878899889552252215238554554"
  "754477877777878888955855558555855558555855585555855585558555252225222585"
  "5855465";
 static constexpr char wetKeys[]=
  "888888888888888888888887898885855855865755855486585585585585585558558558"
  "555855555556845855855585595485558558558354252322252528585457444777778787"
  "888988898555152225322248555547444477777777777888899996858575548585658558"
  "545856855855575586585584558558565848555855586584585585558658458555855856"
  "584585585585559557555855825252235122285594544744477777787887988898556222"
  "152226555458445444877787778778888898895575558558558565845855855586584558"
  "5552522235122555565455586";
 return wet?wetKeys:dryKeys;
}
Controls decode(char digit){
 int key=digit-'1';
 Controls in;in.fwd=float(key/3-1);in.strafe=float(key%3-1);return in;
}
void exportTrack(bool wet){
 // Frame zero presses E in the gallery. The recording reader integrates
 // four steps per 30 Hz frame, so each 10 Hz key lasts three frames.
 std::cout<<"0 0 0 0 0 E\n";
 for(auto keys=circuitKeys(wet);*keys;keys++){
  auto in=decode(*keys);
  for(int j=0;j<3;j++)std::cout<<in.fwd<<" "<<in.strafe<<" 0 0 0 -\n";
 }
}
void circuit(bool wet){
 const char*keys=circuitKeys(wet);
 City city;Driving d;auto w=cafe();
 require(d.start(city,w,2),"circuit start");
 vec3 start=d.p;
 // Gloucester Road, Stewart Road, Jaffe Road, Marsh Road, back past the cafe.
 vec3 gates[]={{1250,0,4376},{1255,0,4424},{1515,0,4341},{1495,0,4298},start};
 size_t gate=0;int frame=0;
 for(;*keys;keys++){
  auto in=decode(*keys);
  for(int j=0;j<12;j++){
   d.tick(city,w,in,dt,2+(++frame)*dt,wet?1.f:0.f);
   if(gate<std::size(gates)&&dist(gates[gate],d.p)<5.f)gate++;
   require(d.impact<.04f&&!macchina::forecourt(d.p),"circuit contact");
  }
 }
 require(gate==std::size(gates)&&d.travel>675,"Wan Chai circuit");
}
void flyover(){
 City city;Driving d;Walker w;
 // Southbound Kowloon Park Drive, starting five metres before the deck.
 vec3 a{518.086f,0,2287.332f},b{551.386f,0,2386.795f},axis=unit(b-a);
 d.p=db.floorPoint(a-axis*5.f-out(axis)*1.6f,.068f);
 d.active=true;d.trail=d.yaw=yawOf(axis);
 Controls in;in.fwd=1;
 float rise=0;int changes=0;
 for(int k=0;k<960&&dot(d.p-b,axis)<4;k++){
  bool was=d.deck;
  d.tick(city,w,in,dt,2+k*dt);
  changes+=d.deck!=was;
  require(w.mode==(d.deck?-4:-1)&&d.impact==0,"flyover contacts");
  rise=max(rise,d.p.y-db.ground(d.p));
 }
 require(changes==2&&rise>5&&!d.deck&&dot(d.p-b,axis)>3,"complete deck traversal");
}
void lowPodium(){
 // This lane starts below the Tai Wo Sports Centre podium. The road
 // rises until the car no longer fits, without ever touching a side wall.
 City city;Driving d;Walker w;
 vec3 start{-410.570374f,5.874842f,-14593.9727f};
 d.p=start;d.active=true;d.yaw=d.trail=-.66968888f;
 d.streets.collect(start);
 require(abs(d.streets.ground(start)-start.y)<.003f,"surveyed low parking level");
 require(!d.streets.occupied(start)&&d.streets.occupied(start,1.65f),"headroom for parking");
 vec3 target=start+Y*.74f;
 require(d.streets.cameraCeiling(target,target+Y*4.f)<6.9f,"camera clears the podium");
 Controls in;in.fwd=1;float impact=0;
 for(int j=0;j<240;j++){
  d.tick(city,w,in,dt,2+j*dt);
  impact=max(impact,d.impact);
  require(!d.streets.occupied(d.p),"podium underside");
 }
 require(impact>.1f&&dist(start,d.p)>3.f&&dist(start,d.p)<5.f,"uphill clearance");
 require(impact>.45f&&abs(d.speed)<.10f,"longitudinal roof contact");
}
void highway(){
 // Westbound North Lantau Highway. This also exercises metre-scale
 // precision on the far side of the map and several contact tile changes.
 City city;Driving d;Walker w;
 w.place(db.floorPoint({-20288.584f,0,2245.961f}),-1.80474f);
 require(d.start(city,w,2),"highway start");
 auto start=d.p;Controls in;in.fwd=1;
 for(int i=0;i<1800;i++){
  d.tick(city,w,in,dt,2+(i+1)*dt);
  require(d.impact<.02f&&w.p==d.p&&d.streets.cache.size()<40,"highway streaming");
 }
 require(dist(d.p,start)>625&&d.speed>55&&d.gear==6,"sixth gear on North Lantau Highway");
}
void stationSweep(){
 City city;Driving d;int leftStarts=0;
 for(auto&station:db.stations){
  d.clear();city.stations.clear();
  city.stations.emplace_back(std::make_unique<Metro>())->load(db.ids.at(station.code),false);
  Walker w;w.place(station.street,station.yaw);
  require(d.start(city,w,2),"station summon");
  for(auto*r:d.streets.roads){
   if((r->flags&15)<2||r->deck()!=d.deck||abs(dot(r->d,forward(d.yaw)))<.999f)continue;
   auto q=foot(d.p,r->a,r->b);
   if(dist(d.p,q)<r->half&&dot(d.p-q,out(forward(d.yaw)))<-.85f){leftStarts++;break;}
  }
  require(d.exit(city,w)&&d.near(w.p)&&d.start(city,w,2),"station park and re-enter");
  Controls in;in.fwd=1;
  for(int k=0;k<240;k++){
   d.tick(city,w,in,dt,2+(k+1)*dt);
   if(d.impact>.02f)throw std::runtime_error("launch at "+station.code);
  }
 }
 require(leftStarts>=5,"left-hand traffic on multi-lane roads");
 std::cout<<db.stations.size()<<" street starts clear\n";
}
void audio(){
 DriveAudio synth,chunked;
 driving_detail::CarState state;
 vector<float> buffer(4800*2,.12f);
 synth.update(state);synth.mix(buffer.data(),4800);
 for(float value:buffer)require(value==.12f,"inactive synth changed the city mix");
 state.active=true;state.speed=28;state.rpm=10400;state.throttle=1;state.slip=.3f;state.impact=.5f;
 synth.update(state);synth.mix(buffer.data(),4800);
 float total=0;
 for(float value:buffer){
  require(std::isfinite(value)&&abs(value)<=1,"bounded audio");
  total+=abs(value-.12f);
 }
 require(total>20,"engine voice");
 vector<float> split(buffer.size(),.12f);
 chunked.update(state);
 chunked.mix(split.data(),717);chunked.mix(split.data()+1434,4800-717);
 require(buffer==split,"audio independent of callback block size");
 state.active=false;synth.update(state);
 std::fill(buffer.begin(),buffer.end(),0.f);
 synth.mix(buffer.data(),4800);
 require(abs(buffer.back())<.001f,"engine release after parking");
 std::fill(buffer.begin(),buffer.end(),0.f);
 synth.mix(buffer.data(),4800);
 require(abs(buffer.back())<.00001f,"engine silent on foot");
}
}
int main(int argc,char**argv){
 try{
  if(argc>1&&string(argv[1])=="--track"){
   if(argc!=3||(string(argv[2])!="dry"&&string(argv[2])!="wet"))
    throw std::runtime_error("expected --track dry or --track wet");
   exportTrack(string(argv[2])=="wet");return 0;
  }
  db.init();transmission();handling();streetsAndDecks();trafficContacts();gameplay();audio();
  orbit();lensClearance();reversing();flyover();lowPodium();highway();circuit(false);circuit(true);
  if(argc>1&&string(argv[1])=="--all")stationSweep();
  std::cout<<"Driving tests passed\n";
 }catch(const std::exception&e){std::cerr<<"Driving failed at "<<e.what()<<"\n";return 1;}
}
