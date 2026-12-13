#include "../src/exploration.hpp"
#include <iomanip>

// Replay the public route in ten-centimetre walking steps. An actual
// mapped lift is the only permitted instantaneous change of level.
bool walk(Explore&g,const Metro&m,const Path&path,const string&label){
 auto&w=g.player;
 int count=0;
 for(auto point:path.points){
  int n=max(1,int(ceil(dist(point,w.p)/.1f)));
  vec3 start=w.p;
  if(abs(point.y-start.y)>.26f){
   bool elevator=false;
   for(auto f:m.lifts)for(int side=0;side<2;side++)
    if(distance(f->p[side],start)<.81f&&distance(f->p[1-side],point)<.15f)elevator=true;
   if(elevator){
    g.guide.points={point};g.interact();g.guide={};
    if(distance(w.p,point)>.15f){std::cerr<<label<<" unreachable lift\n";return false;}
    continue;
   }
  }
  for(int i=1;i<=n;i++){
   vec3 q=mix(start,point,float(i)/n);
   if(!w.move(g.city,horiz(q-w.p))||abs(w.p.y-q.y)>1.1f){
    std::cerr<<label<<" obstacle "<<count<<" "<<q.x<<" "<<q.y<<" "<<q.z<<" error "<<w.p.y-q.y<<"\n";
    return false;
   }
  }
  count++;
 }
 return !path.points.empty();
}

// Walk each distinct cross-line arrival/departure combination. Branches
// sharing the same stop pad do not create extra physical interchanges.
bool transfers(Explore&g){
 auto&rail=g.rail;auto&w=g.player;
 int pairs=0,connected=0,walked=0,ready=0,boards=0,stations=0;
 for(int id=0;id<int(db.stations.size());id++){
  auto&m=*g.city.station(id);WalkGraph graph(m);auto&deps=rail.departures[id];
  std::set<pair<string,string>> tested;
  for(auto from:deps)for(auto to:deps){
   auto&a=rail.services[from.line],&b=rail.services[to.line];
   if(a.line==b.line||from.index==0||to.index+1==int(b.stops.size()))continue;
   auto&f=a.stops[from.index];auto&t=b.stops[to.index];
   if(!tested.insert({a.line+f.number,b.line+t.number}).second)continue;
   auto label=m.s.code+" "+a.line+f.number+" to "+b.line+t.number;
   pairs++;g.reset();w.place(f.pad,0,id);
   auto path=graph.route(w.p,{{t.pad,b.line}});
   if(path.points.empty()){std::cerr<<label<<" disconnected\n";continue;}
   connected++;
   path.points.push_back(t.pad);
   if(!walk(g,m,path,label)||w.mode!=id||distance(w.p,t.pad)>.2f)continue;
   walked++;
   rail.meet(to,-4);
   auto pick=g.onPlatform();
   if(g.ready(pick).line!=to.line){std::cerr<<label<<" wrong connecting train\n";continue;}
   ready++;
   g.interact();
   if(g.riding()&&rail.riding==to.line)boards++;
   else std::cerr<<label<<" could not board at transfer pad\n";
  }
  if(!tested.empty())stations++;
 }
 std::cout<<stations<<" interchanges, "<<pairs<<" transfer paths, "<<connected<<" connected, "
          <<walked<<" walked, "<<ready<<" ready, "<<boards<<" boarded\n";
 return stations==21&&pairs==164&&boards==pairs;
}

