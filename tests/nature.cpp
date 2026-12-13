// CPU-only regression test for the integrated terrain.hpp and city.hpp.
// Build and run from the project root (commands in docs/nature.md).
#include "navigation.hpp"
#include <iomanip>
namespace {
void require(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}
struct Stats{
 uint64_t hash=14695981039346656037ull;
 size_t triangles=0,bytes=0;
 void add(const void*data,size_t size){
  auto p=static_cast<const unsigned char*>(data);
  for(size_t i=0;i<size;i++){hash^=p[i];hash*=1099511628211ull;}
  bytes+=size;
 }
 void validate(const Mesh&m){
  require(m.idx.size()%3==0,"Invalid triangle count");
  for(auto index:m.idx)require(index<m.v.size(),"Mesh index out of bounds");
  for(const auto&v:m.v){
   require(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y+v.emit),"Nonfinite vertex");
   if(v.color>>24==nature::foliage)
    require(v.uv.x>=0&&v.uv.x<=1&&v.uv.y>=0&&v.uv.y<.75f,"Bad cutout UV");
  }
  for(const auto&b:m.boxes){
   require(std::isfinite(len2(b.center)+len2(b.r)+len2(b.u)+len2(b.n)),"Nonfinite instance");
  }
  triangles+=m.idx.size()/3+m.boxes.size()*12;
  add(m.idx.data(),m.idx.size()*sizeof(u32));
  add(m.v.data(),m.v.size()*sizeof(Vertex));
  add(m.boxes.data(),m.boxes.size()*sizeof(Instance));
 }
};
Stats generate(Key k,int lod){
 Mesh m;Groups props;Stats stats;
 Surface::terrain(m,k,false,lod);
 if(lod)for(auto&f:db.streets.load(k))if(f.k==2)natureRoad(m,props,f,lod);
 natureTile(m,props,k,lod);
 stats.validate(m);
 for(const auto&item:props.parts)stats.validate(item.second.m);
 return stats;
}
void verifyPack(){
 auto&data=nature::habitat();
 require(data.ways.at(776756376)==3,"Lugard Road missing");
 require(data.ways.at(123533051)==1,"Summit access path missing");
 size_t markers=0,steps=0,trees=0;
 for(const auto&[k,dir]:data.pack.index){
  if(k.first==-32768)continue;
  auto raw=data.pack.decode(k);Reader r(raw);
  array<u8,1089> mask;r.bytes(mask.data(),mask.size());
  for(u8 b:mask){
   require((b&7)<=4&&b<24,"Invalid habitat");
   if(b==1)trees++;
  }
  while(r.more()){
   Feature f(r);
   require(f.k==6&&f.sub>=1&&f.sub<=5&&!f.p.empty(),"Bad trail feature");
   if(f.sub==1){steps++;require(f.p.size()>1&&f.a>0,"Invalid steps");}
   if(f.sub==4)markers++;
  }
 }
 require(steps>1000&&markers>100&&trees>100000,"Missing map coverage");
 std::cout<<data.ways.size()<<" classified ways, "<<steps<<" stair sections, "<<markers<<" trail posts\n";
}
void load(City&city,vec3 p){
 Key k=key(p);
 for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
  Key a{k.first+i,k.second+j};
  if(city.tiles.count(a))continue;
  auto t=std::make_unique<Tile>();t->k=a;t->lod=2;
  t->buildings=db.blocks.load(a);
  t->buildings.erase(std::remove_if(t->buildings.begin(),t->buildings.end(),natureOpenBay),t->buildings.end());
  t->bridges.edges=db.structures.load(a);
  city.tiles.emplace(a,std::move(t));
 }
}
void spawn(City&city,float x,float z){
 vec3 p=db.floorPoint({x,0,z});load(city,p);
 Walker w;w.place(p,0);
 require(!w.insideBuilding(city,p),"Spawn inside building");
 for(int i=0;i<8;i++){
  w.place(p,0);
  for(int j=0;j<4;j++)require(w.move(city,forward(i*PI*.25f)*.16f),"Blocked spawn");
 }
 std::cout<<"Walkable "<<p.x<<" "<<p.y<<" "<<p.z<<"\n";
}
void summitRoute(City&city){
 // Follow the connected edges in the street pack, never a straight line
 // between POIs. The final two adjacent ways meet on the south summit loop.
 vector<vec3> path;
 auto append=[&](Key k,u32 id,int from,int to){
  for(const auto&f:db.streets.load(k))if(f.k==2&&f.id==id){
   if(!path.empty())require(dist(path.back(),f.p.at(from))<.01f,"Disconnected summit route");
   for(int i=from;;i+=from<to?1:-1){
    path.push_back(f.p.at(i));if(i==to)break;
   }
   return;
  }
  throw std::runtime_error("Missing summit way");
 };
 append({21,25},895736951,2,0);
 append({20,25},123533051,5,0);
 append({20,25},105734898,0,3);
 append({20,25},123533052,0,1);
 Walker w;w.place(db.floorPoint(path.front()),0);
 float total=0;
 for(size_t i=1;i<path.size();i++){
  vec3 a=path[i-1],b=path[i];
  int steps=1+int(dist(a,b)/.16f);
  for(int j=1;j<=steps;j++)
   require(w.move(city,horiz(mix(a,b,float(j)/steps)-w.p)),"Summit route blocked");
  total+=dist(a,b);
 }
 require(total>120&&dist(w.p,{3335.95f,0,4064.67f})<.03f,"Summit route incomplete");
 std::cout<<"Lo Fung Au to summit "<<total<<" m\n";
}
void peakRoute(City&city){
 // Follow the way cuts in order through Lugard Road and back along Harlech.
 // The western Harlech branch to Hatton Road is outside this circuit.
 vector<Feature> pieces;
 for(int x=-18;x<=-9;x++)for(int z=27;z<=34;z++){
  for(auto&f:db.streets.load({x,z})){
   const auto&ways=nature::habitat().ways;auto it=ways.find(f.id);
   if(f.k==2&&it!=ways.end()&&it->second==3&&f.id!=155738201)pieces.push_back(f);
  }
 }
 vec3 start(-1550.24646f,0,5287.52734f);
 Walker walker;walker.place(db.floorPoint(start),0);
 float total=0,viaduct=0;
 while(!pieces.empty()){
  auto it=std::find_if(pieces.begin(),pieces.end(),[&](const auto&f){return dist(f.p.front(),walker.p)<.02f;});
  require(it!=pieces.end(),"Broken Lugard or Harlech Road");
  auto&line=it->p;
  for(size_t j=1;j<line.size();j++){
   vec3 a=line[j-1],b=line[j];load(city,b);
   int n=1+int(dist(a,b)/.19f);
   for(int i=1;i<=n;i++){
    vec3 step=horiz(mix(a,b,float(i)/n)-walker.p);
    if(!walker.move(city,step)){
     std::cerr<<"Blocked at "<<walker.p.x<<", "<<walker.p.z<<" on OSM "<<it->id<<" after "<<total<<" m\n";
     throw std::runtime_error("Obstructed Peak circuit");
    }
   }
   total+=dist(a,b);if(it->id==776756376)viaduct+=dist(a,b);
  }
  pieces.erase(it);
 }
 require(total>3470&&viaduct>302&&dist(walker.p,start)<8,"Incomplete Peak circuit");
 std::cout<<"Lugard and Harlech roads "<<total<<" m including "<<viaduct<<" m on viaduct 776756376\n";
}
}
int main(){
 db.init();verifyPack();
 City city;
 std::cout<<std::fixed<<std::setprecision(3);
 spawn(city,3335.9f,4064.7f);spawn(city,3329,4064.9f);
 spawn(city,3397.8f,4149.3f);spawn(city,4284.4f,4163.3f);
 spawn(city,-1832.4f,4522.1f);spawn(city,-1826.3f,4538.4f);
 spawn(city,-1553.7f,5282.9f);spawn(city,-1422,5317.62f);
 spawn(city,-1833.7f,4522.88f);spawn(city,-1555.12f,5281.15f);
 spawn(city,3397.4f,4151.75f);spawn(city,3383.2f,4115.8f);
 spawn(city,4287.3f,4156.7f);spawn(city,-1695.5f,4631.5f);
 spawn(city,3334.8f,4063.8f);spawn(city,-1826.28f,4536.86f);
 spawn(city,-1425,5328);spawn(city,-1526,5323);
 spawn(city,3395.35f,4151.81f);spawn(city,3396.61f,4154.9f);
 spawn(city,3340.88f,4069.72f);spawn(city,-1557.7f,5282.5f);
 summitRoute(city);peakRoute(city);
 for(Key k:{Key{20,25},Key{26,26},Key{-12,28},Key{-9,33},Key{-10,33},Key{-1,-1}}){
  auto reference=generate(k,2);auto far=generate(k,0);auto mid=generate(k,1);
  require(reference.hash==generate(k,2).hash,"Reordered generation changed output");
  std::cout<<k.first<<","<<k.second<<" triangles LOD0/1/2 "<<far.triangles<<"/"
           <<mid.triangles<<"/"<<reference.triangles<<", "<<reference.bytes/1024<<" KiB near\n";
 }
 auto a=generate({26,26},2);seed+=1;require(a.hash!=generate({26,26},2).hash,"Seed did not vary");
}
