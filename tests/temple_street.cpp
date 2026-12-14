#include "temple_street.hpp"

namespace {
void require(bool ok,const string& msg){
 if(!ok)throw std::runtime_error("Temple Street: "+msg);
}
int geometry(int quality){
 using namespace temple_street;
 Groups fixtures;
 build(fixtures,{3,7},quality);
 require(fixtures.parts.empty(),"duplicated market on the next block");
 build(fixtures,key(gateway),quality);
 require(!fixtures.parts.empty(),"missing Jordan Road entrance");
 auto entrance=fixtures.parts.size();
 build(fixtures,key(souvenirs::origin),quality);
 require(fixtures.parts.size()>entrance,"missing north block");
 int triangles=0;
 for(auto& [key,part]:fixtures.parts){
  const auto& m=part.m;
  for(const auto& v:m.v){
   require(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y+v.emit),"non-finite vertex");
   require(abs(length(vec3(unpackSnorm4x8(v.normal)))-1.f)<.018f,"malformed normal");
  }
  for(const auto* index:{&m.idx,&m.transparent}){
   require(index->size()%3==0,"incomplete triangle");
   for(auto j:*index)require(j<m.v.size(),"invalid vertex index");
   for(size_t j=0;j<index->size();j+=3){
    auto p=[&](int k){return m.v[(*index)[j+k]].pos;};
    require(length(cross(p(1)-p(0),p(2)-p(0)))>1e-8f,"degenerate triangle");
   }
  }
  for(const auto& b:m.boxes){
   require(std::isfinite(b.center.x+b.center.y+b.center.z+b.emit),"non-finite box");
   require(dot(cross(b.r,b.u),b.n)>1e-9f,"degenerate instance");
  }
  triangles+=int((m.idx.size()+m.transparent.size())/3+m.boxes.size()*12);
 }
 return triangles;
}
void pedestrians(int quality){
 using namespace temple_street;
 Camera cam;
 cam.dir=north;
 struct Visitor{vec3 p,d;float phase,dist;u32 id;bool wet,inside,idle;};
 for(float z:{0.f,63.f})for(float t:{0.f,1.f,64.7f,755.f}){
  cam.eye=lane(0,z,1.73f);cam.update(1.778f);
  vector<Visitor> people;
  shoppers(people,cam,t,quality);
  require(!people.empty(),"deserted street");
  int walking=0,vendors=0;
  for(auto& w:people){
   require(abs(length(w.d)-1.f)<.001f&&std::isfinite(w.phase),"malformed pedestrian");
   require(w.dist<=(quality?52.f:26.f),"pedestrian too far from the camera");
   if(w.idle){if(blocked(w.p))++vendors;continue;}
   ++walking;
   require(!blocked(w.p),"pedestrian in a pillar or counter");
  }
  require(walking>0,"no moving pedestrians");
  require(vendors>0,"no staffed stalls");
 }
 cam.eye=lane(0,240);cam.update(1.778f);
 vector<Visitor> people;
 shoppers(people,cam,0,quality);
 require(people.empty(),"shoppers on another street");
}
}
int main(){
 using namespace temple_street;
 db.init();
 int previous=0;
 for(int quality=0;quality<=3;quality++){
  int count=geometry(quality);
  require(count>=previous&&count>0,"unexpected level of detail");
  std::cout<<"Preset "<<quality<<"  "<<count<<" triangles\n";
  previous=count;
  pedestrians(quality);
 }
 for(float z=-9;z<52;z+=.15f)
  for(float x:{-5.51f,-1.27f,0.f,1.27f,5.51f})
   require(!blocked(lane(x,z)),"obstructed through route");
 for(float s:{-1.f,1.f}){
  require(blocked(db.floorPoint(gateway+across*(s*3.334f))),"missing column");
  for(float z:souvenirs::booths){
   require(blocked(souvenirs::lane(souvenirs::centerX(s),z)),"missing souvenir stand");
   require(!blocked(souvenirs::lane(-.63f+s,z)),"obstructed souvenir aisle");
  }
  for(float z:booths)require(blocked(lane(centerX(s,z),z)),"missing stall");
 }
 for(float z=-1;z<54;z+=.15f)
  for(float x:{-5.67f,-1.89f,-.63f,.63f,4.54f})
   require(!blocked(souvenirs::lane(x,z)),"obstructed souvenir through route");
}
