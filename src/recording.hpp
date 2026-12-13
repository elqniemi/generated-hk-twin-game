#pragma once
#ifndef __EMSCRIPTEN__
#include <filesystem>
#include <chrono>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#else
#include <unistd.h>
#endif

// An optional frame-indexed sequence of real game inputs. The native
// build can stream it to a local encoder at 30 Hz, with the same four
// physics steps per frame and exactly 1600 stereo samples. Playback speed
// is independent of the time the graphics driver spends on a frame.
struct Recording {
 struct Input {Controls move;float yaw,pitch;string events;};
 vector<Input> track;
 std::ofstream pcm;
 vector<u8> pixels;
 bool shooting=false;
 bool active()const{return !track.empty();}
 void open(const string&name,const string&audio,Sound&sound,bool mute){
#ifdef _WIN32
  if(_isatty(_fileno(stdout)))throw std::runtime_error("Pipe the film output through tools/film.py");
  _setmode(_fileno(stdout),_O_BINARY);
#else
  if(isatty(fileno(stdout)))throw std::runtime_error("Pipe the film output through tools/film.py");
#endif
  std::ifstream file(name);
  if(!file)throw std::runtime_error("Could not read the control track");
  string line;
  while(std::getline(file,line)){
   if(line.empty()||line[0]=='#')continue;
   std::istringstream read(line);
   Input f{};
   if(!(read>>f.move.fwd>>f.move.strafe>>f.move.vertical>>f.yaw>>f.pitch>>f.events))
    throw std::runtime_error("Incomplete control track frame");
   for(auto v:{f.move.fwd,f.move.strafe,f.move.vertical,f.yaw,f.pitch})
    if(!std::isfinite(v))throw std::runtime_error("Non-finite control track");
   auto has=[&](char key){return f.events.find(key)!=string::npos;};
   f.move.sprint=has('S');f.move.super=has('Q');f.move.duck=has('C');f.move.jump=has('J');
   track.push_back(f);
  }
  if(track.empty())throw std::runtime_error("Empty control track");
  pcm.open(audio,std::ios::binary);
  if(!pcm)throw std::runtime_error("Could not write film audio");
  sound.enabled=!mute;sound.legacySeed=seed;sound.speech.load("data/sound.hk",db.stations);
  sound.active=true;
 }
 template<class Game> Controls apply(Game&g){
  auto&c=track.at(g.frame);
  g.player.yaw+=c.yaw;
  g.player.pitch=clamp(g.player.pitch+c.pitch,-1.546f,1.546f);
  for(unsigned char key:c.events)if(string("EXGFTBNV").find(key)!=string::npos)
    g.press(int(key),GLFW_PRESS,0);
  return c.move;
 }
 void write(Renderer&r,Sound&sound){
  pixels.resize(size_t(r.sw)*r.sh*4);
  glReadPixels(0,0,r.sw,r.sh,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  std::cout.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
  array<float,2*hk_sound::hz/30> block{};
  sound.generate(block.data(),hk_sound::hz/30);
  pcm.write(reinterpret_cast<const char*>(block.data()),sizeof(block));
  if(!std::cout||!pcm)throw std::runtime_error("Recording stream closed");
 }
 void photo(Renderer&r,Interface&ui){
  shooting=false;
  try{
   std::filesystem::create_directories("shots");
   auto when=std::chrono::system_clock::now().time_since_epoch();
   auto name="shots/Harbour-"+to_string(seed)+"-"+to_string(std::chrono::duration_cast<std::chrono::milliseconds>(when).count())+".png";
   r.capture(name);ui.notify("Saved "+name);
   std::cerr<<name<<'\n';
  }catch(const std::exception&e){ui.notify("Screenshot unavailable");std::cerr<<e.what()<<'\n';}
 }
};
#endif
