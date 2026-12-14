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
bool includesBox(const Mesh& mesh,const Instance& expected){
 return std::any_of(mesh.boxes.begin(),mesh.boxes.end(),[&](const Instance& box){
  return box.center==expected.center&&box.r==expected.r&&box.u==expected.u&&box.n==expected.n;
 });
}
void shopBounds(const Mesh& inset,float width,float height,float projection=0.f){
 auto within=[&](vec3 q,vec3 extent){
  require(q.z+extent.z<projection+.001f&&q.z-extent.z>=-1.731f,"furniture escaped shop depth");
  require(abs(q.x)+extent.x<=width*.5f+.001f,"trim crossed neighbour");
  require(q.y+extent.y<=height+.001f,"shop fitting crossed lintel");
 };
 for(auto& v:inset.v)within(v.pos,vec3(0));
 for(auto& box:inset.boxes)within(box.center,(abs(box.r)+abs(box.u)+abs(box.n))*.5f);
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
  Mesh inset;
  Shopfront shop(inset,{},X,w,h,k,name,id,2);
  shop.aged=j%2;shop.gallery=j%4<2;
  shop.keepInside(j%7==0);
  shop.build(true);
  shopBounds(inset,w,h);
  // An ordinary storefront may carry awnings or a roundel. Keep the
  // projecting hardware and gallery pilasters inside the tenant's width.
  Mesh outer;
  Shopfront street(outer,{},X,w,h,k,"美華|Example",id,2);
  street.aged=j%2;street.gallery=j%4<2;street.build(false);
  shopBounds(outer,w,h,street.gallery?.51f:1.78f);
 }
 pair<string,Dining> restaurants[]={
  {"萬福茶餐廳",Dining::Local},{"譚仔雲南米線",Dining::Noodles},{"Outback Steakhouse",Dining::Tables},
  {"Pacific Coffee",Dining::Coffee},{"麥當勞|McDonald's",Dining::Counter}
 };
 for(const auto& item:restaurants)for(int j=0;j<20;j++){
  Mesh inset;
  float w=2.4f+j*.244f,h=2.88f+.51f*(j%5);
  Shopfront shop(inset,{},X,w,h,j%2?Diner:Cafe,item.first,hash32(j),2);
  shop.identify(true);shop.closed=false;
  require(shop.meal==item.second,"incorrect menu for "+item.first);
  shop.keepInside(false);shop.build(true);valid(inset);shopBounds(inset,w,h);
 }
 require(diningStyle(Diner,"民記雲吞麵|Man Kee Wonton Noodles",false)==Dining::Noodles,"fallback menu contradicts sign");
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
void elevations(){
 auto f=testBlock();
 Architecture t(f);
 Edge e(f,0,t);
 Mesh far,near,economy,full;
 frontage::flats(far,e,t,e.podium,true);
 frontage::flats(near,e,t,e.podium,false);
 require(far.v.size()==4&&far.boxes.empty(),"distant apartment wall subdivided");
 for(int i=0;i<4;i++)require(near.v[i].uv==far.v[i].uv,"room grid changed on approach");
 vec2 grid=(far.v[1].uv-far.v[3].uv)*4.f;
 require(grid==vec2(frontage::modules(e,t),e.levels)&&far.v[0].uv.x>=64.f,"residential atlas phase");
 Mesh upper;
 float floorHeight=(e.top-e.podium)/e.levels;
 frontage::upperBay(upper,e,t,at(e.center,e.podium),e.w/frontage::modules(e,t),floorHeight,1,3,.43f,false);
 require(upper.v.size()>=4&&upper.v[3].uv==far.v[3].uv+vec2(.25f,0)&&
         upper.v[0].uv==far.v[0].uv+vec2(.25f,-.75f),"upper bay changed grid phase");
 valid(upper);
 shell(economy,f,t,false,true);shell(full,f,t,false);
 require(economy.boxes.size()<full.boxes.size()&&economy.v.size()<full.v.size(),"economy shell grew full trim");
 valid(far);valid(near);valid(economy);
 Mesh a,b,alternate;
 auto build=[&](Mesh& m){
  Architecture style(f);Edge face(f,0,style);
  shopRow(m,f,0,face,style,2);detailBays(m,f,0,face,style,2);
 };
 u32 original=seed;
 build(a);seed=182173;build(alternate);seed=original;build(b);
 require(!equalMesh(a,alternate)&&equalMesh(a,b),"seed did not restore frontage");
 // Exercise fanlight mounts and compact bays. A support must not extend
 // below the first residential floor into the fascia or pedestrian space.
 for(int i=1;i<=128;i++){
  Mesh m,medium;
  auto fit=[&](Mesh& mesh,int lod){
   frontage::fittedCasement(mesh,vec3(0),X,2.52f,2.48f,vec3(.75f),hash32(i),lod,1.f,false,.83f,.33f,chrome,
                             {i%2?.372f:0.f,true,true,true});
  };
  fit(m,2);fit(medium,1);valid(m);valid(medium);
  // Only the grille and fittings change at a detail boundary. The last
  // instance on the simpler casement is its compressor housing.
  const auto& chassis=medium.boxes.back();
  require(includesBox(m,chassis),"AC moved at LOD transition");
  for(auto& box:m.boxes){
   float bottom=box.center.y-(abs(box.r.y)+abs(box.u.y)+abs(box.n.y))*.5f;
   require(bottom>-.005f,"AC bracket crossed shop lintel");
  }
  Mesh services;
  int columns=2+i%13;
  frontage::cableRun(services,{},X,2.52f*columns,hash32(i),columns);
  valid(services);
  int wires=0;
  for(auto& box:services.boxes)if(length(box.r)<.03f){
   auto half=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
   require(box.center.y-half.y>.02f&&box.center.y+half.y<.28f,"cable caught a fascia or compressor shelf");
   ++wires;
  }
  require(wires>=10,"missing service wires");
  Mesh sign,coarse;
  retail::Shopfront(sign,vec3(0),X,4.f,3.8f,retail::Grocery,"美華|Example",hash32(i),2).fascia(true);
  retail::Shopfront(coarse,vec3(0),X,4.f,3.8f,retail::Grocery,"美華|Example",hash32(i),1).fascia(true);
  // The main tray and its mounting plate both survive the LOD transition.
  int solids=0;
  for(auto& plate:coarse.boxes)if(plate.center.y>3.81f){
   ++solids;
   require(includesBox(sign,plate),"projecting sign moved at LOD transition");
  }
  require(solids>=3,"missing sign supports");
 }
 // Glass shopping podiums have a separate band-and-mullion generator.
 // Even on a short level its first AC frame must clear the sign below.
 {
  Mesh podium;
  auto shortWall=e;shortWall.top=e.podium+2.55f;shortWall.levels=1;
  auto arcade=t;arcade.arcade=true;arcade.ac=1;arcade.spandrel=.29f;
  frontage::curtainWall(podium,f,shortWall,arcade,1,2);valid(podium);
  for(auto& box:podium.boxes){
   auto half=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
   require(box.center.y-half.y>=e.podium-.005f,"shopping podium crossed lintel");
  }
 }
 Mesh back;
 retail::recess(back,vec3(0),X,3.8f,2.7f,1.61f,{retail::Diner,12,23,409,404},vec3(1));
 valid(back);
 require(back.idx.size()==30,"missing stock room returns");
 for(auto& v:back.v){
  require(v.uv.x>.6666f&&v.uv.x<1&&v.uv.y>.3333f&&v.uv.y<.6667f,"shop image crossed atlas cell");
  require(v.pos.z<-.9f&&v.pos.z>=-1.62f,"stock room escaped recess");
 }
 // These limits are also used by the clearance query in shopRow. Include
 // the hatch, tie rods, lettering on both faces and the short roof case.
 for(int j=0;j<128;j++){
  Mesh blade;
  float height=1.17f+(j%17)*.337f;
  retail::mountedBlade(blade,vec3(0),X,j%2?"大藥房":"Restaurant",SignColors{0x232323,0xffeded},
                        hash32(j),height,1.174f,true,true,false);
  require(!blade.v.empty()&&!blade.boxes.empty(),"missing mounted blade");
  shopBounds(blade,.39f,height,4.28f);
  valid(blade);
 }
}
void serviceDetails(){
 auto check=[&](const Mesh&m,float width,float height){
  valid(m);
  require(m.lights.empty(),"service wall created street light");
  auto bounds=[&](vec3 p,vec3 half){
   require(p.y+half.y<=height+.003f&&abs(p.x)+half.x<=width*.5f+.003f,"fitting outside side street bay");
   require(p.z+half.z<(p.y-half.y<2.15f?.18f:.46f),"service hardware escaped pedestrian skin");
  };
  for(auto&v:m.v){
   bounds(v.pos,{});
   require(v.emit==0,"self-lit rear wall");
  }
  for(auto&b:m.boxes)bounds(b.center,(abs(b.r)+abs(b.u)+abs(b.n))*.5f);
  for(size_t i=0;i<m.idx.size();i+=3){
   auto p=m.v[m.idx[i]].pos;
   auto area=cross(m.v[m.idx[i+1]].pos-p,m.v[m.idx[i+2]].pos-p);
   require(len2(area)>1.e-16f,"degenerate shutter or vent");
  }
  return m.idx.size()/3+12*m.boxes.size();
 };
 // These notices are read at walking distance. Do not silently substitute
 // '?' for a Traditional Chinese glyph when regenerating the local atlas.
 for(auto code:utf8("貨物出入請勿泊車消防入水掣今日休息大廈通告送貨時間水錶私人地方通告告示電器維修裝修工程專業清潔冷氣安裝紙皮回收"))
  require(db.glyphs.count(code),"missing lane lettering");
 for(u32 id=0;id<96;id++)for(float w:{1.427f,2.748f,7.316f}){
  Mesh first,second;
  float h=id%3?2.632f:3.721f;
  auto draw=[&](Mesh&m){frontage::lane::Fittings(m,{},X).compact(w,h,id,id%2==0);};
  draw(first);draw(second);
  require(equalMesh(first,second),"changed lane fittings on re-entry");
  auto count=check(first,w,h);
  require(count>100&&count<(w>4.f?660u:520u),"compact lane geometry budget");
 }
 for(float w:{2.25f,4.382f})for(float h:{2.23f,3.54f})for(bool loading:{false,true}){
  Mesh low,high,again;
  auto draw=[&](Mesh&m,bool fine){frontage::Roller(m,{},X).build(w,h,887,0xa59c84,fine,loading);};
  draw(high,true);draw(low,false);draw(again,true);
  require(equalMesh(high,again),"shutter shape changed across quality levels");
  auto a=check(low,w+.014f,h),b=check(high,w+.014f,h);
  require(a<72&&b>240&&b<780,"roller detail budget");
 }
 // Exercise every slat decoration, including the pressure strokes and
 // stencils. Check printed lettering, fold endpoints and the tracks at once.
 for(u32 id=0;id<48;id++)for(bool loading:{false,true}){
  Mesh m;
  frontage::Roller(m,{},X).build(2.251f,3.54f,id,0x899487,true,loading);
  require(check(m,2.265f,3.54f)<780,"paint exceeded the curtain budget");
 }
 for(bool detailed:{false,true}){
  Mesh m;
  frontage::Service side(m,{},X);
  side.door(-1.542f,1.836f,3.45f,321,detailed,true);
  side.cabinet(.21f,3.24f,detailed,420);
  side.vent(1.672f,1.836f,.059f,1.763f,1.276f,vec3(.59f),detailed);
  side.riser(2.84f,3.35f,detailed,325);
  auto count=check(m,6.f,3.45f);
  require(count<(detailed?1120u:310u),"utility wall detail budget");
 }
 // Short returns visible beside two pedestrian passages in Mong Kok
 // and Tsim Sha Tsui. In Fast or at a distance the bare shell suffices.
 int returns=0;
 for(auto k:{Key{3,-1},Key{4,14},Key{4,15}})for(auto&f:highways::streetBlocks(k)){
  if(f.id!=1108235067u&&f.id!=1108244085u)continue;
  Architecture t(f);
  int i=f.id==1108235067u?0:6;
  Edge e(f,i,t);
  require(!e.shop&&!e.cls&&e.w<3.19f&&e.w>=1.9f,"unexpected lane return");
  Mesh now,fast,away,again;
  detailBays(now,f,i,e,t,2);
  detailBays(fast,f,i,e,t,2,true);
  detailBays(away,f,i,e,t,1);
  detailBays(again,f,i,e,t,2);
  require(equalMesh(now,again),"return changed after switching levels");
  require(now.idx.size()>fast.idx.size()&&now.idx.size()>away.idx.size(),"undressed pedestrian lane");
  require(now.lights.empty(),"unexpected lamp on a narrow return");
  ++returns;
 }
 require(returns==2,"missing surveyed pedestrian returns");
 // Blank surveyed walls in two different blocks. At a shared party wall,
 // another building's frontage has priority over hypothetical utilities.
 int fitted=0;
 for(auto k:{Key{3,-1},Key{11,27}})for(auto&f:highways::streetBlocks(k)){
  if(f.id!=1108234219u&&f.id!=1103127659u)continue;
  Architecture t(f);
  Edge e(f,f.id==1108234219u?2:3,t);
  Mesh wall;
  auto build=[&](u32 owner){frontage::serviceWall(wall,at(e.center,e.g),e.r,e.w,e.podium,
                                               t.paint,owner,e.id,t.old,true);};
  build(f.id);
  if(wall.boxes.empty())continue;
  ++fitted;valid(wall);
  for(auto&v:wall.v){
   auto delta=v.pos-e.center;
   require(abs(dot(delta,e.r))<e.w*.5f,"utility across party line");
   require(dot(delta,e.n)<(v.pos.y<e.g+2.15f?.18f:.46f),"utility obstructs alley");
  }
  wall.clear();build(f.id+1u);
  require(wall.boxes.empty()&&wall.v.empty(),"decorated a coincident wall twice");
 }
 require(fitted>0,"empty service walls");
}

