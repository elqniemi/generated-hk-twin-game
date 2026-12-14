#pragma once
// Tick with player physics, never with the presentation frame rate. A
// filtered turn rate creates a short chest-camera lag while mouse aim and
// collision still use the instantaneous heading.
struct Motion {
 float yaw=0,pitch=0,grade=0;
 vec2 turn{},push{};
 bool ready=false;
 // A foot plants on actual contact changes, independent of the stride
 // oscillator. This critically damped pulse reaches its maximum 42 ms
 // after contact and cannot build up while running down a long flight.
 float contact=0,load=0;
 bool footfall(float rise,float distance,bool planted,float dt){
  bool hit=planted&&distance>.00001f&&abs(rise)>.052f+.23f*distance&&abs(rise)<.285f;
  if(hit){
   contact=clamp(abs(rise)*(rise<0?1.19f:1.f)/.162f,.32f,1.3f);
   load=0;
  }
  float k=24.f*max(0.f,dt),e=exp(-k);
  load=(load+contact*k)*e;
  contact*=e;
  return hit;
 }
 void integrate(float heading,float tilt,vec3 velocity,vec3 initial,float rise,float dt){
  if(dt<=0)return;
  if(ready){
   float angle=heading-yaw;
   vec2 change(atan2(sin(angle),cos(angle)),tilt-pitch);
   if(length(change)>.75f)turn={};
   else turn=mix(turn,clamp(change/dt,vec2(-9),vec2(9)),1.f-exp(-13.f*dt));
  }
  ready=true;yaw=heading;pitch=tilt;
  vec3 accel=(velocity-initial)/dt;
  vec2 force(dot(accel,forward(yaw+PI*.5f)),dot(accel,forward(yaw)));
  push=mix(push,clamp(force,vec2(-24),vec2(24)),1.f-exp(-7.3f*dt));
  float climb=length(velocity)>.2f?clamp(rise/dt,-2.f,2.f):0.f;
  grade=mix(grade,climb,1.f-exp(-6.5f*dt));
 }
 static float cadence(float speed,bool walk){
  // Half a revolution per footfall. A 1.6 m/s walk has ~77 cm steps.
  return walk?mix(4.68f,4.08f,smoothstep(.35f,1.58f,speed)):
              mix(2.42f,1.24f,smoothstep(3.f,11.f,speed));
 }
};
