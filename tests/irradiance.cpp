#include "irradiance.hpp"
#include <chrono>
#include <stdexcept>
static void require(bool value,const char*reason){
 if(!value)throw std::runtime_error(reason);
}
int main(){
 Irradiance v;
 for(int q:{1,2,3}){
  vec3 world(16024,0,-18420);
  v.start(world,q);
  for(int z=0;z<v.width;z++)for(int x=0;x<v.width;x++)v.column(x,z,-100,0,vec3(.21f));
  int x=v.width/2,y=v.height/3,z=x;
  auto p=v.position(x,y,z);
  auto wall=[&](float at,float base,float top){
   v.building({world+X*at-Z*70.f,world+X*at+Z*70.f,world+X*(at+2)+Z*70.f,world+X*(at+2)-Z*70.f},
      base,top,{.92f,.1f,.04f});
  };
  wall(6,-1,90);
  wall(-6,6,9);
  require(!v.cells[v.index(x-3,y,z)].solid&&v.cells[v.index(x-3,y+3,z)].solid,"elevated floor blocked a street");
  require(!v.sunlit(x,y,z,normalize(X+Y)),"sun passed through a tower");
  require(v.sunlit(x,y,z,normalize(-X+Y*.1f)),"open side blocked");
  v.illuminate({p+X*4.f,{1,1,1},10});
  require(len2(v.cells[v.index(x+4,y,z)].source)==0,"lamp passed through a wall");
  auto sliced=v;
  auto start=std::chrono::steady_clock::now();
  v.solve(Y,{},{}); // no sun, sky or screen contribution
  double millis=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
  sliced.prepare(Y,{});
  int frames=1;
  while(!sliced.advance(Y,{},{},4)){
   require(++frames<=13,"transport failed to finish within the slice budget");
  }
  require(sliced.pixels==v.pixels,"sliced transport diverged from still render");
  auto indirect=v.cells[v.index(x,y,z)].incoming;
  require(indirect.r>indirect.g*1.1f&&indirect.r>.002f,"coloured bounce missing");
  require(v.pixels[v.index(x+3,y,z)]==0,"solid probes must be invalid");
  require(len2(v.cells[v.index(x+4,y,z)].incoming)==0,"bounce passed through solid wall");
  require(v.pixels.size()*sizeof(u32)<170000,"volume upload too large");
  std::cout<<q<<" : "<<v.pixels.size()<<" probes, "<<millis<<" ms, reflected red "<<indirect.r<<" green "<<indirect.g<<"\n";
 }
}
