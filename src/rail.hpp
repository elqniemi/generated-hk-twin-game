#pragma once
#include "metro.hpp"

// Keep only the local sweep of the coaches, not references into a Railway.
// Stations stream in after the service pack is loaded and can outlive a run.
namespace rail_platform {
struct Chord{
 vec3 a,b,normal,portal;
 bool center;
};
inline vector<vector<Chord>> sweeps;

inline bool crosses(vec3 a,vec3 b,const Chord&car,float radius){
 if(abs(a.y-car.a.y)>.4f)return false;
 auto c=car.a,d=car.b;
 auto close=[&](vec3 p,vec3 s,vec3 t){return dist(p,foot(p,s,t))<radius;};
 if(close(a,c,d)||close(b,c,d)||close(c,a,b)||close(d,a,b))return true;
 vec3 u=out(b-a),v=out(d-c);
 return dot(c-a,u)*dot(d-a,u)<0&&dot(a-c,v)*dot(b-c,v)<0;
}

inline void fitScreens(vector<Feature>&data,const vector<Chord>&cars){
 // Small offsets only where a corner intrudes into the moving stock. Keep
 // vertices shared by adjoining screen facets together. A long panel can
 // have one end on a bend and the central door on the straight stretch.
 auto clear=[&](vec3 p){
  float worst=0;
  vec3 q=p;
  for(auto&car:cars){
   if(abs(car.a.y-p.y)>.2f)continue;
   if(car.center&&len2(p-car.portal)<sq(2.41f)&&abs(dot(p-car.portal,car.normal))<.035f)return p;
   vec3 delta=p-foot(p,car.a,car.b);
   if(len2(delta)>=sq(1.663f))continue;
   // A terminus can have a second screen on the far side (Lo Wu).
   vec3 n=dot(delta,car.normal)<-.25f?-car.normal:car.normal;
   float shift=1.663f-dot(delta,n);
   if(shift>worst){q=p+n*shift;worst=shift;}
  }
  return q;
 };
 vector<Feature> extra;
 std::set<const Feature*> omit;
 for(auto&f:data)if(f.k==8&&(f.sub==1||f.flags)){
  auto a=f.p[0],b=f.p[1],u=unit(b-a),c=clear(a),d=clear(b);
  // Two transverse wall segments on the west approach to Causeway Bay
  // straddle the full track. Cut an opening only for a true crossing.
  // Keep the public floor, route and the wall on either side of the bore.
  if(f.sub!=1){
   for(auto&car:cars){
    float slope=abs(dot(u,car.normal));
    if(slope<.7f||!crosses(a,b,car,0.f))continue;
    float left=(abs(dot(a-car.a,car.normal))-2.78f)/slope;
    float right=(abs(dot(b-car.a,car.normal))-2.78f)/slope;
    if(left>.15f){extra.push_back(f);extra.back().p={c,a+u*left};}
    if(right>.15f){extra.push_back(f);extra.back().p={b-u*right,d};}
    omit.insert(&f);break;
   }
   if(omit.count(&f))continue;
  }
  float w=dist(a,b);
  vector<float> cuts;
  auto cut=[&](float t){if(t>.96f&&t<w-.96f)cuts.push_back(t);};
  if(w>12.f){
   if(dist(a,c)>.01f)cut(6.f);
   if(dist(b,d)>.01f)cut(w-6.f);
  }
  for(auto&car:cars){
   if(abs(car.a.y-a.y)>.2f)continue;
   for(auto corner:{car.a,car.b}){
    float t=dot(corner-a,u);
    if(len2(corner-a-u*t)<sq(1.66f))cut(t);
   }
   if(car.center&&dist(foot(car.portal,a,b),car.portal)<.04f){
    float t=dot(car.portal-a,u);
    cut(t-2.2f);cut(t+2.2f);
   }
  }
  if(cuts.empty()&&c==a&&d==b)continue;
  std::sort(cuts.begin(),cuts.end());
  vector<vec3> edge{c};
  float prev=0;
  for(float t:cuts)if(t-prev>.93f){
   edge.push_back(clear(a+u*t));prev=t;
  }
  edge.push_back(d);
  // Simplify against all the original samples, not just immediate
  // neighbours. Local errors otherwise accumulate along a 300 m panel.
  vector<vec3> run{c};
  auto simplify=[&](auto&&self,int start,int finish)->void{
   float worst=.008f;
   int split=-1;
   for(int j=start+1;j<finish;j++){
    float error=dist(edge[j],foot(edge[j],edge[start],edge[finish]));
    if(error>worst){worst=error;split=j;}
   }
   if(split<0){run.push_back(edge[finish]);return;}
   self(self,start,split);self(self,split,finish);
  };
  simplify(simplify,0,int(edge.size())-1);
  edge.swap(run);
  f.p={edge[0],edge[1]};
  for(size_t j=2;j<edge.size();j++){
   extra.push_back(f);extra.back().p={edge[j-1],edge[j]};
  }
 }
 if(!omit.empty())data.erase(std::remove_if(data.begin(),data.end(),[&](auto&f){return omit.count(&f);}),data.end());
 for(auto&f:extra)data.push_back(std::move(f));
 // b is unused on packed wall records. A negative value suppresses only
 // the decorative recess across the tracks, never the platform glass.
 for(auto&f:data)if(f.k==8&&f.sub==1){
  auto a=f.p[0],b=f.p[1],u=unit(b-a),offset=out(u)*4.56f;
  for(auto&car:cars)if(crosses(a+offset-u*.14f,b+offset+u*.14f,car,1.79f)){
   f.b=-1;break;
  }
 }
}
}
// Nam Cheong's platform 4 amenity adjoins an aisle. The original screen
// classifier picked its inner boundary, behind the platform. Use the outer
// parallel wall facing the track, keeping all floor and walk vertices intact.
// tools/rail.py applies the same test before fitting the track.
inline void namCheongScreens(vector<Feature>&data){
 for(auto&point:data)if(point.k==10&&point.sub==8&&point.name.find("4號月台")!=string::npos){
  vec3 axis=unit(vec3(.746f,0,.666f)),normal=out(axis);
  for(auto&wall:data)if(wall.k==8&&abs(wall.p[0].y-point.p[0].y)<.1f){
   auto a=wall.p[0]-point.p[0],b=wall.p[1]-point.p[0];
   if(abs(dot((a+b)*.5f,axis))>100||abs(dot((a+b)*.5f,normal))>4)continue;
   if(wall.sub==1){wall.sub=0;wall.name.clear();}
   if(dot(b-a,axis)>.5f&&min(dot(a,normal),dot(b,normal))>.65f&&max(dot(a,normal),dot(b,normal))<3.f){
    wall.sub=1;wall.name=point.name;
   }
  }
  break;
 }
}
inline void alignRailScreens(const Station&station,vector<Feature>&data){
 if(station.code=="NAC")namCheongScreens(data);
 // At some platform amenities the buffered floor polygon has a small
 // rounded lobe. Following each facet with a solid wall puts a pillar
 // straight through the centre door (for example at Lai King). Bridge
 // only short outward bulges between two matching long screen panels.
 // This runs before Metro indexes any feature pointers. Floor polygons,
 // height anchors, station entrances and public walk lines stay intact.
 vector<Feature*> faces;
 std::set<const Feature*> omit;
 for(auto&f:data)if(f.k==8&&f.sub==1)faces.push_back(&f);
 for(auto first:faces){
  if(dist(first->p[0],first->p[1])<4.f)continue;
  auto a=first->p[1],axis=unit(a-first->p[0]),normal=out(axis);
  vec3 b=a;
  vector<Feature*> facets;
  float height=0;
  for(int j=0;j<10;j++){
   Feature*next=nullptr;
   for(auto f:faces)if(distance(f->p[0],b)<.012f&&!omit.count(f)){next=f;break;}
   if(!next)break;
   vec3 chord=next->p[1]-b;
   if(length(chord)>3.95f){
    if(facets.size()<2||height<.1f||dot(axis,unit(chord))<.995f||
       dot(b-a,axis)<.89f||abs(dot(b-a,normal))>.118f)break;
    omit.insert(facets.begin(),facets.end());
    // Keep the original meeting points at both ends of a curved join.
    // On a straight run, extend the first panel for continuous markings.
    if(abs(dot(b-a,normal))<.022f)first->p[1]=b;
    else{omit.erase(facets.front());facets.front()->p[1]=b;}
    break;
   }
   if(dot(chord,axis)<-.05f||length(chord)>2.7f)break;
   b=next->p[1];
   float h=dot(b-a,normal);
   if(dot(b-a,axis)>6.f||h<-.13f||h>1.3f)break;
   height=max(height,h);
   facets.push_back(next);
  }
 }
 if(!omit.empty())data.erase(std::remove_if(data.begin(),data.end(),[&](auto&f){return omit.count(&f);}),data.end());
 if(!rail_platform::sweeps.empty())
  rail_platform::fitScreens(data,rail_platform::sweeps.at(db.ids.at(station.code)));
}
struct RailSample{
 vec3 p;float s,tunnel;
 enum {Tube=1,Bridge=2,Platform=4,OpenLeft=8,OpenRight=16,Shared=32,
       Canopy=64,Mouth=128,Chamber=256,NoPier=512,Standard=1024,LowClearance=2048};
 bool has(int flag)const{return (int(abs(tunnel))&flag)!=0;}
};
static_assert(sizeof(RailSample)==20,"rail.hk uses five packed floats per sample");
struct Stop{
 int station;float s;vec3 pad;string number;
 float arrive=0,depart=0,accelTime=0,cruise=0;int point=0;
 // Project onto the real boarding side of each stationary car. Platform
 // amenities on opposite sides of an island can be tens of metres apart
 // along the track, so comparing only their centres gives the wrong train.
 vector<pair<vec3,vec3>> boarding;
 float platformDistance(vec3 p)const{
  float d=distance(p,pad);
  for(auto&edge:boarding)d=min(d,distance(p,foot(p,edge.first,edge.second)));
  return d;
 }
};
struct Train{
 int line=-1,run=0,stop=-1,next=0;
 float s=0,speed=0,open=0,remaining=0,side=1;
 bool operator==(const Train&b)const{return b.line==line&&b.run==run;}
};
struct Service{
 string line,branch,direction;
 vector<RailSample> path;vector<Stop> stops;
 float period=160,offset=0,total=0;
 int cars=8,id=0;
 static constexpr float acceleration=1.09f;
 int segment(float s)const{
  auto it=std::upper_bound(path.begin(),path.end(),s,[](float s,auto&pt){return s<pt.s;});
  return clamp(int(it-path.begin())-1,0,int(path.size())-2);
 }
 vec3 pos(float s)const{
  int i=segment(s);auto a=path[i],b=path[i+1];
  return mix(a.p,b.p,clamp((s-a.s)/max(.0001f,b.s-a.s),0.f,1.f));
 }
 vec3 dir(float s)const{return unit(horiz(pos(s+2)-pos(s-2)));}
 vec3 right(float s)const{return out(dir(s));}
 bool inTunnel(float s)const{return path[segment(s)].tunnel>.5f;}
 // Store one speed-time curve at load time. The speed limit uses the change
 // of heading over approximately one car, not the jitter between OSM nodes.
 // Forward and backward passes enforce acceleration and ensure every stop
 // can be reached with zero speed. All interpolated segments remain monotone.
 struct Motion{float v=0,t=0;};
 vector<Motion> motion;
 void schedule(){
  cars=(line=="SIL"||line=="DRL")?3:line=="EAL"?9:8;
  period=line=="EAL"?420:line=="TKL"?276:line=="AEL"?660:line=="TCL"?330:
         line=="DRL"?240:line=="KTL"?192:154;
  float limit=line=="AEL"?32.f:line=="TCL"?28.f:line=="EAL"||line=="TML"?26.f:21.3f;
  motion.assign(path.size(),{});
  for(int j=0;j<int(path.size());j++){
   int a=max(0,j-3),b=min(int(path.size())-1,j+3);
   float curve=length(unit(horiz(path[j].p-path[a].p))-unit(horiz(path[b].p-path[j].p)));
   float radius=.5f*(path[b].s-path[a].s)/max(curve,.00001f);
   motion[j].v=min(limit,sqrt(1.38f*radius));
  }
  int previous=-2;
  for(auto&stop:stops){
   stop.point=segment(stop.s);
   // There must be a nonzero-speed node between two stops. Otherwise a
   // damaged input yields a division by zero in both timing passes.
   if(stop.point-previous<2||abs(path[stop.point].s-stop.s)>.005f)
    throw std::runtime_error("Missing track sample at "+line+" stop");
   previous=stop.point;
   motion[stop.point].v=0;
  }
  auto constrain=[&](int a,int b){
   float ds=abs(path[b].s-path[a].s);
   motion[b].v=min(motion[b].v,sqrt(sq(motion[a].v)+2*acceleration*ds));
  };
  for(int i=1;i<int(path.size());i++)constrain(i-1,i);
  for(int i=int(path.size())-1;i>0;i--)constrain(i,i-1);
  double t=0;
  for(size_t j=0;j<stops.size();j++){
   auto&a=stops[j];a.arrive=float(t);a.depart=a.arrive+18.f;
   if(j+1==stops.size())break;
   t=a.depart;a.accelTime=0;
   for(int k=a.point;k<stops[j+1].point;k++){
    motion[k].t=float(t);
    float v=motion[k].v,w=motion[k+1].v;
    t+=2.0*(path[k+1].s-path[k].s)/(v+w);
    a.accelTime=max(a.accelTime,w/acceleration);
   }
   a.cruise=max(0.f,float(t)-a.depart-2*a.accelTime);
  }
  total=stops.back().depart;
 }
 Train state(double clock,int run)const{
  float t=float(clock-offset-double(run)*period);
  Train tr;tr.line=id;tr.run=run;
  if(t<0||t>=total){tr.line=-1;return tr;}
  for(size_t i=0;i<stops.size();i++){
   const auto&stop=stops[i];
   if(t<stop.depart){
    tr.stop=tr.next=i;tr.s=stop.s;tr.remaining=stop.depart-t;
    tr.open=smoothstep(.35f,1.48f,min(t-stop.arrive,tr.remaining));
    tr.side=dot(stop.pad-pos(stop.s),right(stop.s))>0?1:-1;
    return tr;
   }
   if(i+1==stops.size()||t>=stops[i+1].arrive)continue;
   tr.next=i+1;tr.remaining=stops[i+1].arrive-t;
   auto end=motion.begin()+stops[i+1].point;
   auto it=std::upper_bound(motion.begin()+stop.point,end,t,[](float a,const Motion&b){return a<b.t;});
   int k=max(stop.point,int(it-motion.begin())-1);
   float ds=path[k+1].s-path[k].s,v=motion[k].v,w=motion[k+1].v;
   float dt=clamp(t-motion[k].t,0.f,2*ds/(v+w));
   tr.speed=v+dt*(w*w-v*v)/(2*ds);
   tr.s=path[k].s+dt*(v+tr.speed)*.5f;
   return tr;
  }
  tr.line=-1;return tr;
 }
 string terminal()const{
  // The same text is used on the whole route, including after Racecourse.
  return db.stations[stops.back().station].en+(branch=="RAC"?" (Racecourse service)":"");
 }
};
struct ServiceRef{int line=-1,index=0;};
#include "coaches.hpp"
struct Railway{
 vector<Service> services;
 vector<vector<ServiceRef>> departures;
 map<Key,vector<pair<int,int>>> sections;
 vector<Train> active;
 vector<vec4> portals;
 // Subtract the run phase in double precision before converting to the
 // local timetable. A long 120 Hz session must not drift relative to a
 // replay driven by larger time steps.
 double clock=0;
 int riding=-1,run=0;float alongCar=1.72f,lateral=.45f;float viewYaw=0;bool express=false;
 Train onboard;
 coaches::Fleet fleet;
 bool seated=false;int currentCar=0;
 Groups railMeshes;
 bool subsurface=false;
 int lastRide=-2,lastQuality=-1;
 vector<GPU*> trackDraws;
 vec3 focus=vec3(1e6);
 u32 dispatchSeed=0;
 // Services on a common right of way share the same random phase. The
 // simulated timetable spaces branches at their junction, not their origin.
 void dispatch(){
  float previous=riding<0?0:services[riding].offset;
  dispatchSeed=seed;
  for(auto&svc:services){
   bool up=svc.direction=="UT";
   string group=svc.line=="TCL"?"AEL":svc.line;
   u32 code=0;for(char c:group)code=code*257+u32(c);
   float phase=float(hash32(code^hash32(seed))%120);
   auto arrival=[&](const string&station){
    for(auto&s:svc.stops)if(db.stations[s.station].code==station)return s.arrive;
    throw std::runtime_error("Missing junction "+station+" on "+svc.branch);
   };
   if(svc.line=="EAL"){
    phase+=(up?159:0)+(svc.branch=="LMC"?140:svc.branch=="RAC"?280:0)-arrival("SHS");
   }else if(svc.line=="TKL"){
    if(up)phase-=svc.total+12;
    if(svc.branch=="TKS")phase+=138;
   }else if(svc.line=="TCL"){
    phase+=up?-90:-36;
   }else if(svc.line=="SIL"&&up){
    phase-=svc.total+12;
   }else if((svc.line=="KTL"||svc.line=="TWL")&&up){
    // Leave time after the last arriving car clears the shared throat.
    for(auto&other:services)if(other.branch==svc.branch&&other.direction=="DT")phase+=other.total+12;
   }else if(up&&svc.line!="DRL"&&svc.line!="AEL")phase+=61;
   svc.offset=mod(phase,svc.period);
  }
  // An in-game seed change must not teleport an occupied carriage.
  if(riding>=0)clock+=services[riding].offset-previous;
 }
 void load(){
  string data=slurp("data/rail.hk");Reader r(data);int count=r.get<int>();
  if(count<=0||count>256)throw std::runtime_error("Invalid service count in rail.hk");
  services.clear();sections.clear();active.clear();portals.clear();riding=-1;
  focus=vec3(1e6);departures.assign(db.stations.size(),{});
  rail_platform::sweeps.assign(db.stations.size(),{});
  for(int i=0;i<count;i++){
   Service svc;svc.id=i;svc.line=r.str();svc.branch=r.str();svc.direction=r.str();int points=r.get<int>(),stops=r.get<int>();
   if(points<3||size_t(points)>size_t(r.end-r.cur)/sizeof(RailSample)||stops<2||stops>int(db.stations.size()))
    throw std::runtime_error("Invalid route size on "+svc.branch);
   svc.path.resize(points);r.bytes(svc.path.data(),points*sizeof(RailSample));
   // Validate before integer flag conversion, tile lookup or a binary
   // search. Reject non-finite terrain, duplicated samples and bad offsets.
   auto validPoint=[](vec3 p){
    return abs(p.x)<100000.f&&abs(p.z)<100000.f&&abs(p.y)<2000.f;
   };
   for(int j=0;j<points;j++){
    const auto&point=svc.path[j];
    if(!validPoint(point.p)||!std::isfinite(point.s)||abs(point.tunnel)>=4096.f||
       point.tunnel!=std::trunc(point.tunnel)||(j?point.s<=svc.path[j-1].s:point.s!=0.f))
     throw std::runtime_error("Invalid track sample on "+svc.branch);
   }
   for(int j=0;j<stops;j++){
    Stop s;s.station=r.get<int>();s.s=r.get<float>();s.pad=r.get<vec3>();s.number=r.str();
    if(s.station<0||s.station>=int(departures.size())||!validPoint(s.pad)||!(s.s>0&&s.s<svc.path.back().s)||
       (j&&s.s<=svc.stops.back().s))throw std::runtime_error("Invalid rail stop on "+svc.branch);
    svc.stops.push_back(s);departures[s.station].push_back({i,j});
   }
   for(int j=1;j<points;j++)if(!svc.path[j-1].has(RailSample::Shared))
    sections[key(svc.path[j].p)].push_back({i,j});
   svc.schedule();
   for(auto&s:svc.stops){
    auto&cars=rail_platform::sweeps[s.station];
    float side=dot(s.pad-svc.pos(s.s),svc.right(s.s))>0?1:-1;
    vec3 portal=s.pad+(svc.pos(s.s)-s.pad)*(1.25f/2.97f);
    s.boarding.reserve(svc.cars);
    for(int car=0;car<svc.cars;car++){
     coaches::Pose pose(svc,s.s+22.f*(car-svc.cars/2));
     vec3 p=pose.p+pose.right*(side*2.97f);
     s.boarding.emplace_back(p-pose.axis*11.f,p+pose.axis*11.f);
    }
    // Include moving coaches through the platform ends. Stop at the last
    // reachable car centre on a reversing road, before its buffer stop.
    int from=&s==&svc.stops.front()?-22*(svc.cars/2):-220;
    int to=&s==&svc.stops.back()?22*(svc.cars-svc.cars/2-1):220;
    for(int step=-220;step<=220;step+=4){
     if(step<from-3||step>to+3)continue;
     int offset=clamp(step,from,to);
     float p=s.s+offset;
     auto a=svc.pos(p-11.f),b=svc.pos(p+11.f);
     if(abs((a.y+b.y)*.5f-s.pad.y)>2.98f)continue;
     a.y=b.y=s.pad.y;
     cars.push_back({a,b,unit(out(b-a))*side,portal,offset==0});
    }
   }
   services.emplace_back(std::move(svc));
  }
  if(r.more())throw std::runtime_error("Unexpected trailing bytes in rail.hk");
  dispatch();
  for(auto&list:departures)std::stable_sort(list.begin(),list.end(),[&](auto a,auto b){
   return (a.index+1<int(services[a.line].stops.size()))>(b.index+1<int(services[b.line].stops.size()));});
 }
 ServiceRef closest(int station,vec3 p,bool leaving=true)const{
  ServiceRef pick;float best=1e9;
  for(auto ref:departures[station]){
   const auto&line=services[ref.line];auto&s=line.stops[ref.index];
   if(leaving&&ref.index==int(line.stops.size())-1)continue;
   float d=s.platformDistance(p)+abs(s.pad.y-p.y)*5;
   // When multiple services use one physical side, prefer the doors
   // already open or the first train due. Explicit map choices remain
   // authoritative in Explore::onPlatform.
   if(d<best-.02f||(leaving&&pick.line>=0&&abs(d-best)<=.02f&&wait(ref)<wait(pick))){
    best=d;pick=ref;
   }
  }return pick;
 }
 float wait(ServiceRef ref)const{
  const auto&s=services[ref.line];double arrival=double(s.offset)+s.stops[ref.index].arrive;
  float elapsed=float(mod(clock-arrival,double(s.period)));
  if(elapsed<s.stops[ref.index].depart-s.stops[ref.index].arrive-1.4f)return 0;
  return s.period-elapsed;
 }
 void meet(ServiceRef ref,float seconds=6){
  if(dispatchSeed!=seed)dispatch();
  auto&line=services[ref.line];
  clock=double(line.offset)+line.stops[ref.index].arrive-seconds;
 }
 void tick(float delta){
  if(dispatchSeed!=seed)dispatch();
  clock+=delta;
  if(riding<0)return;
  auto&svc=services[riding];
  // Hold at the terminus while the player explores the carriage. Keep the
  // doors open instead of repeatedly closing and reopening them.
  double hold=double(svc.offset)+double(run)*svc.period+svc.total-4.;
  clock=min(clock,hold);
  auto t=svc.state(clock,run);
  if(t.line<0){
   clock=hold;
   t=svc.state(clock,run);
  }
  onboard=t;
 }
 void board(Train t){
  riding=t.line;run=t.run;onboard=t;express=false;
  seated=false;currentCar=services[riding].cars/2;alongCar=1.76f;lateral=.43f*t.side;viewYaw=yawOf(services[riding].dir(t.s));
 }
 float carS(const Service&svc,const Train&tr,int i)const{return tr.s+(i-svc.cars/2)*22.f;}
 // Coarse terrain and building solids can extend into a cutting or across
 // a flyover (for example just south of Tai Wai). Clip exterior fill only
 // inside the moving coaches. The exterior shader's 53 m window covers at
 // most two neighbouring cars in each direction. The rail and station
 // meshes, passengers and trains have already been drawn at this point.
 void carClearance(vector<RectHole>&holes)const{
  if(riding<0)return;
  const auto&svc=services[riding];
  for(int car=max(0,currentCar-2);car<=min(svc.cars-1,currentCar+2);car++){
   coaches::Pose pose(svc,carS(svc,onboard,car));
   float rise=11.f*abs(pose.axis.y);
   holes.push_back({pose.p,pose.right,1.74f,11.16f,pose.p.y-rise-.22f,pose.p.y+rise+2.94f});
  }
 }
 void railbed(Mesh&m,const Service&svc,int j,bool full){
  using R=RailSample;
  auto&a=svc.path[j-1];auto&b=svc.path[j];
  if(a.has(R::Shared))return;
  // Share the end frames of adjacent segments. Independent perpendiculars
  // on the two sides of a joint open visible wedges on curves.
  auto sideAt=[&](int k){
   return out(unit(horiz(svc.path[min(k+1,int(svc.path.size())-1)].p-svc.path[max(0,k-1)].p)));
  };
  vec3 u=sideAt(j-1),v=sideAt(j),d=unit(horiz(b.p-a.p)),r=out(d);
  vec3 p=a.p-Y*1.30f,q=b.p-Y*1.30f;
  bool station=a.has(R::Platform),tube=a.has(R::Tube),box=a.has(R::Chamber);
  bool viaduct=a.has(R::Bridge)&&!box&&!tube;
  bool covered=a.has(R::Canopy);
  float l=b.s-a.s;
  auto open=[&](float side){return a.has(side>0?R::OpenRight:R::OpenLeft);};
  auto strip=[&](float x,float y,float x2,float y2,Paint color){
   m.quad(p+u*x+Y*y,q+v*x+Y*y,q+v*x2+Y*y2,p+u*x2+Y*y2,color,
          {a.s*.25f,0},{b.s*.25f,length(vec2(x2-x,y2-y))*.25f});
  };
  auto rail=[&](float x,float y,float w,float h,Paint color){
   m.bar(p+u*x+Y*y,q+v*x+Y*y,w,h,color);
  };
  float width=tube||box?2.77f:2.08f;
  strip(-width,0,width,0,{0x4d4e50,tube||box?CONCRETE:ROCK});
  // Model railhead, web and foot separately at close range. The gauge is
  // the clear distance between the inside faces, not the centre spacing.
  float gauge=a.has(R::Standard)?1.435f:1.432f;
  for(float side:{-1.f,1.f}){
   float x=side*(gauge+.067f)*.5f;
   strip(x-.034f,.218f,x+.034f,.218f,chrome);
   if(full){
    rail(x,.193f,.067f,.048f,{0x9ca3a6,METAL});
    rail(x,.134f,.031f,.072f,{0x594b40,METAL});
    rail(x,.092f,.147f,.026f,dark);
   }else strip(x,.218f,x,.015f,dark);
  }
  if(full)for(float t=ceil((a.s-.36f)/.74f)*.74f+.36f;t<b.s;t+=.74f){
   auto base=mix(p,q,(t-a.s)/l);
   m.box(base+Y*.037f,r,2.24f,.078f,.225f,{0x777572,CONCRETE});
  }
  if(viaduct){
   strip(width,-.81f,-width,-.81f,{0x858581,CONCRETE});
   for(float side:{-1.f,1.f}){
    float x=side*width;
    strip(x,-.81f,x,.02f,{0x90918f,CONCRETE});
    if(open(side)||station)continue;
    rail(x,.35f,.17f,.74f,{0xb6b8b7,CONCRETE});
    rail(x,.88f,.076f,.068f,chrome);
    if(full)m.bar(p+u*x+Y*.64f,p+u*x+Y*.92f,.066f,.055f,chrome);
    if(covered){
     // The railway occupies the lower deck on the covered Lantau Link.
     auto base=p+u*side*2.7f,top=q+v*side*2.7f+Y*6.f;
     m.bar(base,top,.26f,.31f,{0x839095,METAL});
     m.bar(base,base+Y*6.f,.21f,.28f,{0x727d84,METAL});
    }
   }
   if(covered)strip(-2.87f,6.f,2.87f,6.f,{0x878d94,METAL});
   if(!station&&!covered&&!a.has(R::NoPier)&&j%5==1){
    auto ground=db.floorPoint(p);
    if(p.y-ground.y>2.42f){
     m.bar(ground,p-Y*1.07f,1.34f,1.46f,{0x999e9e,CONCRETE});
     m.box(p-Y*1.06f,u,3.83f,.57f,1.62f,{0x888d90,CONCRETE});
    }
   }
  }
  if(tube||box){
   // The crown flattens at shared bores. Leave the wall, cables and ribs
   // out on the platform side and across the neighbouring train's path.
   bool start=j==1||!svc.path[j-2].has(R::Tube);
   bool end=j+1==int(svc.path.size())||!b.has(R::Tube);
   for(float side:{-1.f,1.f}){
    bool clear=open(side);
    float x=width*side;
    if(!clear){
     strip(x,0,x,box?5.f:3.71f,{box?0x252b30u:0x575958u,CONCRETE});
     if(full&&tube){
      rail(x*.90f,.25f,.48f,.44f,{0x858681,CONCRETE});
      for(float y:{.77f,.94f,1.19f,2.39f,2.5f})rail(x*.944f,y,.088f,.084f,{0x272d31,METAL});
      rail(x*.948f,1.37f,.066f,.047f,{0x93724b,METAL});
      for(float h:{1.18f,2.44f})m.box(p+u*x*.946f+Y*h,u,.24f,.38f,.067f,chrome);
      if(j%4==0){
       auto cabinet=p+u*x*.932f+Y*1.899f;
       m.box(cabinet,u,.28f,.746f,.54f,{0x778183,METAL});
       m.box(cabinet-u*side*.155f+Y*.19f,u,.02f,.055f,.089f,{0xb5e0bb,PLAIN,.91f});
      }
     }
     if(tube&&j%3==0){
      auto lamp=p+u*side*2.53f+Y*3.13f;
      if(full)m.box(lamp+u*side*.078f,u,.173f,.246f,1.864f,dark);
      m.box(lamp,u,.092f,.132f,1.73f,fluoro);
      if(full)m.light(lamp-u*side*.21f,vec3(.27f,.32f,.35f),4.3f);
     }
    }
    if(box){
     strip(x,5.f,0,5.f,{0x353a40,CONCRETE});
    }else{
     int bit=side>0?R::OpenRight:R::OpenLeft;
     bool flatStart=start||clear||svc.path[j-2].has(bit);
     bool flatEnd=end||clear||b.has(bit);
     vec3 prevP=p+u*x+Y*(flatStart?5.f:3.71f),prevQ=q+v*x+Y*(flatEnd?5.f:3.71f);
     if(!clear){
      if(flatStart||flatEnd){
       auto bp=p+u*x+Y*3.71f,bq=q+v*x+Y*3.71f;
       if(flatStart&&flatEnd)m.quad(bp,bq,prevQ,prevP,{0x575958,CONCRETE});
       else m.tri(bp,bq,flatStart?prevP:prevQ,{0x575958,CONCRETE});
      }
      if(start||end||(full&&j%3==0))m.bar(p+u*x,prevP,.068f,.087f,dark);
      if(end)m.bar(q+v*x,prevQ,.09f,.09f,dark);
     }
     for(int k=1;k<=5;k++){
      float t=PI*.1f*k,h=3.71f+sin(t)*1.45f;
      vec3 np=p+u*(x*cos(t))+Y*(flatStart?5.f:h),nq=q+v*(x*cos(t))+Y*(flatEnd?5.f:h);
      m.quad(prevP,prevQ,nq,np,{0x565956,CONCRETE},{a.s*.25f,0},{b.s*.25f,.216f});
      if(start||(full&&j%3==0))m.bar(prevP,np,.067f,.071f,dark);
      if(end)m.bar(prevQ,nq,.08f,.095f,dark);
      prevP=np;prevQ=nq;
     }
    }
   }
  }
  // Contact wire and a sagging messenger wire on open track. The
  // terminals of each short span share the same height and stagger.
  // Use the compact conductor in tunnels, stations and under other decks.
  constexpr int low=R::Platform|R::Tube|R::Chamber|R::Canopy|R::LowClearance;
  auto shortWire=[&](int k){
   return svc.path[k].has(low)||(k&&svc.path[k-1].has(low));
  };
  auto wire=[&](vec3 base,vec3 side,int k){
   if(shortWire(k))return base+Y*4.76f;
   float t=(k%5)*.2f,stagger=((k/5)&1?-.115f:.115f)*(1.f-2*t);
   return base+side*stagger+Y*5.26f;
  };
  auto contact=wire(p,u,j-1),next=wire(q,v,j);
  if(full||!a.has(low))m.bar(contact,next,.038f,.04f,{0x715946,METAL});
  if(!a.has(low)){
   auto rise=[](int k){float f=(k%5)*.2f;return 1.16f-1.74f*f*(1.f-f);};
   auto upper=contact+Y*rise(j-1),upperNext=next+Y*rise(j);
   m.bar(upper,upperNext,.035f,.035f,dark);
   if(full)m.bar(contact,upper,.023f,.023f,dark);
   if((j-1)%5==0&&!shortWire(j-1)&&!(open(1)&&open(-1))){
    const Paint zinc(0x7d898a,METAL),shade(0x41494b,METAL);
    auto toward=u*(open(-1)?1.f:-1.f),base=p+toward*1.95f;
    auto arm=upper-toward*.27f;
    m.bar(base,base+Y*6.92f,.167f,.216f,zinc);
    m.bar(base+Y*6.43f,arm,.117f,.093f,zinc);
    m.bar(base+Y*5.38f,upper+toward*.51f,.076f,.082f,zinc);
    m.bar(base+Y*5.61f,contact,.055f,.054f,shade);
    if(full){
     m.box(base+Y*.24f,u,.31f,.48f,.37f,shade);
     m.box(base+Y*6.92f,u,.213f,.076f,.268f,zinc);
     for(int i=0;i<5;i++){
      auto ins=mix(base+Y*5.61f,contact,.13f+.031f*i);
      m.box(ins,toward,.036f,.152f,.149f,{0x43332a,METAL});
     }
    }
   }
  }
  // Simulated buffer stops beyond the longest possible overhang, including
  // reversed services on a common terminal track. Never across a through leg.
  if(j==1||j+1==int(svc.path.size())){
   auto e=j==1?p:q,across=j==1?u:v,back=j==1?d:-d;
   if(tube||box)m.rect(e+Y*2.49f,across*5.56f,Y*5.08f,{0x2d3034,CONCRETE});
   auto end=e+back*5.f;
   m.box(end+Y*1.14f,across,2.19f,.32f,.37f,{0xa52d24,METAL});
   for(float side:{-1.f,1.f}){
    vec3 x=end+across*(side*.75f);
    m.bar(x+Y*.17f,x+Y*1.14f,.155f,.21f,dark);
    m.bar(x+Y*1.14f,x-back*1.69f+Y*.17f,.153f,.16f,dark);
    m.box(x+Y*1.14f+back*.202f,across,.32f,.319f,.06f,rubber);
    m.box(x+Y*1.39f,across,.117f,.12f,.18f,{0xff2e17,PLAIN,1.3f});
   }
  }
 }
 void rebuild(vec3 pos,bool below,int quality){
  railMeshes.parts.clear();focus=pos;subsurface=below;lastRide=riding;lastQuality=quality;auto c=key(pos);
  // Keep the 25 m rebuild margin and a full segment beyond the draw
  // radius. An underground camera never draws the outer surface ring.
  float radius=below?(quality==0?112.f:180.f):(quality==0?192.f:288.f);
  for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
   auto iter=sections.find({c.first+i,c.second+j});if(iter==sections.end())continue;
   for(auto [line,k]:iter->second){
    auto&s=services[line];auto&p=s.path[k];
    float range=dist(pos,p.p);
    if(range>radius||abs(pos.y-p.p.y)>(below?19:78))continue;
    if(!below&&riding!=line&&p.p.y<db.ground(p.p)-4.5f&&range>14)continue;
    bool full=range<(quality==0?36:quality==1?77:132);
    // At Fast quality the platform apron hides the ties and the lower
    // rail profile. Keep the two heads, decks, walls and end stops.
    if(!quality&&s.path[k-1].has(RailSample::Platform))full=false;
    railbed(railMeshes.get(p.p,24),s,k,full);
   }
  }
  railMeshes.bake();
 }
 void prepare(const Camera&cam,int quality){
  auto eye=cam.eye;
  bool below=cam.interior>.95f;
  bool inShaft=riding>=0&&services[riding].inTunnel(carS(services[riding],onboard,currentCar));
  if(distance(focus,eye)>25||below!=subsurface||riding!=lastRide||lastQuality!=quality)rebuild(eye,below,quality);
  fleet.begin();active.clear();portals.clear();
  trackDraws.clear();
  for(auto&[key,g]:railMeshes.parts){
   float far=quality==0?(inShaft?50:below?75:157):inShaft?118:below?142:252;
   if(g.visible(cam,far,below?(quality==0?2.7f:6.6f):82.f)){
    trackDraws.push_back(&g.gpu);
    if(quality>0)for(auto&lamp:g.lights)if(len2(lamp.p-eye)<400)fleet.lights.push_back(lamp);
   }
  }
  for(auto&svc:services){
   int start=int(ceil((clock-svc.offset-svc.total)/svc.period));
   int end=int(floor((clock-svc.offset)/svc.period));
   for(int n=start;n<=end;n++){
    Train tr=svc.state(clock,n);if(tr.line<0)continue;
    auto p=svc.pos(tr.s);
    if(dist(p,eye)>325||abs(p.y-eye.y)>64)continue;
    active.push_back(tr);
    bool own=riding==tr.line&&run==tr.run;
    if(!own&&below&&abs(p.y-eye.y)>11.f)continue;
    for(int k=0;k<svc.cars;k++){
     if(own&&inShaft&&abs(k-currentCar)>(quality>0?3:2))continue;
     float s=carS(svc,tr,k);
     auto q=svc.pos(s);float d=distance(q,eye);
     // Cull by car, not by the consist centre. The cab of a passing
     // train can be alongside the window a full 90 m before its centre.
     if(!own){
      float reach=inShaft?(quality==0?64.f:130.f):below?(quality==0?89.f:159.f):195.f;
      if(d>reach)continue;
      if(below&&abs(q.y+1.5f-eye.y)>(quality==0?3.65f:7.8f))continue;
     }
     if(!own&&!below&&q.y<db.ground(q)-4.5f&&d>13)continue;
     bool interior=(own&&k==currentCar)||d<(quality==0?0.f:quality==1?10.f:15.f);
     coaches::Pose pose(svc,s);
     vec3 box=abs(pose.axis)*11.1f+abs(pose.right)*1.76f+abs(pose.up)*2.35f;
     auto center=pose.p+pose.up;
     if(cam.intersects(center-box,center+box)){
      bool detailed=interior||d<(quality==0?18:47)||(own&&abs(k-currentCar)<=2);
      fleet.add(svc,tr,s,k+1==svc.cars,k==0,interior?2:detailed?1:0,quality,k);
     }
     if(tr.open>.01f&&d<45){
      for(int i=-2;i<=2;i++){
       vec3 pos=pose.p+pose.axis*(i*4.32f)+pose.right*tr.side*1.72f;
       if(distance(pos,eye)<17&&portals.size()<24)portals.emplace_back(pos,tr.open);
      }
     }
    }
   }
  }

 }
};
