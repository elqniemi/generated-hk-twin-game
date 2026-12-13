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
// build can stream it to a local encoder at 24, 30 or 60 Hz. Both the 120 Hz
// simulation and 48 kHz stereo track divide evenly. Playback speed
// is independent of the time the graphics driver spends on a frame.
struct Recording {
 struct Input {
  Controls move;float yaw,pitch;string events;
  float fov=0;
  bool dolly=false;
  vec3 position{};
 };
 int rate=30,skip=1,mapTravel=-1;
 bool logging=false;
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
   if(read>>f.fov){
    if(f.fov!=0&&!(f.fov>=35&&f.fov<=108))throw std::runtime_error("Invalid recording field of view");
    if(read>>f.position.x){
     if(!(read>>f.position.y>>f.position.z)||!std::isfinite(dot(f.position,f.position)))
      throw std::runtime_error("Invalid camera path");
     f.dolly=true;
    }
   }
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
  if(c.fov!=0)g.view=c.fov;
  g.player.yaw+=c.yaw;
  g.player.pitch=clamp(g.player.pitch+c.pitch,-1.546f,1.546f);
  for(unsigned char key:c.events){
   if(key=='M')g.press(g.ui.panel==MAP?GLFW_KEY_ESCAPE:GLFW_KEY_M,GLFW_PRESS,0);
   else if(key=='Z'&&g.ui.panel==MAP)mapTravel=g.frame;
   else if(string("EXGFTBNVH").find(key)!=string::npos)g.press(int(key),GLFW_PRESS,0);
  }
  if(g.ui.panel!=MAP)mapTravel=-1;
  if(mapTravel>=0){
   auto&ui=g.ui;
   int origin=Journey::source(g.rail,g.player.mode,g.player.p);
   auto trip=Journey::plan(g.rail,origin,ui.selected,g.player.p,g.player.mode<0);
   ui.fit();
   float start=ui.zoom*.86f;
   vec2 centre=ui.pan+vec2(0,51)/start;
   ui.fitTrip(g.rail,trip);
   // Fit the real route with a smooth logarithmic zoom. The world under
   // the destination stays in view throughout the move.
   float t=smoothstep(.50f,2.77f,float(g.frame-mapTravel)/rate);
   float zoom=exp(mix(log(start),log(ui.zoom),t));
   ui.pan=mix(ui.pan,centre,(1.f-t)*start/zoom);
   ui.zoom=zoom;
   if(t>=1.f)mapTravel=-1;
  }
  return c.move;
 }
 template<class Game>void afterStep(Game&g){
  const auto&c=track[g.frame];
  if(c.dolly){
   if(!g.player.flying)throw std::runtime_error("A camera spline needs drone mode");
   g.player.p=c.position;
  }
  if(logging&&(g.frame%rate==0||g.frame+1==int(track.size()))){
   auto p=g.player.p;
   std::cerr<<"trace "<<g.frame<<" "<<p.x<<" "<<p.y<<" "<<p.z<<" "<<g.player.yaw<<" "<<g.player.pitch
            <<" "<<g.player.mode<<" "<<g.rail.riding<<" "<<g.rooms.active()<<" "<<g.player.slide<<" "<<g.player.jump<<"\n";
  }
 }
 void write(Renderer&r,Sound&sound){
  pixels.resize(size_t(r.sw)*r.sh*4);
  glReadPixels(0,0,r.sw,r.sh,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
  std::cout.write(reinterpret_cast<const char*>(pixels.data()),pixels.size());
  array<float,2*hk_sound::hz/24> block{};
  int count=hk_sound::hz/rate;
  sound.generate(block.data(),count);
  pcm.write(reinterpret_cast<const char*>(block.data()),count*2*sizeof(float));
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
