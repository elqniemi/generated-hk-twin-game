#pragma once
#include "metro.hpp"
struct RailSample{vec3 p;float s,tunnel;};
struct Stop{
 int station;float s;vec3 pad;string number;
 float arrive=0,depart=0,accelTime=0,cruise=0;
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
 void schedule(){
  cars=(line=="SIL"||line=="DRL")?3:line=="EAL"?9:8;
  period=(line=="EAL")?420:line=="TKL"?276:line=="AEL"?225:154;
  offset=hash32(u32(line[0])*8223+u32(line[1])*17+direction[0])%117;
  if(branch=="LMC")offset+=140;
  if(branch=="RAC")offset+=280;
  if(branch=="TKS")offset+=138;
  float t=0;
  for(size_t j=0;j<stops.size();j++){
   auto&a=stops[j];a.arrive=t;a.depart=t+18.f;
   if(j+1==stops.size())break;
   float length=stops[j+1].s-a.s;
   float v=min(line=="AEL"?32.f:line=="EAL"||line=="TML"?26.f:21.3f,sqrt(length*acceleration));
   a.accelTime=v/acceleration;a.cruise=max(0.f,length/v-a.accelTime);
   t=a.depart+2*a.accelTime+a.cruise;
  }
  total=stops.back().depart;
 }
 Train state(float clock,int run)const{
  float t=clock-offset-run*period;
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
   float dt=t-stop.depart,v=stop.accelTime*acceleration;
   if(dt<stop.accelTime){tr.s=stop.s+.5f*acceleration*dt*dt;tr.speed=acceleration*dt;}
   else if(tr.remaining<stop.accelTime){tr.s=stops[i+1].s-.5f*acceleration*sq(tr.remaining);tr.speed=tr.remaining*acceleration;}
   else{tr.s=stop.s+v*(dt-.5f*stop.accelTime);tr.speed=v;}
   return tr;
  }
  tr.line=-1;return tr;
 }
 string terminal()const{return db.stations[stops.back().station].en;}
};
struct ServiceRef{int line=-1,index=0;};
#include "coaches.hpp"
struct Railway{
 vector<Service> services;
 vector<vector<ServiceRef>> departures;
 map<Key,vector<pair<int,int>>> sections;
 vector<Train> active;
 vector<vec4> portals;
 float clock=0;
 int riding=-1,run=0;float alongCar=1.72f,lateral=.45f;float viewYaw=0;bool express=false;
 Train onboard;
 coaches::Fleet fleet;
 bool seated=false;int currentCar=0;
 Groups railMeshes;
 bool subsurface=false;
 int lastRide=-2,lastQuality=-1;
 vector<GPU*> trackDraws;
 vec3 focus=vec3(1e6);
 void load(){
  string data=slurp("data/rail.hk");Reader r(data);int count=r.get<int>();
  departures.resize(db.stations.size());
  for(int i=0;i<count;i++){
   Service svc;svc.id=i;svc.line=r.str();svc.branch=r.str();svc.direction=r.str();int points=r.get<int>(),stops=r.get<int>();
   svc.path.resize(points);r.bytes(svc.path.data(),points*sizeof(RailSample));
   for(int j=0;j<stops;j++){
    Stop s;s.station=r.get<int>();s.s=r.get<float>();s.pad=r.get<vec3>();s.number=r.str();
    svc.stops.push_back(s);departures[s.station].push_back({i,j});
   }
   for(int j=1;j<points;j++)sections[key(svc.path[j].p)].push_back({i,j});
   svc.schedule();services.emplace_back(std::move(svc));
  }
  for(auto&list:departures)std::stable_sort(list.begin(),list.end(),[&](auto a,auto b){
   return (a.index+1<int(services[a.line].stops.size()))>(b.index+1<int(services[b.line].stops.size()));});
 }
 ServiceRef closest(int station,vec3 p,bool leaving=true)const{
  ServiceRef pick;float best=1e9;
  for(auto ref:departures[station]){
   const auto&line=services[ref.line];auto&s=line.stops[ref.index];
   if(leaving&&ref.index==int(line.stops.size())-1)continue;
   float d=distance(s.pad,p)+abs(s.pad.y-p.y)*5;
   if(d<best){best=d;pick=ref;}
  }return pick;
 }
 float wait(ServiceRef ref)const{
  const auto&s=services[ref.line];float arrival=s.offset+s.stops[ref.index].arrive;
  return mod(arrival-clock,s.period);
 }
 void meet(ServiceRef ref,float seconds=6){
  auto&line=services[ref.line];
  clock=line.offset+line.stops[ref.index].arrive-seconds;
 }
 void tick(float delta){
  clock+=delta;
  if(riding<0)return;
  auto&svc=services[riding];
  // Hold at the terminus while the player explores the carriage. Keep the
  // doors open instead of repeatedly closing and reopening them.
  clock=min(clock,svc.offset+run*svc.period+svc.total-4.f);
  auto t=svc.state(clock,run);
  if(t.line<0){
   clock=svc.offset+run*svc.period+svc.total-4;
   t=svc.state(clock,run);
  }
  onboard=t;
 }
 void board(Train t){
  riding=t.line;run=t.run;onboard=t;express=false;
  seated=false;currentCar=services[riding].cars/2;alongCar=1.76f;lateral=.43f*t.side;viewYaw=yawOf(services[riding].dir(t.s));
 }
 float carS(const Service&svc,const Train&tr,int i)const{return tr.s+(i-svc.cars/2)*22.f;}
 void railbed(Mesh&m,const Service&svc,int j,bool full){
  auto&a=svc.path[j-1];auto&b=svc.path[j];
  vec3 p=a.p-Y*1.12f,q=b.p-Y*1.12f,d=unit(horiz(q-p)),r=out(d);
  bool enclosed=a.tunnel>.5f;
  bool onBridge=!enclosed&&db.ground(p)<p.y-1.6f;
  m.quad(p-r*1.93f,q-r*1.93f,q+r*1.93f,p+r*1.93f,{0x454854,ROCK},{0,0},{2,2});
  if(!full){
   for(float x:{-.728f,.728f}){
    vec3 a=p+r*x+Y*.18f,b=q+r*x+Y*.18f;
    m.quad(a-r*.065f,b-r*.065f,b+r*.065f,a+r*.065f,chrome);
    m.quad(a,b,b-Y*.18f,a-Y*.18f,dark);
   }
   if(!enclosed&&!onBridge)return;
  }
  if(full)for(float x:{-.728f,.728f}){
   m.bar(p+r*x+Y*.151f,q+r*x+Y*.151f,.112f,.146f,chrome);
   m.bar(p+r*x+Y*.054f,q+r*x+Y*.054f,.185f,.048f,dark);
  }
  float l=dist(p,q);
  if(full)for(float i=.36f;i<l;i+=.74f)m.box(mix(p,q,i/l)+Y*.037f,r,2.1f,.075f,.227f,0x514f48);
  if(onBridge){
   for(float side:{-1.f,1.f}){
    auto v=r*side*1.9f;m.bar(p+v,q+v,.185f,1.43f,{0x9d9c97,CONCRETE});
    m.bar(p+v+Y*.83f,q+v+Y*.83f,.08f,.062f,chrome);
   }
   m.quad(p-r*1.94f-Y*.66f,p+r*1.94f-Y*.66f,q+r*1.94f-Y*.66f,q-r*1.94f-Y*.66f,0x767778);
   if(j%5==1)m.bar(db.floorPoint(p),p,1.15f,1.15f,{0x8c9393,CONCRETE});
  }
  if(enclosed){
   vec3 u=svc.right(a.s),v=svc.right(b.s);
   vec3 last1=p-u*2.7f-Y*.22f,last2=q-v*2.7f-Y*.22f;
   for(int k=0;k<=10;k++){
    float angle=PI*.1f*k;float x=-cos(angle)*2.7f,y=2.2f+sin(angle)*2.83f;
    vec3 n1=p+u*x+Y*y,n2=q+v*x+Y*y;
    m.quad(last1,last2,n2,n1,{0x464d51,CONCRETE},{0,0},{l*.26f,.37f});
    if(full&&j%2)m.bar(last1,n1,.068f,.067f,dark);
    last1=n1;last2=n2;
   }
   m.quad(last1,last2,q+v*2.7f-Y*.22f,p+u*2.7f-Y*.22f,{0x494e58,CONCRETE},{0,0},{l*.26f,.63f});
   for(float side:{1.f,-1.f}){
    if(full)for(float y:{.75f,.91f,1.18f,2.45f})m.bar(p+u*2.57f*side+Y*y,q+v*2.57f*side+Y*y,.096f,.082f,dark);
    if(j%3==0)m.box(p+u*side*2.51f+Y*2.83f,r,.1f,.145f,1.79f,fluoro);
   }
  }
 }
 void rebuild(vec3 pos,bool below,int quality){
  railMeshes.parts.clear();focus=pos;subsurface=below;lastRide=riding;lastQuality=quality;auto c=key(pos);std::set<array<int,4>> built;
  for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
   auto iter=sections.find({c.first+i,c.second+j});if(iter==sections.end())continue;
   for(auto [line,k]:iter->second){
    auto&s=services[line];auto&p=s.path[k];
    float range=dist(pos,p.p);
    if(range>(quality==0?184:272)||abs(pos.y-p.p.y)>(below?19:78))continue;
    if(!below&&riding!=line&&p.p.y<db.ground(p.p)-4.5f&&range>14)continue;
    if((s.branch=="LMC"||s.branch=="RAC"||s.branch=="TKS")&&riding!=line){
     // Shared trunk rails are already supplied by the main relation.
     int root=s.branch=="TKS"?16:20;
     auto&main=services[root+line%2];bool overlap=false;
     for(auto q:sections[key(p.p)])if(q.first==main.id&&dist(main.path[q.second].p,p.p)<4){overlap=true;break;}
     if(overlap)continue;
    }
    if(!built.insert({int(p.p.x*2),int(p.p.z*2),int(p.p.y*2),line%2}).second)continue;
    railbed(railMeshes.get(p.p,24),s,k,range<(quality==0?46:quality==1?77:132));
   }
  }
  railMeshes.bake();
 }
 void prepare(const Camera&cam,int quality){
  auto eye=cam.eye;
  bool below=cam.interior>.95f;
  bool inShaft=riding>=0&&services[riding].inTunnel(carS(services[riding],onboard,currentCar));
  if(distance(focus,eye)>25||below!=subsurface||riding!=lastRide||lastQuality!=quality)rebuild(eye,below,quality);
  trackDraws.clear();
  for(auto&[key,g]:railMeshes.parts){
   float far=quality==0?(inShaft?50:below?75:157):inShaft?118:below?142:252;
   if(g.visible(cam,far,below?6.6f:82.f))trackDraws.push_back(&g.gpu);
  }
  fleet.begin();active.clear();portals.clear();
  for(auto&svc:services){
   int start=int(ceil((clock-svc.offset-svc.total)/svc.period));
   int end=int(floor((clock-svc.offset)/svc.period));
   for(int n=start;n<=end;n++){
    Train tr=svc.state(clock,n);if(tr.line<0)continue;
    auto p=svc.pos(tr.s);
    if(dist(p,eye)>325||abs(p.y-eye.y)>64)continue;
    active.push_back(tr);
    bool own=riding==tr.line&&run==tr.run;
    if(!own&&inShaft&&dist(p,eye)>55)continue;
    if(!own&&below&&abs(p.y-eye.y)>7.8f)continue;
    for(int k=0;k<svc.cars;k++){
     if(own&&inShaft&&abs(k-currentCar)>(quality>0?3:2))continue;
     float s=carS(svc,tr,k);
     auto q=svc.pos(s);float d=distance(q,eye);if(d>195&&!own)continue;
     if(!own&&!below&&q.y<db.ground(q)-4.5f&&d>13)continue;
     bool interior=(own&&k==currentCar)||d<(quality==0?0.f:quality==1?10.f:15.f);
     vec3 box=abs(svc.dir(s))*11.1f+abs(svc.right(s))*1.76f+Y*2.35f;
     if(cam.intersects(q+Y-box,q+Y+box)){
      bool detailed=interior||d<(quality==0?18:47)||(own&&abs(k-currentCar)<=2);
      fleet.add(svc,tr,s,k+1==svc.cars,k==0,interior?2:detailed?1:0,quality,k);
     }
     if(tr.open>.01f&&d<45){
      auto dir=svc.dir(s),right=out(dir);
      for(int i=-2;i<=2;i++){
       vec3 pos=q+dir*(i*4.32f)+right*tr.side*1.72f;
       if(distance(pos,eye)<17&&portals.size()<24)portals.emplace_back(pos,tr.open);
      }
     }
    }
   }
  }

 }
};