void clearance(){
 const auto& zones=frontage::transit();
 size_t entries=0,stops=0,flights=0;
 for(int id=0;id<int(db.stations.size());id++){
  Metro metro;metro.load(id,false);
  for(auto& t:metro.doorways){
   require(zones.hit(t.p,t.r,.2f,-.1f,.1f,1.f,true),"unprotected station door");
   Mesh rear;
   frontage::serviceWall(rear,t.p,t.r,6.f,t.p.y+3.611f,vec3(.43f),53,17,true,true);
   frontage::serviceWall(rear,t.p,t.r,2.24f,t.p.y+3.611f,vec3(.43f),53,17,true,true);
   require(rear.v.empty()&&rear.boxes.empty(),"fitted hardware in the station landing");
   require(zones.hit(t.outer(),t.r,.2f,-.1f,.1f,1.f,true),"unprotected landing");
   for(float s:{-.5f,.5f}){
    auto corner=t.outer()+t.r*(s*t.width);
    require(zones.hit(corner,t.r,.1f,-.05f,.05f,1.f,true),"unprotected landing shoulder");
   }
   if(!t.walkway){
    auto forecourt=t.outer()+t.n*(t.front()-t.run-.12f);
    require(zones.hit(forecourt,t.r,.1f,-.05f,.05f,1.f),"unprotected station approach");
   }
   ++entries;
  }
 }
 for(const auto& item:db.stops.index)for(const auto& stop:db.stops.load(item.first)){
  auto p=db.floorPoint(stop.p.at(0));
  require(zones.hit(p,X,.1f,-.1f,.1f,1.f),"unprotected stop");
  ++stops;
 }
 for(const auto& item:db.structures.index)for(const auto& f:db.structures.load(item.first)){
  if(f.sub!=8&&f.sub!=12)continue;
  for(size_t j=1;j<f.p.size();j++){
   auto a=f.p[j-1],b=f.p[j];
   if(dist(a,b)<.05f||abs(a.y-b.y)<=.25f)continue;
   if(min(abs(a.y-db.ground(a)),abs(b.y-db.ground(b)))>1.65f)continue;
   for(auto end:{a,b})require(zones.stair(end,X,.2f,1.f),"unprotected public flight");
   ++flights;
  }
 }
 require(entries&&stops&&flights,"empty transit index");
 std::cout<<entries<<" portals, "<<flights<<" public flights and "<<stops<<" stop flags checked\n";
}
void scan(){
 size_t blocks=0,rows=0,slots=0,clipped=0,observed=0,touched=0,retained=0,stairs=0;
 bool plaza=false;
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
   if(f.id==1103126784u&&i==0){
    // At Causeway Bay Plaza 1 a separate public staircase rises beside
    // station exit B. Its final steps pass behind the normal shop backing.
    auto pockets=frontage::transit().landings(at(run.center,e.g-.5f),e.r,run.w,e.podium-e.g+.5f);
    require(std::any_of(pockets.begin(),pockets.end(),[](auto& q){
     return q.depth>4.f&&q.right-q.left>=2.25f&&abs(q.landing-4.95f)<.03f;
    }),"Causeway Bay staircase meets solid wall");
    Mesh plazaWall;shell(plazaWall,f,t,false);shopRow(plazaWall,f,i,e,t,2);valid(plazaWall);
    plaza=true;
   }
   std::set<string> seen,mapped;
   for(const auto& s:f.shops)if(s.edge==i)mapped.insert(retail::readableLabel(s.name));
   if(e.transferred)for(const auto& s:*e.transferred)mapped.insert(retail::readableLabel(s.name));
   if(!mapped.empty()){
    u32 original=seed;
    seed=982675;
    Architecture alternate(f);
    Edge edge(f,i,alternate);
    auto other=retail::run(f,i,edge,alternate);
    auto slots2=retail::layout(f,i,other,alternate);
    seed=original;
    require(edge.shop&&run.a==other.a&&run.b==other.b,"seed changed a mapped corner return");
    for(auto& slot:row)if(mapped.count(slot.name)){
     require(std::any_of(slots2.begin(),slots2.end(),[&](const retail::Slot& item){
      return slot.name==item.name&&slot.kind==item.kind&&slot.x==item.x&&slot.w==item.w;
     }),"seed changed mapped tenant "+slot.name);
    }
   }
   float end=0;
   for(auto& slot:row){
    ++slots;
    vec3 p=db.floorPoint(run.b+run.r*slot.x,.132f);
    float h=clamp(e.podium-p.y,2.88f,5.08f);
    p.y=min(p.y,e.podium-h);
    const auto& zones=frontage::transit();
    auto span=zones.frontageSpan(p,e.r,slot.w,h);
    require(span.second>=0&&2.f*abs(span.first)+span.second<=slot.w+.001f,"clipping moved business outside slot");
    if(span.second<slot.w-.001f){
     ++touched;
     if(zones.stair(p,e.r,slot.w,h))++stairs;
     if(span.second>=2.4f){
      ++retained;
      require(!zones.hit(p+e.r*span.first,e.r,span.second,-1.73f,.23f,h,true),"partial shop crosses public entry");
     }
    }
    if(mapped.count(slot.name)){
     // Stress every mapped sign and trade as a fully fitted, open shop
     // against the same tight depth limits used alongside bus stops.
     ++observed;
     Mesh inset;
     float w=span.second>=2.4f?span.second:slot.w;
     retail::Shopfront shop(inset,{},X,w,h,slot.kind,slot.name,slot.id,2);
     shop.identify(true);shop.closed=false;shop.aged=t.old;shop.gallery=t.gallery;
     shop.keepInside(false);shop.build(true);
     shopBounds(inset,w,h);
    }else if(slot.kind!=retail::Lobby)synthetic.insert(slot.name);
    require(!slot.name.empty()&&retail::readableLabel(slot.name)==slot.name,"unreadable sign on "+to_string(f.id));
    require(seen.insert(slot.name).second,"duplicate shop in row on "+to_string(f.id));
    require(slot.w>2.5f&&abs(slot.x-.5f*slot.w-end)<.01f,"invalid frontage interval");
    require(slot.kind>=0&&slot.kind<retail::Kinds,"bad trade");
    end=slot.x+.5f*slot.w;
   }
   require(abs(end-run.w)<.01f,"row does not cover frontage");
  }
 }
 require(plaza&&stairs,"Causeway Bay public passage missing");
 std::cout<<retained<<" trimmed shops from "<<touched<<" entrance overlaps, including "<<stairs<<" with public stairs\n";
 std::cout<<blocks<<" buildings, "<<clipped<<" shared edges, "<<rows<<" retail rows, "<<slots<<" units, "
          <<observed<<" mapped signs, "<<synthetic.size()<<" distinct fallback names\n";
}
} // namespace
int main(int argc,char** argv){
 try{
  db.init();trades();layoutChecks();elevations();serviceDetails();
  if(argc>1&&string(argv[1])=="--scan"){clearance();scan();}
  std::cout<<"Facade checks passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
