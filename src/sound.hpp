#pragma once
#include "base.hpp"
#ifndef __EMSCRIPTEN__
#include <SDL2/SDL_audio.h>
#include <SDL2/SDL.h>
#endif
#include <atomic>
struct Sound{
 bool enabled=true,active=false;
 std::atomic<float> rain{0},indoor{0},speed{0},road{0},step{0},tone{0};
#ifndef __EMSCRIPTEN__
 SDL_AudioDeviceID device=0;
 static void callback(void*ctx,Uint8*buf,int bytes){
  auto&self=*static_cast<Sound*>(ctx);self.generate(reinterpret_cast<float*>(buf),bytes/8);
 }
#endif
 float time=0,lo=0,smooth=0,foot=0,chime=0,phase=0,pan=0;
 u32 state=5631;
 void generate(float*dst,int count){
  float dr=rain.load(),sub=indoor.load(),train=speed.load(),car=road.load();
  if(step.exchange(0)>0)foot=1;
  if(tone.exchange(0)>0)chime=1;
  for(int j=0;j<count;j++){
   time+=1.f/48000;phase+=2*PI*(42+train*4.4f)/48000.f;if(phase>6.2832f)phase-=2*PI;
   state=state*1664525u+1013904223u;float noise=float(state>>8)/8388608-1;
   lo+=(noise-lo)*.014f;smooth+=(noise-smooth)*.17f;
   float rainBed=dr*(.058f*smooth+.023f*(noise-smooth));
   float engine=(.16f+.15f*car+train*.011f)*lo+(.007f*car+.011f*sub+.00062f*train)*sinf(phase);
   float f=(sinf(phase*1.73f)*.04f+.18f*lo+.09f*smooth)*foot;foot*=.99931f;
   float bell=.062f*chime*(sinf(2*PI*660*time)+.67f*sinf(2*PI*880*time));chime*=.99993f;
   float sample=rainBed+engine+f+bell;
   dst[j*2]=sample;dst[j*2+1]=sample*.94f+pan*.06f;pan=noise*dr*.05f;
   if(time>4)time-=4;
  }
 }
 void open(){
#ifndef __EMSCRIPTEN__
  if(SDL_InitSubSystem(SDL_INIT_AUDIO))return;
  SDL_AudioSpec want{};want.freq=48000;want.format=AUDIO_F32SYS;want.channels=2;want.samples=1024;want.callback=callback;want.userdata=this;
  device=SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
  if(device){active=true;SDL_PauseAudioDevice(device,0);}
#else
  active=true;
#endif
 }
 void toggle(){
  enabled=!enabled;
#ifndef __EMSCRIPTEN__
  if(device)SDL_PauseAudioDevice(device,!enabled);
#endif
 }
 ~Sound(){
#ifndef __EMSCRIPTEN__
  if(device)SDL_CloseAudioDevice(device);
#endif
 }
};
