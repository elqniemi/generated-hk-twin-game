#include "irradiance.hpp"
#include <chrono>
#include <stdexcept>
static void require(bool value,const char*reason){
 if(!value)throw std::runtime_error(reason);
}
int main(){
 {
  WallBase base;
  vec3 anchor(16016,8,-18432);
  auto grade=[&](vec3 p){return 6.7f+.035f*(p.x-anchor.x)+.022f*(p.z-anchor.z);};
  auto street=[&](vec3 offset){
   base.begin(anchor+offset,48,grade);
   base.add({anchor-Z*8.f,anchor+Z*8.f,anchor+Z*8.f-X*8.f,anchor-Z*8.f-X*8.f},2,32);
   base.add({anchor+X*3.f+Z*8.f,anchor+X*3.f-Z*8.f,
             anchor+X*6.f-Z*8.f,anchor+X*6.f+Z*8.f},12,32);
   vector<u32> pixels(48*48);
   base.encode(pixels.data(),-4,36);
   auto sample=[&](int i,int j){
    int x=i+24-int(offset.x),z=j+24-int(offset.z);
    vec2 p=base.origin+vec2(x,z);
    vec4 data=unpackUnorm4x8(pixels.at(x+z*48));
    float ground=dot(vec2(data),vec2(256.f,1.f))/257.f*36.f-4.f;
    require(abs(ground-grade(xyz(p)))<.0004f,"ground codec error");
    return data;
   };
   auto left=sample(-1,0),right=sample(0,0),above=sample(3,0);
   require(left.b<.5f&&right.b>.5f&&abs(right.b+left.b-1)<.01f,"wall distance lost its sign");
   require(right.a>.63f&&above.a==0&&above.b==1,"overhead structure stained the pavement");
   return right;
  };
  require(street({})==street({8,0,-8}),"wall contact shifted as probes recentered");
 }
 Irradiance v;
 for(int q:{0,1,2,3}){
  vec3 world(16024,0,-18420);
  v.start(world,q);
  if(q==0)require(v.width*v.width*(v.height+1)*4<=13000&&v.rays.size()==14,"Fast volume budget");
  for(int z=0;z<v.width;z++)for(int x=0;x<v.width;x++)v.column(x,z,-100,0,vec3(.21f));
  int x=v.width/2,y=v.height/3,z=x;
  {
   Mesh fixture;
   auto bulb=v.position(x,y+2,z);
   fixture.streetLamp(bulb,{2.1,1.55,.93},15.5f,X*1.76f);
   auto&lamp=fixture.lights.front();
   require(lamp.downlight&&lamp.span()==0,"fixture should not be a shop strip");
   require(lamp.distribution(-Y)==0&&lamp.distribution(Y)>1,"light escaped through the housing");
   require(lamp.distribution(3.f*Y+7.f*X)<lamp.distribution(3.f*Y-7.f*X),"lamp pointed at the pavement");
   auto cone=v;cone.illuminate(lamp);
   require(len2(cone.cells[v.index(x,y,z)].source)>.02f,"no light beneath head");
   require(len2(cone.cells[v.index(x,y+3,z)].source)==0,"voxel above shield received direct light");
  }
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
