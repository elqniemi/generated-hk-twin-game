#include "../src/exploration.hpp"
#include <iomanip>

// Exercise the production boarding, ride and exit code without a GL context.
// We intentionally build the same generated columns as the renderer does.
int main(){
 Explore g;g.init();
 auto&rail=g.rail;auto&city=g.city;auto&w=g.player;
 int bad=0,trips=0,stops=0,supported=0,blocked=0,exits=0,guides=0,routes=0,failed=0;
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
    bool ok=true;int count=0;
    for(auto point:path.points){
     int n=max(1,int(ceil(dist(point,w.p)/.1f)));
     vec3 start=w.p;
     if(abs(point.y-start.y)>.26f){
      bool elevator=false;
      for(auto f:m.lifts)for(int side=0;side<2;side++)
       if(distance(f->p[side],start)<.81f&&distance(f->p[1-side],point)<.15f)elevator=true;
      if(elevator){
       g.guide.points={point};g.interact();g.guide={};
       if(distance(w.p,point)>.15f){report("unreachable lift");ok=false;break;}
       continue;
      }
     }
     for(int i=1;i<=n;i++){
      vec3 q=mix(start,point,float(i)/n);
      if(!w.move(city,horiz(q-w.p))||abs(w.p.y-q.y)>1.1f){
       std::cout<<s.code<<" "<<svc.branch<<" "<<svc.direction<<" "<<a.number<<" obstacle "<<count<<" "<<q.x<<" "<<q.y<<" "<<q.z<<" error "<<w.p.y-q.y<<"\n";
       ok=false;break;
      }
     }
     if(!ok)break;
     count++;
    }
    if(ok)guides++;
    w=save;
   }else report("no exit guide");
   if(j+1==int(svc.stops.size()))continue;
   trips++;
   auto next=svc.stops[j+1];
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
    g.tick({},30.f);if(rail.onboard.open<.99f){report("terminal lock");bad++;}
   }
   g.interact();
   if(g.riding()||w.mode!=next.station||distance(w.p,next.pad)>.01f){report("wrong exit");bad++;failed++;}
  }
 }
 std::cout<<"stops "<<stops<<", route legs "<<trips<<", supported pads "<<supported<<", obstructed pads "<<blocked<<"\nexit routes "<<exits<<"/"<<routes<<", walkable "<<guides<<", train failures "<<bad<<"\n";
 return bad||trips<250||guides!=stops||supported!=stops||blocked;
}
