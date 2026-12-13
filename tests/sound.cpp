#include "sound.hpp"
#include <chrono>
#include <iomanip>
#include <thread>
#include <new>

// In test builds count C++ allocations on the generating thread only.
#ifndef __EMSCRIPTEN__
static thread_local unsigned allocations=0;
void* operator new(size_t n){
 ++allocations;
 if(auto p=std::malloc(n?n:1))return p;
 throw std::bad_alloc();
}
void* operator new[](size_t n){return ::operator new(n);}
void operator delete(void*p)noexcept{std::free(p);}
void operator delete[](void*p)noexcept{std::free(p);}
void operator delete(void*p,size_t)noexcept{std::free(p);}
void operator delete[](void*p,size_t)noexcept{std::free(p);}
#endif

namespace {
using namespace hk_sound;
using PCM=vector<float>;
void check(bool ok,const char*why){if(!ok)throw std::runtime_error(why);}

void wav(string file,const PCM&pcm){
 std::ofstream out(file,std::ios::binary);
 auto write=[&](auto x){out.write(reinterpret_cast<const char*>(&x),sizeof(x));};
 out.write("RIFF",4);write(u32(36+pcm.size()*2));out.write("WAVEfmt ",8);
 write(u32(16));write(u16(1));write(u16(2));write(u32(hz));write(u32(hz*4));write(u16(4));write(u16(16));
 out.write("data",4);write(u32(pcm.size()*2));
 for(auto x:pcm)write(int16_t(std::lround(32767*x)));
 check(bool(out),"WAV write failed");
}

struct Stats {
 double sum=0,square=0,side=0,peak=0,jump=0;
 explicit Stats(const PCM&pcm){
  for(size_t i=0;i<pcm.size();i++){
   double x=pcm[i];check(std::isfinite(x),"non-finite sample");
   sum+=x;square+=x*x;side+=sq(float(x-pcm[i^1]));
   peak=std::max(peak,std::abs(x));
   if(i>=2)jump=std::max(jump,std::abs(x-pcm[i-2]));
  }
  sum/=pcm.size();square=std::sqrt(square/pcm.size());side=std::sqrt(side/pcm.size());
 }
 void report(string name){
  std::cout<<std::setw(11)<<name<<"   peak "<<peak<<"   RMS "<<square<<"   side "<<side
           <<"   max delta "<<jump<<"   mean "<<sum<<'\n';
  check(peak<.96&&square>.001&&square<.17&&std::abs(sum)<.001&&side>.0002,"mix range");
 }
};

void generate(Sound&sound,float*dst,int frames){
#ifndef __EMSCRIPTEN__
 unsigned before=allocations;
#endif
 sound.generate(dst,frames);
#ifndef __EMSCRIPTEN__
 check(before==allocations,"allocation in audio callback");
#endif
}

vector<Station> stationIds(){
 vector<Station> ids;
 for(auto&row:split(slurp("data/stations.txt"),'\n')){
  Station station{};station.code=row.substr(0,3);ids.push_back(station);
 }
 return ids;
}

PCM render(Scene scene,int seconds,bool walk,bool split=false){
 Sound sound;
 if(scene.people>.12f)check(sound.speech.load("data/sound.hk",stationIds()),"ambient speech pack");
 sound.mailbox.publish(scene);
 PCM pcm(hz*seconds*2);
 for(int i=0;i<seconds*3;i++){
  if(walk)sound.step=i==5?1.55f:1;
  int off=0;
  while(off<hz/3){
   int n=std::min(split?int(hash32(u32(i*hz+off))%4127)+1:hz/3,hz/3-off);
   generate(sound,pcm.data()+2*(i*(hz/3)+off),n);
   off+=n;
  }
 }
 return pcm;
}

void replay(){
 Scene scene;
 scene.hill=.65f;scene.rain=.55f;scene.road=.42f;scene.people=.9f;
 scene.wet=.81f;scene.pace=4;scene.station=.45f;scene.train=.88f;
 scene.speed=21.5f;scene.bend=-.65f;scene.accel=.7f;
 auto a=render(scene,3,true);auto b=render(scene,3,true,true);
 check(a==b,"buffer-dependent synthesis");
 scene.world++;
 check(render(scene,3,true)!=a,"seed ignored");
 Sound sound;sound.rain=.7f;sound.speed=14;sound.road=.65f;sound.step=1;sound.tone=1;
 generate(sound,a.data(),int(a.size()/2));Stats(a).report("legacy");
 sound.toggle();
 generate(sound,a.data(),int(a.size()/2));
 check(std::all_of(a.begin(),a.end(),[](float v){return v==0;}),"mute leaked audio");
 sound.toggle();generate(sound,a.data(),256);
 check(a[0]!=0||a[1]!=0,"unmute");
 generate(sound,nullptr,0);

 // Re-seeding an existing game must restart all clocks and delay lines.
 Sound fresh;
 scene.people=0;
 sound.mailbox.publish(scene);fresh.mailbox.publish(scene);
 generate(sound,a.data(),hz);generate(fresh,b.data(),hz);
 check(std::equal(a.begin(),a.begin()+2*hz,b.begin()),"stale previous seed");
 sound.paused=true;generate(sound,a.data(),hz);
 check(std::all_of(a.begin(),a.begin()+2*hz,[](float v){return v==0;}),"pause leaked audio");
 sound.paused=false;
 generate(sound,a.data(),hz);generate(fresh,b.data(),hz);
 check(std::equal(a.begin(),a.begin()+2*hz,b.begin()),"pause advanced mixer");
}

void announcements(){
 auto ids=stationIds();
 Sound sound;
 auto&bank=sound.speech;
 check(bank.load("data/sound.hk",ids),"missing offline announcements");
 for(int i=-1;i<bank.count;i++){
  PublicAddress voice;
  voice.play(bank,i);
  if(i>=0){
   check(voice.parts[1].offset==bank.names[i].hk.offset,"wrong Cantonese name");
   check(voice.parts[3].offset==(bank.names[i].en.size?bank.names[i].en:bank.names[i].hk).offset,
         "wrong English name");
  }
  int frames=voice.wait+15360+(i>=0?2*8530:0);
  for(int j=0;j<voice.count;j++)frames+=bank.factor*int(voice.parts[j].size);
  check(frames>2*hz&&frames<6*hz,"announcement length");
  // Decode every selected phrase through the actual interpolator, including
  // the final sample of each part and all pauses between parts.
  double energy[4]{};
  for(int j=0;j<frames;j++){
   check(voice.playing(),"early end of PA");
   int part=voice.piece;float x=voice.tick(bank);
   check(std::isfinite(x)&&abs(x)<.87f,"clipped voice");
   energy[part]+=x*x;
  }
  check(!voice.playing(),"overlong PA");
  for(int j=0;j<voice.count;j++)
   check(energy[j]/(bank.factor*voice.parts[j].size)>.0036,"inaudible PA fragment");
 }
 check(bank.warningTime()<5.5f,"door PA overlaps tones");
 Scene s;s.aboard=true;s.line=1;s.train=s.inside=1;s.next=1;s.speed=4;s.remaining=30;
 s.people=.73f;
 sound.mailbox.publish(s);
 PCM pcm(hz*2*6);
 generate(sound,pcm.data(),int(pcm.size()/2));
 Stats(pcm).report("PA");
 check(!sound.mixer.pa.playing(),"PA stuck");
 check(sound.mixer.bystanders[0].previous>=0&&sound.mixer.bystanders[1].previous>=0,"missing voices");
 sound.mailbox.publish(s);generate(sound,pcm.data(),480);
 check(!sound.mixer.pa.playing(),"same station announced twice");
 s.next=4;s.express=true;s.remaining=9;
 sound.mailbox.publish(s);generate(sound,pcm.data(),480);
 check(!sound.mixer.pa.playing(),"short express leg");
 s.express=false;s.next=5;s.remaining=25;
 sound.mailbox.publish(s);generate(sound,pcm.data(),hz);
 check(sound.mixer.pa.playing(),"PA did not retrigger");
 sound.mailbox.publish(Scene{});generate(sound,pcm.data(),4800);
 check(!sound.mixer.pa.playing(),"stale announcement after teleport");
 s.stop=3;s.open=1;s.speed=0;s.remaining=bank.warningTime()+2.8f;
 sound.mailbox.publish(s);generate(sound,pcm.data(),480);
 check(!sound.mixer.pa.playing(),"late boarding PA overlaps tones");
 s.stop=4;s.remaining=8;
 sound.mailbox.publish(s);generate(sound,pcm.data(),4800);
 check(sound.mixer.pa.playing()&&sound.mixer.pa.warning,"door PA missing");
 sound.toggle();sound.step=1;sound.tone=1;
 s.remaining=1.2f;s.open=.75f;
 sound.mailbox.publish(s);sound.toggle();generate(sound,pcm.data(),4800);
 check(!sound.mixer.pa.playing()&&sound.mixer.bell.env==0&&sound.mixer.shoes[0].gain==0,
       "muted events replayed");
 check(sound.mixer.doors.timer>0,"closing warning missing");
 s.last=true;
 sound.mailbox.publish(s);generate(sound,pcm.data(),480);
 check(sound.mixer.doors.timer==0,"closing warning at held terminus");
 check(!bank.load("data/stations.txt",ids),"invalid PA pack accepted");
 s.stop=-1;s.speed=4;s.remaining=30;
 sound.mailbox.publish(s);generate(sound,pcm.data(),4800);
 check(!sound.mixer.pa.playing()&&sound.mixer.bell.env>0,"missing pack fallback");
}

void direction(){
 // The frame in which a gap ends starts a new pass. Check both the
 // initial wait and the gap following one complete distant vehicle.
 Streets lanes;
 lanes.rng.init(852);lanes.carWait=1;
 Scene busy;busy.road=1;
 Stereo mix;Colour air;
 for(int i=0;i<2;i++){
  lanes.tick(mix,busy,air,air,1);
  check(lanes.pitch>=53&&lanes.pitch<=99&&abs(lanes.direction)==1&&
        lanes.passing>0&&lanes.passing<.001f&&!lanes.carWait,"no distant vehicle after gap");
  lanes.passing=1.f-dt*.1f;
  lanes.tick(mix,busy,air,air,1);
  check(lanes.carWait>0&&lanes.passing>=1,"no gap between distant vehicles");
  lanes.carWait=1;lanes.pitch=0;
 }
 Scene s;s.car=1;s.bus=1;s.carHz=62;s.carPan=.88f;
 auto right=render(s,1,false);
 s.carPan=-.88f;auto left=render(s,1,false);
 double a=0,b=0;
 for(size_t j=0;j<right.size();j+=2){
  a+=sq(right[j+1])+sq(left[j]);b+=sq(right[j])+sq(left[j+1]);
 }
 check(a>2.5*b,"car does not follow bearing");
 s={};s.pace=4;
 auto dry=render(s,1,true);s.wet=1;auto wet=render(s,1,true);
 check(dry!=wet,"no change to wet steps");
 s.wet=0;s.floor=Floor::Carpet;
 check(Stats(render(s,1,true)).square<Stats(dry).square*.85,"missing soft floor damping");
 s.skid=.8f;
 check(render(s,1,true)==render(s,1,false),"footfalls during slide");
}

#ifndef __EMSCRIPTEN__
void stress(){
 Mailbox box;
 constexpr u32 loops=300000;
 std::thread writer([&]{
  Scene s;
  for(u32 i=1;i<=loops;i++){
   s.world=i;s.speed=float(i);s.stop=int(~i);s.next=int(i*7);s.line=int(i%14);
   box.publish(s);
  }
 });
 Scene value;u32 previous=0;
 while(previous<loops)if(box.receive(value)){
  auto x=value.world;
  check(x>previous&&value.speed==float(x)&&value.stop==int(~x)&&value.next==int(x*7)&&value.line==int(x%14),"torn control frame");
  previous=x;
 }
 writer.join();
 if(std::getenv("SDL_AUDIODRIVER")&&string(std::getenv("SDL_AUDIODRIVER"))=="dummy"){
  Sound sound;sound.enabled=false;sound.open();
  check(sound.active,"dummy device failed");sound.toggle();
  for(int j=0;j<20;j++){
   Scene s;s.road=.8f;s.speed=j; sound.mailbox.publish(s);sound.step=1;
   SDL_Delay(6);
  }
  sound.toggle();
  check(sound.mixer.started,"callback never ran");
 }
}
#endif

void examples(const string&prefix){
 auto demo=[&](string name,Scene s,int seconds,bool walk=false){
  auto pcm=render(s,seconds,walk);Stats(pcm).report(name);
  if(!prefix.empty())wav(prefix+name+".wav",pcm);
 };
 Scene s;s.pace=4;
 const char*names[]={"street","tile","bridge","earth","carpet","vinyl","pavers","asphalt"};
 for(int i=0;i<int(std::size(names));i++){s.floor=Floor(i);demo(names[i],s,2,true);}
 s.floor=Floor::Street;s.people=.88f;s.road=.91f;s.roadPan=-.67f;
 s.crossing=.83f;s.crossPan=.85f;demo("crossing",s,8,true);
 s.rain=s.wet=1;s.crossingLight=2;demo("monsoon",s,8,true);
 s={};s.hill=s.wind=1;s.floor=Floor::Earth;demo("hillside",s,10);
 s.day=.03f;demo("night",s,6);
 s={};s.inside=1;s.station=1;s.people=.84f;s.floor=Floor::Tile;
 s.gate=.95f;s.gatePan=-.55f;s.escalator=.61f;s.escalatorPan=.41f;demo("concourse",s,8,true);
 s.station=s.gate=s.escalator=0;s.aboard=true;s.train=1;s.speed=21.3f;s.bend=.76f;s.accel=1;
 demo("tunnel",s,6);
 s.rain=s.people=s.road=s.hill=s.open=.5f;s.speed=32;s.floor=Floor::Deck;
 s.bridge=1;s.pass=.82f;s.relativeSpeed=54;s.passPan=-.75f;
 demo("stress",s,4,true);
}
} // namespace

int main(int argc,char**argv){
 try{
  std::cout<<std::fixed<<std::setprecision(5);
  replay();
  announcements();
  direction();
#ifndef __EMSCRIPTEN__
  stress();
#endif
  auto start=std::chrono::steady_clock::now();
  examples(argc>1?argv[1]:"");
  double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
  std::cout<<"66 s rendered + checked in "<<elapsed<<" s, sizeof(Sound) = "<<sizeof(Sound)<<" bytes\n";
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
