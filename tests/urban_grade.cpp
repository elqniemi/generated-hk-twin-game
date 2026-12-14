#include "pedestrian_tiles.hpp"

// Check both plane gradients of the survey and the finer fitted mesh.
// The street centre alone misses abrupt grades where the pavement meets
// a narrow space between buildings.
namespace {
void checkBlock(const char*name,int x0,int z0,int x1,int z1,float limit){
 float peak=0,fitted=0;
 for(int x=x0;x<x1;x+=5)for(int z=z0;z<z1;z+=5){
  int i=x/5,j=z/5;
  float a=db.grid(i,j),b=db.grid(i+1,j),c=db.grid(i,j+1),d=db.grid(i+1,j+1);
  if(min(min(a,b),min(c,d))<1.f)throw std::runtime_error(string(name)+" missing ground");
  peak=max(peak,max(length(vec2(a-b,a-c)),length(vec2(d-b,d-c)))*.2f);
  for(int dx=0;dx<2;dx++)for(int dz=0;dz<2;dz++){
   int u=2*i+dx,v=2*j+dz;
   float p=db.level(u,v),q=db.level(u+1,v),r=db.level(u,v+1),s=db.level(u+1,v+1);
   fitted=max(fitted,max(length(vec2(p-q,p-r)),length(vec2(s-q,s-r)))/Ground::step);
  }
 }
 std::cout<<name<<" maximum grade "<<peak<<" survey, "<<fitted<<" fitted\n";
 if(max(peak,fitted)>limit)throw std::runtime_error(string(name)+" has a sharp terrain step");
}

// Walk the narrow passage from D2 towards D1 and back. This exercises the
// pavement, doorway and building collisions on top of the measured grid.
void checkPassage(){
 City city;city.rail.load();
 vec3 a(-779.45f,0,4100),b(-762.35f,0,4123);
 pedestrianTiles(city,a);pedestrianTiles(city,b);
 for(int i=0;i<int(db.stations.size());i++){
  if(dist(a,db.stations[i].platform)>=City::stationRadius)continue;
  auto metro=std::make_unique<Metro>();metro->load(i,false);
  metro->furnish();metro->rooms.parts.clear();city.stations.emplace_back(std::move(metro));
 }
 for(int direction=0;direction<2;direction++){
  Walker w;w.place(db.floorPoint(a,.14f),yawOf(b-a));
  int n=int(ceil(dist(a,b)/.067f));
  for(int i=1;i<=n;++i){
   auto q=mix(a,b,float(i)/n);float y=w.p.y;
   if(!w.move(city,horiz(q-w.p))||abs(w.p.y-y)>.18f||dist(q,w.p)>.2f)
    throw std::runtime_error("Pedder Street passage blocked or discontinuous");
  }
  std::swap(a,b);
 }
}
}
int main(){
 db.init();
 checkBlock("Hong Kong C",-790,3955,-750,3995,.28f);
 checkBlock("Central B and C",-750,4015,-705,4090,.32f);
 checkBlock("Pedder Street D1 and D2",-805,4080,-740,4130,.36f);
 checkBlock("Central G",-730,4100,-700,4130,.32f);
 checkBlock("Sai Ying Pun A2",-2115,3440,-2080,3480,.32f);
 checkBlock("East Tsim Sha Tsui L1",830,2525,930,2625,.32f);
 checkBlock("Austin F",255,1705,355,1805,.36f);
 checkBlock("Tai Wai A",1420,-6095,1520,-5995,.28f);
 if(db.grid(-192,1078)<330.f)throw std::runtime_error("Lost relief above Central");
 checkPassage();
}
