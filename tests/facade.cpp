// Standalone, no window or GL context required. See docs/facade.md.
#include "facade.hpp"
#include <iostream>

namespace {
void require(bool ok,const string& what){
 if(!ok)throw std::runtime_error(what);
}
template<class T> bool same(const vector<T>& a,const vector<T>& b){
 return a.size()==b.size()&&(a.empty()||std::memcmp(a.data(),b.data(),a.size()*sizeof(T))==0);
}
bool equalMesh(const Mesh& a,const Mesh& b){
 return same(a.v,b.v)&&same(a.idx,b.idx)&&same(a.transparent,b.transparent)&&same(a.boxes,b.boxes)&&same(a.lights,b.lights);
}
bool finite3(vec3 p){
 return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
void valid(const Mesh& m){
 for(const auto& v:m.v)require(finite3(v.pos)&&std::isfinite(v.uv.x+v.uv.y+v.emit),"non-finite vertex");
 for(u32 i:m.idx)require(i<m.v.size(),"invalid index");
 for(u32 i:m.transparent)require(i<m.v.size(),"invalid pane index");
 for(const auto& b:m.boxes){
  require(finite3(b.center)&&finite3(b.r)&&finite3(b.u)&&finite3(b.n),"non-finite box");
  require(length(b.r)>.0001f&&length(b.u)>.0001f&&length(b.n)>.0001f,"empty box");
 }
 for(const auto& l:m.lights)require(finite3(l.p)&&finite3(l.color)&&l.radius>0,"invalid light");
}
void trades(){
 using namespace retail;
 require(kindFor("旺角新之城|Mong Kok New Town Mall",7)==Lobby,"mall mapped to garments");
 require(kindFor("滙豐銀行|HSBC",3)==Bank,"bank mapped to jewellery");
 require(kindFor("華記燒味",5)==Roast,"roast counter missing");
 require(kindFor("CSL",7)==Mobile,"missing OSM trade index");
 require(kindFor("成記找換|Shing Kee Money Exchange",3)==Exchange,"wrong money exchange");
 require(readableLabel("東環１號住宅大樓|Block １")=="東環1號住宅大樓|Block 1","full width digits");
 require(readableLabel("ABC\u00a0HK")=="ABC HK","nonbreaking space");
 require(readableLabel("中國聯通 China Unicom")=="中國聯通|China Unicom","one-field bilingual observation");
 require(readableLabel("ABC|ABC")=="ABC","duplicate sign lines");
 require(readableLabel("高橋Outlet")=="高橋Outlet","mixed script brand name");
 for(const auto& family:families)for(const auto& trade:suffixes)for(const auto& suffix:trade){
  string label=string(family.zh)+suffix.zh+"|"+family.en+" "+suffix.en;
  require(readableLabel(label)==label,"unavailable fallback glyph in "+label);
 }
 std::set<string> names;
 for(int k=0;k<2000;k++){
  RNG rng(k);
  auto name=inventedShop(rng,k%9);
  require(readableLabel(name)==name,"missing synthetic glyph");
  names.insert(name);
 }
 require(names.size()>1100,"insufficient name variation");
 for(int k=0;k<Kinds;k++)for(int j=0;j<20;j++){
  float w=j%2==0?2.585f:6.42f,h=j%3==0?2.88f:4.91f;
  u32 id=hash32(k*71u+j);
  Mesh a,b,c;vec3 p(559,5,-156);vec3 axis=unit(vec3(2,0,-1));
  string name=k>8?"大廈|Arcade":"";
  store(a,p,axis,w,h,k,name,id,2,true);
  store(c,p,axis,w,h,k,name,id,1,true);
  store(b,p,axis,w,h,k,name,id,2,true);
  require(equalMesh(a,b),"changing LOD changed a store");
  require(!a.boxes.empty()&&!a.v.empty(),"empty retail bay");
  valid(a);valid(c);
 }
}
Feature testBlock(){
 auto v=db.blocks.load({3,-1});
 require(!v.empty(),"Mong Kok buildings not loaded");
 auto f=v.front();f.id=7182242;f.sub=0;f.a=5.1f;f.b=40.7f;f.flags=4;
 f.p={{549,4,-103},{571,4,-103},{571,4,-83},{549,4,-83}};
 f.name="";f.shops={{0,.16f,7,"Example"},{0,.17f,7,"美華|Example"},{0,.88f,3,"滙豐銀行|HSBC"}};
 return f;
}
void layoutChecks(){
 auto f=testBlock();Architecture t(f);
 require(t.floors>=9&&t.floors<=12,"implausible storey height");
 Edge e(f,0,t);
 require(e.shop,"observed edge lost");
 auto row=retail::layout(f,0,e,t);
 require(row.front().kind==retail::Bank&&row.back().name=="美華|Example","observation order or bilingual preference");
 for(const auto& a:row)require(a.name!="Example","duplicate entrance and shop");
 int cropped=0;
 for(int i=0;i<4;i++){
  Edge wall(f,i,t);
  if(wall.shop&&retail::run(f,i,wall,t).w<wall.w-.5f)cropped++;
 }
 require(cropped>0,"perpendicular shop interiors overlap");
 Mesh a,b,c;
 shell(a,f,t,false);shopRow(a,f,0,e,t,2);detailBays(a,f,0,e,t,2);
 shell(c,f,t,true);shopRow(c,f,0,e,t,1);detailBays(c,f,0,e,t,1);
 shell(b,f,t,false);shopRow(b,f,0,e,t,2);detailBays(b,f,0,e,t,2);
 require(equalMesh(a,b),"non-deterministic wall geometry");valid(a);valid(c);
 require(a.boxes.size()>c.boxes.size(),"no LOD reduction");
 f.sub=2;f.name="置地歷山|LANDMARK ALEXANDRA";f.b=16.2f;
 Architecture gallery(f);
 Edge front(f,0,gallery);
 require(gallery.gallery&&gallery.ac==0&&front.shop,"missing shopping centre frontage");
 auto tenants=retail::layout(f,0,retail::run(f,0,front,gallery),gallery);
 require(tenants.front().kind==retail::Bank&&tenants.back().name=="美華|Example","mall hid mapped tenant");
 for(const auto& tenant:tenants)require(!tenant.project,"street blade in luxury mall");
 Mesh d;shopRow(d,f,0,front,gallery,2);valid(d);
 // The shorter face of Alexandra House shares the longer shopping-podium
 // frontage. Its original OSM observation must remain in the merged row.
 const auto& index=frontage::overlaps();
 require(index.clips.count(frontage::Overlaps::key(1103125889,0)),"missing shared frontage");
 auto it=index.moved.find(frontage::Overlaps::key(1103117726,11));
 require(it!=index.moved.end()&&!it->second.empty(),"observation lost on merged frontage");
}
void scan(){
 size_t blocks=0,rows=0,slots=0,clipped=0,observed=0;
 std::set<string> synthetic;
 for(const auto& tile:db.blocks.index)for(const auto& f:db.blocks.load(tile.first)){
  ++blocks;if(f.sub>=10||f.sub==3)continue;
  Architecture t(f);
  for(int i=0;i<int(f.p.size());i++){
   Edge e(f,i,t);
   if(e.clipped)clipped++;
   if(!e.shop)continue;
   ++rows;
   auto run=retail::run(f,i,e,t);
   auto row=retail::layout(f,i,run,t);
   std::set<string> seen,mapped;
   for(const auto& s:f.shops)if(s.edge==i)mapped.insert(retail::readableLabel(s.name));
   if(e.transferred)for(const auto& s:*e.transferred)mapped.insert(retail::readableLabel(s.name));
   float end=0;
   for(auto& slot:row){
    ++slots;
    if(mapped.count(slot.name))++observed;
    else if(slot.kind!=retail::Lobby)synthetic.insert(slot.name);
    require(!slot.name.empty()&&retail::readableLabel(slot.name)==slot.name,"unreadable sign on "+to_string(f.id));
    require(seen.insert(slot.name).second,"duplicate shop in row on "+to_string(f.id));
    require(slot.w>2.5f&&abs(slot.x-.5f*slot.w-end)<.01f,"invalid frontage interval");
    require(slot.kind>=0&&slot.kind<retail::Kinds,"bad trade");
    end=slot.x+.5f*slot.w;
   }
   require(abs(end-run.w)<.01f,"row does not cover frontage");
  }
 }
 std::cout<<blocks<<" buildings, "<<clipped<<" shared edges, "<<rows<<" retail rows, "<<slots<<" units, "
          <<observed<<" mapped signs, "<<synthetic.size()<<" distinct fallback names\n";
}
} // namespace
int main(int argc,char** argv){
 try{
  db.init();trades();layoutChecks();
  if(argc>1&&string(argv[1])=="--scan")scan();
  std::cout<<"Facade checks passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
