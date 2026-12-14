#include "ultra_street.hpp"
#include <chrono>

namespace {
void require(bool ok,const char* reason){
 if(!ok)throw std::runtime_error(reason);
}
template<class T> bool same(const vector<T>& a,const vector<T>& b){
 return a.size()==b.size()&&(a.empty()||!std::memcmp(a.data(),b.data(),a.size()*sizeof(T)));
}
bool same(const Mesh& a,const Mesh& b){
 return same(a.boxes,b.boxes)&&same(a.v,b.v)&&same(a.idx,b.idx)&&same(a.transparent,b.transparent)&&same(a.lights,b.lights);
}
size_t triangles(const Mesh& m){
 return (m.idx.size()+m.transparent.size())/3+m.boxes.size()*12;
}
size_t bytes(const Mesh& m){
 return m.v.size()*sizeof(Vertex)+(m.idx.size()+m.transparent.size())*sizeof(u32)+m.boxes.size()*sizeof(Instance);
}
void valid(const Mesh& m){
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
 require(m.lights.empty(),"street furniture consumed a light slot");
}
void clearance(const retail::Shopfront& bay){
 auto check=[&](vec3 q,vec3 e){
  vec3 d=q-bay.p;
  float u=dot(bay.r,d)*bay.side,z=dot(bay.n,d);
  float reach=bay.type==retail::Fruit&&u<0&&d.y+e.y<.92f?.452f:.18f;
  if(abs(u)+e.x>bay.w*.5f-.144f||d.y-e.y<.048f||d.y+e.y>bay.opening||
     z+e.z>reach||z-e.z<-bay.depth||!(u+e.x<=-.012f||u-e.x>=1.30f)){
   std::cerr<<bay.type<<" "<<bay.id<<" w "<<bay.w<<" x "<<u<<" y "<<d.y<<" z "<<z<<" extents "<<e.x<<" "<<e.y<<" "<<e.z<<"\n";
   throw std::runtime_error("fitting crossed door, threshold, jamb or pavement");
  }
 };
 for(auto& v:bay.m.v)check(v.pos,vec3(0));
 for(auto& b:bay.m.boxes){
  auto half=[&](vec3 axis){return .5f*(abs(dot(axis,b.r))+abs(dot(axis,b.u))+abs(dot(axis,b.n)));};
  check(b.center,{half(bay.r),half(Y),half(bay.n)});
 }
}
void fittings(){
 using namespace retail;
 struct Example {int kind;string name;};
 const Example cases[]={{Fruit,"鮮果店"},{Diner,"茶餐廳"},{Diner,"美食居"},{Diner,"雲吞麵"},
  {Grocery,"士多"},{Pharmacy,"中西大藥房"},{Electronics,"數碼"},{Roast,"燒臘"},{Bakery,"餅家"},{General,"扭蛋"},{Fashion,"時裝"}};
 for(auto& item:cases){
  int made=0;size_t peak=0;
  for(int j=0;j<80;j++){
   u32 id=hash32(17*j+719);
   Mesh m;
   vec3 axis=unit(vec3(1,0,(j-19)*.072f));
   Shopfront bay(m,{1891.f,34.f,-4213.f},axis,2.57f+.077f*j,j%2?2.88f:5.08f,item.kind,item.name,id,2);
   bay.identify(true);bay.closed=false;
   ultra_street::dress(bay);valid(m);clearance(bay);
   if(triangles(m))++made;
   peak=max(peak,triangles(m));
   auto first=std::move(m);m=Mesh();
   ultra_street::dress(bay);
   require(same(m,first),"repeat changed geometry");
   m.clear();bay.closed=true;ultra_street::dress(bay);
   require(!triangles(m),"stock outside shutter");
   bay.closed=false;bay.keepInside(false);ultra_street::dress(bay);
   require(!triangles(m),"stock outside reserved bay");
  }
  std::cout<<item.name<<" "<<made<<" fitted, "<<peak<<" max triangles\n";
  require(made>0&&peak<7400,"empty or over-budget trade");
 }
}
struct Row{Feature f;int side;};
vector<Row> nearRows(vec3 eye){
 // Match the horizontal focus quantization and Ultra near radius in City.
 eye=round(eye/4.f)*4.f;
 vector<Row> rows;
 for(const auto& tile:db.blocks.index){
  if(dist(center(tile.first),eye)>280.f)continue;
  for(const auto& f:db.blocks.load(tile.first)){
   if(f.sub>=10||f.sub==3)continue;
   Architecture t(f);
   for(int i=0;i<int(f.p.size());i++){
    auto a=f.p[i],b=f.p[(i+1)%f.p.size()];
    if(dist(foot(eye,a,b),eye)>=43.f||dist(a,b)<1.9f)continue;
    Edge e(f,i,t);
    if(e.shop)rows.push_back({f,i});
   }
  }
 }
 return rows;
}
Mesh render(const Row& row){
 Mesh m;
 Architecture t(row.f);Edge e(row.f,row.side,t);
 ultraStreet(m,row.f,row.side,e,t);return m;
}
// Move an otherwise identical open stall onto the measured envelopes. This
// checks clearance even if the corresponding station tile has never loaded.
void reservations(){
 auto blocks=db.blocks.load({3,-1});
 require(!blocks.empty(),"Mong Kok tile missing");
 auto f=blocks.front();
 f.sub=0;f.id=7182242;f.flags=4;f.name.clear();f.shops={{0,.5f,retail::Fruit,"鮮果店"}};
 auto place=[&](vec3 p){
  p=at(p,0);
  f.a=db.ground(p);f.b=f.a+23.f;
  f.p={p+X*1.94f+Y*4.f,p-X*1.94f,p-X*1.94f-Z*7.f,p+X*1.94f-Z*7.f};
  return render({f,0});
 };
 int control=0;
 for(;control<16&&!triangles(place({550,0,-131}));control++)++f.id;
 require(control<16,"clear control never received stock");
 array<int,3> checked{};
 for(auto& [key,items]:frontage::transit().tiles){
  for(const auto& item:items){
   int group=item.flight?2:item.entrance?1:0;
   if(checked[group]>=12)continue;
   float ground=db.ground(item.c);
   if(item.low>ground+1.f||item.high<ground+1.f)continue;
   require(!triangles(place(item.c)),"occupied a reserved approach");
   ++checked[group];
  }
  if(*std::min_element(checked.begin(),checked.end())>=12)break;
 }
 for(auto count:checked)require(count>0,"approach class untested");
}
// Sweep the raw retail pack without a window or a GL context. Also sample
// aggregate residency on a 32 m grid to catch outliers on long podiums.
void scan(){
 size_t total=0,decorated=0,peakBytes=0,peakTriangles=0;
 std::map<Key,size_t> samples;
 Mesh m;
 for(const auto& tile:db.blocks.index)for(const auto& f:db.blocks.load(tile.first)){
  if(f.sub>=10||f.sub==3)continue;
  Architecture t(f);
  for(int i=0;i<int(f.p.size());i++){
   Edge e(f,i,t);if(!e.shop)continue;
   ++total;m.clear();
   ultraStreet(m,f,i,e,t);
   if(!triangles(m))continue;
   try{valid(m);}catch(const std::exception& ex){
    throw std::runtime_error("block "+to_string(f.id)+" edge "+to_string(i)+" "+ex.what());
   }
   ++decorated;peakBytes=max(peakBytes,bytes(m));peakTriangles=max(peakTriangles,triangles(m));
   auto lo=ivec2(floor((flat(min(e.a,e.b))-43.f)/32.f));
   auto hi=ivec2(ceil((flat(max(e.a,e.b))+43.f)/32.f));
   for(int x=lo.x;x<=hi.x;x++)for(int z=lo.y;z<=hi.y;z++){
    vec3 eye(x*32.f,0,z*32.f);
    if(dist(eye,foot(eye,e.a,e.b))<43.f)samples[{x,z}]+=bytes(m);
   }
  }
 }
 require(decorated>0,"no decorated retail rows");
 auto best=std::max_element(samples.begin(),samples.end(),[](auto& a,auto& b){return a.second<b.second;});
 std::cout<<decorated<<" of "<<total<<" retail rows fitted. Peak per row "<<peakBytes<<" bytes and "
          <<peakTriangles<<" triangles. Largest grid sample "<<best->second<<" bytes at "
          <<best->first.first*32<<" "<<best->first.second*32<<"\n";
}
void district(vec3 eye){
 seed=852;
 auto rows=nearRows(eye);
 size_t count=0,total=0,size=0,base=0;
 vector<Mesh> reference;
 for(const auto& row:rows){
  auto m=render(row);valid(m);
  Architecture t(row.f);Edge e(row.f,row.side,t);
  Mesh original;shopRow(original,row.f,row.side,e,t,2);
  base+=triangles(original);
  auto combined=original;
  ultraStreet(combined,row.f,row.side,e,t);
  require(same(original.lights,combined.lights),"stock modified shop lights");
  combined.lights.clear();valid(combined);
  require(triangles(combined)==triangles(original)+triangles(m),"stock failed to append");
  require(std::equal(original.v.begin(),original.v.end(),combined.v.begin(),
     [](const Vertex& a,const Vertex& b){return !std::memcmp(&a,&b,sizeof(Vertex));}),"stock modified an existing vertex");
  total+=triangles(m);size+=bytes(m);count+=triangles(m)>0;
  reference.push_back(std::move(m));
 }
 seed=83241;
 int changed=0;
 for(size_t j=0;j<rows.size();j++)changed+=!same(reference[j],render(rows[j]));
 seed=852;
 for(size_t j=rows.size();j>0;j--)require(same(reference[j-1],render(rows[j-1])),"streaming order changed stock");
 require(count&&changed,"missing district or no seed variation");
 require(size<4*1024*1024,"excessive near mesh");
 auto start=std::chrono::steady_clock::now();
 for(int pass=0;pass<8;pass++)for(auto& row:rows)render(row);
 auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/8;
 std::cout<<eye.x<<" "<<eye.z<<" rows "<<count<<"/"<<rows.size()<<", "<<total<<" added triangles vs "<<base
          <<" shop triangles, "<<size<<" bytes, "<<ms<<" ms per warm rebuild\n";
}
}
int main(int argc,char** argv){
 try{
  db.init();fittings();reservations();
  for(vec3 eye:{vec3(549.8f,0,-104),vec3(1462,0,4312),vec3(-210,0,-1290),vec3(891,0,4532)})district(eye);
  if(argc>1&&string(argv[1])=="--scan")scan();
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
