#pragma once
#include "base.hpp"

// Public roads come from directed OSM circuits. Each signal or double stop
// is a distance along that circuit. Phase zero matches material 58 in both
// world shaders. Evaluate the entire motion from seed and absolute time,
// including after a long train ride or after loading a neighbouring tile.
namespace roadflow {
constexpr float period=54.f;
inline float phase(float t,float span=period){
 float q=std::fmod(t,span);
 return q<0?q+span:q;
}
struct Gate{
 float s,offset;
 int kind;
 bool signal()const{return offset>=0;}
};
struct Observation{
 vector<Gate> gates;
 int maxBody=0;
};
struct Survey{
 vector<Observation> rows;
 Survey(){
  string limits=slurp("data/vehicles.hk");
  rows.resize(limits.size()+1);
  for(unsigned i=0;i<limits.size();i++)rows[i+1].maxBody=u8(limits[i]);
  Pack control;
  control.open("traffic_controls");
  for(auto&f:control.load({0,0})){
   if(f.id>=rows.size()||f.k!=15)throw std::runtime_error("Mismatched road control pack");
   for(auto p:f.p)rows[f.id].gates.push_back({p.x,p.y,int(p.z)});
  }
 }
};
inline const Observation&survey(u32 id){
 static Survey data;
 return data.rows.at(id);
}
struct Motion{float travel=0,speed=0,accel=0;};
struct Leg{
 float s=0,start=0,length=0,peak=0,ramp=0,coast=0,brake=0;
 static constexpr float up=1.89f,down=2.49f;
 void fit(float l,float cruise,bool fromRest,bool stop){
  length=l;
  float span=(fromRest?1.f/up:0.f)+(stop?1.f/down:0.f);
  peak=span>0?min(cruise,sqrt(2*l/span)):cruise;
  ramp=fromRest?peak/up:0;
  brake=stop?peak/down:0;
  coast=max(0.f,l/peak-.5f*(ramp+brake));
 }
 float end()const{return start+ramp+coast+brake;}
 Motion at(float clock)const{
  float t=max(.0f,clock-start);
  if(t<ramp)return {s+.5f*up*t*t,up*t,up};
  if(t<ramp+coast)return {s+peak*(t-.5f*ramp),peak,0};
  float left=max(0.f,end()-clock);
  return {s+length-.5f*down*left*left,down*left,left>0?-down:0};
 }
};
struct Car{
 u32 id;
 int type;
 float width,length;
 int wave;
 float gap;
};
struct Route{
 vector<Leg> runs;
 vector<Car> cars;
 float lap=0,origin=0,road=0,cruise=0;
 bool timed=false;
 // A circulating timetable needs the same lamp aspect each time the first
 // approach is reached. Start on a red approach, accelerate after green,
 // and wrap on a whole number of the simulated 54-second cycles.
 float plan(const vector<Gate>&gates,int first,float release,float speed){
  runs.clear();cruise=speed;
  origin=timed?gates[first].offset+release:release;
  float start=origin;
  bool standing=true;
  float s=gates[first].s-1.42f;
  float penalty=0;
  for(int j=0;j<int(gates.size());j++){
   const Gate&a=gates[(first+j)%gates.size()];
   const Gate&b=gates[(first+j+1)%gates.size()];
   float distance=b.s-a.s;
   if(distance<.01f)distance+=road;
   auto&leg=runs.emplace_back();leg.start=start;leg.s=s;
   leg.fit(distance,speed,standing,false);
   float green=phase(leg.end()+1.42f/leg.peak+b.offset);
   bool closing=j+1==int(gates.size());
   // Leave time for the rest of the car and one follower to cross. No
   // vehicle starts across the line during the amber interval.
   bool stop=closing||!b.signal()||green<.51f||green>17.15f;
   if(stop)leg.fit(distance,speed,standing,true);
   start=leg.end();s+=distance;
   if(stop){
    if(!b.signal())start+=1.36f;
    else if(closing){
     float wait=phase(origin-start);
     if(wait<.57f)wait+=period;
     penalty=max(.0f,wait-35.f);
     start=origin+period*round((start+wait-origin)/period);
    }else{
     float lamp=phase(start+b.offset);
     start+=lamp<14.f?max(.87f,release-lamp):period-lamp+release;
    }
   }
   standing=stop;
  }
  lap=start-origin;
  return penalty;
 }
 void build(const Feature&f){
  auto&info=survey(f.id);
  if(!info.maxBody)return;
  auto&gates=info.gates;
  road=f.a;
  RNG rng(f.id+374);
  cruise=rng.range(5.2f,9.3f);
  float placement=rng.f();
  timed=std::any_of(gates.begin(),gates.end(),[](auto&g){return g.signal();});
  if(gates.empty()){
   origin=-road*placement/cruise;
   Leg leg;leg.s=0;leg.start=origin;leg.fit(road,cruise,false,false);
   runs.push_back(leg);lap=road/cruise;
  }else if(!timed){
   plan(gates,0,-placement*road/cruise,cruise);
  }else{
   float release=.63f+1.51f*placement;
   float preferred=cruise,bestCost=1e6f,bestSpeed=0;
   int best=0;
   for(int k=0;k<19&&bestCost>.001f;k++){
    float speed=clamp(preferred*(1.f+(k%2?1.f:-1.f)*((k+1)/2)*.046f),4.26f,9.49f);
    for(int j=0;j<int(gates.size());j++)if(gates[j].signal()){
     float cost=plan(gates,j,release,speed);
     if(cost<bestCost){bestCost=cost;best=j;bestSpeed=speed;}
     if(bestCost<=.001f)break;
    }
   }
   plan(gates,best,release,bestSpeed);
  }
  int waves=timed?max(1,int(round(lap/period))):max(1,int(road/108.f));
  int followers=timed?clamp(int(road/92.f+.5f)-waves,0,waves):0;
  auto add=[&](int wave,float gap,bool follower){
   u32 id=rng.next();int kind=rng.i(10);
   int type=kind<4?1:kind==9?2:kind==8?3:0;
   if(follower&&type>=2)type=0;
   if(type==2&&info.maxBody<3)type=3;
   if(type==3&&info.maxBody<2)type=0;
   float width=type==2?2.54f:type==3?2.28f:1.88f,depth=type==2?11.2f:type==3?7.05f:4.83f;
   cars.push_back({id,type,width,depth,wave,gap});
  };
  for(int j=0;j<waves;j++){
   add(j,0,false);
   if(j<followers){
    float gap=cars.back().length+2.17f;
    add(j,gap,true);
   }
  }
 }
 Motion motion(float clock,int wave)const{
  float time=clock-origin+wave*lap/(timed?max(1.f,round(lap/period)):float(cars.size()));
  float local=phase(time,lap)+origin;
  auto it=std::upper_bound(runs.begin(),runs.end(),local,[](float t,const Leg&leg){return t<leg.start;});
  auto m=(it==runs.begin()?runs.front():*std::prev(it)).at(local);
  m.travel+=floor(time/lap)*road;
  return m;
 }
};
inline const Route&route(const Feature&loop){
 static u32 edition=seed;
 static unordered_map<u32,Route> cache;
 if(edition!=seed){cache.clear();edition=seed;}
 auto [it,first]=cache.try_emplace(loop.id);
 if(first)it->second.build(loop);
 return it->second;
}
inline Motion scheduled(const Route&service,const Car&car,float clock){
 auto m=service.motion(clock,car.wave);
 // Add a small speed-dependent gap behind each lead vehicle. The follower
 // closes up under braking, then pulls away behind the leading car.
 if(car.gap>0){
  m.travel-=car.gap+.047f*m.speed*m.speed;
  m.speed*=1.f-.094f*m.accel;
 }
 m.travel-=car.length*.5f;
 return m;
}
} // namespace roadflow

#include "traffic_player.hpp"

namespace roadflow {
template<class Visit>
inline void vehicles(const Feature&loop,float clock,Visit visit){
 const auto&service=route(loop);
 if(response::sample(loop.id,clock,visit))return;
 for(auto&car:service.cars){
  auto m=scheduled(service,car,clock);
  visit(car,m,phase(m.travel,loop.a));
 }
}
} // namespace roadflow
