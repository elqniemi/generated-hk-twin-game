#pragma once
#include "base.hpp"
#include <iomanip>
#ifndef __EMSCRIPTEN__
#include <SDL2/SDL.h>
#include <filesystem>
#endif

// One local profile per installation or web origin. World generation never
// reads progress. Captures, replay exports and benchmarks use an empty,
// in-memory profile, so visiting Macchina in a film cannot unlock a player.
struct HarbourProfile{
 struct Saved{vec3 position{};string title;};
 static constexpr size_t limit=24;
 bool discovered=false,persistent=false;
 vector<Saved> saved;
#ifndef __EMSCRIPTEN__
 std::filesystem::path file;
#endif
 string encode()const{
  std::ostringstream s;s<<"HK2 "<<int(discovered)<<" "<<saved.size()<<"\n"<<std::setprecision(9);
  for(auto&v:saved)s<<v.position.x<<" "<<v.position.y<<" "<<v.position.z<<" "<<std::quoted(v.title)<<"\n";
  return s.str();
 }
 bool decode(const string&data){
  std::istringstream s(data);
  string magic;int car=0;size_t n=0;
  if(!(s>>magic>>car>>n)||magic!="HK2"||(car!=0&&car!=1)||n>limit)return false;
  vector<Saved> items;
  for(size_t i=0;i<n;++i){
   vec3 p;string title;
   if(!(s>>p.x>>p.y>>p.z>>std::quoted(title)))return false;
   if(!std::isfinite(dot(p,p))||p.x<-35000||p.x>29000||p.z<-28000||p.z>20000||
      p.y< -300||p.y>2400||title.size()>240||title.find_first_of("\r\n")!=string::npos)return false;
   items.push_back({p,title});
  }
  discovered=car;saved=std::move(items);return true;
 }
 void open(){
  string data;
#ifdef __EMSCRIPTEN__
  char text[16384]={};
  persistent=EM_ASM_INT({
   try{
    const value=localStorage.getItem("harbour.hk.profile.2")||"";
    stringToUTF8(value,$0,$1);return 1;
   }catch(e){return 0;}
  },text,sizeof(text));
  data=text;
#else
  char*base=SDL_GetPrefPath("Harbour","Hong Kong");
  if(!base)return;
  file=std::filesystem::u8path(base)/"explorer.txt";SDL_free(base);persistent=true;
  std::ifstream input(file,std::ios::binary);
  if(input){data.resize(16384);input.read(data.data(),data.size());data.resize(input.gcount());}
#endif
  if(!data.empty())decode(data);
 }
 bool write()const{
  if(!persistent)return false;
  string data=encode();
#ifdef __EMSCRIPTEN__
  return EM_ASM_INT({
   try{localStorage.setItem('harbour.hk.profile.2',UTF8ToString($0));return 1;}
   catch(e){return 0;}
  },data.c_str());
#else
  auto tmp=file;tmp+=".new";
  std::ofstream out(tmp,std::ios::binary|std::ios::trunc);
  out.write(data.data(),data.size());out.close();if(!out)return false;
  std::error_code e;std::filesystem::rename(tmp,file,e);return !e;
#endif
 }
 int index(vec3 p)const{
  for(int i=0;i<int(saved.size());i++)if(dist(p,saved[i].position)<1.9f)return i;
  return -1;
 }
 bool toggle(vec3 p,string title){
  int i=index(p);
  if(i>=0)saved.erase(saved.begin()+i);
  else{
   if(title.size()>240){size_t end=239;while(end&&(title[end]&192)==128)--end;title.resize(end);}
   saved.insert(saved.begin(),{p,title});if(saved.size()>limit)saved.pop_back();
  }
  write();return i<0;
 }
};
