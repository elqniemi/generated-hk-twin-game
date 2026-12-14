#pragma once
// Included by traffic.hpp after the seeded timetable. Only player() commits
// simulation time. A mirror, a second camera or a launch forecast may ask
// for the same circuit at arbitrary times without advancing anyone else.
namespace roadflow {
namespace response {
struct Pose{
 vec3 p,d;
 float halfLength=2.46f,halfWidth=1.1f;
 float reach()const{return halfLength+7.04f;}
};
struct Stop{float entry,span;int kind;};

inline int sizeClass(const Car&c){return max(1,c.type);}

// Retain geometry only on affected circuits. Driving's district cache can
// discard a tile while cars on that circuit are still leaving the queue.
struct Track{
 u32 id;
 Route service;
 vector<vec3> points;
 vector<float> arc;
 explicit Track(const Feature&f):id(f.id),service(route(f)),points(f.p),arc(points.size()){
  for(size_t j=1;j<points.size();j++)arc[j]=arc[j-1]+length(points[j]-points[j-1]);
 }
 vec3 point(float s)const{
  s=phase(s,service.road);
  size_t i=min(points.size()-1,size_t(std::upper_bound(arc.begin(),arc.end(),s)-arc.begin()));
  return mix(points[i-1],points[i],clamp((s-arc[i-1])/max(.001f,arc[i]-arc[i-1]),0.f,1.f));
 }
 Pose pose(float s)const{
  return {point(s),unit(horiz(point(s+2.6f)-point(s-2.6f)))};
 }
 // Test oriented bodies on the same smoothed heading as City and Streets.
 // The player box includes both wings and the exposed rear wheels.
 static bool touches(Pose a,Pose b,const Car&c){
  vec3 v=horiz(a.p-b.p);
  float ca=abs(dot(a.d,b.d)),sa=abs(dot(out(a.d),b.d));
  float x=c.length*.5f+.09f,z=c.width*.5f+.09f;
  return abs(dot(v,a.d))<=a.halfLength+x*ca+z*sa&&abs(dot(v,out(a.d)))<=a.halfWidth+x*sa+z*ca&&
         abs(dot(v,b.d))<=x+a.halfLength*ca+a.halfWidth*sa&&abs(dot(v,out(b.d)))<=z+a.halfLength*sa+a.halfWidth*ca;
 }
 void cuts(Pose car,vector<Stop>&stops)const{
  stops.clear();
  // Only test the short arcs whose centres can reach the player, even for
  // a double decker. Merge a split interval through the circuit seam.
  vector<pair<float,float>> spans;
  for(size_t i=1;i<points.size();i++){
   auto a=points[i-1],b=points[i];
   float l=arc[i]-arc[i-1];
   if(l<.001f)continue;
   vec3 d=(b-a)/l;
   float t=dot(car.p-a,d);
   float rr=sq(car.reach())-len2(horiz(car.p-a)-t*d);
   if(rr<=0)continue;
   float r=sqrt(rr),lo=arc[i-1]+max(0.f,t-r),hi=arc[i-1]+min(l,t+r);
   if(hi<=lo)continue;
   if(!spans.empty()&&lo<spans.back().second+.002f)spans.back().second=hi;
   else spans.emplace_back(lo,hi);
  }
  if(spans.empty())return;
  if(spans.size()>1&&spans.front().first<.002f&&spans.back().second>service.road-.01f){
   spans.front().first=spans.back().first-service.road;spans.pop_back();
  }
  array<const Car*,4> types{};
  for(auto&c:service.cars)types[sizeClass(c)]=&c;
  for(auto [lo,hi]:spans){
   array<float,4> entry{};
   array<bool,4> inside{};
   int steps=int(ceil((hi-lo)/.32f));
   for(int k=0;k<=steps;k++){
    float s=mix(lo,hi,float(k)/steps);
    Pose q=pose(s);
    for(int j=1;j<=3;j++)if(types[j]){
     bool overlap=touches(car,q,*types[j])&&abs(db.ground(q.p)+.074f-car.p.y)<1.48f;
     if(overlap&&!inside[j]){
      float a=s-.32f,b=s;
      for(int n=0;n<5;n++){
       float m=(a+b)*.5f;
       auto q=pose(m);
       if(touches(car,q,*types[j])&&abs(db.ground(q.p)+.074f-car.p.y)<1.48f)b=m;
       else a=m;
      }
      entry[j]=a;
     }
     if(!overlap&&inside[j])stops.push_back({entry[j],s-entry[j],j});
     inside[j]=overlap;
    }
   }
  }
 }
};

struct Driver{
 Motion m;
 double travel;
 bool delayed=false;
 float dwell=0;
 int passed=-1;
};
struct Lane{
 std::shared_ptr<const Track> track;
 vector<Stop> stops;
 vector<Driver> drivers;
 explicit Lane(const Feature&f,float clock):track(std::make_shared<Track>(f)){reset(clock);}
 void reset(float clock){
  drivers.clear();
  for(auto&car:track->service.cars){
   Motion m=scheduled(track->service,car,clock);
   drivers.push_back({m,m.travel});
  }
 }
 bool occupied()const{
  for(size_t i=0;i<drivers.size();i++)for(auto&stop:stops)
   if(stop.kind==sizeClass(track->service.cars[i])&&
      phase(drivers[i].m.travel-stop.entry,track->service.road)<stop.span)return true;
  return false;
 }
 bool delayed()const{
  return std::any_of(drivers.begin(),drivers.end(),[](auto&d){return d.delayed;});
 }
};
struct World{
 u32 edition=seed,vicinity=0;
 float clock=0;
 Pose car{};
 vector<Lane> lanes;
};
inline World world;

struct Limit{
 float speed=1e6f,distance=1e6f;
 // Reserve a little reaction time as well as the difference between
 // braking distances. A stopped leader keeps a real bumper gap.
 void follow(float clearance,float buffer,float leader=0){
  float space=clearance-buffer;
  constexpr float b=3.25f,bt=b*.34f;
  speed=min(speed,max(0.f,sqrt(max(0.f,leader*leader+2*b*space+bt*bt))-bt));
  distance=min(distance,max(0.f,clearance-.25f));
 }
};

// The base timetable is tied to signal phase. Once a driver is delayed,
// use the actual lamp clock at the next line until it rejoins its slot.
inline void controls(Driver&d,const Track&track,float nose,float time,float dt,Limit&limit){
 auto&gates=survey(track.id).gates;
 float nearest=1e6f;int next=-1;
 for(int i=0;i<int(gates.size());i++){
  float gap=phase(gates[i].s-nose,track.service.road);
  if(gap<nearest){nearest=gap;next=i;}
 }
 if(next<0||nearest>35){d.passed=-1;d.dwell=0;return;}
 if(d.passed==next)return;
 d.passed=-1;
 auto&gate=gates[next];
 if(gate.signal()){
  float lamp=phase(time+gate.offset);
  float eta=nearest/max(2.f,d.m.speed);
  if(lamp>=.65f&&lamp+eta<22.7f)return;
 }else if(nearest<1.53f&&d.m.speed<.12f){
  d.dwell+=dt;
  if(d.dwell>=1.36f){d.passed=next;d.dwell=0;return;}
 }
 limit.follow(nearest,1.42f);
}

struct Body{
 Pose pose;
 float length,width,speed;
 u32 loop;
 bool delayed;
};
inline bool step(vector<Lane>&lanes,float time,float dt){
 bool held=true;
 // All constraints see the previous tick, independent of tile or car order.
 vector<Body> bodies;
 if(lanes.size()>1)for(auto&lane:lanes){
  auto&track=*lane.track;
  for(size_t i=0;i<lane.drivers.size();i++){
   auto&d=lane.drivers[i];auto&car=track.service.cars[i];
   bodies.push_back({track.pose(d.m.travel),car.length,car.width,d.m.speed,track.id,d.delayed});
  }
 }
 for(auto&lane:lanes){
  auto&track=*lane.track;
  auto&route=track.service;
  auto&cars=route.cars;
  auto&drivers=lane.drivers;
  auto prior=drivers;
  for(size_t i=0;i<cars.size();i++){
   auto&car=cars[i];auto&d=drivers[i];
   Motion planned=scheduled(route,car,time);
   float s=phase(d.m.travel,route.road);
   Limit limit;
   for(auto&stop:lane.stops)if(stop.kind==sizeClass(car)){
    float gap=phase(stop.entry-s,route.road);
    // A cut-in can put the front bumper inside the margin. Cars whose
    // centres have already gone past the obstruction continue out.
    if(gap>route.road-stop.span*.5f)gap=0;
    limit.follow(gap,1.36f);
   }
   for(size_t j=0;j<cars.size();j++)if(i!=j&&(d.delayed||prior[j].delayed)){
    auto&m=prior[j].m;
    float gap=phase(m.travel-d.m.travel,route.road)-.5f*(car.length+cars[j].length);
    if(gap<38)limit.follow(gap,1.64f,m.speed);
   }
   // Different directed circuits sometimes share a stretch of asphalt.
   // Let a queue propagate along that shared lane, never across a median.
   if(!bodies.empty()){
    auto q=track.pose(s);
    for(auto&b:bodies)if(b.loop!=track.id&&(d.delayed||b.delayed)){
     vec3 v=b.pose.p-q.p;
     if(len2(v)>sq(38.f)||dot(q.d,b.pose.d)<.85f)continue;
     float ahead=dot(v,q.d);
     if(ahead<=0||abs(dot(v,out(q.d)))>.5f*(car.width+b.width)+.19f)continue;
     limit.follow(ahead-.5f*(car.length+b.length),1.64f,b.speed);
    }
   }
   // Once every car is physically held by the player or a stopped
   // predecessor, even a long train wait leaves this queue unchanged.
   if(!d.delayed||d.m.speed>0||limit.speed>=.055f)held=false;
   if(!d.delayed&&planned.speed<=limit.speed+.001f&&planned.travel-d.m.travel<=limit.distance){
    d.m=planned;d.travel=planned.travel;continue;
   }
   controls(d,track,s+car.length*.5f,time,dt,limit);
   float speed=d.m.speed;
   // Catch up at a modest surplus while leaving enough room to match
   // the original speed, including a scheduled stop just ahead.
   float lag=max(0.f,planned.travel-d.m.travel);
   float target=min(route.cruise+1.4f,min(planned.speed+lag,sqrt(sq(planned.speed)+6.5f*lag)));
   float next=min(speed+Leg::up*dt,min(target,limit.speed));
   next=max(next,speed-6.f*dt);
   if(next<.055f&&limit.speed<.055f)next=0;
   float move=min(limit.distance,.5f*(speed+next)*dt);
   if(move==limit.distance)next=0;
   d.travel+=move;
   if(d.travel>=planned.travel-.002f&&planned.speed<=limit.speed+.001f&&planned.travel>=d.m.travel){
    held=false;d={planned,planned.travel};
   }else{
    d.delayed=true;
    d.m={float(d.travel),next,(next-speed)/dt};
   }
  }
 }
 return held;
}
inline void advance(vector<Lane>&lanes,float from,float to){
 if(lanes.empty()||to<=from)return;
 int steps=max(1,int(ceil((to-from)*20.f-.0005f)));
 float dt=(to-from)/steps;
 for(int i=1;i<=steps;i++)if(step(lanes,i==steps?to:from+dt*i,dt))break;
}

template<class Visit>
inline bool sample(u32 id,float clock,Visit&visit){
 if(world.edition!=seed||clock<world.clock)return false;
 for(size_t i=0;i<world.lanes.size();i++)if(world.lanes[i].track->id==id){
  vector<Lane> future;
  if(clock>world.clock){
   future=world.lanes;
   advance(future,world.clock,clock);
  }
  auto&lane=future.empty()?world.lanes[i]:future[i];
  auto&route=lane.track->service;
  for(size_t j=0;j<lane.drivers.size();j++){
   auto m=lane.drivers[j].m;
   visit(route.cars[j],m,phase(m.travel,route.road));
  }
  return true;
 }
 return false;
}
} // namespace response

inline void clearPlayer(){response::world={};}
inline void player(float clock,vec3 p,vec3 facing,const vector<const Feature*>&loops,
                   float halfLength=2.46f,float halfWidth=1.1f,bool placing=false){
 using namespace response;
 bool reset=world.edition!=seed||clock<world.clock;
 bool parked=placing||(reset&&world.car.p==p);
 if(reset)clearPlayer();
 advance(world.lanes,world.clock,clock);
 world.clock=clock;
 u32 vicinity=0;
 for(auto*f:loops)vicinity+=hash32(f->id);
 bool changed=world.car.p!=p||world.car.d!=facing||world.vicinity!=vicinity||
              world.car.halfLength!=halfLength||world.car.halfWidth!=halfWidth;
 world.car={p,facing,halfLength,halfWidth};world.vicinity=vicinity;
 auto&lanes=world.lanes;
 if(changed)for(auto&lane:lanes)lane.track->cuts(world.car,lane.stops);
 // A released circuit can settle while the McLaren stays parked nearby.
 // Otherwise discard a delay only beyond sight of the entire circuit.
 lanes.erase(std::remove_if(lanes.begin(),lanes.end(),[&](const Lane&lane){
  if(!lane.stops.empty())return false;
  if(!lane.delayed())return true;
  if(!changed)return false;
  auto&v=lane.track->points;
  for(size_t i=1;i<v.size();i++)if(dist(p,foot(p,v[i-1],v[i]))<160.f)return false;
  return true;
 }),lanes.end());
 if(!changed&&!placing)return;
 for(auto*f:loops){
  if(route(*f).cars.empty())continue;
  if(std::any_of(lanes.begin(),lanes.end(),[&](auto&l){return l.track->id==f->id;}))continue;
  for(size_t j=1;j<f->p.size();j++)if(dist(p,foot(p,f->p[j-1],f->p[j]))<world.car.reach()){
   auto&lane=lanes.emplace_back(*f,clock);
   lane.track->cuts(world.car,lane.stops);
   if(lane.stops.empty())lanes.pop_back();
   break;
  }
 }
 // A destination can rewind the clock with a parked car or place a
 // player bus directly at a stop. If that puts traffic inside it, find
 // a clear recent start and replay the approach on the new clock.
 if(parked){
  float start=clock;
  for(int j=1;j<=108&&std::any_of(lanes.begin(),lanes.end(),[](auto&l){return l.occupied();});j++){
   start=clock-.5f*j;
   for(auto&lane:lanes)lane.reset(start);
  }
  advance(lanes,start,clock);
 }
}
} // namespace roadflow
