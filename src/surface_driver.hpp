#pragma once
#include "surface_landing.hpp"
#include "surface_cab.hpp"
#include "windscreen.hpp"
#include "driving_motion.hpp"
#include "interface.hpp"

// The scheduled vehicle, a passenger's view and the driver's controls use
// one directed line. A bus can leave it under manual steering. A tram's
// wheelsets always follow its rails.
struct SurfaceDriver {
 bool active=false,manual=false,deck=false,braking=false,wantOpen=false;
 int route=-1,next=0,view=0,served=-1;
 vec3 p{},dir{},residual{};
 float speed=0,s=0,doors=0,power=0,steer=0,reverseHold=0,travel=0;
 float lookYaw=0,lookPitch=0,wait=0,trail=0,roll=0,impact=0,clatter=0,trafficTime=-1;
 float trafficLimit=1e6f;
 std::set<u32> sharedBay;
 double chain=0;
 vector<float> guideSpeed2;
 struct Bend {float s,turn;};
 vector<Bend> bends;
 driving_detail::Streets streets;
 Mesh mesh;
 GPU gpu;

 const surface::Route&line()const{return surface::routes.at(route);}
 bool bus()const{return surface::isBus(line().kind);}
 surface::Dimensions size()const{return surface::dimensions(line().kind);}
 driving_detail::Body body()const{
  auto a=size();return {a.halfLength+.094f,a.halfWidth+.018f,a.height};
 }
 float brakeRate()const{
  switch(line().kind){
   case surface::Kind::Tram:return 1.65f;
   case surface::Kind::LightRail:return 1.56f;
   case surface::Kind::Minibus:return 4.63f;
   default:return 3.73f;
  }
 }
 void clear(){
  active=false;route=-1;streets={};mesh.clear();gpu.release();roadflow::clearPlayer();
 }
 void sync(Walker&w)const{
  w.p=p;w.mode=deck?-4:-1;w.v=dir*speed;w.yaw=yawOf(dir);w.pitch=asin(dir.y);
 }
 void start(int routeIndex,int stopIndex,Walker&w){
  route=routeIndex;next=stopIndex;active=true;view=0;served=stopIndex-1;
  s=line().stops.at(next).s;
  prepareGuide();
  place(w);
 }
 // The timetable stops at every platform. Here the driver chooses which
 // calls to serve, so constrain just the bends and the end of the line.
 // Work in v² for constant braking over each metre of track or lane.
 void prepareGuide(){
  auto&rt=line();
  float lateral=bus()?2.65f:1.75f;
  float decel=brakeRate()*.81f;
  int end=int(ceil(rt.length));
  guideSpeed2.resize(end+1);
  guideSpeed2[end]=0;
  for(int j=end-1;j>=0;--j){
   float a=max(0.f,j-1.5f),b=min(rt.length,j+1.5f);
   auto turn=unit(horiz(rt.dir(b)))-unit(horiz(rt.dir(a)));
   float curve=length(turn)/(b-a);
   float stop=guideSpeed2[j+1]+2*decel*min(1.f,rt.length-j);
   guideSpeed2[j]=min(stop,lateral/max(.001f,curve));
  }
  // Use the heading before and after a junction. Group the samples
  // across a single bend so the distance counts down to a fixed point.
  bends.clear();
  if(bus())for(float at=3;at<rt.length-3;at+=2.f){
   auto a=unit(horiz(rt.dir(at-10))),b=unit(horiz(rt.dir(at+10)));
   float turn=atan2(dot(out(a),b),dot(a,b));
   if(abs(turn)<.62f)continue;
   if(bends.empty()||bends.back().turn*turn<0||at-bends.back().s>22.f)bends.push_back({at,turn});
   else if(abs(turn)>abs(bends.back().turn))bends.back()={at,turn};
  }
 }
 float guideSpeed()const{
  int i=int(s);
  if(i+1>=int(guideSpeed2.size()))return 0;
  float f=(s-i)/min(1.f,line().length-i);
  return sqrt(max(0.f,mix(guideSpeed2[i],guideSpeed2[i+1],f)));
 }
 void place(Walker&w){
  chain=s;
  p=line().pos(s);dir=line().dir(s);trail=yawOf(dir);
  speed=steer=power=doors=reverseHold=impact=clatter=roll=lookYaw=lookPitch=wait=0;
  residual={};manual=wantOpen=braking=false;travel=s;trafficTime=-1;trafficLimit=1e6f;
  deck=p.y>db.ground(p)+.31f;
  streets.collect(p,27);streets.cars.clear();
  w.place(p,trail);sync(w);
 }
 float zone()const{return line().kind==surface::Kind::LightRail?8.f:5.5f;}
 int atStop()const{
  // Also allow reopening after the departure display advances.
  for(int i=next;i>=max(0,next-1);i--){
   auto&stop=line().stops[i];
   if(abs(stop.s-s)<=zone()&&distance(line().pos(stop.s),p)<=zone()+.4f)return i;
  }
  return -1;
 }
 bool terminal()const{return abs(speed)<.12f&&atStop()==int(line().stops.size())-1;}
 void recover(Walker&w){
  if(terminal()){
   int reverse=line().reverse;
   start(reverse<0?route:reverse,0,w);
   return;
  }
  if(next>0&&s-line().stops[next-1].s<18.f&&next-1>served)--next;
  if(abs(s-line().stops[next].s)<20.f)s=line().stops[next].s;
  place(w);
 }
 bool toggleDoors(){
  if(!active||abs(speed)>.12f)return false;
  int i=atStop();
  if(!wantOpen&&i<0)return false;
  speed=0;
  wantOpen=!wantOpen;
  if(wantOpen){served=i;next=i;}
  return true;
 }
 bool exit(City&city,Walker&w){
  if(!active||abs(speed)>.16f)return false;
  int i=atStop();
  if(i>=0){
   if(!surface::land(city,w,line(),i))return false;
   clear();return true;
  }
  if(!bus()||deck)return false;
  // A stopped bus can finish a shift away from its scheduled stops.
  // Search from the kerb-side door first, with standing headroom.
  for(float sign:{-1.f,1.f})for(float along:{.63f,0.f,-.62f}){
   auto start=p+unit(horiz(dir))*(along*size().halfLength);
   for(float gap=.51f;gap<3.6f;gap+=.36f){
    auto q=start+unit(out(dir))*sign*(size().halfWidth+gap);
    q.y=streets.ground(q);
    if(abs(q.y-p.y)>.82f||q.y<.92f||streets.occupied(q,1.74f)||w.insideBuilding(city,q,.29f))break;
    bool clearSpace=true;
    for(auto*a:streets.walls)
     if(!streets.removed(*a)&&a->low<q.y+1.66f&&a->high>q.y+.22f&&dist(q,foot(q,a->a,a->b))<a->radius+.26f)clearSpace=false;
    for(auto&c:streets.cars)if(abs(c.a.y-q.y)<1.76f&&dist(q,foot(q,c.a,c.b))<c.radius+.45f)clearSpace=false;
    if(!clearSpace)break;
    if(!streets::raised(streets.material(q))&&gap<1.46f)continue;
    w.place(q,yawOf(p-q));clear();return true;
   }
  }
  return false;
 }
 void followLine(float ds,float dt){
  auto&rt=line();
  chain=std::min(double(rt.length),chain+double(ds));
  s=float(chain);p=rt.pos(s);dir=rt.dir(s);
  deck=p.y>db.ground(p)+.31f;
  float curve=dot(unit(horiz(rt.dir(s+3))),unit(out(dir)))/3.f;
  steer=clamp(atan(curve*(rt.kind==surface::Kind::Minibus?3.842f:6.122f)),-.62f,.62f);
  roll=driving_detail::approach(roll,clamp(-curve*speed*speed*.006f,-.044f,.044f),5.6f,dt);
  if(s>=rt.length){speed=0;braking=true;}
 }
 void locate(){
  // Project only onto the current stretch. A crossing or a turning loop
  // must not jump the player to the opposite end of the timetable.
  auto&rt=line();
  auto it=std::lower_bound(rt.chain.begin(),rt.chain.end(),s-36.f);
  float best=1e6f,at=s;
  for(size_t j=max(size_t(1),size_t(it-rt.chain.begin()));j<rt.path.size()&&rt.chain[j-1]<s+36;++j){
   auto a=rt.path[j-1],b=rt.path[j];
   float t=proj(p,a,b),candidate=mix(rt.chain[j-1],rt.chain[j],t);
   float d=len2(p-mix(a,b,t))+.012f*sq(candidate-s);
   if(d<best){best=d;at=candidate;}
  }
  chain=s=at;
 }
 void manualStep(City&city,float ds,float turn,float dt){
  float base=line().kind==surface::Kind::Minibus?3.842f:6.122f;
  float limit=min(.628f,atan(base*5.69f/max(1.f,sq(speed))));
  steer=driving_detail::approach(steer,limit*turn,5.64f,dt);
  float angle=ds*tan(steer)/base;
  auto prev=unit(horiz(dir)),d=forward(yawOf(dir)+angle);
  // Rigid bicycle model, rotating about the rear axle group.
  auto delta=unit(prev+d)*ds+(d-prev)*(base*.486f)+residual;
  auto q=p+delta;residual=delta-(q-p);
  auto floor=streets.support(q,d,deck,.56f);
  auto hull=body();
  auto stop=[&](){
   impact=max(impact,min(1.f,abs(speed)*.083f));
   residual={};speed=0;braking=true;
  };
  if(!floor.valid){stop();return;}
  q.y=floor.height;
  vec3 velocity=dt>0?delta/dt:vec3(0);
  for(int i=0;i<5;i++){
   auto hit=streets.contact(q,d,0,true,floor.deck,hull);
   if(hit.depth<=0)break;
   float closing=max(0.f,dot(hit.velocity-velocity,hit.normal));
   if(hit.post&&closing>hit.post->threshold()*.77f){
    driving_detail::breakPost(city.damage,*hit.post,q,velocity,hit.normal,closing);
    speed*=hit.post->kind==streets::Bin?.983f:.929f;
    impact=max(impact,min(1.f,closing*.075f));
    clatter=max(clatter,min(1.f,.22f+closing*.052f));
    continue;
   }
   // A service may have started against a kerb in the source survey.
   // Always let the driver steer back out of an existing overlap.
   if(hit.depth>.04f&&streets.contact(p,prev,0,true,deck,hull).depth>hit.depth)break;
   if(closing>1.3f||hit.depth>.064f||i==4){stop();return;}
   q+=hit.normal*(hit.depth+.004f);
   residual={};
   speed*=1.f-.49f*dt;
  }
  if(streets.occupied(q,hull.height)){stop();return;}
  float height[2];
  for(int i=0;i<2;++i){
   auto axle=q+d*(base*(i?.5f:-.5f));
   auto road=streets.support(axle,d,floor.deck,1.63f);
   if(!road.valid||abs(road.height-q.y)>.308f*base*.5f+.28f){stop();return;}
   height[i]=road.height;
  }
  p=q;dir=unit(d+Y*((height[1]-height[0])/base));deck=floor.deck;
  roll=driving_detail::approach(roll,clamp(-sin(steer)*sq(speed)*.006f/base,-.049f,.049f),5.6f,dt);
 }
 // Guided steering cannot pull out to pass. Leave room to brake for
 // slower traffic on this path, including a tram dwelling at a stop.
 // Test the rear bumper against the route ahead to ignore parallel
 // tracks, queues around the corner on another road and overpasses.
 float followingSpeed()const{
  auto hull=body();
  float limit=1e6f,decel=.78f*brakeRate(),reaction=decel*.41f;
  for(auto&other:streets.cars){
   auto aim=unit(other.b-other.a);
   auto bumper=other.a-aim*other.radius;
   if(dot(bumper-p,dir)<hull.halfLength*.66f)continue;
   float ahead=distance(bumper,p);
   // The chord underestimates distance around bends. Project once
   // onto the local tangent before measuring lateral separation.
   ahead+=dot(bumper-line().pos(s+ahead),line().dir(s+ahead));
   auto q=line().pos(s+ahead);
   if(abs(q.y-bumper.y)>1.24f||dist(q,bumper)>hull.halfWidth+other.radius-.12f||
      dot(aim,line().dir(s+ahead))<.84f)continue;
   float gap=max(0.f,ahead-hull.halfLength-1.6f);
   float lead=length(other.velocity);
   limit=min(limit,sqrt(sq(lead)+2*decel*gap+sq(reaction))-reaction);
  }
  return max(0.f,limit);
 }
 void traction(Controls in,float dt){
  const float input=clamp(in.fwd,-1.f,1.f);
  const bool lock=in.jump||in.vertical>0;
  bool interlock=wantOpen||doors>0||(!manual&&s>=line().length);
  if(manual&&speed<.1f&&input<0&&!interlock&&!lock)reverseHold+=dt;
  else if(speed>=0||input>=0||lock)reverseHold=0;
  bool reverse=manual&&(speed<-.01f||reverseHold>.52f);
  float throttle=interlock||lock?0.f:max(0.f,reverse?-input:input);
  float pedal=interlock||lock?1.f:max(0.f,reverse?input:-input);
  float top=0,accel=0;
  switch(line().kind){
   case surface::Kind::Tram:top=11.11f;accel=1.14f;break;
   case surface::Kind::LightRail:top=19.44f;accel=1.31f;break;
   case surface::Kind::Minibus:top=20.f;accel=2.62f;break;
   case surface::Kind::DoubleDecker:top=18.f;accel=1.83f;break;
   case surface::Kind::Ferry:return;
  }
  power=driving_detail::approach(power,throttle-pedal,7.4f,dt);
  braking=pedal>.02f;
  if(interlock){speed=0;return;}
  float u=abs(speed);
  float pull=accel*max(0.f,power)*min(1.f,top*.62f/max(.5f,u));
  float drag=(bus()?.19f:.051f)+u*u*.0008f;
  float slope=9.81f*dir.y*smoothstep(.22f,1.68f,u);
  if(!braking)speed+=dt*((reverse?-pull:pull)-slope);
  float resist=dt*(drag+pedal*brakeRate()*(lock?1.72f:1.f));
  speed-=clamp(speed,-resist,resist);
  speed=clamp(speed,manual?-4.1f:0.f,top);
  if(!manual){
   float limit=min(guideSpeed(),max(trafficLimit,u-brakeRate()*dt));
   if(speed>limit){
    braking=braking||limit<u;
    speed=limit;
   }
  }
 }
 void tick(City&city,Walker&w,Controls in,float dt,float time){
  if(!active||dt<=0)return;
  dt=min(.25f,dt);streets.damage=&city.damage;streets.collect(p,27);
  if(bus()&&!manual&&abs(in.strafe)>.06f&&!wantOpen){manual=true;trafficTime=-1;}
  // A new shift or a steering handover can start in a traffic queue.
  // Reserve the bus footprint before the first collision query.
  if(bus()&&trafficTime==-1)
   roadflow::player(time-dt,p,unit(horiz(dir)),streets.loops,body().halfLength,body().halfWidth,true);
  int steps=max(1,int(ceil(dt*120.f-.00001f)));
  float h=dt/steps;
  for(int i=0;i<steps;i++){
   doors=clamp(doors+(wantOpen?1.36f:-1.49f)*h,0.f,1.f);
   float now=time-(steps-1-i)*h;
   if(abs(now-trafficTime)>(manual?.034f:.1f)){
    float reach=manual?22.f:body().halfLength+16.f+sq(speed)/(1.46f*brakeRate());
    streets.traffic(p,now,reach,route);
    // Two services can call at the same stop. The fleet gives the
    // player the bay and hides a coincident scheduled vehicle. Keep
    // that trip out of collisions only until the two bodies separate.
    bool first=trafficTime==-1;
    if(first)sharedBay.clear();
    if(manual&&(first||!sharedBay.empty())){
     auto&cars=streets.cars;
     auto sharing=[&](const driving_detail::Traffic&other){
      if(other.service<0||(!first&&!sharedBay.count(other.id)))return false;
      if(abs(foot(p,other.a,other.b).y-p.y)<1.14f&&
         body().test(p,unit(horiz(dir)),other.a,other.b,other.radius).depth>0){
       sharedBay.insert(other.id);return true;
      }
      sharedBay.erase(other.id);return false;
     };
     cars.erase(std::remove_if(cars.begin(),cars.end(),sharing),cars.end());
    }
    trafficTime=now;
    if(!manual)trafficLimit=followingSpeed();
   }
   float old=speed;
   traction(in,h);impact*=exp(-7.f*h);clatter*=exp(-8.f*h);
   float ds=(old+speed)*.5f*h;
   if(manual){
    manualStep(city,ds,clamp(in.strafe,-1.f,1.f),h);
   }else followLine(ds,h);
   travel+=(old+speed)*.5f*h;
   auto d=unit(horiz(dir));
   clatter=max(clatter,streets.objects(city.damage,h,p,d,d*speed,body()));
   trail=driving_detail::wrap(trail+driving_detail::wrap(yawOf(dir)-trail)*(1.f-exp(-h*5.4f)));
  }
  if(manual)locate();
  auto&stops=line().stops;
  while(next+1<int(stops.size())&&(s>stops[next].s+zone()||(served>=next&&!wantOpen&&doors==0)))++next;
  while(next>0&&s<stops[next-1].s-zone())--next;
  wait-=dt;
  if(wait<=0&&abs(speed)>1.24f){
   lookYaw=driving_detail::approach(lookYaw,0,3.8f,dt);
   lookPitch=driving_detail::approach(lookPitch,0,3.8f,dt);
  }
  sync(w);
  roadflow::player(time,p,unit(horiz(dir)),streets.loops,body().halfLength,body().halfWidth);
 }
 void cycleView(){view=(view+1)%3;lookYaw=lookPitch=wait=0;trail=yawOf(dir);}
 void look(float dx,float dy){
  lookYaw=view==0?driving_detail::wrap(lookYaw+dx):clamp(lookYaw+dx,-1.56f,1.56f);
  lookPitch=clamp(lookPitch+dy,view==0?-.95f:-.74f,view==0?.24f:.69f);
  if(abs(dx)+abs(dy)>.00001f)wait=1.f;
 }
 void camera(Camera&cam)const{
  if(!active)return;
  auto size=this->size();
  float grade=asin(dir.y),l=size.halfLength;
  auto side=unit(out(dir)),up=cross(side,dir);
  cam.interior=0;cam.nearPlane=.054f;cam.roll=roll;
  if(view==0){
   auto aim=p+Y*(size.height*.45f)+dir*(l*.28f);
   float range=l+6.6f+abs(speed)*.132f;
   // Keep the trolley wire out of the centre of the chase view.
   auto eye=p-forward(trail+lookYaw+(bus()?0.f:.147f))*(range*cos(lookPitch))+
            Y*(size.height+2.64f+speed*.04f-range*sin(lookPitch)-grade*range*.37f);
   eye.y=streets.cameraCeiling(aim,eye);
   float t=streets.cameraRange(aim,eye);
   cam.eye=mix(aim,eye,clamp(t-.017f,.16f,1.f));
   if(t<.94f)cam.eye.y=streets.cameraCeiling(aim,at(cam.eye,max(cam.eye.y,p.y+size.height+1.46f)));
   cam.dir=unit(aim-cam.eye);
   cam.fov=60.f+min(8.f,abs(speed)*.35f);cam.roll*=.26f;
  }else{
   float x=bus()?.484f:.347f;
   if(view==1)cam.eye=p+dir*(l-1.024f)+side*x+up*(size.cabHeight+.034f);
   else cam.eye=p+dir*(l+.41f)+up*size.cabHeight;
   float pitch=lookPitch+grade*cos(lookYaw)-(view==1?.107f:.061f)-impact*.032f;
   cam.dir=forward(yawOf(dir)+lookYaw)*cos(pitch)+Y*sin(pitch);
   cam.fov=view==1?76:69;
  }
 }
 void glass(Renderer&r)const{
  if(!active||view!=1)return;
  auto side=unit(out(dir)),up=unit(cross(side,dir));
  auto k=line().kind;
  auto windshield=surface::Windscreen::of(k);
  auto&c=r.optics.cabin;
  c.place(side,up,dir,r.cam.eye-p,size().halfWidth-.012f,windshield.front,size().height);
  c.windshield={windshield.sill,windshield.span,windshield.height};
  c.curve={windshield.front,windshield.slope,windshield.crown};
  c.sweep={windshield.phase(r.visualTime(),r.climate().rain),windshield.reach,1.f};
 }
 void draw(Renderer&r,const City&){
  if(!active||view==2)return;
  mesh.clear();
  surface::vehicle(mesh,line(),p,dir,travel,0,r.quality,smoothstep(0.f,1.f,doors),braking,view==1,steer);
  if(view==1)surface::controls(mesh,line().kind,p,dir,speed,steer,power,doors);
  surface::Windscreen::of(line().kind).blades(mesh,p,dir,r.visualTime(),r.climate().rain);
  gpu.upload(mesh,GL_STREAM_DRAW);r.global();r.draw(gpu);
 }
 void hud(Interface&ui)const{
  if(!active)return;
  auto&rt=line();auto&call=rt.stops[next];
  float gap=max(0.f,call.s-s),off=dist(p,rt.pos(s));
  float x=ui.touch?(ui.w-292.f)*.5f:ui.w-316.f,y=ui.h-150.f;
  bool stop=atStop()>=0&&abs(speed)<.12f;
  bool approaching=gap>zone()&&gap<=sq(speed)/(2*brakeRate())+speed*.84f+2.f;
  string cue;
  u32 tint=muted;
  if(terminal()&&!wantOpen){
   cue=rt.reverse<0?"R   Repeat route":"R   Return service";tint=mint;
  }else if(wantOpen||doors>0){
   cue=wantOpen?"E   Close doors":"Doors closing";tint=amber;
  }else if(stop){cue="E   Open doors";tint=mint;}
  else if(manual&&off>6.f){cue="R   Return to route";tint=amber;}
  else if(!manual&&trafficLimit<speed+.1f){cue="Traffic ahead";tint=amber;}
  else if(approaching){cue="Brake for stop";tint=amber;}
  else if(bus()){
   auto turn=std::lower_bound(bends.begin(),bends.end(),s-2.f,[](const Bend&b,float at){return b.s<at;});
   if(manual&&dot(dir,rt.dir(s))<-.42f){cue="R   Wrong direction";tint=amber;}
   else if(turn!=bends.end()&&turn->s-s<clamp(5.f*speed,32.f,95.f)){
    int metres=int(round(max(0.f,turn->s-s)));
    cue=turn->turn>0?"Right":"Left";
    cue+=metres>8?" in "+integer(metres)+" m":" turn";
    tint=mint;
   }else cue=manual?"Manual steering":"A / D   Take steering";
  }else cue="On rails";
  ui.round(x,y,292,119,11,ink,.94f);
  ui.badge(x+14,y+20,rt.code,mint);
  ui.text(x+82,y+20,16,rt.destination,paper,194);
  ui.text(x+14,y+56,37,integer(int(abs(speed)*3.6f+.5f)),paper,64);
  ui.text(x+15,y+82,13,speed<-.1f?"R   km/h":"km/h",muted);
  ui.text(x+89,y+48,18,call.name,paper,187);
  string distance=gap<1000.f?integer(int(round(gap)))+" m":
                         integer(int(gap*.001f))+"."+integer(int(gap*.01f)%10)+" km";
  ui.text(x+89,y+72,15,stop?"At stop":distance,approaching?amber:mint,79);
  ui.text(x+277,y+72,14,integer(next+1)+" / "+integer(int(rt.stops.size())),muted,80,1);
  ui.rect(x+15,y+92,262,2,0x354757);
  ui.rect(x+15,y+92,262*clamp(s/rt.length,0.f,1.f),2,mint);
  ui.text(x+15,y+106,13,cue,tint,176);
  ui.text(x+277,y+106,13,braking?"BRAKE":power>.06f?"POWER":"COAST",braking?amber:muted,79,1);
 }
};
