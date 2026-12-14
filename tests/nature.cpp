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
   if(v.color>>24==nature::foliage){
    require(v.uv.x>=0&&v.uv.x<1&&v.uv.y>=0&&v.uv.y<.75f,"Bad cutout UV");
    int cell=int(v.uv.x*4)+4*int(v.uv.y*4);
    require(cell!=7,"Foliage overlaps the ground canopy tile");
   }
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
void checkAtlas(){
 int w=0,h=0,n=0;
 std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> atlas(
  stbi_load("data/nature.jpg",&w,&h,&n,3),stbi_image_free);
 auto pixels=atlas.get();
 require(pixels&&n==3&&w==2048&&h==2048,"Missing RGB nature atlas");
 for(int cell=0;cell<12;cell++){
  int count=0;bool rooted=false;
  for(int z=0;z<512;z++)for(int x=0;x<512;x++){
   size_t offset=((cell/4*512+z)*w+cell%4*512+x)*3;
   if(pixels[offset+2]>=90){
    count++;
    if(z>493&&abs(x-256)<9)rooted=true;
   }
  }
  if(cell==7)require(count<512*512/50,"Canopy tile contains cutout blue");
  else require(count>512*512/10&&rooted,"Empty or off-axis foliage cell");
 }
}

void checkTrees(){
 vec3 p=db.floorPoint({4284.4f,0,4163.3f});
 for(u32 id=1;id<=64;id++){
  nature::Tree t(p,id,6.f+float(id%11));
  // Include narrow park trees, broad specimens and high street forks.
  if(id%3==0)t.width=3.5f;
  if(id%5==0)t.width=t.h*1.41f;
  if(id%7==0)t.fork=p+Y*t.h*.64f;
  for(int lod=0;lod<4;lod++){
   Mesh m;t.crown(m,lod);
   if(lod>=2){
    // Exercise both the open hillside and the ordinary branching path.
    t.opening=id%2?X:vec3(0);
    t.detail(m,lod==3);
   }
   Stats stats;stats.validate(m);
   require(stats.triangles<=(lod<2?8u:lod==2?88u:256u),"Unexpected tree geometry cost");
   vec3 lo(1e6f),hi(-1e6f);
   for(auto&v:m.v){
    if(v.color>>24!=nature::foliage)continue;
    int cell=int(v.uv.x*4)+4*int(v.uv.y*4);
    require(cell<7,"Tree UV in a non-branch cell");
    vec3 n=vec3(unpackSnorm4x8(v.normal));
    require(dot(n,n)>.005f,"Invalid crown normal");
    lo=min(lo,v.pos-p);hi=max(hi,v.pos-p);
   }
   require(hi.y>t.h*.78f&&hi.y<t.h*1.36f,"Crown outside the tree envelope");
   if(lod){
    require(hi.x-lo.x>.33f*t.width&&hi.z-lo.z>.33f*t.width,"Narrow tree crown");
    vec3 a=m.v[0].pos,normal=unit(cross(m.v[1].pos-a,m.v[2].pos-a));
    float depth=0;
    for(const auto&v:m.v)if(v.color>>24==nature::foliage)
     depth=max(depth,abs(dot(normal,v.pos-a)));
    require(depth>.12f*t.width,"Coplanar woodland crown");
   }
  }
 }
}
void checkGround(){
 // Test both halves of a DTM cell and shared grid vertices, including
 // negative coordinates on the Lugard Road side of the harbour.
 for(vec3 p:{vec3(4284.4f,0,4163.3f),vec3(-1833.3f,0,4522.2f)}){
  Mesh ground;Surface::terrain(ground,key(p),false,2);
  for(auto&v:ground.v)require(nature::groundNormal(v.pos)==v.normal,"DTM normal seam");
  for(size_t i=0;i<ground.idx.size();i+=3){
   vec3 center(0),expected(0);
   for(size_t j=0;j<3;j++){
    const auto&v=ground.v[ground.idx[i+j]];
    center+=v.pos;expected+=vec3(unpackSnorm4x8(v.normal));
   }
   vec3 n=vec3(unpackSnorm4x8(nature::groundNormal(center/3.f)));
   require(length(n-expected/3.f)<.018f,"Path normal misses the terrain plane");
  }
 }
}
void checkFork(){
 // The two dirt tracks meet at Lo Fung Au. Their eroded edges need
 // to sit below the middle of the tread and above the DTM surface.
 bool shoulder=false,centre=false;
 for(auto&f:db.streets.load({21,25}))if(f.k==2&&f.id==895736951u){
  Mesh path;Groups fixtures;
  require(natureRoad(path,fixtures,f,1),"Missing Lo Fung Au trail");
  for(auto&v:path.v){
   require(v.color>>24==nature::trail,"Unexpected fork material");
   float lift=v.pos.y-db.ground(v.pos);
   require(lift>.014f&&lift<.05f,"Detached trail");
   if(abs(v.uv.x)>.95f&&lift<.025f)shoulder=true;
   if(abs(v.uv.x)<.01f&&lift>.04f)centre=true;
  }
 }
 require(shoulder&&centre,"Missing graded trail junction");
}
void verifyPack(){
 auto&data=nature::habitat();
 require(data.ways.at(776756376)==3,"Lugard Road missing");
 require(data.ways.at(123533051)==1,"Summit access path missing");
 require(data.routeIds.size()==data.routes.size()&&std::is_sorted(data.routeIds.begin(),data.routeIds.end()),
         "Invalid route index");
 array<int,4> count{};
 for(auto id:data.routeIds){
  auto mask=data.route(id);
  for(int i=0;i<4;i++)if(mask&(1<<i))count[i]++;
 }
 require(count[0]>=210&&count[1]>=197&&count[2]>=277&&count[3]>=133,"Missing long-distance route stages");
 require(data.route(30256309)==5&&data.route(25373204)==6,"Lost shared trail membership");
 require(data.path(184728033)==2&&data.path(776756376)==3,"Lost paved track or contour path");
 require(data.route(1191713168)==4&&data.path(1191713168)==0,"Reclassified covered sidewalk");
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
  t->hiking.load(a,2,[](const nature::HillRun&,const nature::HillFlight*){});
  t->buildings=db.blocks.load(a);
  t->buildings.erase(std::remove_if(t->buildings.begin(),t->buildings.end(),natureOpenBay),t->buildings.end());
  t->bridges.edges=db.structures.load(a);
  t->roads=db.streets.load(a);
  // Match Tile::init's mutable road dispatch before the walking test.
  for(auto&f:t->roads)if(f.k==2&&(f.flags&2048)){
   Mesh ground;Groups fixtures;
   bool handled=natureRoad(ground,fixtures,f,1);
   if(f.id==776756376u)require(handled&&!(f.flags&2048)&&(f.flags&32),"Stale viaduct profile");
   else require(f.flags&2048,"Changed unrelated road profile");
  }
  city.tiles.emplace(a,std::move(t));
 }
}
void cecilStair(City&city){
 // Follow both arms of the same stair, including its right-angle turn,
 // from ordinary hillside ground back onto the trail in both directions.
 auto raw=nature::habitat().pack.decode({26,25});Reader r(raw);
 array<u8,1089> mask;r.bytes(mask.data(),mask.size());
 vector<vec3> path;
 while(r.more()){
  Feature f(r);
  if(f.sub==1&&f.id==148900162)path=f.p;
 }
 require(path.size()==3,"Missing Sir Cecil stair");
 auto start=path.front()-unit(horiz(path[1]-path[0]));
 auto end=path.back()+unit(horiz(path[2]-path[1]))*.55f;
 path.insert(path.begin(),start);path.push_back(end);
 load(city,start);
 int contacts=0;float worst=0;
 for(int direction=0;direction<2;direction++){
  Walker w;w.place(city.surfacePoint(path.front()),0);
  float first=w.p.y;
  for(size_t i=1;i<path.size();i++){
   auto a=path[i-1],b=path[i];int n=int(ceil(dist(a,b)/.05f));
   for(int j=1;j<=n;j++){
    float previous=w.p.y;
    auto p=mix(a,b,float(j)/n);
    require(w.move(city,horiz(p-w.p))&&w.mode==-1,"Blocked stair or landing");
    require(abs(w.p.y-city.surfaceHeight(p))<.002f,"Lost trail contact");
    if(w.p.y>db.ground(w.p)+.05f)contacts++;
    worst=max(worst,abs(w.p.y-previous));
   }
  }
  require(abs(w.p.y-first)>15,"Lost measured stair rise");
  std::reverse(path.begin(),path.end());
 }
 std::cout<<contacts<<" tread contacts on Sir Cecil's Ride, largest step "<<worst<<" m\n";
 require(contacts>1700&&worst<.37f,"Stair support gap");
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
   total+=dist(a,b);
   if(it->id==776756376){
    require(abs(walker.p.y-db.ground(walker.p))<.15f,"Floating over Lugard Road");
    viaduct+=dist(a,b);
   }
  }
  pieces.erase(it);
 }
 require(total>3470&&viaduct>302&&dist(walker.p,start)<8,"Incomplete Peak circuit");
 std::cout<<"Lugard and Harlech roads "<<total<<" m including "<<viaduct<<" m on viaduct 776756376\n";
}
}
int main(){
 db.init();verifyPack();checkAtlas();checkTrees();checkGround();checkFork();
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
 cecilStair(city);summitRoute(city);peakRoute(city);
 for(Key k:{Key{20,25},Key{26,26},Key{-12,28},Key{-9,33},Key{-10,33},Key{-1,-1}}){
  auto reference=generate(k,2);auto far=generate(k,0);auto mid=generate(k,1);
  require(reference.hash==generate(k,2).hash,"Reordered generation changed output");
  std::cout<<k.first<<","<<k.second<<" triangles LOD0/1/2 "<<far.triangles<<"/"
           <<mid.triangles<<"/"<<reference.triangles<<", "<<reference.bytes/1024<<" KiB near\n";
 }
 auto a=generate({26,26},2);seed+=1;require(a.hash!=generate({26,26},2).hash,"Seed did not vary");
}
