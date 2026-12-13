#pragma once
#include "sound_dsp.hpp"

namespace hk_sound {
// A quiet, indistinct crowd. Three independently excited pairs of vowel
// resonances with short voiced pulses, breath and gaps. No speech samples.
struct Murmur {
 Resonance vowel,formant;
 float pitch=0,slope=0,pan=0,env=0,phase=0;
 int wait=0,age=0,duration=0;
 void tick(Stereo&mix,Random&r,float level,float registerHz){
  if(wait){--wait;return;}
  if(age==duration){
   if(level<.016f){wait=3600;return;}
   pitch=registerHz*r.range(.87f,1.14f);
   slope=r.range(-.29f,.22f);
   pan=r.range(-.8f,.8f);
   vowel.set(r.range(330,720),4);formant.set(r.range(950,1960),6);
   age=0;duration=int(r.range(4300,15100));env=r.range(.013f,.024f);
  }
  float u=float(age)/duration;
  phase+=pitch*(1+slope*u)*dt;
  if(phase>=1)phase-=1;
  float excitation=(phase<.1f?1.f:-.11f)+r.noise()*.32f;
  float syllable=vowel.ring(excitation)+.46f*formant.ring(excitation);
  mix.add(syllable*env*level*u*(1-u)*4,pan);
  if(++age==duration)wait=int(r.range(650,r.unit()<.3f?59000.f:5100.f));
 }
};

struct Streets {
 Random rng;
 Murmur crowd[3];
 Osc motor,rumble,bus,high,low,locator;
 Osc engine,firing,gearbox;
 Bell gate;
 bool nearGate=false;
 float pitch=0,pan=0,click=0,passing=0,duration=1,direction=0;
 int carWait=8000,hornWait=313000,horn=0,crossWait=7000,gateWait=170000;
 void tick(Stereo&mix,const Scene&s,const Colour&l,const Colour&r,float outdoors){
  float level=s.road*outdoors;
  // Local tyre spray follows the actual nearest vehicle envelope. Offset
  // a slower pass to suggest the changing bearing and pitch of other lanes.
  if(carWait>0)--carWait;
  if(!carWait&&(passing>=1||passing==0)){
   pitch=rng.range(53,99);direction=rng.noise()<0?-1.f:1.f;
   duration=rng.range(2.4f,5.9f);passing=dt;
  }
  float t=clamp(2*passing-1,-1.f,1.f);
  float near=carWait?0.f:sq(1-t*t);
  pan=.57f*s.roadPan+.49f*t*direction;
  if(!carWait&&(passing+=dt/duration)>=1)carWait=int(hz*rng.range(.42f,3.8f));
  float freq=pitch*(1-.062f*t+.032f*near);
  float drive=.014f*motor.wave(freq)+.01f*rumble.wave(freq*2.013f)+.005f*bus.wave(freq*3.04f);
  float hiss=(.013f+.022f*s.wet)*l.air+(.006f+.008f*s.wet)*r.spray;
  mix.add(level*(near*(drive+hiss+.034f*r.body)+.037f*l.bass+.026f*r.body+.36f*hiss)
          *(1-.61f*s.car),pan);
  float revs=engine.wave(s.carHz)+.52f*firing.wave(s.carHz*2.013f)+.21f*gearbox.wave(s.carHz*4.08f);
  float close=s.car*s.car*outdoors;
  float tyres=(.029f+.045f*s.wet)*r.air+(.007f+.009f*s.wet)*r.spray;
  mix.add(close*(tyres+.045f*l.body+(.014f+.019f*s.bus)*revs+(.041f+.038f*s.bus)*r.bass),s.carPan);
  if(--hornWait<=0){
   hornWait=int(hz*rng.range(21,51));
   if(level>.38f){horn=int(hz*rng.range(.12f,.29f));}
  }
  if(horn>0){
   float note=low.wave(395+5*t)+.66f*high.wave(491+6*t);
   mix.add(note*level*min(1.f,horn*.0015f)*.019f,s.roadPan);--horn;
  }
  // Slow locator, interrupted transition, then the short green pulse
  // train. Static fallback poles have only the locator.
  if(--crossWait<=0){
   crossWait=s.crossingLight==2?4940:s.crossingLight==1?14300:42720;
   click=s.crossing*s.crossing*(.62f+.38f*smoothstep(.03f,.2f,s.day));
  }
  if(click>.0001f){
   mix.add(click*(.055f*locator.wave(958)+.044f*l.air),s.crossPan);
   click*=s.crossingLight==2?.9986f:.9978f;
  }
  crowd[0].tick(mix,rng,s.people,116);
  crowd[1].tick(mix,rng,s.people,186);
  crowd[2].tick(mix,rng,s.people,157);
  if(s.gate<.78f)nearGate=false;
  if(s.gate>.93f&&!nearGate){
   nearGate=true;gateWait=99600;
   gate.strike(1118,.044f,s.gatePan,false);
  }else if(--gateWait<=0){
   gateWait=int(hz*rng.range(2.5f,8.f));
   if(s.gate>.07f)gate.strike(rng.range(1010,1180),.026f*s.gate,s.gatePan,false);
  }
  gate.tick(mix);
 }
};

struct Ventilation {
 Osc fan,hum,blade,pump,chain,sprocket,belt;
 void tick(Stereo&mix,const Scene&s,const Colour&l,const Colour&r,float cabin){
  float level=max(cabin,max(s.inside,.75f*s.station));
  float fanTone=fan.wave(49.93f)+.63f*hum.wave(100.18f)+.39f*blade.wave(194.7f);
  float swell=.85f+.14f*pump.wave(.235f);
  mix.add(fanTone*level*swell*.0062f);
  float air=level*(.65f+.35f*s.station+.19f*cabin)*swell;
  mix.l+=air*(l.bass*.026f+l.body*.032f+l.air*.011f);
  mix.r+=air*(r.bass*.026f+r.body*.032f+r.air*.011f);
  if(s.escalator>.001f){
   float step=chain.wave(1.47f);
   float roller=sq(sat(4*step-3));
   float drive=.008f*sprocket.wave(72.5f)+.005f*belt.wave(290.1f);
   mix.add(sq(s.escalator)*(drive+.025f*l.body+.015f*r.air+
           roller*(.041f*r.body+.02f*l.air)),s.escalatorPan);
  }
 }
};

struct Wheels {
 Random rng;
 Osc gear,traction,whine,field,rail,beating,flange,axle,wobble,windows,gaps;
 Resonance joint,truck,girder;
 float until=2.2f,hit=0,side=0,bogie=1;
 int axleIndex=0;
 void init(u32 key){
  rng.init(key);joint.set(743,10);truck.set(124,4);girder.set(83,5);
 }
 void tick(Stereo&mix,const Scene&s,const Colour&l,const Colour&r,float cabin){
  if(s.pass>.0001f){
   // Window pillars and inter-car gaps move past the listener at the
   // relative speed of the two consists, even while our own car is still.
   float rhythm=.78f+.088f*windows.wave(s.relativeSpeed/2.16f)+
                .32f*sq(sat(gaps.wave(s.relativeSpeed/22)*4-3));
   float sweep=.064f*l.bass+.066f*r.body+.028f*l.air;
   mix.add(s.pass*rhythm*sweep,s.passPan);
  }
  float speed=s.speed,v=sat(speed/25.f);
  float move=smoothstep(.04f,2.4f,speed);
  if(s.train<.0001f||move<.0001f)return;
  // Wheel circumference ~2.65 m. Two axles per bogie excite the rail
  // across a short seam, followed by a variable length of welded track.
  until-=speed*dt;
  if(until<=0){
   static constexpr float spacing[]={2.23f,12.6f,2.23f,5.f};
   until+=spacing[axleIndex];
   if(axleIndex==3)until+=rng.range(0,29);
   bogie=axleIndex<2?1.f:-1.f;
   axleIndex=(axleIndex+1)&3;hit=rng.range(.43f,1.f);
   side=rng.noise()*.13f;
  }
  float rotation=speed/2.65f;
  float roll=.86f+.089f*axle.wave(rotation)+.074f*wobble.wave(rotation*2.03f);
  float gain=s.train*move;
  float pressure=gain*(.16f+.84f*v)*roll;
  float airRush=pressure*(.67f+.48f*s.inside);
  mix.l+=airRush*(.051f*l.body+.062f*l.bass+.021f*l.air);
  mix.r+=airRush*(.051f*r.body+.062f*r.bass+.021f*r.air);
  float kick=rng.noise()*hit;
  hit*=.9986f;if(hit<1e-10f)hit=0;
  float knock=joint.ring(kick)*.078f+truck.ring(kick)*.145f;
  float fore=bogie*.42f*s.trackFront*cabin;
  mix.add(gain*knock*(.42f+.58f*v)*(1+.36f*bogie*s.alongCar),s.trainPan*.69f+side+fore);
  if(s.bridge>.001f){
   float resonance=girder.ring(kick+r.air*.28f);
   mix.add(s.bridge*pressure*(.105f*resonance+.045f*r.bass),s.trainPan);
  }
  // Variable-frequency motor banks. The gear pitch follows wheel speed,
  // while electrical harmonics emerge under traction and regeneration.
  float load=.19f+.81f*abs(s.accel);
  float motor=rotation*13.8f;
  float fundamental=gear.wave((29+motor)*s.trainPitch);
  float inverter=traction.wave((68+motor*3.01f)*s.trainPitch)+
                 .45f*whine.wave((116+motor*5.96f)*s.trainPitch);
  float hum=field.wave((47+motor*1.98f)*s.trainPitch);
  float driven=.016f*fundamental+.014f*hum+.012f*inverter*(1-.57f*v);
  mix.add(gain*(driven*load+.038f*l.bass*v),s.trainPan);
  // On curves the two wheel/rail contact patches beat slightly out of
  // tune. At low speed brake squeak replaces rolling hiss.
  float curve=abs(s.bend)*(.24f+.76f*v);
  float pitch=(1094+speed*8.3f+24*roll)*s.trainPitch;
  float rub=rail.wave(pitch)+.66f*beating.wave(pitch*1.008f+5);
  float squeak=flange.wave((2180+speed*14.1f+18*roll)*s.trainPitch);
  float braking=sat(-s.accel)*(1-smoothstep(2.f,10.f,speed));
  float grind=.015f*rub*curve+.011f*squeak*braking+.029f*(curve+braking)*l.air;
  mix.add(grind*gain,s.trainPan+.45f*cabin*s.bend*s.trackSide);
 }
};

struct Doors {
 Osc servo,pulley,alert,over;
 Resonance latch;
 float hiss=0,clunk=0,tickGain=0;
 int timer=0;
 void start(){latch.set(269,5);}
 void transition(const Scene&old,const Scene&s,bool same){
  if(s.stop<0||s.train<.04f||!same)return;
  if(old.stop<0||(old.open<=.005f&&s.open>.005f))hiss=1;
  if((old.open<.995f&&s.open>=.995f)||(old.open>.005f&&s.open<=.005f)){
   clunk=s.open>.5f?.65f:1;hiss=max(hiss,.31f);
  }
 }
 void tick(Stereo&mix,const Scene&s,const Scene&target,const Colour&l,const Colour&r){
  float moving=4*s.open*(1-s.open);
  float gain=s.train*s.doorGain;
  float freq=(112+moving*101)*s.trainPitch;
  float whirr=servo.wave(freq)+.42f*pulley.wave(freq*3.05f);
  float sound=moving*(.019f*whirr+.067f*l.body+.053f*r.air)+hiss*(.048f*r.air+.024f*l.spray);
  if(clunk>1e-6f)sound+=clunk*.145f*latch.ring(l.air);
  clunk*=.9987f;hiss*=.99986f;
  if(clunk<1e-7f)clunk=0;
  if(hiss<1e-7f)hiss=0;
  bool closing=target.stop>=0&&!target.last&&target.remaining<2.8f&&target.remaining>.45f;
  if(!closing)timer=0;
  else if(--timer<=0){timer=8070;tickGain=1;}
  if(tickGain>.0001f){
   float beep=alert.wave(739)+.35f*over.wave(1479);
   sound+=.058f*beep*tickGain*min(1.f,(8070-timer)*.006f);tickGain*=.99932f;
  }
  mix.add(sound*gain,s.doorPan*.8f);
 }
};
} // namespace hk_sound
