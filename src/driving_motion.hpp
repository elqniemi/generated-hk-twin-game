#pragma once
#include "driving_world.hpp"

namespace driving_detail {
inline float approach(float a,float b,float rate,float dt){return mix(a,b,1.f-exp(-rate*dt));}
inline float wrap(float a){return std::remainder(a,2.f*PI);}
struct Spring {
 float value=0,rate=0;
 void step(float target,float frequency,float dt){
  float offset=value-target,v=rate+frequency*offset,fall=exp(-frequency*dt);
  value=target+(offset+v*dt)*fall;
  rate=(rate-frequency*v*dt)*fall;
 }
};
// Rear contact history lives in the simulation. Additional shutter samples
// can render it repeatedly without stamping duplicate tracks on the road.
struct Skids {
 struct Pair {vec3 center,across;float time,strength;};
 static constexpr int limit=56;
 array<Pair,limit> samples{};
 int count=0,next=0;
 float clock=0;
 const Pair&latest(int age)const{return samples[(next+limit-1-age)%limit];}
 void tick(vec3 p,vec3 d,float dt,float strength){
  clock+=dt;
  if(strength<.17f)return;
  if(count&&dist(p,latest(0).center)<.36f)return;
  samples[next]={p,out(d),clock,strength};
  next=(next+1)%limit;count=min(limit,count+1);
 }
};
struct CarState {
 bool active=false,parked=false,deck=false;
 vec3 p{};
 float yaw=0,speed=0,rpm=1650,throttle=0,brake=0,slip=0,impact=0,clatter=0;
 int gear=1,view=0;

 float steer=0,wheelAngle=0,lateral=0,yawRate=0,handbrake=0,reverseHold=0,shift=0;
 float pitch=0,bank=0,rough=0,ride=0,travel=0,trafficTime=0,clock=0;
 Skids skids;
 float tunnelCover=0;
 float offsetYaw=0,offsetPitch=0,lookWait=0,trail=0,trailPitch=0,effect=0,backing=0;
 vec3 residual{};
 Spring rollLoad,pitchLoad,compression;
 array<float,4> rotation{},suspension{};

