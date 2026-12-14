#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>

// Optional post-mix voice for Harbour's 48 kHz interleaved stereo stream.
// Only targets cross from the simulation thread. Oscillator phases, filters
// and noise all belong to the audio callback, including on single-thread WebGL.
class DriveAudio {
 std::atomic<float> level{0},revs{0},power{0},road{0},slide{0},collision{0},metal{0},cut{0};
 // The callback owns two short, damped reflections. Non-commensurate
 // delays keep passing harmonics distinct at constant engine speed.
 std::atomic<float> cover{0};
 float early[1049]{},late[1627]{},enclosure=0,left=0,right=0;
 int earlyCursor=0,lateCursor=0;
 template<class Car>static auto roof(const Car&s,int)->decltype(s.tunnelCover){return s.tunnelCover;}
 template<class Car>static float roof(const Car&,long){return 0;}
 float gain=0,rpm=1650,load=0,speed=0,slip=0,hit=0,shift=0;
 float ring=0,steel=0;
 float crank=0,gear=0,tyre=0,sub=0,low=0,mid=0,wind=0,flutter=0,air=0;
 std::uint32_t pattern=0x94bbd731u;
 static float follow(float&v,float target,float amount){return v+=(target-v)*amount;}
 float noise(){
  pattern^=pattern<<13;pattern^=pattern>>17;pattern^=pattern<<5;
  return float(pattern>>8)*(1.f/8388608.f)-1.f;
 }
 static float wave(float phase){
  float t=2.f*(phase-std::floor(phase))-1.f;
  float x=4.f*t*(std::abs(t)-1.f);
  return x*(.775f+.225f*std::abs(x));
 }
 static float add(float source,float value){
  // Preserve the city mix exactly while silent, then spend less headroom
  // on peaks that already approach the limiter.
  return std::clamp(source+value*(1.f-std::abs(source)), -1.f,1.f);
 }
public:
 template<class Car>void update(const Car&s){
  revs.store(s.rpm,std::memory_order_relaxed);
  power.store(s.throttle,std::memory_order_relaxed);
  road.store(std::abs(s.speed),std::memory_order_relaxed);
  slide.store(s.slip,std::memory_order_relaxed);
  collision.store(s.impact,std::memory_order_relaxed);
  metal.store(s.clatter,std::memory_order_relaxed);
  cut.store(s.shift>.03f?1.f:0.f,std::memory_order_relaxed);
  cover.store(s.active?roof(s,0):0.f,std::memory_order_relaxed);
  level.store(s.active?(s.view==1?1.f:.82f):0.f,std::memory_order_release);
 }
 void mix(float*dst,int count){
  float target=level.load(std::memory_order_acquire);
  if(!target&&gain<.00001f){gain=0;return;}
  float enclosed=cover.load(std::memory_order_relaxed);
  float r=revs.load(std::memory_order_relaxed),p=power.load(std::memory_order_relaxed);
  float v=road.load(std::memory_order_relaxed),skid=slide.load(std::memory_order_relaxed);
  float debris=metal.load(std::memory_order_relaxed);
  float bump=collision.load(std::memory_order_relaxed),change=cut.load(std::memory_order_relaxed);
  for(int j=0;j<count;j++){
   follow(gain,target,.0016f);follow(rpm,std::max(1550.f,r),.0019f);
   follow(load,p,.0012f);follow(shift,change,.003f);
   follow(speed,v,.0013f);follow(slip,skid,.0011f);follow(hit,bump,bump>hit?.009f:.001f);
   float n=noise(),gust=noise();
   follow(sub,n,.006f);follow(low,n,.029f);follow(mid,n,.188f);
   follow(wind,gust,.049f);follow(air,gust,.335f);follow(flutter,n,.0019f);
   // One four-stroke cycle occupies two turns of the crank. The paired
   // exhaust banks contribute eight pulses and weaker half orders.
   float rev=rpm/120.f;
   crank+=rev*(1.f+.012f*flutter)/48000.f;
   if(crank>=1)crank-=1;
   gear+=(117.f+speed*23.f)/48000.f;
   if(gear>=1)gear-=1;
   tyre+=(659.f+speed*6.3f+flutter*530.f+slip*174.f)/48000.f;
   if(tyre>=1)tyre-=1;
   float fuel=load*(1.f-.87f*shift);
   float bass=.42f*wave(2*crank)+.66f*wave(4*crank+.15f)+.22f*wave(5*crank);
   float firing=wave(8*crank+.17f)+.43f*wave(16*crank)+.28f*wave(12*crank+.37f);
   float edge=.19f*wave(24*crank)+.14f*wave(32*crank+.27f);
   float exhaust=(bass+.65f*firing+edge*fuel+(.45f+firing*.36f)*(mid-low))*(.046f+.084f*fuel);
   float transmission=(.012f*wave(gear)+.005f*wave(2*gear))*std::min(speed*.1f,1.f);
   float rubber=slip*(.047f*wave(tyre)+.028f*wave(2*tyre)+.135f*(mid-low));
   float impact=hit*hit*(2.5f*sub+.79f*low+.13f*mid);
   // The sheared fitting and the second strike against pavement have
   // a short, inharmonic ring over the low chassis thump.
   follow(ring,debris,debris>ring?.015f:.00045f);
   steel+=1.f/48000.f;
   if(steel>=1.f)steel-=1.f;
   if(ring>.0001f)impact+=ring*(.094f*wave(683*steel)+.051f*wave(1151*steel)
                              +.032f*wave(1867*steel)+.16f*ring*(n-mid));
   float rush=std::min(1.f,speed/54.f);
   float mono=exhaust+transmission+rubber+impact+.16f*rush*low;
   float stereo=(wind*.17f+air*.041f)*rush+.008f*fuel*wave(7*crank);
   follow(enclosure,enclosed,.00084f);
   if(enclosure>.0001f){
    follow(left,early[earlyCursor],.39f);follow(right,late[lateCursor],.32f);
    early[earlyCursor]=mono+right*.47f;late[lateCursor]=mono+left*.43f;
    if(++earlyCursor==1049)earlyCursor=0;
    if(++lateCursor==1627)lateCursor=0;
    mono+=enclosure*.21f*(left+right);
    stereo+=enclosure*.115f*(left-right);
   }else if(enclosure>0&&!enclosed){
    std::fill_n(early,1049,0.f);std::fill_n(late,1627,0.f);
    enclosure=left=right=0;
   }
   dst[2*j]=add(dst[2*j],gain*(mono-stereo));
   dst[2*j+1]=add(dst[2*j+1],gain*(mono+stereo));
  }
 }
};
