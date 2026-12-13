#include "approach.hpp"
#include <iomanip>

// Exercise the same station doorway choice and walking rules as the map's
// street destination, using the CPU side of the nearest detailed city tiles.
int main(int argc,char**argv){
 db.init();City city;
 std::cout<<std::fixed<<std::setprecision(2);
 int entrances=0,spawns=0,street=0,entered=0,blocked=0,stuck=0;
 for(int i=0;i<int(db.stations.size());i++){
  const auto&s=db.stations[i];
  if(argc>1&&s.code!=argv[1])continue;
  auto metro=std::make_unique<Metro>();metro->load(i,false);auto&m=*metro;
  city.stations.clear();city.stations.emplace_back(std::move(metro));
  auto&doors=m.doorways;
  city.tiles.clear();auto xz=key(s.platform);
  for(int x=-4;x<=4;x++)for(int z=-4;z<=4;z++){
   Key k{xz.first+x,xz.second+z};
   if(dist(center(k),s.platform)>=248)continue;
   auto tile=std::make_unique<Tile>();tile->k=k;tile->lod=2;
   tile->survey.load(k);tile->survey.discardVectors();
   tile->buildings=db.blocks.load(k);
   tile->buildings.erase(std::remove_if(tile->buildings.begin(),tile->buildings.end(),natureOpenBay),tile->buildings.end());
   tile->roads=db.streets.load(k);tile->paths=db.paths.load(k);
   city.tiles.emplace(k,std::move(tile));
  }
  Walker w;
  entrances+=int(doors.size());
  auto a=approach(city,m,w);
  w.place(a.spawn,0);
  bool ok=!w.insideBuilding(city,w.p,.16f);spawns++;blocked+=!ok;
  std::cout<<s.code<<" "<<doors.size()<<" ";
  if(a.door>=0){
   auto&t=doors[a.door];street++;
   std::cout<<t.label<<" "<<t.width<<"m "<<a.cost<<" "<<t.along(w.p)<<" ";
   int n=int(ceil(dist(w.p,t.p)/.067f));
   for(int j=1;j<=n;j++){
    if(!w.move(city,horiz(mix(a.spawn,t.p,float(j)/n)-w.p)))break;
   }
   if(w.mode==i&&distance(w.p,t.p)<.17f)entered++;
   else{std::cout<<"stuck "<<dist(w.p,t.p)<<"m";stuck++;}
  }else std::cout<<"fallback "<<a.cost<<" "<<dist(a.spawn,a.target)<<"m";
  if(!ok)std::cout<<" blocked";
  std::cout<<"\n";
  if(argc>1)for(auto&t:doors){
   std::cout<<t.label<<" @ "<<t.p.x<<" "<<t.p.y<<" "<<t.p.z<<" out "<<t.n.x<<" "<<t.n.z<<" w "<<t.width<<" dh "<<t.ground-t.p.y<<" run "<<t.run<<"\n";
  }
 }
 std::cout<<entrances<<" doorways, "<<spawns<<" street visits, "<<street<<" street entrances, "<<entered<<" walked, "<<blocked<<" blocked, "<<stuck<<" stuck\n";
 return stuck+blocked==0?0:1;
}