 static constexpr float front=1.284f,rear=1.78f,base=front+rear;
 static vec3 axle(int j){
  return {(j&1)?rear:-front,.332f,(j<2?-1:1)*((j&1)?.82f:.854f)};
 }
 vec3 velocity()const{
  vec3 d=forward(yaw);return d*speed+out(d)*lateral;
 }
 void sync(Walker&w)const{
  w.p=p;w.mode=deck?-4:-1;w.v=velocity();w.yaw=yaw;w.pitch=pitch;
 }
 bool near(vec3 q)const{return parked&&dist(q,p)<5.4f&&abs(q.y-p.y)<1.55f;}
 void cycleView(){
  view=(view+1)%3;offsetYaw=offsetPitch=lookWait=0;trail=yaw;trailPitch=pitch;
 }
 void look(float dx,float dy){
  offsetYaw=view==0?wrap(offsetYaw+dx):clamp(offsetYaw+dx,-1.62f,1.62f);
  offsetPitch=clamp(offsetPitch+dy,view==0?-1.03f:-.75f,view==0?.24f:.8f);
  if(abs(dx)+abs(dy)>.00001f)lookWait=.86f;
 }
 // Relative velocity at a rear tyre contact tends to zero when it has
 // grip. Under handbrake that restoring force drops and yaw can build up.
 // The velocity itself stays in the world frame during the turn.
 void dynamics(Controls in,float dt,float rain){
  const float input=clamp(in.fwd,-1.f,1.f),turn=clamp(in.strafe,-1.f,1.f);
  const bool lock=in.jump||in.vertical>0;
  handbrake=approach(handbrake,lock?1.f:0.f,lock?15.f:8.f,dt);
  float u=abs(speed);
  bool changing=(input<0&&gear>0)||(input>0&&gear<0);
  if(changing&&u<.22f){
   reverseHold+=dt;
   if(reverseHold>=(input<0?.29f:.095f)){
    gear=input<0?-1:1;changing=false;shift=0;reverseHold=0;
   }
  }else reverseHold=0;
  float pedal=changing?0.f:abs(input);
  throttle=approach(throttle,pedal,pedal>throttle?10.f:24.f,dt);
  brake=approach(brake,max(changing?abs(input):0.f,handbrake*.73f),22.f,dt);
  float grip=(1.f-.21f*rain)*(1.f-.43f*rough);
  float drag=.53f+.025f*u+.00136f*u*u+rough*(1.4f+u*.44f);
  float motive=gear<0?-5.7f:min(10.7f,452.f/max(24.f,u));
  float power=changing?0.f:throttle*(shift>.029f?.21f:1.f)*(1.f-handbrake);
  float slope=-9.81f*sin(pitch)*smoothstep(.2f,1.6f,u);
  float accel=motive*power*grip+slope;
  float resistance=drag+grip*max(changing?16.8f*abs(input):0.f,handbrake*10.4f);
  float old=speed;
  speed=clamp(speed+accel*dt,-10.f,71.f);
  speed-=clamp(speed,-resistance*dt,resistance*dt);
  if(abs(speed)<.035f&&power<.08f)speed=0;
  steer=approach(steer,turn,turn==0?13.f:steer*turn<0?12.f:8.6f,dt);
  u=abs(speed);
  float lateralLimit=(13.25f+.0033f*u*u)*grip;
  float lockAngle=min(.58f,atan(base*(14.1f+.0033f*u*u)/max(1.f,u*u)));
  wheelAngle=lockAngle*steer;
  float target=speed*tan(wheelAngle)/base;
  float drift=handbrake*smoothstep(3.f,10.f,u);
  target*=1.f+.69f*drift;
  float maximum=lateralLimit/max(1.f,u)*(1.f+.71f*drift);
  target=clamp(target,-maximum,maximum);
  // Stability control unwinds excess sideslip once the rear axle grips.
  target+=clamp(lateral/max(5.f,u),-.48f,.48f)*sign(speed)*(1.f-drift)*smoothstep(6.f,15.f,u)*.61f;
  yawRate=approach(yawRate,target,13.4f-5.3f*drift,dt);
  if(u<.02f)yawRate=0;
  float angle=yawRate*dt;
  yaw=wrap(yaw+angle);
  float magnitude=sqrt(speed*speed+lateral*lateral);
  float side=lateral*cos(angle)-speed*sin(angle);
  float desired=rear*yawRate;
  float force=clamp((desired-side)*(17.5f-13.6f*drift),-lateralLimit,lateralLimit);
  force*=1.f-.55f*drift;
  lateral=side+force*dt;
  float sideways=abs(lateral-desired);
  if(u<1.f)lateral*=exp(-dt*13.f);
  // Tyre scrub spends energy. Resolving the changing basis must never
  // produce forward acceleration out of a powerslide or a steering input.
  // Bound recovery after a broadside impact. Shedding lateral speed
  // must not catapult a nearly stationary car along its nose.
  speed=sign(speed)*min(abs(speed)+12.f*dt,sqrt(max(0.f,magnitude*magnitude-sq(lateral))));
  speed*=exp(-dt*min(.86f,sideways*.037f));
  slip=approach(slip,max(.83f*handbrake,smoothstep(.55f,4.4f,sideways))*smoothstep(1.f,5.f,u),12.f,dt);
  pitchLoad.step(.00134f*clamp((speed-old)/dt,-17.f,11.f),19.f,dt);
  rollLoad.step(.0021f*clamp(force,-16.f,16.f),16.f,dt);
  shift=max(0.f,shift-dt);
  constexpr float redline[]={10.7f,16.3f,26.1f,36.3f,47.6f,59.f,72.f};
  if(gear>0&&shift<=0){
   if(gear<6&&u>redline[gear]*.96f){gear++;shift=.113f;}
   else if(gear>1&&u<redline[gear-1]*.77f){gear--;shift=.093f;}
  }
  float motor=max(1650.f+throttle*2630.f,11800.f*u/redline[max(0,gear)]);
  rpm=approach(rpm,min(11800.f,motor),shift>0?24.f:14.f,dt);
  for(int j=0;j<4;j++){
   float roadSpeed=speed+axle(j).z*yawRate;
   if(j&1)roadSpeed*=1.f-handbrake;
   rotation[j]=wrap(rotation[j]+roadSpeed*dt/.328f);
  }
  travel+=speed*dt;
 }
 void suspensionAt(const Streets&map,float dt,bool init=false){
  vec3 d=forward(yaw),r=out(d);
  float frontY=0,rearY=0,side=0;
  array<float,4> heights;
  for(int j=0;j<4;j++){
   vec3 a=axle(j),q=p-d*a.x-r*a.z;
   auto floor=map.support(q,d,deck,.76f);
   float h=floor.valid?floor.height:p.y;
   heights[j]=clamp(h-p.y,-.46f,.46f);
   ((j&1)?rearY:frontY)+=heights[j]*.5f;
   side+=heights[j]/(-4.f*a.z);
  }
  float grade=clamp(atan((frontY-rearY)/base),-.29f,.29f);
  float tilt=clamp(atan(side),-.24f,.24f);
  pitch=init?grade:approach(pitch,grade,30.f,dt);
  bank=init?tilt:approach(bank,tilt,26.f,dt);
  float mean=(frontY*rear+rearY*front)/base;
  compression.step(clamp(mean,-.04f,.084f),29.f,dt);
  if(init)compression.value=mean;
  ride=max(-.013f,compression.value)+.009f;
  for(int j=0;j<4;j++){
   vec3 a=axle(j);
   float travel=heights[j]+a.x*sin(pitch+pitchLoad.value)+a.z*sin(bank+rollLoad.value)-ride;
   suspension[j]=clamp(travel,-.085f,.096f);
  }
 }
 mat4 frame()const{
  vec3 d=forward(yaw);
  vec3 f=d*cos(pitch+pitchLoad.value)+Y*sin(pitch+pitchLoad.value);
  vec3 u=cross(out(d),f);
  vec3 r=out(d)*cos(bank+rollLoad.value)+u*sin(bank+rollLoad.value);
  return mat4(vec4(-f,0),vec4(cross(r,f),0),vec4(-r,0),vec4(p+Y*ride,1));
 }
 void chase(float dt){
  lookWait-=dt;
  if(lookWait<=0&&abs(speed)>1.65f){
   offsetYaw=approach(offsetYaw,0,4.2f,dt);
   offsetPitch=approach(offsetPitch,0,4.2f,dt);
  }
  float follow=yaw+clamp(atan(lateral/max(4.f,abs(speed))),-.34f,.34f)*.55f;
  trail=wrap(trail+wrap(follow-trail)*(1.f-exp(-dt*7.4f)));
  trailPitch=approach(trailPitch,pitch,8.f,dt);
  effect=approach(effect,smoothstep(1.5f,53.f,abs(speed)),4.6f,dt);
  backing=approach(backing,gear<0?smoothstep(.35f,3.8f,-speed):0.f,6.1f,dt);
 }
 void lens(Camera&c,const Streets&map)const{
  c.interior=0;c.nearPlane=.045f;
  float aspect=c.halfViewport.y>0?c.halfViewport.x/c.halfViewport.y:16.f/9;
  float shake=impact*.026f*sin(impact*27.f);
  if(view==0){
   float angle=trail+offsetYaw;
   vec3 target=p+Y*(.74f+ride+shake),ahead=forward(angle);
   float orbit=smoothstep(.22f,1.52f,abs(offsetYaw));
   // Lift and pull back for reversing. Keep the steering reference stable
   // and yield to an explicit orbit or pitch adjustment by the driver.
   float reverse=backing*(1-orbit)*(1-smoothstep(.03f,.32f,abs(offsetPitch)));
   float down=clamp(.359f-trailPitch*.68f-offsetPitch+.19f*reverse,.101f,1.41f);
   float steep=smoothstep(.32f,.92f,down);
   float portrait=orbit*(1-steep);
   vec3 boom=(Y*sin(down)-ahead*cos(down))*(5.86f+.86f*effect-.59f*portrait+1.46f*reverse);
   float t=map.cameraRange(target,target+boom);
   c.eye=target+boom*t;
   // Pull the boom up around the chassis when a wall blocks the lens.
   // Preserve the eye-to-car distance needed to see the full wheelbase.
   float room=sqrt(max(0.f,sq(4.96f)-len2(horiz(boom*t))));
   auto tunnel=road_tunnels::locate(p);
   float ground=tunnel.level(p)?p.y:map.terrain(c.eye);
   c.eye.y=max(c.eye.y,max(target.y+room,ground+.49f));
   float roof=map.cameraCeiling(target,c.eye);
   if(c.eye.y>roof){
    c.eye.y=roof;
    // Trade height for horizontal distance if there is room behind us.
    float reach=sqrt(max(0.f,sq(4.96f)-sq(roof-target.y)));
    if(reach>dist(target,c.eye)){
     vec3 next=at(target-ahead*reach,roof);
     float clear=map.cameraRange(target,next);
     if(reach*clear>dist(target,c.eye)){
      c.eye=mix(target,next,clear);c.eye.y=map.cameraCeiling(target,c.eye);
     }
    }
    t=min(t,distance(target,c.eye)/4.96f);
   }
   float close=1.f-smoothstep(.66f,.999f,t);
   float follow=(1-steep)*(1-orbit)*(1-close);
   vec3 aim=mix(p+Y*(.51f+ride),target+ahead*(2.44f+effect)+Y*(trailPitch*2.35f),follow);
   aim=mix(aim,p+Y*(.51f+ride)-ahead*2.13f,reverse*(1-close));
   c.fov=57.f+10.f*effect-7.f*portrait+11.f*close+4.f*steep+5.f*reverse;
   // Look far enough down to keep the back tyres in frame on a descent.
   // Use actual projected corners so an orbital view can still look ahead
   // on a normal straight without cropping the car at elevated angles.
   float tilt=atan(c.eye.y-aim.y,max(.2f,dot(aim-c.eye,ahead)));
   mat4 frame=this->frame();
   for(float x:{-2.32f,2.32f})for(float z:{-.92f,.92f}){
    vec3 corner=vec3(frame*vec4(x,0,z,1))-c.eye;
    tilt=max(tilt,atan(-corner.y,dot(corner,ahead))-radians(c.fov*.46f));
   }
   tilt=min(tilt,1.52f);
   c.dir=ahead*cos(tilt)-Y*sin(tilt);
   c.roll=-rollLoad.value*.46f+shake*.29f;
   // The renderer's last viewport is available before the next projection.
   // Reserve enough horizontal angle for a side-on car in a narrow window.
   if(aspect<1.32f){
    vec3 side=unit(cross(c.dir,Y*cos(c.roll)+out(ahead)*sin(c.roll)));
    float width=0;
    for(float x:{-2.32f,2.32f})for(float y:{0.f,1.05f})for(float z:{-1.f,1.f}){
     vec3 corner=vec3(frame*vec4(x,y,z,1))-c.eye;
     width=max(width,abs(dot(corner,side))/max(.14f,dot(corner,c.dir)));
    }
    c.fov=max(c.fov,min(94.8f,degrees(2.f*atan(width/max(.28f,.94f*aspect)))));
   }
   return;
  }
  mat4 basis=frame();
  // Keep the glass clear of both lower HUD corners at the default seat.
  vec3 eye=view==1?vec3(-.018f,.824f,0):vec3(-1.18f,.76f,0);
  eye.y+=shake*.63f;
  c.eye=vec3(basis*vec4(eye,1.f));
  float tilt=offsetPitch-(view==1?.150f:.095f);
  vec3 local=vec3(-cos(offsetYaw)*cos(tilt),sin(tilt),-sin(offsetYaw)*cos(tilt));
  c.dir=unit(mat3(basis)*local);
  c.roll=atan(dot(vec3(basis[1]),unit(out(c.dir))),basis[1].y)+shake*.23f;
  // Preserve the mirror span when a narrower window brings the minimap
  // inwards. Leave some room for the increase in field of view at speed.
  float field=view==1?80.f+clamp((16.f/9-aspect)*45.f,0.f,11.5f):66.f;
  c.fov=mix(field,min(field+7.f,94.8f),effect);
  c.nearPlane=view==1?.023f:.041f;
 }
};
} // namespace driving_detail
