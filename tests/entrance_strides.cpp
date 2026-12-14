#include "pedestrian_tiles.hpp"
#include "entrances.hpp"
#include <iostream>

// A doorway can lead to a sub-step overlap at one walking speed and be
// completely clear at another. Sample different strides in both directions
// using the actual shipped (millimetre-rounded) start and end coordinates.
int main(int argc,char**argv){
 db.init();City city;city.rail.load();entrances.load();
 const bool full=argc>1&&string(argv[1])=="--all";
 vector<float> strides={.024f,.05f,.067f,.118f};
 if(full)strides={.0167f,.024f,.0268f,.0308f,.035f,.04f,.05f,.06f,.0645f,.066f,.067f,.075f,.083f,.102f,.137f,.16f};
 int walks=0,passed=0,gates=0;
 for(int id=0;id<int(db.stations.size());id++){
  city.stations.clear();city.tiles.clear();
  auto m=std::make_unique<Metro>();m->load(id,false);m->furnish();m->rooms.parts.clear();
  auto&metro=*m;city.stations.emplace_back(std::move(m));
  for(auto&e:entrances.rows(id)){
   ++gates;pedestrianTiles(city,e.at);
   for(bool back:{false,true}){
    vec3 a=back?e.at:e.spawn,b=back?e.spawn:e.at;
    for(float stride:strides){
     Walker w;w.place(a,0,back?id:arrivalMode(metro,e.door));
     int n=max(1,int(ceil(dist(a,b)/stride)));++walks;
     bool ok=true;
     for(int j=1;j<=n;j++){
      auto q=mix(a,b,float(j)/n);
      if(!w.move(city,horiz(q-w.p))){ok=false;break;}
     }
     if(ok&&distance(w.p,b)<.5f&&(back?w.mode<0:w.mode==id)){++passed;continue;}
     std::cerr<<db.stations[id].code<<" "<<e.label<<(back?" out ":" in ")<<stride
       <<" stopped at "<<w.p.x<<" "<<w.p.y<<" "<<w.p.z<<" layer "<<w.mode<<"\n";
    }
   }
  }
 }
 std::cout<<passed<<" / "<<walks<<" walks at "<<strides.size()<<" stride lengths for "<<gates<<" exits\n";
 return gates!=594||walks!=passed;
}
