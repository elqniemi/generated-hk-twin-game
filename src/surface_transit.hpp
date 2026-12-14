#pragma once
#include "base.hpp"

// One direction per service. s is measured along the track or lane, in metres.
// Stop::p is the boarding platform. Route::pos(stop.s) is the vehicle centre.
namespace surface {
enum class Kind { Tram, LightRail, Minibus, DoubleDecker };
// Body dimensions are shared with the camera, traffic and contact solvers.
// Origin at rail head or tyre contact, longitudinal centre of the body.
struct Dimensions {
 float halfLength,halfWidth,height,cabHeight;
};
inline Dimensions dimensions(Kind kind){
 switch(kind){
  case Kind::Tram:return {4.50f,1.f,4.70f,1.75f};
  case Kind::LightRail:return {10.10f,1.325f,3.65f,2.2f};
  case Kind::Minibus:return {3.47f,1.012f,2.64f,1.63f};
  default:return {5.56f,1.235f,4.334f,1.59f};
 }
}
inline bool isBus(Kind k){return k==Kind::Minibus||k==Kind::DoubleDecker;}

inline const char* mode(Kind k){
 switch(k){
  case Kind::Tram:return "Island tram";
  case Kind::LightRail:return "Light Rail";
  case Kind::Minibus:return "Green minibus";
  default:return "Double-decker";
 }
}
struct Stop {
 string name;
 vec3 p;
 float s;
 string zh;
 float arrival=0,departure=0;
 int point=0;
};
struct State {
 int stop=-1,next=0;
 float s=0,speed=0,doors=0,remaining=0;
 bool braking=false;
};
struct Route {
 Kind kind;
 string code,destination,destinationZh;
 vector<vec3> path;
 vector<Stop> stops;
 float length=0;
 string origin,id;
 vector<float> chain;
 int reverse=-1;
 float interval=0,phase=0;
 vec2 low{1e6f},high{-1e6f};
 struct Sample {float speed,arrival,departure;};
 vector<Sample> timing;

