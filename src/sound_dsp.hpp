#pragma once
#include "sound_scene.hpp"

namespace hk_sound {
constexpr int hz=48000;
constexpr float dt=1.f/hz;
inline float sat(float x){return clamp(x,0.f,1.f);}
inline float follow(float&v,float target,float k){
 v+=(target-v)*k;
 if(abs(v)<1e-18f)v=0;
 return v;
}

struct Random {
 u32 state;
 void init(u32 key){state=hash32(key)|1u;}
 u32 next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
 float unit(){return float(next()>>8)*(1.f/16777216.f);}
 float range(float a,float b){return a+(b-a)*unit();}
 float noise(){return 2.f*unit()-1.f;}
};

// Phase is always bounded. Use a polynomial sine in cycles so the oscillator
// bank costs the same on WebAssembly and desktop without libm per partial.
inline float sine(float phase){
 float x=phase*2-1;
 float a=4*x*(abs(x)-1);
 return a*(.775f+.225f*abs(a));
}
struct Osc {
 float p=0;
 float wave(float freq){
  p+=freq*dt;
  if(p>=1)p-=1;
  return sine(p);
 }
};
struct Stereo {
 float l=0,r=0;
 void add(float mono,float pan=0){
  float side=mono*pan*.68f;
  l+=mono-side;r+=mono+side;
 }
};

// Difference bands for broad noise, a damped two-pole for resonant bodies.
struct Colour {
 float dc=0,lo=0,mid=0,hi=0,top=0;
 float bass=0,body=0,air=0,spray=0;
 void filter(float n){
  dc+=(n-dc)*.0032f;lo+=(n-lo)*.012f;mid+=(n-mid)*.064f;
  hi+=(n-hi)*.31f;top+=(n-top)*.72f;
  bass=(lo-dc)*13;body=(mid-lo)*4.7f;air=(hi-mid)*2.1f;spray=(top-hi)*1.61f;
 }
};
struct Resonance {
 float v=0,w=0,a=0,b=0,c=0;
 void set(float freq,float q){
  float omega=2.f*PI*dt*freq,alpha=sinf(omega)*.5f/q;
  float k=1/(1+alpha);
  a=2*cosf(omega)*k;b=(alpha-1)*k;c=sqrtf(alpha)*k;
  w=v=0;
 }
 float ring(float input){
  // Normalise the impulse energy approximately across frequency and Q.
  if(input==0&&abs(v)+abs(w)<1e-18f)return 0;
  float y=input*c+v;
  v=w+a*y;w=b*y-input*c;
  return y;
 }
};

// A damped four-line orthogonal feedback network. Unequal prime-ish delays
// avoid the obvious repeated copies of a single echo in the station.
struct Space {
 struct Line {
  array<float,2304> buffer{};
  int index=0;
  float smoothed=0;
  float tap(int delay,float input){
   float old=buffer[index];buffer[index]=input;
   if(++index==delay)index=0;
   return follow(smoothed,old,.38f);
  }
 };
 Line lines[4];
 float a=0,b=0,c=0,d=0;
 void reflect(Stereo&mix,float amount){
  float gain=.13f+.24f*amount;
  float x=(a+b)*gain,y=(a-b)*gain,z=(c+d)*gain,t=(c-d)*gain;
  a=lines[0].tap(1153,mix.l+x+z);b=lines[1].tap(1481,mix.r+y+t);
  c=lines[2].tap(1877,mix.r+x-z);d=lines[3].tap(2203,mix.l+y-t);
  float level=.034f+.107f*amount;
  mix.l+=(a+c-d)*level;mix.r+=(b+d-c)*level;
 }
};

struct Shoe {
 struct Material {float body,tap,grit,ring,thudHz,ringHz;};
 static constexpr Material materials[]={
  {1,.82f,.29f,.08f,105,960},      // concrete
  {.94f,1.1f,.10f,.29f,137,1710},  // polished tile
  {1,1,.13f,.39f,89,416},          // hollow bridge
  {.78f,.21f,1,.02f,81,590},       // trail
  {.68f,.13f,.14f,.02f,101,305},   // soft floor
  {.89f,.7f,.12f,.23f,122,547},    // coach
  {.96f,.96f,.26f,.21f,116,1320},  // clay and interlocking pavers
  {.86f,.52f,.52f,.035f,91,755}    // bituminous road
 };
 Material m{};
 Resonance body,sole,echo;
 float gain=0,pan=0,wet=0,heel=0,slap=0,grain=0,rustle=0,water=0;
 int age=0,delay=0;
 void start(Random&r,const Scene&s,float weight,float side){
  m=materials[int(s.floor)];
  float pitch=r.range(.87f,1.14f);
  body.set(m.thudHz*pitch,2.2f);sole.set(710*pitch,1.4f);
  echo.set(m.ringHz*pitch,s.floor==Floor::Deck?22.f:10.f);
  wet=s.wet;pan=side*r.range(.12f,.24f);
  gain=weight*r.range(.81f,1.09f)*(.76f+.48f*sat(s.pace*.14f));
  age=0;heel=1;slap=grain=water=0;rustle=m.grit;
  delay=int(r.range(1680,3400)*(1-.32f*sat(s.pace*.13f)));
 }
 void tick(Stereo&out,Random&r,const Colour&n){
  if(gain==0)return;
  if(++age==delay){slap=r.range(.53f,.91f);water=wet;rustle+=m.grit*.68f;}
  float noise=r.noise();
  float pressure=heel+.67f*slap;
  float impact=body.ring(noise*pressure)*.17f*m.body;
  float click=sole.ring(noise*(heel*heel+slap))*.075f*m.tap;
  float hard=echo.ring(noise*pressure)*.238f*m.ring;
  if(r.unit()<.0039f*rustle)grain=r.range(.28f,1);
  float scrape=n.air*(.032f*rustle+.081f*grain)+n.body*rustle*.085f;
  float splash=water*(.069f*n.air+.055f*n.spray+.044f*n.body);
  out.add((impact+click+hard+scrape+splash)*gain*min(1.f,age*.008f),pan);
  heel*=.99909f;slap*=.99934f;grain*=.991f;rustle*=.99959f;water*=.99951f;
  if(grain<1e-10f)grain=0;
  if(age>17800)gain=0;
 }
};

struct Bell {
 Osc low,high,metal;
 float env=0,pitch=0,pan=0;
 int age=0,second=0;
 void strike(float freq,float level,float side,bool pair){
  pitch=freq;env=level;age=0;pan=side;second=pair?8550:0;
 }
 void tick(Stereo&out){
  if(env<.00001f)return;
  if(++age==second){pitch*=1.33333f;env*=1.86f;second=0;age=0;}
  float note=low.wave(pitch)+.34f*high.wave(2.005f*pitch)+.14f*metal.wave(3.017f*pitch);
  out.add(note*env*min(1.f,age*.004f),pan);env*=.99989f;
 }
};

// Short phrases use two gliding partials, vibrato and a faster breathy
// attack. Leave long, irregular silences between the call and its reply.
struct Birds {
 Osc fundamental,overtone,vibrato;
 float pitch=0,x=0,z=0,volume=0,bend=0;
 int wait=32000,age=0,duration=0,left=0;
 bool low=false;
 void tick(Stereo&out,Random&r,const Scene&s,float density,float breath){
  if(wait>0){--wait;return;}
  if(age==duration){
   if(!left){
    if(density<.027f){wait=24000;return;}
    low=r.unit()<.32f;left=low?2:3+int(r.next()%4);
    pitch=low?r.range(610,840):r.range(1780,2760);
    // Keep an individual call fixed in the world as the camera turns.
    float angle=r.range(0,2*PI);
    x=cosf(angle)*.86f;z=sinf(angle)*.86f;volume=r.range(.021f,.046f);
   }
   --left;
   duration=int(low?r.range(11500,18300):r.range(2800,7950));
   bend=r.range(-.29f,.23f);age=0;
  }
  float u=float(age)/duration,curve=u*(1-u)*4;
  float f=pitch*(low?(left?.89f+.07f*u:1.01f+.24f*u)+.04f*curve:
                  1+bend*u+.16f*curve+.018f*vibrato.wave(33));
  float note=fundamental.wave(f)+.17f*overtone.wave(f*2.003f)+.042f*breath;
  out.add(note*volume*density*curve*min(1.f,7*(1-u)),x*s.rightX+z*s.rightZ);
  if(++age==duration){
   wait=int(hz*(left?r.range(.037f,.14f):r.range(1.7f,6.6f)/(.22f+density)));
   pitch*=r.range(.94f,1.055f);
  }
 }
};

struct WeatherBed {
 Random rng,calls;
 Birds birds,far;
 Osc gust,flutter,crickets,trill,chorus,leaves,wash,shower;
 Osc shaft,prop,diesel;
 Resonance drop;
 float splash=0,pan=0;
 int nextDrop=100;
 void init(u32 key){
  rng.init(key^0x11666a8b);calls.init(key^0x12fd597f);
  birds.wait=int(calls.range(.42f,2.1f)*hz);
  far.wait=int(calls.range(2.4f,5.1f)*hz);
 }
 void tick(Stereo&out,const Scene&s,const Colour&l,const Colour&r,float outdoors){
  float wind=.54f+.3f*gust.wave(.124f)+.15f*flutter.wave(.309f);
  float breeze=outdoors*(.011f+.021f*s.wind+.012f*s.hill+.011f*s.rain)*(.57f+wind);
  float brush=s.hill*outdoors*(.009f+.012f*wind+.005f*leaves.wave(.48f));
  float tide=s.water*outdoors*(.023f+.012f*wash.wave(.208f));
  float wet=s.rain*(.89f+.22f*wind+.155f*shower.wave(.079f));
  auto channel=[&](const Colour&n,const Colour&other){
   // The long wavelengths of wind and water reach both ears.
   float bass=.88f*n.bass+.38f*other.bass;
   return breeze*(bass+.46f*n.body)+brush*(n.air+.25f*n.spray)+
          wet*(.034f*n.air+.014f*n.spray+.034f*n.body+.019f*bass)+
          tide*(n.body+.55f*bass+.6f*n.air);
  };
  out.l+=channel(l,r);out.r+=channel(r,l);
  if(s.boat>.001f){
   float rumble=shaft.wave(s.boatHz)+.59f*diesel.wave(s.boatHz*2.013f);
   float screw=.76f+.24f*prop.wave(3.2f+s.wake*7.4f);
   float wake=s.wake*(.031f*l.body+.017f*r.air);
   out.add((.019f*rumble+.046f*r.bass+wake)*screw*s.boat,s.boatPan);
  }
  if(--nextDrop<=0){
   nextDrop=int(rng.range(625,3300)/(.14f+s.rain));
   // Evaluate in a fixed order on GCC and Clang.
   float q=rng.range(3,10);
   drop.set(rng.range(850,4290),q);
   splash=s.rain*rng.range(.018f,.063f);pan=rng.noise()*.84f;
  }
  if(splash>.00002f){out.add(drop.ring(rng.noise())*splash,pan);splash*=.994f;}
  float life=outdoors*sat(.069f+.93f*s.hill)*(1-.82f*s.rain);
  float light=smoothstep(.04f,.46f,s.day);
  birds.tick(out,calls,s,life*light,l.air);
  far.tick(out,calls,s,life*light*s.hill*.55f,r.air);
  if(life>.015f){
   // A narrow cricket chorus at night and softer buzzing foliage by day.
   float pulse=sat(.47f+.82f*trill.wave(24.8f))*sat(.45f+.92f*chorus.wave(1.28f));
   float side=-.46f*s.rightX+.38f*s.rightZ;
   out.add((crickets.wave(4380)+.34f*r.spray)*pulse*life*(.012f-.009f*light),side);
  }
 }
};
} // namespace hk_sound
