#pragma once
#include "sound_mixer.hpp"
#include "driving_audio.hpp"
#include "surface_audio.hpp"
#include <type_traits>
#ifndef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#endif

struct Sound {
 DriveAudio motor;
 hk_sound::SurfaceAudio transit;
 static_assert(std::atomic<float>::is_always_lock_free&&std::atomic<bool>::is_always_lock_free);
 std::atomic<bool> enabled{true},paused{false};
 std::atomic<bool> resume{false};
 bool active=false;
 // Keep the original scalar controls available to small embedders. A
 // published scene replaces continuous scalars, step and tone remain live.
 std::atomic<float> rain{0},indoor{0},speed{0},road{0},step{0},tone{0};
 hk_sound::Listener listener;
 hk_sound::Mailbox mailbox;
 hk_sound::SpeechBank speech;
 hk_sound::Mixer mixer;
 bool hasScene=false;
 u32 legacySeed=852;
#ifndef __EMSCRIPTEN__
 SDL_AudioDeviceID device=0;
 static void callback(void*ctx,Uint8*buf,int bytes){
  static_cast<Sound*>(ctx)->generate(reinterpret_cast<float*>(buf),bytes/8);
 }
#endif

 // Game thread. Call after the visible scene and nearby train list update.
 template<class Game,class WeatherType,class Habitat,class Fleet=std::nullptr_t>
 void update(const Game&game,const WeatherType&w,const Habitat&habitat,Fleet fleet=nullptr){
  auto scene=listener.map(game,w,habitat);
  if constexpr (!std::is_same_v<Fleet,std::nullptr_t>)listener.harbour(scene,game,fleet);
  mailbox.publish(scene);
 }

 // Audio thread only, except on the single-threaded browser client.
 void generate(float*dst,int count){
  if(count<=0)return;
  if(!enabled.load(std::memory_order_acquire)||paused.load(std::memory_order_acquire)){
   std::fill_n(dst,2*count,0.f);return;
  }
  if(resume.exchange(false)){
   // Time can keep passing while SDL is paused. Never resume a half
   // spoken destination or the tail of a footfall from a previous scene.
   mixer.pa={};mixer.bell={};mixer.fade=0;
   for(auto&shoe:mixer.shoes)shoe.gain=0;
  }
  hk_sound::Scene s;
  if(mailbox.receive(s)){
   hasScene=true;mixer.update(s,speech);
  }else if(!hasScene){
   s.world=legacySeed;
   s.rain=s.wet=rain.load();s.inside=indoor.load();s.road=road.load();
   s.speed=speed.load();s.train=s.speed>0?1.f:0.f;s.aboard=s.speed>0;
   s.floor=s.aboard?hk_sound::Floor::Vinyl:s.inside>.5f?hk_sound::Floor::Tile:hk_sound::Floor::Street;
   mixer.update(s,speech);
  }
  mixer.strike(step.exchange(0));
  if(tone.exchange(0)>0)mixer.bell.strike(698.46f,.075f,.15f,true);
  mixer.generate(dst,count,speech);
  motor.mix(dst,count);
  transit.mix(dst,count);
 }

 void open(){
  if(active)return;
  legacySeed=seed;
  speech.load("data/sound.hk",db.stations);
#ifndef __EMSCRIPTEN__
  if(SDL_InitSubSystem(SDL_INIT_AUDIO))return;
  SDL_AudioSpec want{};want.freq=hk_sound::hz;want.format=AUDIO_F32SYS;
  want.channels=2;want.samples=1024;want.callback=callback;want.userdata=this;
  device=SDL_OpenAudioDevice(nullptr,0,&want,nullptr,0);
  if(device){active=true;SDL_PauseAudioDevice(device,!enabled);}
#else
  active=true;
#endif
 }
 void toggle(){
  bool starting=!enabled;
  step=0;tone=0;
  if(starting)resume=true;
  enabled=starting;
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