// Exercise the production boarding, ride and exit code without a GL context.
// We intentionally build the same generated columns as the renderer does.
int main(int argc,char**argv){
 bool checkAllDoors=argc==2&&string(argv[1])=="--all-doors";
 Explore g;g.init();
 auto&rail=g.rail;auto&city=g.city;auto&w=g.player;
 int supportedDoors=0,readyDoors=0;
 int bad=0,trips=0,stops=0,supported=0,blocked=0,exits=0,guides=0,routes=0,terminals=0;
 for(int i=0;i<int(db.stations.size());i++){
  auto m=std::make_unique<Metro>();m->load(i,false);m->furnish();m->rooms.parts.clear();city.stations.emplace_back(std::move(m));
  if(rail.departures[i].empty())bad++;
 }
 std::cout<<std::fixed<<std::setprecision(2);
 for(auto&svc:rail.services){
  for(int j=0;j<int(svc.stops.size());j++){
   auto&a=svc.stops[j];auto id=a.station;
   auto&m=*city.station(id);
   auto&s=m.s;
   auto report=[&](string issue){std::cout<<s.code<<" "<<svc.branch<<" "<<svc.direction<<" "<<a.number<<" "<<issue<<"\n";};
   stops++;
   auto onFloor=[&](vec3 p){
    for(auto f:m.floors)if(abs(f->p.front().y-p.y)<.2f&&contains(*f,p))return true;
    return false;
   };
   if(onFloor(a.pad))supported++;else report("pad outside floor");
   for(auto p:m.columns)if(distance(p,a.pad)<.78f){blocked++;report("pad inside column");break;}
   if(abs(distance(a.pad,svc.pos(a.s))-2.97f)>.1f||abs(svc.pos(a.s).y-a.pad.y)>.1f){report("train alignment");bad++;}
   ServiceRef ref{svc.id,j};
   g.platform(ref,-4);
   if(!onFloor(w.p)){report("spawn outside floor");bad++;}
   WalkGraph graph(m);
   auto path=graph.exit(m,w.p);
   routes++;
   if(!path.points.empty()){
    exits++;
    auto save=w;
    if(walk(g,m,path,s.code+" "+svc.branch+" "+svc.direction+" "+a.number))guides++;
    w=save;
   }else report("no exit guide");
   if(j+1==int(svc.stops.size()))continue;
   trips++;
   auto next=svc.stops[j+1];
   // Exercise waiting both well before arrival and while the doors are
   // opening. A second press in that interval must not skip the train.
   rail.meet(ref,27);g.wait();
   if(abs(rail.wait(ref)-5.f)>.005f||g.ready(ref).line>=0){report("approach timing");bad++;}
   rail.tick(5.62f);
   auto start=rail.clock;g.wait();
   if(rail.clock!=start||g.ready(ref).line>=0){report("skipped opening doors");bad++;}
   rail.tick(3.38f);
   // Walk-up arrivals have no selection from the network map. In particular
   // LMC, Racecourse and LOHAS Park must all be available on shared faces.
   g.chosen={};
   auto spawn=w.p;w.p=a.pad;
   auto walkUp=g.onPlatform();
   if(walkUp.line!=svc.id||walkUp.index!=j||g.ready(walkUp).line!=svc.id){
    report("wrong walk-up service");bad++;
   }
   // The map and walk-up paths must use the same curved boarding side.
   // Test actual car poses in both directions. Exclude samples off the
   // mapped public floor, which do not represent possible player positions.
   auto dwell=svc.state(rail.clock,0);
   for(int car=0;car<svc.cars;car++){
    coaches::Pose pose(svc,rail.carS(svc,dwell,car));
    for(int door=-2;door<=2;door++){
     w.p=pose.p+pose.axis*(door*4.32f)+pose.right*(dwell.side*2.97f);
     if(!m.support(w.p))continue;
     supportedDoors++;
     auto open=g.ready(g.onPlatform());
     if(open.line==svc.id&&open.stop==j)readyDoors++;
     else if((open.line>=0||checkAllDoors)&&bad++<10)report("outer door unavailable");
    }
   }
   w.p=spawn;g.chosen=ref;
   auto choice=g.onPlatform();auto tr=g.ready(choice);
   if(tr.line!=svc.id||tr.stop!=j){report("wrong platform");bad++;continue;}
   g.interact();
   if(!g.riding()||rail.riding!=svc.id){report("could not board");bad++;continue;}
   g.tick({},15.f);
   if(rail.onboard.stop!=-1||rail.onboard.next!=j+1||rail.onboard.open>0){report("did not depart");bad++;}
   g.interact();
   if(!g.riding()){report("left moving train");bad++;continue;}
   g.tick({},next.arrive-a.arrive-15.f);
   if(rail.onboard.stop!=j+1||rail.onboard.open<.99f){report("missed arrival");bad++;}
   if(j+2==int(svc.stops.size())){
    terminals++;
    g.tick({},30.f);
    auto hold=rail.onboard;
    g.tick({},svc.period+3.f);
    if(rail.onboard.open<.99f||hold.stop!=j+1||!(hold==rail.onboard)||
       rail.onboard.remaining!=hold.remaining||rail.onboard.s!=next.s){report("terminal lock");bad++;}
   }
   g.interact();
   if(g.riding()||w.mode!=next.station||distance(w.p,next.pad)>.01f){report("wrong exit");bad++;}
  }
 }
 std::cout<<"stops "<<stops<<", route legs "<<trips<<", supported pads "<<supported<<", obstructed pads "<<blocked<<"\nexit routes "<<exits<<"/"<<routes<<", walkable "<<guides<<", terminal holds "<<terminals<<", train failures "<<bad<<"\n";
 std::cout<<supportedDoors<<" departure door positions on a floor, "<<readyDoors<<" ready to board\n";
 bool interchanges=transfers(g);
 return !interchanges||supportedDoors<10891||readyDoors!=supportedDoors||bad||trips!=278||stops!=304||terminals!=26||guides!=stops||supported!=stops||blocked;
}
