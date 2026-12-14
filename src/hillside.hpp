#pragma once
#include "pavement.hpp"

// Central – Mid-Levels. The pedestrian graph has separate lines for the two
// directions of timed access. They are the edges of a single machine. On
// the Hollywood Road return the physical installation has two machines.
namespace hillside {
constexpr u16 conveyor=8192;
constexpr u16 landing=16384;
constexpr int first=5,last=23;
inline bool nearby(vec3 p){
 return p.x> -1475&&p.x< -950&&p.z>3870&&p.z<4480&&p.y> -5&&p.y<179;
}
inline int direction=1;
inline int scheduled(int minuteOfDay){
 int m=(minuteOfDay%1440+1440)%1440;
 return m<360?0:m<600?-1:1;
}
inline void service(int sign){direction=clamp(sign,-1,1);}

struct Survey {u32 along,opposite;bool flip=false;};
constexpr Survey axes[]={
 {250011096,290066773},{250011990,290066772},{290066748,290066771}, // 5T–7T
 {250011303,0},{250011303,0}, // 8E and 9E share a landing
 {250011674,290066770},{250012510,290066769},
 {250011479,290066768},{250012071,290066767},
 {250011163,290066766},{250009486,0,true},
 {250009795,290066764},{250010006,290066763},{250009706,290066762},
 {250009329,0,true},{250009423,290066761},{250009860,290066760},
 {250009566,290066759},{250021142,0,true}
};
static_assert(sizeof(axes)/sizeof(axes[0])==last-first+1);
inline bool replaces(u32 id){
 if(id<250009329||id>290066773)return false;
 for(auto&axis:axes)if(axis.along==id||axis.opposite==id)return true;
 return false;
}
// Every 35 pallets or 30 stairs. Both chain pitches divide the
// interval, so a transfer can be timed to the centre of a real tread.
constexpr double spacing=21.7;
template<class Emit>void arrivals(double time,double start,double duration,Emit emit){
 int index=int(floor((time-start)/spacing));
 for(;;index--){
  double t=time-(start+spacing*index);
  if(t>=duration)break;
  if(t>=0)emit(t,0x646e1000u+u32(index)*15485863u);
 }
}
struct Machine {
 vec3 a,b,d,r;
 float run=0,flat=0,transition=0,slope=0,speed=0,pitch=0;
 int number=0;
 double board[2]{};
 double cadence()const{return spacing/(travelator()?35:30);}
 double align(double arrival,int sign)const{
  double t=.5*cadence()-(sign<0?double(run)/speed:0);
  return t+ceil((arrival-t)/cadence())*cadence();
 }
 bool travelator()const{return number<8;}
 bool hollywood()const{return number==8||number==9;}
 // 8E descends from the bridge to Shelley Street. 9E always rises
 // back to the bridge. They form a two-way pair during service hours.
 int sign()const{return hollywood()&&direction?(number==8?1:-1):direction;}
 u32 id()const{return hollywood()?(number==8?817778719u:817778721u):axes[number-first].along;}
 vec3 mid()const{return (a+b)*.5f;}
 void fit(){
  d=unit(horiz(b-a));r=out(d);run=dist(a,b);
  flat=clamp(run*.044f,.53f,1.08f);
  transition=clamp(run*.056f,.67f,1.28f);
  slope=(b.y-a.y)/(run-flat*2-transition);
  // Speed and pitch along the tread chain. The drive is reversible.
  float cosine=1.f/sqrt(1.f+sq(slope));
  speed=cosine*(travelator()?.66f:.53f);
  pitch=float(speed*cadence());
 }
 float along(vec3 p)const{return dot(p-a,d);}
 float side(vec3 p)const{return dot(p-a,r);}
 // Integral of a trapezoidal grade. Both comb plates are horizontal,
 // then the risers open gradually before the constant-slope main flight.
 float level(float s)const{
  bool upper=s>run*.5f;
  float x=max(0.f,(upper?run-s:s)-flat);
  float h=x<transition?.5f*x*x/transition:x-.5f*transition;
  return upper?b.y-slope*h:a.y+slope*h;
 }
 vec3 point(float s,float side=0.f)const{return at(a+d*s+r*side,level(s));}
 double offset(double time)const{return time*double(speed)*sign();}
 float split(float s,double time)const{
  double phase=offset(time);
  return float(phase+floor((s-phase)/pitch)*pitch);
 }
 float height(float s,double time)const{
  float x=split(s,time);
  if(!travelator())return level(x+pitch*.5f);
  // Rigid travelator pallets follow a chord through the two transitions.
  return mix(level(x),level(x+pitch),clamp((s-x)/pitch,0.f,1.f));
 }
 // Occupants stay on the same step from the entry comb to the exit.
 // Leave the left of the band clear for people walking past.
 template<class F> void riders(double time,F emit)const{
  if(!sign()||sign()!=direction)return;
  arrivals(time,board[direction<0],run/speed,[&](double t,u32 id){
   float s=float(t*speed);
   emit(direction>0?s:run-s,direction*.277f,id);
  });
 }
 vec3 tread(float s,double time,float side=0.f)const{return at(point(s,side),height(s,time));}
};

struct Transfer {
 vector<vec3> path;
 vector<float> stations;
 float length=0;
 double depart=0,duration=0;
 vec3 lo{1e6f},hi{-1e6f};
 void add(vec3 p){
  if(!path.empty()){
   float d=distance(p,path.back());if(d<.009f)return;
   length+=d;
  }
  path.push_back(p);stations.push_back(length);
  lo=min(p,lo);hi=max(p,hi);
 }
 vec3 position(float s)const{
  auto it=std::upper_bound(stations.begin(),stations.end(),s);
  if(it==stations.begin())return path.front();
  if(it==stations.end())return path.back();
  auto i=it-stations.begin();
  return mix(path[i-1],path[i],(s-stations[i-1])/(stations[i]-stations[i-1]));
 }
};
struct Line {
 vector<Transfer> transfers[2];
 void schedule(int sign);
 array<Machine,last-first+1> machines;
 Machine& unit(int n){return machines[n-first];}
 const Machine& unit(int n)const{return machines[n-first];}
 Line(){
  // Read only the original records from the existing 3D pedestrian pack.
  // Some machines at street level have no elevated structure record.
  map<u32,pair<vec3,vec3>> samples;
  for(int x=-9;x<=-7;x++)for(int z=24;z<=27;z++)
   for(auto&f:db.paths.load({x,z}))if(replaces(f.id)&&f.p.size()>1)
    samples[f.id]={f.p.front(),f.p.back()};
  for(int n=first;n<=last;n++){
   auto&motor=unit(n);motor.number=n;
   auto row=axes[n-first];
   auto[a,b]=samples.at(row.along);
   if(row.opposite){
    auto[v,u]=samples.at(row.opposite);
    a=mix(a,u,.5f);b=mix(b,v,.5f);
   }
   if(row.flip)std::swap(a,b);
   if(motor.hollywood()){
    auto shift=out(::unit(horiz(b-a)))*(n==8?-.898f:.898f);
    a+=shift;b+=shift;
   }
   motor.a=a;motor.b=b;
  }
  // At street crossings the simulated paving takes precedence over the
  // raw spot height. Keep the adjoining elevated footbridge elevations.
  auto street=[](vec3 p){return db.ground(p)+streets::top(streets::Map::coverage(p));};
  auto meet=[&](vec3&p,float extra=.17f){p.y=street(p)+extra;};
  for(int n:{8,9})meet(unit(n).b);
  meet(unit(10).a,.32f);
  meet(unit(11).b,.32f);
  meet(unit(12).a,.3f);
  meet(unit(13).b,.35f);
  meet(unit(14).a,.44f);
  meet(unit(18).b,.31f);
  meet(unit(19).a,.29f);
  meet(unit(23).b,.28f);
  for(int n:{10,12,22}){
   auto&b=unit(n).b;auto&a=unit(n+1).a;
   float level=max(max(a.y,b.y),max(street(a),street(b))+.47f);
   a.y=b.y=level;
  }
  for(auto&motor:machines)motor.fit();
  schedule(1);schedule(-1);
 }
};
inline const Line& line(){static const Line route;return route;}
inline const Machine& machine(int n){return line().unit(n);}
inline const Machine& byId(u32 id){
 for(auto&m:line().machines)if(m.id()==id)return m;
 throw std::runtime_error("unmapped moving walkway");
}
inline pair<vec3,vec3> streetRamp(const Machine&m,bool end,float length){
 auto p=end?m.b:m.a,v=end?m.d:-m.d;
 auto a=p+v*(m.hollywood()?.44f:.54f),b=p+v*length;
 b.y=db.ground(b)+streets::top(streets::Map::coverage(b))+.019f;
 return {a,b};
}
constexpr float conduitRamp=2.776f;
inline vec3 start(int sign=direction){
 if(sign>=0)return machine(5).point(-3.25f);
 auto[a,b]=streetRamp(machine(23),true,conduitRamp);
 return mix(a,b,.953f);
}
inline float yaw(int sign=direction){return yawOf(sign<0?-machine(23).d:machine(5).d);}
}
#include "hillside_flow.hpp"
