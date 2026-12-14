#include "navigation.hpp"
#include "pedestrian_tiles.hpp"
#include "ferry_piers.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}

void sailing(){
 int probes=0;
 for(int i=0;i<3;i++){
  const auto&route=ferry::routes()[i];const auto&ship=ferry::spec(i);
  require(route.chain.size()==route.path.size()&&route.length>1000,"short sailing");
  for(int end:{0,1}){
   auto&pier=route.stops[end];float s=end?route.length:0;
   require(distance(pier.berth,route.pos(s))<.002f,"displaced berth");
   for(bool back:{false,true})
    require(dot(pier.axis,route.heading(s,back))>.99999f,"wrong bow at terminal");
   auto handoff=pier.boardingPoint(ship),axis=unit(pier.gate-handoff);
   float gap=dist(handoff,pier.gate)-ferry::pier::half;
   require(dot(axis,out(pier.axis))*pier.side>.99999f&&abs(handoff.y-pier.gate.y)<.001f&&
           gap>1.3f&&gap<2.153f,"gangway misses platform");
  }
  // Sweep a rectangular hull including both bows. Sample the live
  // separated tracks and the full turn outside each island berth.
  for(bool back:{false,true}){
   for(float s=0;s<route.length;s+=.9f){
    auto d=route.heading(s,back);
    if(ferry::lane(route,s)>0){
     auto u=unit(ferry::track(route,s+13,back)-ferry::track(route,s-13,back));
     d=dot(d,u)<0?-u:u;
    }
    auto centre=ferry::track(route,s,back);
    float span=ship.length*.5f+1,beam=ship.beam*.5f+.5f;
    int count=int(ceil(2*span/1.3f));
    for(int j=0;j<=count;j++)for(float x:{-beam,0.f,beam}){
     vec3 q=ferry::toWorld(centre,d,{x,0,mix(-span,span,float(j)/count)});
     require(db.ground(q)<.67f,"ship touches terrain");
     probes++;
    }
   }
  }
 }
 std::cout<<probes<<" hull clearance samples in six directions\n";
}

void approach(City&city,const ferry::pier::Approach&walk,const Pack&models){
 auto&stop=walk.stop;
 city.tiles.clear();pedestrianTiles(city,stop.shore);pedestrianTiles(city,stop.gate);
 vector<Mesh> objects;
 for(int lod:{0,1,2}){
  auto&pier=objects.emplace_back();
  ferry::pierMesh(pier,key((stop.shore+stop.gate)*.5f),lod);
  require(!pier.idx.empty(),"empty pier");
  if(lod==2)std::cout<<stop.name<<" "<<pier.idx.size()/3<<" faces, "<<pier.boxes.size()<<" fixtures\n";
 }
 int layer=stop.building==1108244376?24:stop.building==1103121045?59:
           stop.building==1103121206?60:stop.building==1103121430?61:0;
 if(layer){
  Landmark site;site.building=stop.building;site.layer=layer;
  site.supports=models.load({layer,1});site.grade=layer==24?3.7f:4.1f;site.cornice=15;
  for(int lod:{0,1})objects.push_back(site.geometry(models,lod,true));
 }
 auto lane=walk.line;lane[0]=stop.gate;
 vec3 exit=unit(horiz(lane.back()-lane[lane.size()-2]));
 lane.push_back(city.surfacePoint(lane.back()+exit*2.35f));
 for(int pass=0;pass<2;pass++){
  Walker w;w.place(lane.front(),0);
  for(size_t j=1;j<lane.size();j++){
   auto a=lane[j-1],b=lane[j];vec3 right=out(unit(horiz(b-a)));
   if(!pass)for(auto offset:{0.f,-.74f,.74f}){
    fitout::Passage open(a+right*offset,b+right*offset);
    int index=0;
    for(auto&object:objects){
     require(!open.obstructed(object),stop.name+" mesh "+to_string(index)+" across approach "+to_string(j));
     index++;
    }
   }
   int count=int(ceil(dist(a,b)/.063f));
   for(int k=1;k<=count;k++){
    auto p=mix(a,b,float(k)/count),q=w.p;
    bool ok=w.move(city,horiz(p-w.p));
    if(!ok||abs(w.p.y-q.y)>.26f||w.mode!=-1){
     std::cerr<<stop.name<<" stopped at "<<q.x<<" "<<q.y<<" "<<q.z<<" to "<<p.x<<" "<<w.p.y<<" "<<p.z<<" layer "<<w.mode<<"\n";
     require(false,"disconnected pier");
    }
   }
   require(distance(w.p,b)<.028f,stop.name+" missed landing");
  }
  std::reverse(lane.begin(),lane.end());
 }
 auto handoff=stop.boardingPoint(ferry::spec(walk.crossing));
 auto dir=unit(horiz(handoff-stop.gate));
 // Probe across the waiting bay as well as along the approach. A post
 // beside the ramp can otherwise pass a centreline-only walking test.
 for(float shift:{0.f,-.74f,.74f}){
  auto side=stop.axis*shift;
  fitout::Passage through(stop.gate+side,handoff+side);
  for(auto&object:objects)require(!through.obstructed(object),stop.name+" obstructed boarding bridge");
 }
 Walker w;w.place(stop.gate,0);
 bool stopped=false;
 for(int i=0;i<60;i++)if(!w.move(city,dir*.055f)){stopped=true;break;}
 require(stopped&&dist(w.p,stop.gate)>.65f&&dist(w.p,stop.gate)<1.56f,"unprotected water");
}
}
int main(){
 db.init();surface::load();sailing();City city;Pack models;models.open("landmarks");
 for(auto&walk:ferry::pier::approaches())approach(city,walk,models);
}