 vec3 pos(float s)const{
  if(s<=0)return path.front();
  if(s>=length)return path.back();
  auto i=std::upper_bound(chain.begin(),chain.end(),s)-chain.begin();
  return mix(path[i-1],path[i],(s-chain[i-1])/(chain[i]-chain[i-1]));
 }
 vec3 dir(float s)const{
  float radius=kind==Kind::LightRail?4.7f:kind==Kind::DoubleDecker?3.2f:2.f;
  return unit(pos(s+radius)-pos(s-radius));
 }
 // Limit speed in tight curves, then propagate braking backwards and
 // acceleration forwards. A single analytic time coordinate drives all
 // vehicle poses, the departure board and passenger fast-forward.
 void schedule(){
  bool rail=kind==Kind::LightRail,tram=kind==Kind::Tram;
  float limit=rail?17.f:tram?9.6f:12.8f;
  float accel=rail?1.12f:tram?.93f:1.55f;
  float decel=rail?1.28f:tram?1.23f:2.08f;
  timing.assign(path.size(),{limit,0,0});
  int n=int(path.size());
  for(int j=3;j<n-3;j++){
   auto a=horiz(path[j]-path[j-3]),b=horiz(path[j+3]-path[j]);
   float curvature=glm::length(unit(a)-unit(b))*2.f/(chain[j+3]-chain[j-3]);
   timing[j].speed=min(limit,sqrt(1.72f/max(.001f,curvature)));
  }
  for(auto&stop:stops)timing[stop.point].speed=0;
  for(int i=n-2;i>=0;i--)
   timing[i].speed=min(timing[i].speed,sqrt(sq(timing[i+1].speed)+2*decel*(chain[i+1]-chain[i])));
  int station=0;
  float clock=0;
  for(int i=0;i<n;i++){
   auto&t=timing[i];
   if(i){
    float delta=chain[i]-chain[i-1],v=timing[i-1].speed;
    t.speed=min(t.speed,sqrt(sq(v)+2*accel*delta));
    clock+=2*delta/(v+t.speed);
   }
   t.arrival=clock;
   if(station<int(stops.size())&&stops[station].point==i){
    auto&stop=stops[station++];
    stop.arrival=clock;
    clock+=i==0||i==n-1?17.f:rail?12.f:tram?9.f:8.f;
    stop.departure=clock;
   }
   t.departure=clock;
  }
 }
 float duration()const{return stops.back().departure;}
 // Absolute time of the trip's first arrival. Include a vehicle currently
 // at this stop until its doors begin to close.
 float tripAt(int index,float time)const{
  auto&stop=stops.at(index);
  return phase+interval*ceil((time-phase-stop.departure+1.1f)/interval);
 }
 float wait(int index,float time)const{
  return max(0.f,tripAt(index,time)+stops[index].arrival-time);
 }
 State state(float elapsed)const{
  State st;
  float t=clamp(elapsed,0.f,duration());
  auto next=std::lower_bound(stops.begin(),stops.end(),t,
    [](const Stop&a,float b){return a.departure<b;});
  st.next=int(next-stops.begin());
  if(t>=next->arrival){
   st.stop=st.next;st.s=next->s;
   st.remaining=next->departure-t;
   st.doors=smoothstep(.15f,1.05f,min(t-next->arrival,st.remaining));
   st.braking=true;
  }else{
   auto j=std::upper_bound(timing.begin(),timing.end(),t,
    [](float a,const Sample&b){return a<b.arrival;})-timing.begin();
   auto&a=timing[j-1];auto&b=timing[j];
   float dt=t-a.departure;
   st.speed=mix(a.speed,b.speed,dt/(b.arrival-a.departure));
   st.s=chain[j-1]+.5f*(a.speed+st.speed)*dt;
   st.braking=b.speed<a.speed-.012f;
   st.remaining=next->arrival-t;
  }
  return st;
 }
 template<class F> void runs(float time,F emit)const{
  int first=int(ceil((time-phase-duration())/interval));
  int last=int(floor((time-phase)/interval));
  for(int i=first;i<=last;i++){
   float start=phase+i*interval;
   emit(start,state(time-start));
  }
 }
};
inline vector<Route> routes;
// Query by simulation time for the forward camera, both mirrors and
// collision forecasts. A second query never advances a vehicle.
template<class Visit>
void nearbyRuns(vec3 origin,float time,float radius,Visit visit){
 auto eye=flat(origin);
 for(int i=0;i<int(routes.size());i++){
  auto&line=routes[i];
  if(distance(eye,clamp(eye,line.low,line.high))>radius)continue;
  line.runs(time,[&](float trip,State st){
   auto p=line.pos(st.s);
   if(dist(origin,p)<=radius)visit(i,trip,st,p);
  });
 }
}
inline int index(const string&id){
 for(int i=0;i<int(routes.size());i++)if(routes[i].id==id)return i;
 return -1;
}
struct Call {
 int route=-1,stop=-1;
 bool valid()const{return route>=0&&stop>=0;}
 const Route& line()const{return routes.at(route);}
 const Stop& platform()const{return line().stops.at(stop);}
 bool open(float time)const{
  auto&l=line();
  return l.state(time-l.tripAt(stop,time)).doors>.64f&&l.wait(stop,time)==0;
 }
};
template<class F> void forPickups(vec3 p,float radius,int filter,F visit){
 for(int i=0;i<int(routes.size());i++){
  auto&line=routes[i];
  if((filter>=0&&int(line.kind)!=filter)||distance(flat(p),clamp(flat(p),line.low,line.high))>radius+8)continue;
  for(int j=0;j+1<int(line.stops.size());j++){
   auto q=line.stops[j].p;
   float gap=dist(q,p);if(gap>radius)continue;
   if(radius<20&&abs(q.y-p.y)>7)continue;
   visit(Call{i,j},gap);
  }
 }
}
inline Call nearby(vec3 p,float time,float radius,Call prefer={},int filter=-1){
 Call result;
 float best=1.e10f;
 forPickups(p,radius,filter,[&](Call call,float gap){
  // At a shared stop, prefer a requested service. Otherwise prefer
  // open doors, then distance and the next arrival.
  float score=gap+.004f*call.line().wait(call.stop,time);
  if(gap<8&&call.open(time))score-=10;
  if(call.route==prefer.route&&call.stop==prefer.stop)score=-100;
  if(score<best){best=score;result=call;}
 });
 return result;
}
inline vector<Call> alternatives(vec3 p,Call current){
 vector<Call> calls;
 forPickups(p,7.8f,-1,[&](Call call,float){calls.push_back(call);});
 // Keep a stable order while a player cycles lines, even as ETAs change.
 auto at=std::find_if(calls.begin(),calls.end(),[&](Call call){
  return call.route==current.route&&call.stop==current.stop;
 });
 if(at!=calls.end())std::rotate(calls.begin(),at,calls.end());
 return calls;
}
// A service approaching a turnout on a bridge may share its last few
// metres with a line arriving on a different grade. Match the upper
// profile there, keeping genuine grade-separated crossings independent,
// then feather the approach at the same grade limit as the importer.
inline void joinTrackHeights(vector<Route>&services){
 struct Span{vec3 a,b;};
 auto tile=[](vec3 p)->Key{return {int(floor(p.x/8)),int(floor(p.z/8))};};
 map<Key,vector<Span>> cells;
 constexpr float margin=.12f;
 for(auto&line:services)if(line.kind==Kind::LightRail){
  for(size_t j=1;j<line.path.size();j++){
   auto a=line.path[j-1],b=line.path[j];
   auto lo=tile(min(a,b)-margin),hi=tile(max(a,b)+margin);
   for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
    cells[{x,z}].push_back({a,b});
  }
 }
 for(auto&line:services)if(line.kind==Kind::LightRail){
  for(auto&p:line.path){
   float high=p.y;
   for(auto&e:cells.at(tile(p))){
    auto q=foot(p,e.a,e.b);
    if(q.y>high&&q.y-p.y<1.65f&&dist(q,p)<=margin)high=q.y;
   }
   if(high>p.y+.02f)p.y=high;
  }
  auto smooth=[&](int i,int j){
   line.path[i].y=max(line.path[i].y,line.path[j].y-.065f*abs(line.chain[j]-line.chain[i]));
  };
  for(int j=1;j<int(line.path.size());j++)smooth(j,j-1);
  for(int j=int(line.path.size())-2;j>=0;j--)smooth(j,j+1);
  for(auto&stop:line.stops)stop.p.y=line.path[stop.point].y;
 }
}
inline void load(){
 if(!routes.empty())return;
 Pack pack;pack.open("surface_transit");
 auto bytes=pack.decode({0,0});Reader r(bytes);
 auto check=[](bool ok){if(!ok)throw std::runtime_error("Invalid surface transit feed");};
 check(r.get<u32>()==0x31534b48); // HKS1
 int count=r.get<u16>();check(count>0&&count<1000);
 vector<string> reverse(count);
 vector<Route> services(count);
 for(int j=0;j<count;j++){
  auto&line=services[j];
  line.kind=Kind(r.get<u8>());
  auto relation=r.get<u32>();
  line.interval=r.get<u16>();
  int stops=r.get<u8>(),n=r.get<u16>();
  check(line.kind<=Kind::DoubleDecker&&n>1&&stops>1&&line.interval>=30);
  line.phase=(hash32(relation)%100000)*.00001f*line.interval;
  line.id=r.str();line.code=r.str();reverse[j]=r.str();
  line.path.resize(n);line.chain.resize(n);
  int x=r.get<int>(),z=r.get<int>();
  for(int i=0;i<n;i++){
   if(i){x+=r.get<int16_t>();z+=r.get<int16_t>();}
   vec2 point(x*.01f,z*.01f);
   line.path[i]=xyz(point);
   line.low=min(line.low,point);line.high=max(line.high,point);
   if(i){
    float step=dist(line.path[i],line.path[i-1]);check(step>.01f&&step<4.f);
    line.chain[i]=line.chain[i-1]+step;
   }
  }
  for(auto&p:line.path)p.y=r.get<int16_t>()*.01f;
  line.length=line.chain.back();
  line.stops.resize(stops);
  int last=-2;
  for(auto&stop:line.stops){
   stop.name=r.str();stop.zh=r.str();
   stop.point=r.get<u16>();r.bytes(&stop.p,12);
   check(stop.point>last+1&&stop.point<n&&!stop.name.empty());
   stop.s=line.chain[stop.point];last=stop.point;
  }
  check(line.stops.front().point==0&&last==n-1);
  line.origin=line.stops.front().name;line.destination=line.stops.back().name;
  line.destinationZh=line.stops.back().zh;
  line.schedule();
 }
 check(!r.more());
 for(int i=0;i<count;i++)if(!reverse[i].empty()){
  for(int j=0;j<count;j++)if(services[j].id==reverse[i])services[i].reverse=j;
  check(services[i].reverse>=0&&reverse[services[i].reverse]==services[i].id);
 }
 // A second pass carries the fitted approach through the next turnout
 // on a shared track. Each pass reads one immutable set of grades.
 for(int pass=0;pass<2;pass++)joinTrackHeights(services);
 routes=std::move(services);
}
}
