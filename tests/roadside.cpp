#include "driving.hpp"
#include "driving_audio.hpp"

namespace {
constexpr float dt=1.f/120;
void check(bool valid,const string&what){if(!valid)throw std::runtime_error(what);}
const vec3 lamp{1487.74f,0,4253.70f};
const vec3 heading=forward(1.16f);
struct Run {
 City city;
 Driving car;
 Walker w;
 int frame=0;
 void place(vec3 target,vec3 direction,float speed,float back){
  car.active=true;
  car.p=target-direction*back;
  car.streets.collect(car.p);
  car.p.y=car.streets.ground(car.p);
  car.speed=speed;car.gear=speed<0?-1:1;
  car.yaw=car.trail=yawOf(speed<0?-direction:direction);
 }
 void step(int n=1){
  frame+=n;
  car.tick(city,w,{},dt*n,2+frame*dt);
 }
};
void bumps(){
 Run run;
 run.place(lamp,heading,2,2.9f);
 float peak=0;
 for(int i=0;i<120;i++){
  run.step();peak=max(peak,run.car.impact);
 }
 check(run.city.damage.down.empty()&&peak>.04f&&abs(run.car.speed)<.1f,"a parking bump must stop at a lamp");
 auto p=at(lamp,run.car.streets.ground(lamp));
 auto&street=run.car.streets;
 auto hit=street.contact(p,heading,0,false);
 check(hit.post&&hit.post->kind==streets::Lamp,"surveyed lamp contact");
 check(!street.contact(p+Y*4.f,heading,0,false,true).post,"underpass mast on a separate level");
}
void cafeDeparture(){
 // Start on the showroom aisle. Use the actual street search and
 // keyboard steering, then recover while the lamp is still tipping.
 roadflow::clearPlayer();
 Run run;
 auto&car=run.car;
 run.w.place(macchina::place({macchina::door,0,1.31f}),-2.086f);
 check(car.start(run.city,run.w,2),"Gloucester Road departure");
 Controls in;in.fwd=1;
 for(int i=0;i<216;i++){
  in.strafe=i>=36&&i<72?-1.f:0.f;
  float time=2+(++run.frame)*dt;
  car.tick(run.city,run.w,in,dt,time);
  roadflow::player(time,car.p,forward(car.yaw),car.streets.loops);
 }
 auto&damage=run.city.damage;
 vec3 mast{1447.38f,0,4316.2f};
 check(damage.broken(mast,streets::Lamp)&&!damage.moving.empty(),"lamp on the cafe departure");
 check(car.reset(run.city,run.w,2+run.frame*dt),"recovery during a break");
 for(int i=0;i<480;i++)run.step();
 check(damage.broken(mast,streets::Lamp)&&damage.moving.empty(),"recovery must preserve the fallen lamp");
 roadflow::clearPlayer();
}
void strike(vec3 target,float yaw,int kind,float speed){
 Run run;
 auto d=forward(yaw);
 run.place(target,d,speed,6);
 auto&damage=run.city.damage;
 for(int i=0;i<160&&!damage.broken(target,kind);i++)run.step();
 check(damage.broken(target,kind),"expected break at "+to_string(target.x)+" speed "+to_string(speed));
 check(damage.down.size()==1&&damage.moving.size()==1&&!damage.chips.empty(),"one sheared fixture");
 check(run.car.speed*speed>0&&abs(run.car.speed)<abs(speed)&&run.car.clatter>0,"impulse response");
 auto&fallen=damage.down.begin()->second;
 check(dot(fallen.direction,d)>.3f,"impact direction");
 auto old=fallen.angle;
 Mesh a,b;
 damage.geometry(a,2);damage.geometry(b,2);
 check(old==fallen.angle&&a.idx==b.idx&&!a.v.empty()&&a.lights.empty(),"repeatable unlit shutter samples");
 for(auto&v:a.v)check((v.color>>24)!=58,"powered signal after impact");
 float angular=0;
 for(int i=0;i<60;i++){
  run.step();
  if(i<14&&kind==streets::Lamp)
   check(driving_detail::footprint(run.car.p,forward(run.car.yaw),fallen.post.p+fallen.offset,
            fallen.post.p+fallen.offset,fallen.post.radius()).depth<.04f,"broken foot went through car");
  angular=max(angular,fallen.angle);
 }
 check(angular>.35f&&dot(run.car.p-target,d)>0,"car clears falling fixture");
 // Leave the neighbourhood and finish the motion after getting out.
 run.car.active=false;run.car.parked=true;
 for(int i=0;i<180;i++)run.car.walk(run.city,run.w,{},2*dt);
 check(damage.moving.empty()&&damage.chips.empty()&&fallen.asleep&&fallen.angle>1.f,"debris settles");
 check(dist(fallen.pivot(fallen.angle),target)>.2f,"detached base moves");
 run.car.streets.collect({0,0,3000});
 run.car.streets.collect(target);
 auto hit=run.car.streets.contact(at(target,run.car.streets.ground(target)),d,0,false);
 check(!hit.post||hit.post->id()!=fallen.post.id(),"streamed post resurrected");
 check(damage.down.size()==1,"persistent damage after streaming");
}
void grouped(){
 Run a,b;
 a.place(lamp,heading,16,9);b.place(lamp,heading,16,9);
 for(int j=0;j<23;j++){
  for(int i=0;i<4;i++)a.step();
  b.step(4);
 }
 auto&pa=a.city.damage;auto&pb=b.city.damage;
 check(pa.moving.size()==1&&pb.moving.size()==1&&distance(a.car.p,b.car.p)<.002f,"grouped impact");
 check(abs(pa.moving[0]->angle-pb.moving[0]->angle)<.0001f&&
       distance(pa.moving[0]->offset,pb.moving[0]->offset)<.001f,"grouped debris");
 DriveAudio resonant,plain;
 a.car.clatter=1;resonant.update(a.car);a.car.clatter=0;plain.update(a.car);
 vector<float> x(8192),y(x);resonant.mix(x.data(),4096);plain.mix(y.data(),4096);
 check(x!=y,"metallic sound on impact");
 for(float v:x)check(std::isfinite(v)&&abs(v)<=1.f,"finite impact mix");
}
void loose(){
 streets::Damage damage;
 streets::Post bin{{0,0,0},X,streets::Bin};
 auto floor=[](vec3){return 0.f;};
 damage.strike(bin,X,8,X);damage.strike(bin,X,8,X);
 check(damage.moving.size()==1,"duplicate break");
 bool rebound=false;
 for(int j=0;j<600;j++){
  damage.tick(dt,floor,[](auto&){});
  auto&f=damage.down.begin()->second;
  if(j>36&&f.velocity.y>0)rebound=true;
 }
 auto&f=damage.down.begin()->second;
 check(rebound&&f.asleep&&f.offset.x>2&&f.angle>1.4f,"bin skids, tips and bounces");
}
void slopes(){
 // An item moving down a grade should lose speed even while its
 // vertical position keeps dropping. A panel starts astride a kerb.
 auto exercise=[](streets::Post post,vec3 d,float speed,auto ground){
  streets::Damage damage;
  damage.strike(post,d,speed,d);
  auto&f=damage.down.at(post.id());
  for(int pass=0;pass<2;pass++){
   if(pass)damage.disturb(f.pivot(f.angle),18,[&](vec3,vec3,float){return -d*4.f;});
   check(!f.asleep&&damage.moving.size()==1,"missing slope impact");
   for(int i=0;i<600&&!f.asleep;i++)damage.tick(dt,ground,[](auto&){});
   check(f.asleep&&f.angle>1.f&&length(f.offset)<34.f,"debris stuck or sliding downhill");
  }
 };
 for(int kind:{int(streets::Bin),int(streets::Lamp)})
  exercise({vec3(0),Z,kind},X,32,[](vec3 p){return -.18f*p.x+(p.x>4?.15f:0.f);});
 auto d=unit(vec3(.4004f,0,.9164f));
 auto ground=[d](vec3 p){return .023f*p.x+.0035f*p.z+(dot(d,p)>-.059f?.15f:0.f);};
 vec3 a{.689f,0,.487f};
 exercise(streets::Post::railing(at(a,ground(a)),at(-a,ground(-a)),true),d,23.87f,ground);
}
void returnPass(){
 driving_detail::Streets street;street.collect(lamp);
 streets::Damage damage;
 streets::Post post{at(lamp,street.ground(lamp)),Z,streets::Lamp};
 damage.strike(post,X,6,X);
 auto&f=damage.down.at(post.id());
 auto settle=[&](){
  for(int j=0;j<600&&!f.asleep;j++)street.objects(damage,dt,lamp+Z*18.f,Z,vec3(0));
  check(f.asleep&&damage.moving.empty()&&damage.resting.size()==1,"settling after impact");
 };
 settle();
 auto pivot=f.pivot(f.angle);
 auto point=pivot+f.rotation(f.angle)*Y*(post.height()*.79f);
 auto p=point-Z*2.34f;
 street.objects(damage,dt,p+Y*6.f,Z,12.f*Z);
 check(f.asleep,"debris jumped levels");
 float sound=street.objects(damage,dt,p,Z,12.f*Z);
 check(sound>0&&!f.asleep&&abs(f.spin)>.15f&&damage.resting.empty(),"second hit near the head");
 settle();
 check(distance(pivot,f.pivot(f.angle))>.8f&&abs(f.yaw)>.08f,"second hit should skid and spin");
 check(damage.down.size()==1&&damage.revision==4,"a second hit must not create another lamp");
}
void wall(){
 // Once the car moves away the upper end of a sheared lamp still
 // needs to respect the wall on the far side of the pavement.
 driving_detail::Streets street;
 vec3 base=at(lamp,street.ground(lamp));
 vec3 face=base+X*5.25f;
 driving_detail::Barrier front{face-Z*8.f,face+Z*8.f,.055f,base.y-2,base.y+9};
 street.walls.push_back(&front);
 streets::Post post{base,Z,streets::Lamp};
 streets::Damage damage;
 damage.strike(post,X,6.f,X);
 auto&f=damage.down.at(post.id());
 for(int i=0;i<600&&!f.asleep;i++)
  street.objects(damage,dt,base-Z*14.f,Z,vec3(0));
 auto tip=f.pivot(f.angle)+f.rotation(f.angle)*Y*post.height();
 check(f.asleep&&tip.x<face.x&&tip.x>face.x-1.f,"mast passed through a wall");
}
void railing(){
 const vec3 target{1398.9199f,0,4322.2100f};
 for(float speed:{2.f,16.f})for(float angle:{-.317683f,2.823910f}){
  Run run;
  auto d=forward(angle);
  run.place(target,d,speed,speed<5.f?2.9f:6.f);
  auto&damage=run.city.damage;
  for(int i=0;i<100;i++)run.step();
  if(speed<5.f){
   check(abs(run.car.speed)<.12f&&damage.down.empty(),"parking bump sheared a railing");
   continue;
  }
  check(damage.broken(target,streets::Fence)&&run.car.speed>4.f,"strike did not open the railing");
  check(dot(run.car.p-target,d)>2.f,"failed to cross the broken panels");
  run.car.active=false;run.car.parked=true;
  for(int j=0;j<180;j++)run.car.walk(run.city,run.w,{},2*dt);
  check(damage.moving.empty(),"panel still moving on a kerb");
  auto&panel=damage.down.at(streets::postKey(target,streets::Fence));
  check(panel.angle>1.f&&length(panel.post.halfSpan)>.88f,"panel should lie on the road");
 }
}
}
int main(){
 try{
  db.init();surface::load();
  bumps();
  strike(lamp,1.16f,streets::Lamp,16);
  strike(lamp,1.16f,streets::Lamp,-9);
  strike(lamp,1.16f,streets::Lamp,66);
  strike({1509.34f,0,4297.74f},1.16f,streets::NamePlate,16);
  strike({1542.24f,0,4377.46f},1.7883f,streets::Signal,16);
  // The crossing's inferred mast now fits on the raised footway.
  vec3 crossing{1488.06506f,0,4113.06494f};
  check(streets::raised(streets::Map::coverage(crossing)),"crossing post embedded in asphalt");
  strike(crossing,1.16f,streets::CrossingPost,16);
  grouped();loose();slopes();railing();returnPass();wall();cafeDeparture();
  std::cout<<"Roadside damage passed\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
