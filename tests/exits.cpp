#include "pedestrian_tiles.hpp"
#include <iomanip>

// Exercise each labelled doorway independently. A passing default station
// arrival tells us nothing about the next entrance around the corner.
namespace {
struct Audit {
 City city;
 int spawns=0,entered=0,platforms=0,returned=0,street=0,missing=0;
 std::set<string> names,reached;
 std::ofstream output;
 bool verbose=false;
 Audit(){db.init();city.rail.load();}
 void load(int id){
  auto focus=db.stations[id].platform;
  city.stations.clear();city.tiles.clear();
  for(int other=0;other<int(db.stations.size());other++){
   if(dist(focus,db.stations[other].platform)>=City::stationRadius)continue;
   auto metro=std::make_unique<Metro>();metro->load(other,false);
   metro->furnish();metro->rooms.parts.clear();city.stations.emplace_back(std::move(metro));
  }
 }
 bool walk(Walker&w,const Metro&m,vec3 q,float limit=.078f){
  auto origin=w.p;
  for(auto f:m.lifts)for(int side:{0,1}){
   if(distance(f->p[side],origin)<.86f&&distance(f->p[1-side],q)<.2f){w.place(q,0,m.id);return true;}
  }
  int n=max(1,int(ceil(dist(origin,q)/limit)));
  for(int i=1;i<=n;i++){
   vec3 target=mix(origin,q,float(i)/n);
   if(!w.move(city,horiz(target-w.p))||(limit>=.07f&&abs(w.p.y-target.y)>1.11f))return false;
  }
  return true;
 }
 int examine(const Metro&m,int door,const Approach&a,WalkGraph&graph,Walker&w){
  const auto&t=m.doorways[door];
  if(a.door<0)return 0;
  if(m.s.code=="SYP"&&t.label=="A1"){
   // Before registering the sloping void, the exterior pavement could
   // fill both descending escalators despite a valid physical route.
   auto&mask=city.stationMask;int wells=0;
   mask.update(t.p+Y*1.66f,city.stations);
   auto inside=[&](vec3 p){
    auto v=p-mask.origin;
    int x=int(v.x/mask.step),z=int(v.z/mask.step);
    if(x<0||x>=mask.side||z<0||z>=mask.side)return false;
    auto span=mask.map[z*mask.side+x];float h=v.y*16.f;
    return (h>=span.lo&&h<span.hi)||(h>=span.lo2&&h<span.hi2);
   };
   for(auto f:m.ramps){
    auto u=f->p[0],v=f->p[1];if(u.y>v.y)std::swap(u,v);
    if(v.y-u.y<6||dist(v,t.p)>10||abs(v.y-t.p.y)>.05f)continue;
    wells++;
    for(float depth:{.4f,1.22f,2.52f,3.8f})for(float lateral:{-.35f,0.f,.35f}){
     auto p=mix(v,u,depth/(v.y-u.y))+t.r*(lateral*f->a);
     if(!inside(p+Y*.13f)||!inside(p+Y*2.35f))
      throw std::runtime_error("Sai Ying Pun A1 stairwell obstructed");
    }
   }
   if(wells!=3||!t.cutsFacade(t.p-t.r*9.f,t.p+t.r*9.f)||
      t.cutsFacade(t.p+t.r*9.f,t.p+t.r*14.f))
    throw std::runtime_error("Sai Ying Pun A1 visibility");
  }
  spawns++;
  // The graph turns a character at waypoints. A player can instead hold
  // forward from the default facing all the way down this straight flight.
  if(m.s.code=="MOK"&&t.label=="A2"){
   w.place(a.spawn,0,arrivalMode(m,a.door));
   vec3 dir=unit(horiz(t.p-a.spawn));
   int steps=int(ceil((dist(t.p,a.spawn)+8.15f)/.024f));
   for(int j=0;j<steps;j++)if(!w.move(city,dir*.024f))return 1;
   if(w.mode!=m.id||w.p.y>t.p.y-4.f||dot(w.p-t.p,dir)<8.05f)return 1;
  }
  w.place(a.spawn,0,arrivalMode(m,a.door));
  if(!walk(w,m,t.p,.067f)||w.mode!=m.id||distance(w.p,t.p)>.17f)return 1;
  entered++;
  auto path=graph.departure(m,w.p);if(path.points.empty())return 2;
  for(auto point:path.points)if(!walk(w,m,point))return 3;
  if(w.mode!=m.id||distance(w.p,path.points.back())>1.1f)return 3;
  platforms++;
  for(auto it=path.points.rbegin()+1;it!=path.points.rend();++it)if(!walk(w,m,*it))return 4;
  if(!walk(w,m,t.p)||distance(w.p,t.p)>.57f)return 4;
  returned++;
  if(!walk(w,m,a.spawn,.067f)||distance(w.p,a.spawn)>.46f)return 5;
  if(t.transfer>=0?w.mode!=t.transfer:w.mode>=0)return 5;
  street++;
  return 6;
 }
 void visit(int id){
  load(id);auto&m=*city.station(id);WalkGraph graph(m);
  std::set<string> labels;
  for(auto f:m.entries){
   auto l=exitCode(f->name);
   if(l!="EXIT"&&l!="MTR")labels.insert(l);
  }
  for(const auto&l:labels){
   names.insert(m.s.code+" "+l);
   if(std::none_of(m.doorways.begin(),m.doorways.end(),[&](auto&t){return m.matchesExit(t,l);})){
    ++missing;std::cout<<m.s.code<<" "<<l<<" MISSING\n";
   }
  }
  static const char*status[]={"NO_APPROACH","NO_ENTRY","NO_GRAPH","NO_PLATFORM","NO_RETURN","NO_STREET","PASS"};
  // Store the default arrival first, then the remaining entrances by
  // survey index. A station pin can now share the street arrival exactly.
  std::vector<int> order(m.doorways.size());std::iota(order.begin(),order.end(),0);
  if(output.is_open()){
   pedestrianTiles(city,m.s.platform);
   Walker player;
   int first=approach(city,m,player).door;
   if(first>=0)std::rotate(order.begin(),order.begin()+first,order.begin()+first+1);
  }
  for(int door:order){
   Walker w;const auto&t=m.doorways[door];
   pedestrianTiles(city,t.p);auto a=approach(city,m,w,{},door);
   int result=examine(m,door,a,graph,w);
   for(const auto&l:labels)if(m.matchesExit(t,l)){
    if(result>=4)reached.insert(m.s.code+" "+l);
    if(output)output<<m.s.code<<" "<<l<<" "<<door<<" "<<t.walkway<<" "<<result<<" "<<int(a.cost>=399.f)<<" "
      <<t.p.x<<" "<<t.p.y<<" "<<t.p.z<<" "<<a.spawn.x<<" "<<a.spawn.y<<" "<<a.spawn.z<<"\n";
   }
   if(result!=6||verbose)std::cout<<m.s.code<<" "<<t.label<<" "<<status[result]<<" "<<door<<" "<<t.walkway<<" "<<a.cost<<" "<<w.p.x<<" "<<w.p.y<<" "<<w.p.z<<" "<<w.mode<<"\n";
  }
 }
};
}
int main(int argc,char**argv){
 Audit run;std::cout<<std::fixed<<std::setprecision(3);
 bool full=argc>1&&string(argv[1])=="--all";
 if(full){
  if(argc>2){
   run.output.open(argv[2]);if(!run.output)throw std::runtime_error("Can't write exit catalogue");
   run.output<<std::fixed<<std::setprecision(3);
  }
  for(int i=0;i<int(db.stations.size());i++)run.visit(i);
 }else{
  run.verbose=true;run.visit(db.ids.at(argc>1?argv[1]:"SYP"));
 }
 std::cout<<run.names.size()<<" named exits, "<<run.missing<<" missing, "<<run.reached.size()<<" with platform walks, "
  <<run.spawns<<" arrivals, "<<run.entered<<" entered, "<<run.platforms<<" walked to train, "
  <<run.returned<<" walked back, "<<run.street<<" returned to start\n";
 if(full)return run.names.size()<594||run.missing||run.reached.size()!=run.names.size()||
   run.spawns<639||run.entered!=run.spawns||run.platforms!=run.spawns||run.street!=run.spawns;
 if(argc>1)return run.entered==0;
 for(auto label:{"A1","A2","B1","B2","B3","C"})if(!run.reached.count(string("SYP ")+label))return 1;
 return run.street!=run.spawns||run.spawns<11;
}
