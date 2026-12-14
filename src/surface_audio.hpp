#pragma once
#include "surface_transit.hpp"
#include "sound_transport.hpp"

namespace hk_sound {
// A separate voice follows the occupied service. Reuse the rail and door
// synthesis without feeding a surface route into the MTR announcement bank.
struct SurfaceAudio {
 Mailbox box;
 Scene target{},current{};
 Wheels wheels;
 Doors doors;
 Bell bell;
 Osc motor,firing,fan,ring,bracket;
 Random rng{852};
 Colour left,right;
 float gain=0;
 bool departure=true;
 SurfaceAudio(){wheels.init(852);doors.start();}
 template<class Driver,class Ride>void update(const Driver&driver,const Ride&ride){
  Scene s;
  if(driver.active||ride.active){
   s.aboard=true;s.run=driver.active?driver.route:ride.route;
   auto kind=surface::routes.at(s.run).kind;
   s.line=int(kind);
   s.speed=driver.active?abs(driver.speed):ride.state.speed;
   s.accel=driver.active?driver.power:ride.state.braking?-1.f:.46f;
   s.open=driver.active?driver.doors:ride.state.doors;
   if(driver.active){s.impact=driver.impact;s.clatter=driver.clatter;}
   s.stop=s.speed<.18f?0:-1;
   s.train=1;s.trainPitch=kind==surface::Kind::Tram?.83f:1.04f;
   s.doorPan=-.48f;
  }
  box.publish(s);
 }
 void mix(float*dst,int count){
  Scene frame;
  if(box.receive(frame)){
   if(frame.aboard){
    bool same=target.aboard&&frame.run==target.run;
    if(!same){departure=true;bell={};}
    if(frame.open>.75f)departure=true;
    if(frame.open<target.open&&target.open>.96f&&frame.open<=.96f&&same)
     bell.strike(954.f,.064f,-.5f,true);
    if(frame.speed>.4f&&departure){
     if(frame.line==int(surface::Kind::Tram))bell.strike(829.f,.113f,.1f,true);
     departure=false;
    }
    doors.transition(target,frame,same);
    current.trainPitch=frame.trainPitch;
    current.doorPan=frame.doorPan;
   }
   target=frame;
  }
  if(!target.aboard&&gain<.00001f){gain=0;return;}
  bool bus=target.line==int(surface::Kind::Minibus)||target.line==int(surface::Kind::DoubleDecker);
  for(int i=0;i<count;i++){
   follow(gain,target.aboard?1.f:0.f,.0014f);
   float speed=follow(current.speed,target.speed,.0012f);
   follow(current.accel,target.accel,.0017f);
   follow(current.open,target.open,.0026f);
   follow(current.impact,target.impact,.0036f);
   follow(current.clatter,target.clatter,.0023f);
   current.train=1;
   Stereo sound;
   left.filter(rng.noise());right.filter(rng.noise());
   if(target.line==int(surface::Kind::Ferry)){
    float moving=sat(speed/11.f),hz=24.f+moving*14.f;
    sound.add((motor.wave(hz)+.38f*firing.wave(hz*2.013f)+.52f*fan.wave(hz*1.019f))*(.013f+.024f*moving));
    sound.l+=moving*(.058f*left.body+.021f*left.air);
    sound.r+=moving*(.058f*right.body+.021f*right.air);
   }else if(bus){
    float load=sat(current.accel),moving=sat(speed/18.f);
    float hz=(target.line==int(surface::Kind::Minibus)?44.f:32.f)+speed*2.7f+load*18.f;
    float firingOrder=motor.wave(hz)+.56f*firing.wave(hz*2.01f)+.23f*fan.wave(hz*4.02f);
    sound.add(firingOrder*(.028f+.041f*load)+(.008f+.023f*load)*left.bass);
    sound.l+=moving*(.029f*left.body+.013f*left.air);
    sound.r+=moving*(.029f*right.body+.013f*right.air);
    if(current.impact>.001f)sound.add(sq(current.impact)*(.24f*left.bass+.11f*right.body));
    if(current.clatter>.001f)
     sound.add(current.clatter*(.073f*ring.wave(684.f)+.044f*bracket.wave(1153.f)+.09f*left.air));
   }else wheels.tick(sound,current,left,right,1);
   doors.tick(sound,current,target,left,right);bell.tick(sound);
   auto add=[&](float&sample,float v){sample=clamp(sample+gain*v*(1.f-abs(sample)),-1.f,1.f);};
   add(dst[2*i],sound.l);add(dst[2*i+1],sound.r);
  }
 }
};
}
