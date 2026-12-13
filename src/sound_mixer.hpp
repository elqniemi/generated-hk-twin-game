#pragma once
#include "sound_pa.hpp"
#include "sound_transport.hpp"

namespace hk_sound {
struct Mixer {
 Scene target{},s{};
 Random noise{},feet{},conversation{};
 Colour left,right;
 Shoe shoes[2];
 int foot=0;
 WeatherBed weather;
 Ventilation fan;
 Streets street;
 Wheels wheels;
 Doors doors;
 Space space;
 Bell bell;
 PublicAddress pa;
 Bystander bystanders[2];
 bool started=false,saidNext=false,saidDoors=false;
 float cabin=0,dcL=0,dcR=0,fade=0;
 float l1=0,r1=0,l2=0,r2=0;

 void init(u32 key){
  noise.init(key^0x685117a1);feet.init(key^0xf7a2c6e5);
  weather.init(key);street.rng.init(key^0xc828a148);
  conversation.init(key^0x79728c66);bystanders[1].wait=17420;
  wheels.init(key^0x43540e10);doors.start();
  started=true;
 }

 void update(const Scene&next,const SpeechBank&bank){
  // Starting a new seeded world also resets old room reflections, clocks
  // and oscillators so that replay does not depend on the previous world.
  if(started&&next.world!=target.world)*this=Mixer{};
  bool same=started&&next.line>=0&&next.line==target.line&&next.run==target.run;
  if(!started)init(next.world);
  if(!same||target.stop!=next.stop||target.next!=next.next){
   saidNext=saidDoors=false;
   pa.cancelled=true;
  }
  if(!next.aboard&&!pa.warning)pa.cancelled=true;
  if(next.crossingLight!=target.crossingLight)street.crossWait=1;
  s.crossingLight=next.crossingLight;
  doors.transition(target,next,same);
  // A full dwell is 18 s. Leave room for both languages before the
  // closing tones. Skip stale requests after waiting or changing trains.
  if(next.stop>=0&&!next.last&&!saidDoors&&next.train>.42f&&
     next.remaining<=8.4f&&next.remaining>bank.warningTime()+2.9f&&(next.aboard||next.station>.5f)){
   saidDoors=true;
   pa.play(bank,-1);
  }
  if(next.aboard&&next.stop<0&&next.next>=0&&!saidNext&&next.speed>2.65f&&
     next.remaining>(next.express?23.f:6.f)){
   saidNext=true;
   bell.strike(587.33f,.061f,-.2f,true);
   pa.play(bank,next.next);
  }
  target=next;
 }

 void strike(float weight){
  if(weight<=0||target.skid>.05f)return;
  shoes[foot].start(feet,target,clamp(weight,.15f,1.65f),foot?1.f:-1.f);
  foot=1-foot;
 }

 void controls(){
  // Slew continuous values every sample. Exact event timing and the RNG
  // stream are independent of SDL/Web Audio callback partitioning.
  constexpr float slow=.00032f,fast=.0013f;
  follow(s.rightX,target.rightX,fast);follow(s.rightZ,target.rightZ,fast);
  follow(s.rain,target.rain,slow);follow(s.wet,target.wet,slow);
  follow(s.day,target.day,slow);follow(s.inside,target.inside,slow);
  follow(s.hill,target.hill,slow);follow(s.water,target.water,slow);
  follow(s.boat,target.boat,slow);follow(s.boatPan,target.boatPan,slow);
  follow(s.boatHz,target.boatHz,slow);follow(s.wake,target.wake,slow);
  follow(s.wind,target.wind,slow);follow(s.road,target.road,slow);
  follow(s.car,target.car,slow);follow(s.carPan,target.carPan,slow);
  follow(s.carHz,target.carHz,slow);follow(s.bus,target.bus,slow);
  follow(s.roadPan,target.roadPan,slow);follow(s.people,target.people,slow);
  follow(s.peoplePan,target.peoplePan,slow);
  follow(s.crossing,target.crossing,slow);follow(s.crossPan,target.crossPan,slow);
  follow(s.station,target.station,slow);follow(s.skid,target.skid,fast);
  follow(s.gate,target.gate,slow);follow(s.gatePan,target.gatePan,slow);
  follow(s.escalator,target.escalator,slow);follow(s.escalatorPan,target.escalatorPan,slow);
  follow(s.train,target.train,slow);follow(s.speed,target.speed,fast);
  follow(s.accel,target.accel,slow);follow(s.bend,target.bend,slow);
  follow(s.trainPan,target.trainPan,slow);follow(s.doorPan,target.doorPan,fast);
  follow(s.doorGain,target.doorGain,slow);follow(s.trainPitch,target.trainPitch,slow);
  follow(s.trackSide,target.trackSide,fast);follow(s.trackFront,target.trackFront,fast);
  follow(s.alongCar,target.alongCar,slow);
  follow(s.open,target.open,fast);follow(cabin,target.aboard?1.f:0.f,slow);
  follow(s.bridge,target.bridge,slow);follow(s.pass,target.pass,slow);
  follow(s.passPan,target.passPan,slow);follow(s.relativeSpeed,target.relativeSpeed,slow);
 }

 void generate(float*dst,int count,const SpeechBank&bank){
  for(int j=0;j<count;j++){
   controls();
   left.filter(noise.noise());right.filter(noise.noise());
   Stereo mix;
   float outdoors=(1-s.inside)*(1-cabin);
   weather.tick(mix,s,left,right,outdoors);
   street.tick(mix,s,left,right,outdoors);
   if(bank.ready){
    bystanders[0].tick(mix,bank,conversation,s,-1);
    bystanders[1].tick(mix,bank,conversation,s,1);
   }
   fan.tick(mix,s,left,right,cabin);
   wheels.tick(mix,s,left,right,cabin);
   doors.tick(mix,s,target,left,right);
   for(auto&shoe:shoes)shoe.tick(mix,feet,left);
   mix.add(s.skid*(left.air*.064f+right.body*.089f));
   bell.tick(mix);
   float speech=pa.tick(bank);
   float background=1-.42f*pa.duck;
   mix.l*=background;mix.r*=background;
   mix.add(speech*.82f*s.train,pa.warning?s.doorPan*.31f:-.1f);
   float hall=max(s.station,s.inside*(1-cabin*.55f));
   space.reflect(mix,max(hall,cabin*.41f));
   // DC blocker and a smooth, monotonic output ceiling, including when
   // several transients land on the same frame.
   float air=.67f-.17f*cabin-.065f*hall;
   float x=follow(l2,follow(l1,mix.l,air),air),y=follow(r2,follow(r1,mix.r,air),air);
   float a=x-follow(dcL,x,.0022f),b=y-follow(dcR,y,.0022f);
   fade=min(1.f,fade+.001f);
   dst[2*j]=.96f*fade*a/sqrtf(1+a*a);
   dst[2*j+1]=.96f*fade*b/sqrtf(1+b*b);
  }
 }
};
} // namespace hk_sound
