#include "traffic.hpp"
#include <iostream>

using namespace roadflow;
void check(bool good,const char*message){if(!good)throw std::runtime_error(message);}
int main(){
 db.init();
 std::set<u32> loaded;
 int active=0,signals=0,stops=0,red=0,cars=0,buses=0,unsteady=0,tooLong=0;
 int backwards=0,checks=0,slow=0;
 for(auto&entry:db.traffic.index)for(auto&f:db.traffic.load(entry.first)){
  if(!loaded.insert(f.id).second)continue;
  const auto&obs=survey(f.id);
  if(!obs.maxBody){check(route(f).cars.empty(),"narrow route");continue;}
  active++;
  for(u32 world:{852u,4u,232613u}){
   seed=world;
   const auto&service=route(f);
   check(service.lap>0&&service.road>0&&service.runs.size()&&service.cars.size(),"missing service");
   check(service.runs.size()==max(size_t(1),obs.gates.size()),"missing controls");
   if(service.timed)check(abs(round(service.lap/period)-service.lap/period)<.00001f,"signal phase at lap seam");
   for(auto&leg:service.runs){
    check(leg.start>=service.origin&&leg.end()<service.origin+service.lap+.001f,"timetable");
    if(leg.brake>0)stops++;
   }
   for(auto&car:service.cars){
    cars++;
    if(car.type>=2)buses++;
    check(car.type<2||obs.maxBody>=(car.type==2?3:2),"bus exceeds swept width");
   }
   float t0=service.origin;
   auto previous=service.motion(t0,0);
   for(int k=1;k<=256;k++){
    float dt=service.lap/256;
    auto now=service.motion(t0+k*dt,0);
    if(now.speed<.001f)slow++;
    if(now.travel<previous.travel-.004f)backwards++;
    if(now.travel>previous.travel+dt*9.51f+.018f)unsteady++;
    checks++;previous=now;
   }
   float gap=0;
   for(auto&car:service.cars)gap=max(gap,car.gap);
   for(auto&gate:obs.gates)if(gate.signal())for(int back=0;back<=(gap>0);back++){
    auto front=[&](float t){
     auto pose=service.motion(t,0);
     return pose.travel-(back?gap+.047f*pose.speed*pose.speed:0.f);
    };
    float target=gate.s,lo=t0,hi=t0+service.lap;
    while(target<front(lo))target+=service.road;
    while(target>front(hi))target-=service.road;
    for(int k=0;k<23;k++){
     float t=(lo+hi)*.5f;
     if(front(t)<target)lo=t;else hi=t;
    }
    signals++;
    float p=phase((lo+hi)*.5f+gate.offset);
    if(p>=23.f){
     if(red<5)std::cerr<<"signal mismatch "<<f.id<<" seed "<<world<<" at "<<gate.s<<" phase "<<p<<" follower "<<back<<"\n";
     red++;
    }
   }
   if(service.timed&&service.origin+service.lap-service.runs.back().end()>36)tooLong++;
  }
  seed=852;
 }
 std::cout<<loaded.size()<<" circuits, "<<active<<" active, "<<cars<<" vehicles ("<<buses<<" buses) across 3 seeds\n"
          <<signals<<" signal crossings, "<<red<<" on amber or red, "<<stops<<" full stops, "<<tooLong<<" waits over 36 s at lap end\n"
          <<checks<<" phase samples, "<<slow<<" stationary, "<<backwards<<" reversed, "<<unsteady<<" overspeed\n";
 return active<1500||signals<3000||red||!stops||buses<100||backwards||unsteady;
}
