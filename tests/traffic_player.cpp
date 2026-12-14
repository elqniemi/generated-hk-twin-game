#include "driving.hpp"

namespace {
using roadflow::Car;
using roadflow::Motion;
using roadflow::vehicles;
using roadflow::phase;
using roadflow::player;
using roadflow::clearPlayer;

void check(bool ok,const char*what){if(!ok)throw std::runtime_error(what);}
struct Sample{
 u32 id;
 float travel,speed,accel;
 bool operator==(const Sample&b)const{
  return id==b.id&&travel==b.travel&&speed==b.speed&&accel==b.accel;
 }
};
using Loops=vector<const Feature*>;
vector<Sample> sample(const Loops&loops,float time){
 vector<Sample> result;
 for(auto*f:loops)vehicles(*f,time,[&](auto&car,Motion m,float s){
  check(s==phase(m.travel,f->a),"wheel and path distance disagree");
  result.push_back({car.id,m.travel,m.speed,m.accel});
 });
 return result;
}
struct Street{
 City city;
 Driving drive;
 Walker walker;
 vec3 p,d;
 Street(const string&station){
  clearPlayer();
  auto&a=db.stations.at(db.ids.at(station));
  walker.place(a.street,a.yaw);
  check(drive.start(city,walker,2),"station standing start");
  p=drive.p;d=forward(drive.yaw);
 }
 ~Street(){clearPlayer();}
 const Loops&loops()const{return drive.streets.loops;}
 void publish(float t){player(t,drive.p,forward(drive.yaw),loops());}
 // Match the City pose against the independently collected collision map.
 int stopped(float t){
  auto&street=drive.streets;
  street.traffic(p,t,40);
  int count=0;
  for(auto&c:street.cars){
   if(abs(c.a.y-p.y)>1.14f)continue;
   check(driving_detail::footprint(p,d,c.a,c.b,c.radius).depth<=0,"car crossed player footprint");
   if(dot(c.b-c.a,d)<=0||dot(c.b-p,d)>=0||abs(dot(c.b-p,out(d)))>2.f)continue;
   bool matched=false;
   for(auto*f:loops())vehicles(*f,t,[&](auto&car,Motion m,float s){
    if(c.id!=car.id)return;
    vec3 n=X,q=db.floorPoint(along(f->p,s,f->a,n),.074f);
    auto a=along(f->p,s+2.6f,f->a,n),b=along(f->p,s+f->a-2.6f,f->a,n);
    n=unit(horiz(a-b));
    matched=distance((c.a+c.b)*.5f,q)<.003f&&distance(c.velocity,n*m.speed)<.001f&&c.travel==m.travel;
   });
   check(matched,"render and collision query disagree");
   if(length(c.velocity)<.01f)count++;
  }
  return count;
 }
};

void standing(){
 Street s("POA");
 auto nominal=sample(s.loops(),25);
 auto start=sample(s.loops(),2);
 s.publish(2);
 vector<driving_detail::Traffic> approach;
 s.drive.streets.sampleTraffic(approach,s.p,2,40);
 float closest=40;
 u32 lead=0;
 for(auto&c:approach){
  float gap=dot(s.p-c.b,s.d);
  if(gap>0&&gap<closest&&dot(c.velocity,s.d)>1&&abs(dot(c.b-s.p,out(s.d)))<1){
   closest=gap;lead=c.id;
  }
 }
 check(lead!=0,"no approaching vehicle");
 check(start==sample(s.loops(),2),"publishing changed standing start");
 check(s.drive.exit(s.city,s.walker),"park at Po Lam");
 auto forecast=sample(s.loops(),4);
 sample(s.loops(),2.33f);sample(s.loops(),3.67f);sample(s.loops(),3);
 check(start==sample(s.loops(),2),"forecast advanced traffic");
 s.publish(4);
 check(forecast==sample(s.loops(),4),"forecast differs from committed time");
 auto prior=forecast;
 bool braking=false;
 for(int k=1;k<=420;k++){
  float t=4+k*.05f;
  s.publish(t);s.stopped(t);
  auto now=sample(s.loops(),t);
  check(now.size()==prior.size(),"traffic removed");
  for(size_t j=0;j<now.size();j++){
   check(now[j].id==prior[j].id,"unstable vehicle identity");
   float delta=now[j].travel-prior[j].travel;
   check(delta>=-.002f&&delta<.66f,"traffic jumped");
   if(now[j].id==lead&&now[j].accel<-.5f)braking=true;
  }
  prior=std::move(now);
 }
 check(braking&&s.stopped(25)>=4,"two routes did not form one queue");
 auto waiting=sample(s.loops(),25);
 check(waiting!=nominal,"delayed cars still on timetable");
 s.publish(25);
 check(sample(s.loops(),25)==waiting,"duplicate publication changed queue");
 // At time five the original blue saloon occupies this same lane.
 s.publish(5);
 s.stopped(5);
 s.publish(600);
 check(s.stopped(600)>=4,"long train wait lost queue");
 check(s.drive.start(s.city,s.walker,600)&&dist(s.drive.p,s.p)<.01f,"queued traffic prevented re-entry");
 Controls in;in.fwd=1;
 for(int k=1;k<=180;k++){
  float t=600+k/60.f;
  s.drive.tick(s.city,s.walker,in,1.f/60,t);s.publish(t);
  check(s.drive.impact<.01f,"standing launch hit traffic");
 }
 check(dist(s.p,s.drive.p)>20,"standing launch was blocked");
 vector<driving_detail::Traffic> cars;
 s.drive.streets.sampleTraffic(cars,s.p,603,18);
 int moving=0;
 for(auto&c:cars)if(dot(c.velocity,s.d)>2)++moving;
 check(moving>=2,"queue failed to depart");
 clearPlayer();
 s.drive.streets.collect(s.p);
 check(nominal==sample(s.loops(),25),"ambient schedule did not reset");
}

vector<Sample> slow(bool forecasts){
 Street s("NAC");
 auto clear=sample(s.loops(),9);
 player(2,s.p+6.f*Y,s.d,s.loops());
 player(9,s.p+6.f*Y,s.d,s.loops());
 check(sample(s.loops(),9)==clear,"upper deck blocked road underneath");
 clearPlayer();
 player(2,s.p+4.f*out(s.d),s.d,s.loops());
 player(9,s.p+4.f*out(s.d),s.d,s.loops());
 check(sample(s.loops(),9)==clear,"adjacent lane blocked traffic");
 clearPlayer();
 s.publish(2);
 auto&street=s.drive.streets;
 vector<Sample> result;
 for(int k=1;k<=360;k++){
  float time=2+k/30.f;
  vec3 p=db.floorPoint(s.p+s.d*(1.8f*min(8.f,k/30.f)),.074f);
  if(forecasts)for(float dt:{2.f,.67f,1.34f})sample(s.loops(),time+dt);
  player(time,p,s.d,s.loops());
  street.traffic(p,time,30);
  int behind=0;
  for(auto&c:street.cars){
   if(abs(c.a.y-p.y)>1.14f)continue;
   check(driving_detail::footprint(p,s.d,c.a,c.b,c.radius).depth<=0,"slow car clipped");
   if(dot(c.b-c.a,s.d)<=0||dot(c.b-p,s.d)>=0||abs(dot(c.b-p,out(s.d)))>2)continue;
   if(k==240)check(abs(length(c.velocity)-1.8f)<.55f,"follower failed to match slow car");
   if(k==360)check(length(c.velocity)<.05f,"follower failed to stop");
   behind++;
  }
  if(k>=180)check(behind>=2,"slow car lost its queue");
  if(k%30==0){
   auto state=sample(s.loops(),time);
   result.insert(result.end(),state.begin(),state.end());
  }
 }
 return result;
}
void brakeLights(){
 for(int kind=0;kind<4;kind++)for(int quality:{2,3}){
  Mesh lit,dark;
  mobility::roadAtTravel(lit,vec3(0),X,kind,233,7,0,quality,true);
  mobility::roadAtTravel(dark,vec3(0),X,kind,233,7,0,quality,false);
  check(lit.lights.size()==dark.lights.size(),"extra brake point lights");
  check((lit.idx.size()>dark.idx.size())==(quality==3),"Ultra brake segments");
 }
}

void seam(){
 // Park across the join between the last and first polyline segments.
 // Drop the publishing tile immediately to exercise district eviction.
 Street s("NAC");
 auto found=std::find_if(s.loops().begin(),s.loops().end(),[](auto*f){return f->id==598;});
 check(found!=s.loops().end(),"missing Nam Cheong circuit");
 auto&f=**found;
 vec3 n=X,p=db.floorPoint(f.p.front(),.074f);
 auto a=along(f.p,2.6f,f.a,n),b=along(f.p,f.a-2.6f,f.a,n);
 vec3 d=out(unit(horiz(a-b)));
 u32 lead=0;
 float target=0,t=0;
 for(;t<250;t+=.25f){
  bool clear=true;
  vehicles(f,t,[&](auto&car,Motion m,float offset){
   if(dist(p,along(f.p,offset,f.a,n))<11)clear=false;
   float gap=f.a-offset;
   if(gap>22&&gap<30&&m.speed>2){lead=car.id;target=m.travel+gap;}
  });
  if(clear&&lead)break;
  lead=0;
 }
 check(lead!=0,"no clear seam approach");
 {
  Feature copy=f;
  player(t,p,d,{&copy});
 }
 bool stopped=false,passed=false;
 for(int k=1;k<=2200;k++){
  bool parked=k<=1100;
  float clock=t+.1f*k;
  player(clock,parked?p:p+Y*6.f,d,{&f});
  vehicles(f,clock,[&](auto&car,Motion m,float){
   if(car.id!=lead)return;
   if(parked){
    check(m.travel<target-3.f,"crossed player at seam");
    if(m.speed<.05f&&target-m.travel<11)stopped=true;
   }else if(m.travel>target+3.f)passed=true;
  });
 }
 check(stopped&&passed,"crossing at circuit seam");
}

// Full data check uses the renderer's path interpolation and the driving
// footprint rather than the queue's own obstruction geometry.
void circuits(){
 int starts=0,signals=0;
 std::set<u32> seen;
 for(auto&entry:db.traffic.index)for(auto&f:db.traffic.load(entry.first)){
  if(!seen.insert(f.id).second)continue;
  for(u32 world:{852u,4u,232613u}){
   seed=world;
   auto&r=roadflow::route(f);
   u32 lead=0;
   float target=0;
   vehicles(f,2,[&](auto&car,Motion m,float){
    if(!lead&&m.speed>4.5f){lead=car.id;target=m.travel+27.3f;}
   });
   if(!lead)continue;
   vec3 d=X,p=db.floorPoint(along(f.p,phase(target,f.a),f.a,d),.074f);
   bool clear=true;
   vehicles(f,2,[&](auto&,Motion,float s){
    vec3 n=X;
    if(dist(along(f.p,s,f.a,n),p)<10)clear=false;
   });
   if(!clear)continue;
   ++starts;
   Loops loops{&f};
   player(2,p,d,loops);
   auto previous=sample(loops,2);
   bool stopped=false,passed=false;
   for(int k=1;k<=4400;k++){
    float t=2+k/20.f;
    bool parked=k<=1800;
    player(t,parked?p:p+6.f*Y,d,loops);
    size_t i=0;
    vehicles(f,t,[&](const Car&car,Motion m,float s){
     auto&last=previous.at(i++);
     float move=m.travel-last.travel;
     check(last.id==car.id&&move>=-.003f&&move<.7f,"vehicle continuity");
     check(m.accel>=-6.1f&&m.accel<2.f,"unbounded acceleration on clear approach");
     if(car.id==lead){
      if(parked){
       check(m.travel<target,"player overtaken while parked");
       // Another vehicle can already occupy the first place in line.
       if(m.speed<.05f&&target-m.travel<18.f)stopped=true;
      }else if(m.travel>target+3)passed=true;
     }
     if(parked&&abs(std::remainder(m.travel-target,f.a))<14){
      vec3 n=X,q=db.floorPoint(along(f.p,s,f.a,n),.074f);
      auto a=along(f.p,s+2.6f,f.a,n),b=along(f.p,s+f.a-2.6f,f.a,n);
      auto axis=unit(horiz(a-b))*(.5f*(car.length-car.width));
      if(abs(q.y-p.y)<1.14f)
       check(driving_detail::footprint(p,d,q-axis,q+axis,car.width*.5f).depth<=0,"player contact");
     }
     for(auto&gate:roadflow::survey(f.id).gates)if(gate.signal()){
      float gap=phase(gate.s-car.length*.5f-last.travel,f.a);
      if(gap>move||move<=0)continue;
      check(phase(t+gate.offset)<23.f,"delayed driver crossed amber or red");
      ++signals;
     }
     last={car.id,m.travel,m.speed,m.accel};
    });
    check(i==r.cars.size(),"missing vehicle");
   }
   check(stopped&&passed,"queue did not stop and restart");
   clearPlayer();
  }
 }
 seed=852;
 check(starts>4000&&signals>30000,"insufficient road coverage");
 std::cout<<starts<<" clear approaches and "<<signals<<" signal crossings across three seeds passed\n";
}
} // namespace

int main(int argc,char**argv){
 db.init();
 standing();seam();brakeLights();
 check(slow(true)==slow(false),"read order changed traffic replay");
 if(argc>1&&string(argv[1])=="--all")circuits();
 std::cout<<"Shared lanes, parking, slow following, deck clearance, seam, lamps and forecasts passed\n";
}
