#pragma once
#include "sound_dsp.hpp"

namespace hk_sound {
// Immutable, resident 16 kHz mono companded samples. Decoding a sample
// requires one table read. Only load() can allocate and it runs before SDL.
struct SpeechBank {
 struct Clip {u32 offset=0,size=0;};
 struct Pair {Clip hk,en;};
 static constexpr int count=98,phrases=12,factor=hz/16000;
 Pair next,doors,names[count];
 Clip talk[phrases];
 array<float,256> decode{};
 vector<u8> bytes;
 bool ready=false;
 float warningTime()const{return ((doors.hk.size+doors.en.size)*factor+15360)*dt;}
 bool load(const char*path,const vector<Station>&stations){
  ready=false;
  std::ifstream f(path,std::ios::binary|std::ios::ate);
  if(!f||stations.size()!=count)return false;
  auto n=f.tellg();
  if(n<12||n>4*1024*1024)return false;
  bytes.resize(size_t(n));f.seekg(0);
  if(!f.read(reinterpret_cast<char*>(bytes.data()),n)||memcmp(bytes.data(),"HPA2",4))return false;
  u32 pos=4;
  auto word=[&](){
   const auto*p=bytes.data()+pos;pos+=4;
   return u32(p[0])|(u32(p[1])<<8)|(u32(p[2])<<16)|(u32(p[3])<<24);
  };
  u32 hash=2166136261u;
  for(size_t i=8;i<bytes.size();i++)hash=(hash^bytes[i])*16777619u;
  if(word()!=hash)return false;
  auto read=[&](Clip&clip,bool optional=false){
   if(pos+4>bytes.size())return false;
   u32 size=word();
   if((!optional||size)&&size<600)return false;
   if(size>64000||pos+size>bytes.size())return false;
   clip={pos,size};pos+=size;return true;
  };
  if(!read(next.hk)||!read(next.en)||!read(doors.hk)||!read(doors.en))return false;
  for(int i=0;i<count;i++){
   if(pos+3>bytes.size()||stations[i].code.size()!=3||
      memcmp(bytes.data()+pos,stations[i].code.data(),3))return false;
   pos+=3;
   if(!read(names[i].hk)||!read(names[i].en,true))return false;
  }
  for(auto&clip:talk)if(!read(clip))return false;
  for(int i=0;i<256;i++){
   float mag=(powf(256.f,abs(i-128)/127.f)-1.f)/255.f;
   decode[i]=i<128?-mag:mag;
  }
  return ready=pos==bytes.size();
 }
 float sample(Clip clip,u32 index,float fraction)const{
  u32 i=clip.offset+index;
  float a=decode[bytes[i]],b=decode[bytes[i+(index+1<clip.size)]];
  return a+(b-a)*fraction;
 }
};

// Two alternating, distant conversations. Vary pitch, excerpt, placement,
// bandwidth and turn-taking so a passing listener hears a fragment rather
// than a recognisable loop. Never borrow a sentence from a PA cue.
struct Bystander {
 SpeechBank::Clip clip{};
 int wait=0,age=0,length=0,previous=-1;
 float position=0,rate=0,pan=0,level=0,filter=0,a=0,b=0;
 void tick(Stereo&mix,const SpeechBank&bank,Random&r,const Scene&s,float side){
  if(wait>0){--wait;return;}
  if(age==length){
   if(s.people<.12f){wait=5800;return;}
   int index=int(r.next()%bank.phrases);
   if(index==previous)index=(index+1)%bank.phrases;
   previous=index;clip=bank.talk[index];
   position=clip.size*r.range(.01f,.26f);
   rate=r.range(.84f,1.08f)/bank.factor;
   length=min(int(r.range(.58f,1.6f)*hz),int((clip.size-position)/rate));
   age=0;pan=side*r.range(.17f,.86f);level=r.range(.067f,.126f);
   filter=r.range(.126f,.255f);a=b=0;
  }
  if(position<clip.size){
   u32 i=u32(position);
   float voice=bank.sample(clip,i,position-i);
   float fade=min(1.f,min(age,length-age)*.0002f);
   float stereo=clamp(pan+s.peoplePan*.72f,-1.f,1.f);
   mix.add(follow(b,follow(a,voice,filter),filter)*fade*level*s.people,stereo);
   position+=rate;
  }
  if(++age==length)wait=int(hz*r.range(.53f,2.4f));
 }
};

struct PublicAddress {
 SpeechBank::Clip parts[4]{};
 int piece=0,count=0,wait=0;
 u32 sample=0;
 float gain=0,duck=0;
 bool warning=false,cancelled=false;
 bool playing()const{return piece<count;}
 void play(const SpeechBank&bank,int station){
  if(!bank.ready||station>=bank.count)return;
  warning=station<0;piece=0;sample=0;cancelled=false;
  if(warning){
   count=2;parts[0]=bank.doors.hk;parts[1]=bank.doors.en;wait=0;
  }else{
   auto name=bank.names[station];
   count=4;parts[0]=bank.next.hk;parts[1]=name.hk;parts[2]=bank.next.en;
   parts[3]=name.en.size?name.en:name.hk;wait=19920;
  }
 }
 float tick(const SpeechBank&bank){
  if(!bank.ready){count=0;gain=duck=0;return 0;}
  bool live=playing()&&!cancelled;
  follow(duck,live?1.f:0.f,live?.0011f:.00013f);
  follow(gain,live?1.f:0.f,.004f);
  if(cancelled&&gain<.0002f)count=0;
  if(!playing())return 0;
  if(wait){--wait;return 0;}
  // X3 interpolation. The packer band-limits for a small PA speaker.
  const auto&clip=parts[piece];
  float voice=bank.sample(clip,sample/bank.factor,float(sample%bank.factor)/bank.factor);
  if(++sample==bank.factor*clip.size){
   ++piece;sample=0;wait=warning||piece==2?15360:8530;
  }
  return voice*gain;
 }
};
} // namespace hk_sound
