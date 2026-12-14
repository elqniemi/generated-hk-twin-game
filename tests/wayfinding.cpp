#include "wayfinding.hpp"
#include <chrono>
static void check(bool valid,const char*reason){if(!valid)throw std::runtime_error(reason);}
int main(int argc,char**argv){
 db.init();
 wayfinding::Network network;
 auto point=[](float x,float z){return db.floorPoint({x,0,z});};
 auto here=[&](string code){return db.stations.at(db.ids.at(code)).street;};
 auto station=[](string name){return db.ids.at(name);};
 vec3 m=point(1460.17f,4307.94f);
 for(bool motor:{false,true}){
  auto begin=std::chrono::steady_clock::now();network.load(motor);
  auto ms=[&](){return std::chrono::duration<float,std::milli>(std::chrono::steady_clock::now()-begin).count();};
  std::cout<<(motor?"Road ":"Foot ")<<network.xyz.size()<<" nodes, "<<network.to.size()<<" arcs, "<<ms()<<" ms load\n";
  check(network.xyz.size()>500000,"Incomplete route graph");
  check(network.names.size()>(motor?4000:6500)&&network.street.size()==network.to.size(),"Missing street names");
  if(!motor){
   auto it=std::find(network.names.begin(),network.names.end(),"彌敦道|Nathan Road");
   check(it!=network.names.end(),"Missing pedestrian street label");
   auto edge=std::find(network.street.begin(),network.street.end(),it-network.names.begin());
   check(edge!=network.street.end()&&network.name(u32(edge-network.street.begin()))=="Nathan Road   彌敦道","Wrong bilingual street name");
  }
  auto trial=[&](string id,vec3 p,vec3 q,bool mandatory=true){
   auto path=network.plan(p,q,motor);if(!path){std::cout<<id<<" disconnected\n";return !mandatory;}
   auto repeat=network.plan(p,q,motor);
   std::cout<<id<<" "<<path.total<<" m, "<<path.points.size()<<" points, "<<path.instructions.size()<<" cues, off graph "<<dist(path.points.front().p,p)<<" + "<<dist(path.points.back().p,q)<<"\n";
   check(path.total>.01f&&path.time>0&&path.total==repeat.total&&path.points.size()==repeat.points.size(),"Unstable or empty path");
   for(size_t i=1;i<path.points.size();++i){
    const auto&a=path.points[i-1];const auto&b=path.points[i];
    check(a.left>=b.left&&b.left>=0&&b.p==repeat.points[i].p&&b.edge==repeat.points[i].edge,"Unstable path");
    check(dist(a.p,b.p)<20.08f,"Gap between walking links");
    check(b.edge<network.kind.size(),"Bad link");
   }
   return true;
  };
  bool result=true;
  for(string id:{"WAC","EXC","CEN","CAB"})result&=trial("Macchina to "+id,m,here(id));
  if(motor)for(string id:{"KOW","LAK"})result&=trial("Tsing Yi to "+id,here("TSY"),here(id));
  for(auto p:{pair{"CEN","ADM"},pair{"MOK","YMT"},pair{"SYP","SHW"},pair{"DIH","WTS"}})
   result&=trial(string(p.first)+" to "+p.second,here(p.first),here(p.second));
  trial("Mong Kok to Central",here("MOK"),here("CEN"),false);
  check(!network.plan(point(3240,15100),point(700,2788),motor),"Sea link should be disconnected");
  if(argc>1&&string(argv[1])=="--all"){
   int legs=0,passed=0;
   for(auto&r:db.lines)for(size_t i=1;i<r.stops.size();i++){
    auto&a=db.stations.at(r.stops[i-1]);auto&b=db.stations.at(r.stops[i]);legs++;
    if(trial(a.code+" > "+b.code,a.street,b.street))passed++;
   }
   std::cout<<passed<<" / "<<legs<<" adjacent pairs\n";
   if(motor)check(passed==legs,"Drive between neighbouring station pins");
  }
  std::cout<<ms()<<" ms since load\n"<<std::flush;
  if(!result)return 2;
 }
}
