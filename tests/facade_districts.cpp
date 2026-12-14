#include "facade.hpp"
#include "skyline.hpp"

namespace {
void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

Feature building(vec2 centre){
 static const Feature sample=db.blocks.load({3,-1}).at(0);
 auto f=sample;
 f.id=0x65bf00a2u;f.k=1;f.sub=0;f.a=6;f.b=45;f.flags=12;
 f.name.clear();f.shops.clear();f.p.clear();
 for(auto d:{vec2(12,9),vec2(-12,9),vec2(-12,-9),vec2(12,-9)})
  f.p.push_back(xyz(centre+d,4));
 return f;
}

void geography(){
 using namespace townscape;
 require(&paletteAt({550,-104})==&mongKok && &paletteAt({383,-665})==&mongKok,"Mong Kok trading streets");
 require(&paletteAt({-209,-1235})==&shamShuiPo && &paletteAt({558,980})==&yauMaTei,"old Kowloon");
 require(&paletteAt({-2317,3640})==&western && &paletteAt({891,4531})==&wanChai,"Island colours");
 require(&paletteAt({-679,4028})==&central && &paletteAt({2080,4327})==&causeway,"business centres");
 require(&paletteAt({6293,682})==&kwunTong && &paletteAt({-13285,-14115})==&yuenLong,"east Kowloon and Yuen Long");
 require(&paletteAt({2395,-7069})==&shaTin && &paletteAt({-19750,-8354})==&tuenMun,"rail towns");
 require(&paletteAt({-26524,8389})==&islands && &paletteAt({10917,-16938})==&village,"outlying communities");
 std::set<int> skins,screens;
 std::set<u32> colours;
 auto f=building({550,-104});
 for(int j=0;j<320;j++){
  f.id=hash32(8743u+j);
  Architecture a(f);
  require(a.street==Neon,"building jitter lost district core");
  auto shifted=f;
  std::rotate(shifted.p.begin(),shifted.p.begin()+1,shifted.p.end());
  shifted.p.front().y=1;
  Finish same(shifted);
  require(a.paint==same.paint&&a.accent==same.accent&&a.skin==same.skin&&a.screen==same.screen,
          "changing street class or first edge moved district");
  skins.insert(a.skin);screens.insert(a.screen);colours.insert(Paint(a.paint).pack());
 }
 require(skins.size()==Piers+1&&screens.size()==Lantern+1&&colours.size()>180,"repetitive infill");
 auto baseline=Finish(f);
 u32 old=seed;seed=2591;
 auto other=Finish(f);
 seed=old;
 require(baseline.paint!=other.paint&&baseline.street==other.street&&baseline.paint==Finish(f).paint,
         "seed restoration or district drift");
 f.name="School";Architecture school(f);
 require(school.publicUse&&school.balcony==0&&school.street==Local,"domestic fittings in school");
 f.sub=2;f.name="海港城";Architecture mall(f);
 require(mall.gallery&&mall.screen==Grid&&mall.street==Boutique,"mall gained market fittings");
}

void cladding(){
 using namespace townscape;
 auto f=building({-2317,3640});
 Architecture t(f);
 Edge e(f,0,t);
 for(int j=Plain;j<=Piers;j++){
  t.skin=Skin(j);
  Mesh close,distant,upper;
  frontage::flats(close,e,t,e.podium,false);
  frontage::flats(distant,e,t,e.podium,true);
  require(distant.v.size()==4&&distant.boxes.empty(),"distant apartment wall subdivided");
  for(int i=0;i<4;i++){
   auto uv=distant.v[i].uv;
   require(uv==close.v[i].uv&&int(floor((uv.x-64.f)/128.f))==j,"unstable skin number");
  }
  frontage::upperBay(upper,e,t,at(e.center,e.podium),e.w/frontage::modules(e,t),(e.top-e.podium)/e.levels,
                     2,3,.375f,false);
  require(upper.v.at(3).uv==close.v.at(3).uv+vec2(.5f,0),"upper bay uses different skin");
 }
 f.sub=1;t=Architecture(f);e=Edge(f,0,t);
 std::set<size_t> variants;
 for(int j=Grid;j<=Lantern;j++){
  t.screen=Screen(j);
  Mesh far,near;
  frontage::tower(near,e,t,e.podium,false);frontage::tower(far,e,t,e.podium,true);
  require(far.v.size()==4&&far.boxes.empty(),"distant curtain wall grew heavy trim");
  auto start=frontage::towerGrid(e,t);
  require(start==far.v.at(3).uv&&(int(start.y)-256)/128%5==j,"skipped office profile");
  for(int i=0;i<4;i++)require(near.v[i].uv==far.v[i].uv,"shifted glazing at detail boundary");
  for(int variant=0;variant<8;variant++){
   auto finish=t;
   finish.pattern=variant;
   std::set<int> rows;
   for(int wing=0;wing<16;wing++)for(int phase=0;phase<=88;phase++){
    auto p=finish.towerAddress((u32(phase)<<8)|(u32(wing)<<20));
    int row=int(p.y+120-256)/128;
    rows.insert(row);
    require(int(p.x)%finish.screenStride()==0&&int(p.x)/256==variant&&
            int(p.x+160)/256==variant&&row%5==j&&p.y+120<32768,"overlapping wall addresses");
   }
   require(rows.size()==16,"lost independent wing circuits");
  }
  variants.insert(near.v.size());
  for(auto& v:near.v)require(v.pos.y>=e.podium-.001f&&v.pos.y<=e.top+.001f,"fin crosses roof or lintel");
 }
 require(variants.size()>=4,"window profiles lack structural variation");
 for(int style:{0,1}){
  f.sub=style;t=Architecture(f);Mesh far;
  Skyline::block(far,f,2);
  bool found=false;
  for(const auto& v:far.v)if(v.emit!=0){
   require(v.color==Paint(t.paint,45).pack()&&v.emit==(style?1.f:-1.f),"distant tint or glazing type");
   found=true;
  }
  require(found,"skyline walls missing");
 }
}

void registration(bool all){
 Pack sky;sky.open("skyline");
 int exact=0,reindexed=0,matched=0;
 for(auto&entry:sky.index){
  auto k=entry.first;
  if(!all&&(abs(k.first)>1||abs(k.second)>1))continue;
  array<vector<Feature>,9> tiles;
  for(const auto&f:sky.load(k)){
   int slot=(f.flags>>8)&15;
   auto& cell=tiles.at(slot);
   if(cell.empty())cell=db.blocks.load({3*k.first+slot%3,3*k.second+slot/3});
   auto original=std::find_if(cell.begin(),cell.end(),[&](const Feature&o){
    return o.id==f.id&&o.sub==f.sub&&o.a==f.a&&o.b==f.b;
   });
   require(original!=cell.end(),"missing parent survey");
   auto& outline=original->p;
   Architecture t(*original);
   Mesh m;Skyline::block(m,f,2);
   require(m.v.size()>=4*f.p.size(),"missing residential ring");
   size_t base=m.v.size()-4*f.p.size();
   int source=-1;
   for(size_t j=0;j<f.p.size();j++){
    source+=1+int(f.p[j].y);
    require(source>=0&&source<int(outline.size()),"edge delta escaped original survey");
    auto a=flat(f.p[j]),b=flat(f.p[(j+1)%f.p.size()]);
    if(a!=flat(outline[source])||b!=flat(outline[(source+1)%outline.size()]))continue;
    exact++;reindexed+=int(j)!=source;
    if(t.publicUse||t.gallery||t.arcade||(!t.curtain&&t.style!=0))continue;
    Edge e(*original,source,t);
    vec2 grid=t.curtain?frontage::towerGrid(e,t):frontage::roomGrid(e)+vec2(0,512*(1+int(t.skin)));
    auto corner=m.v.at(base+4*j+3).uv;
    require(grid==corner,"distant room circuit moved");
    if(t.curtain)require(m.v.at(base+4*j+3).color==Paint(frontage::towerGlass(t),45).pack(),
                         "office floor key changed at skyline distance");
    require(m.v.at(base+4*j+2).uv.x-corner.x==frontage::modules(e,t),"distant window spacing drifted");
    matched++;
   }
  }
 }
 require(exact>300&&reindexed>100&&matched>200,"insufficient skyline registration coverage");
 std::cout<<exact<<" retained survey edges, "<<reindexed<<" renumbered, "<<matched<<" aligned apartment or office circuits\n";
}

// Several wings of one block can have identical widths and finishes.
// Check the lights along the elevation, including narrow end panels.
void officeCircuits(){
 int buildings=0,edges=0,repeated=0,stacks=0,overlap=0;
 std::set<int> addresses;
 for(auto&entry:db.blocks.index){
  for(const auto&f:db.blocks.load(entry.first)){
   if(f.b-f.a<20||f.p.size()<3||!townscape::curtainWall(f))continue;
   Architecture t(f);
   buildings++;
   std::set<int> starts,columns;
   for(int j=0;j<int(f.p.size());j++){
    Edge e(f,j,t);
    if(e.w<1.6f)continue;
    int count=frontage::modules(e,t);
    vec2 start=frontage::towerGrid(e,t);
    int base=int(start.x)+int(start.y)*2048;
    addresses.insert(base);
    edges++;repeated+=!starts.insert(base).second;
    stacks+=count;
    for(int col=0;col<count;col++)overlap+=!columns.insert(base+col).second;
   }
  }
 }
 require(buildings>2000&&edges>25000&&addresses.size()>10000,"insufficient office address variation");
 require(repeated*10<edges&&overlap*10<stacks,"repeated office circuits on neighbouring wings");
 std::cout<<buildings<<" towers, "<<edges<<" glazing edges, "<<addresses.size()<<" room starts, "
          <<repeated<<" duplicate starts and "<<overlap<<"/"<<stacks<<" stacks repeated within one building\n";
}

void wings(){
 auto f=building({550,-104});Architecture t(f);Edge e(f,0,t);
 e.shop=true;
 float floor=(e.top-e.podium)/e.levels;
 int singles=0,pairs=0;
 for(int j=0;j<90;j++){
  e.id=hash32(j);
  t.skin=townscape::Skin((j%5)+1);
  int count=frontage::modules(e,t);
  frontage::Wings wings(e,t,count);
  require(!frontage::Wings(e,t,count,true).span,"extra projections on low quality");
  if(!wings.span)continue;
  require(floor*wings.first>=10.399f,"projection intersects a sign");
  bool paired=wings.start[1]>=0;
  if(paired)pairs++;else singles++;
  int occupied=0;
  for(int i=0;i<count;i++)occupied+=wings.contains(i);
  require(occupied==wings.span*(paired?2:1),"overlapping or clipped projections");
  Mesh shell;
  vec2 origin=frontage::phase(e.id)+frontage::flatOrigin(t);
  wings.build(shell,e,t,count,origin);
  for(const auto& v:shell.v){
   auto p=v.pos-e.center;
   require(p.y>=e.podium-0.002f+floor*wings.first&&p.y<=e.top+.002f,"projection vertical extent");
   require(abs(dot(p,e.r))<=e.w*.5f+.002f&&dot(p,e.n)<=1.31f,"projection horizontal extent");
   if((v.color>>24)==WINDOWS){
    float x=dot(p,e.r)/e.w+.5f,y=(e.top-p.y)/floor;
    require(length(v.uv-origin-vec2(x*count,y)*.25f)<.001f,"projecting room phase misaligned");
   }
  }
 }
 require(singles>5&&pairs>5,"missing single or paired projections");
}

void fittings(){
 Mesh glass,hood,coarse;
 frontage::BayFinish finish{0,false,false,false,townscape::Loggia,rgb(0x337760)};
 frontage::balcony(glass,{},X,3.2f,vec3(.8f),false,11,finish);
 require(std::any_of(glass.v.begin(),glass.v.end(),[](auto&v){return (v.color>>24)==RAILGLASS;}),
         "loggia lost glass guard");
 frontage::windowHood(hood,Y*2.35f,X,2.52f,finish.accent,true,71);
 frontage::windowHood(coarse,Y*2.35f,X,2.52f,finish.accent,false,71);
 require(!hood.boxes.empty()&&coarse.boxes.empty()&&hood.v.size()==coarse.v.size(),"awning detail level");
 for(size_t i=0;i<hood.v.size();i++){
  auto p=hood.v[i].pos;
  require(p==coarse.v[i].pos&&p.z>=-.001f&&p.z<.7f&&p.y>1.8f&&abs(p.x)<=1.261f,"awning bounds or drift");
 }
}

void workplaces(){
 using frontage::Workplace;
 auto f=building({6293,682});
 f.sub=3;
 auto use=[&](){
  Architecture t(f);
  return frontage::workplace(f,t.publicUse,t.street);
 };
 f.name="工業大廈|Industrial Building";
 require(use()==Workplace::Factory,"factory classified as blank wall");
 Architecture t(f);Edge e(f,0,t);
 e.g=e.base;
 Mesh near,far;
 frontage::workElevation(near,f,e,t,use(),false,true);
 frontage::workElevation(far,f,e,t,use(),true,true);
 require(far.v.size()==8&&far.boxes.empty(),"costly distant factory");
 require(std::any_of(near.v.begin(),near.v.end(),[](auto&v){return (v.color>>24)==LABEL;}),"factory name missing");
 for(const auto& v:near.v)require(v.pos.y<=e.top+.001f&&v.pos.y>=e.g-.001f,"factory crossed survey height");
 f.name="學校|School";
 require(use()==Workplace::School,"missing school gallery");
 Mesh school;frontage::workElevation(school,f,e,t,use(),false,true);
 require(school.boxes.empty(),"loading bay appeared on school");
 f.name="Church";
 require(use()==Workplace::Plain,"church became factory");
 f.name.clear();f.b=f.a+4;
 require(use()==Workplace::Plain,"small shed gained upper storeys");
}

void roofPads(){
 auto f=building({550,-104});
 roofs::Plant plant(f);
 require(!plant.pads.empty(),"test roof has no clearance");
 for(float radius:{3.14f,4.2f,7.7f})for(bool close:{true,false}){
  auto pad=plant.pads.front();pad.space=radius;
  Mesh m;
  plant.collector(m,pad,close);
  plant.terrace(m,pad,vec3(.6f),close);
  plant.roofScreen(m,pad,vec3(.5f),close);
  auto inside=[&](vec3 p){
   require(dist(p,pad.p)<radius&&p.y>=pad.p.y-.001f&&p.y<=pad.p.y+3.1f,"roof detail left its pad");
  };
  for(auto&v:m.v)inside(v.pos);
  for(auto&box:m.boxes)for(float x:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})
   inside(box.center+box.r*x+box.u*y+box.n*z);
 }
}

// Sweep both trellis styles, their actual channels and every box corner.
// The far version may simplify the fittings but must retain the lettering
// centre, spectral colour and the position of its one street light.
void marquees(){
 using namespace retail;
 using namespace retail::marquee;
 size_t horizontal=0,vertical=0,bulbs=0,icons=0,drums=0,peak=0,total=0;
 for(unsigned j=0;j<320;j++){
  float height=2.174f+float(j%23)*.342f;
  float reach=mix(4.21f,maximum,float(j%17)/16.f);
  u32 id=hash32(j);
  auto name=j%3?"明記大藥房|MING KEE DISPENSARY":"Deli & Restaurant";
  int trade=int(j%retail::Kinds);
  auto colors=j%7==0?SignColors{0xe0ded2,0x331823}:SignColors{0x7d181f,0xf6e6db};
  Design sign(trade,name,colors,id,j%3==0||j%7==0,height,1.174f,reach);
  Mesh near,far;
  mount(near,{},X,sign,trade,height,true,true);
  mount(far,{},X,sign,trade,height,false,true);
  auto inside=[&](vec3 p){
   require(abs(p.x)<=.1951f&&p.z>=-.106f&&p.z<=reach+.001f,"tubing outside sign corridor");
   require(p.y>=-.001f&&p.y<=height+.001f,"stay crossed the roof or shop lintel");
  };
  auto check=[&](const Mesh&m){
   vector<const Vertex*> letters;
   bool front=false,back=false;
   int caps=0,plates=0;
   for(auto&v:m.v){
    inside(v.pos);
    int material=v.color>>24;
    if(material==NEON_GLASS){
     if(v.emit< -16.f)caps++;
     else if(v.emit< -12.f)plates++;
    }
    if((material==NEON_GLASS&&v.emit>0)||(material==LABEL&&(v.emit==.093f||v.emit==.051f))){
     letters.push_back(&v);
     require(unpackSnorm4x8(v.normal).x*v.pos.x>0,"backwards sign lettering");
     front|=v.pos.x>0;back|=v.pos.x<0;
    }
   }
   require(caps==(sign.drum?8:0)&&plates==(sign.split?16:8),"changed the shape of the sign at a distance");
   for(auto&box:m.boxes)for(float x:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})
    inside(box.center+box.r*x+box.u*y+box.n*z);
   require(front&&back,"missing a face of a projecting sign");
   require(m.lights.size()==1,"missing or duplicate projecting spill");
   require(MeshElements::layout(m)==MeshElements::Shared,"sign no longer uses the shared index buffer");
   require(m.idx.size()%3==0,"broken tube triangle");
   for(auto i:m.idx)require(i<m.v.size(),"tube vertex index outside mesh");
   return letters;
  };
  auto a=check(near),b=check(far);
  require(a.size()==b.size()&&a.size()==8*(sign.title.glyphs.size()+sign.subtitle.glyphs.size()),"lost a letter");
  for(size_t i=0;i<a.size();i++){
   auto u=a[i],v=b[i];
   require(u->pos==v->pos&&u->uv==v->uv&&u->color==v->color&&u->emit==v->emit,"unstable sign lettering");
  }
  auto& closeLight=near.lights[0];auto& farLight=far.lights[0];
  require(closeLight.p==farLight.p&&closeLight.color==farLight.color&&closeLight.radius==farLight.radius,
          "unstable night illumination");
  require(far.boxes.size()<near.boxes.size()&&far.v.size()<=near.v.size(),"distant fittings cost more than close ones");
  auto count=near.idx.size()/3+12*near.boxes.size();
  peak=max(peak,count);total+=count;
  vertical+=sign.upright;horizontal+=!sign.upright;bulbs+=sign.studs;icons+=sign.icon;drums+=sign.drum;
 }
 require(horizontal>120&&vertical>14&&bulbs>21&&icons>36&&drums>10,"lost projecting sign variety");
 require(peak<1400&&total<320*870,"projection mesh became too heavy");
 std::cout<<"320 double-sided signs, "<<horizontal<<" broad, "<<vertical<<" vertical, "<<icons<<" glass icons, "
          <<drums<<" drums, "<<bulbs<<" bulb rails, "<<total/320<<" mean and "<<peak<<" peak triangles\n";
}

// Shell classification drives the close detail streamer. Exercise growth
// of both vectors before looking any parcel up, including non-retail walls.
void elevations(){
 using Book=frontage::Elevations;
 using Band=Book::Band;
 int edges=0,parties=0,thin=0,shops=0;
 for(Key k: {Key{3,-1},Key{3,-2},Key{-7,25},Key{1,-6}}){
  auto blocks=db.blocks.load(k);
  Book book;
  for(size_t j=0;j<blocks.size();j++){
   const auto&f=blocks[j];
   Architecture t(f);
   auto hints=book.record(j,f,t);
   if(f.sub==3||f.sub>=10||f.p.empty()){
    require(!hints,"unstreamed parcel retained");
    continue;
   }
   Mesh m;
   shell(m,f,t,false,false,nullptr,nullptr,nullptr,hints);
  }
  for(const auto&host:book.rows){
   const auto&f=blocks.at(host.parcel);
   Architecture type(f);
   require(host.style.paint==type.paint&&host.style.skin==type.skin&&host.style.retail==type.retail,
           "shifted wall style after vector growth");
   for(size_t i=0;i<f.p.size();i++){
    Edge e(f,int(i),type);
    auto a=f.p[i],b=f.p[(i+1)%f.p.size()];
    auto expected=dist(a,b)<1.9f?Band::Skip:!e.cls?Band::Party:e.shop?Band::Shops:Band::Wall;
    require(book.hints.at(host.first+i)==expected,"streaming hint disagrees with surveyed edge");
    for(float range:{44.f,85.f,112.f,139.f}){
     require(host.near(a+X*range,range)&&host.near(b-Z*range,range),"dropped wall at range boundary");
     require(!host.near(xyz(host.hi)+X*(range+1.f),range),"distant parcel passed broad phase");
    }
    ++edges;parties+=expected==Band::Party;thin+=expected==Band::Skip;shops+=expected==Band::Shops;
   }
  }
 }
 require(edges>500&&parties&&thin&&shops>50,"insufficient wall streaming coverage");
}

void lettering(){
 // The fitted run shares its geometry between the reverse and obverse of a
 // blade. Compare both against the ordinary text path, including fallback
 // glyphs and an empty first or second line.
 for(string name:{"大藥房","Wai Lee|W. L. GROUP","朝|A C","|ICED TEA","I|","K||Skip","🙂",""}){
  retail::SignLabel label(name);
  auto lines=split(name,'|');
  for(vec3 dir:{X,-X}){
   Mesh actual,expected;
   constexpr float w=1.923f,h=.814f;
   const vec3 p{551.21f,9.663f,-103.217f};
   Paint ink(0xffdf96,LABEL,1.3f);
   label.draw(actual,p,dir,w,h,ink);
   auto fit=[&](const string&s,float height){
    auto chars=utf8(s);
    if(chars.empty())return 0.f;
    float margin=0;
    for(auto c:{chars.front(),chars.back()})
     margin=max(margin,1.f-(db.glyphs.count(c)?db.glyphs.at(c).width:.58f));
    return min(height,w/max(.01f,width(s)+margin));
   };
   if(lines.size()>1&&!lines[1].empty()){
    float a=fit(lines[0],h*.68f),b=fit(lines[1],h*.33f);
    expected.text(p+Y*b*.5f,dir,Y,a,lines[0],ink,w);
    expected.text(p-Y*a*.5f,dir,Y,b,lines[1],ink,w);
   }else if(!lines.empty())expected.text(p,dir,Y,fit(lines[0],h*.97f),lines[0],ink,w);
   require(actual.idx==expected.idx&&actual.v.size()==expected.v.size(),"sign glyph count");
   for(size_t i=0;i<actual.v.size();i++){
    auto a=actual.v[i],b=expected.v[i];
    require(a.pos==b.pos&&a.uv==b.uv&&a.normal==b.normal&&a.color==b.color&&a.emit==b.emit,"shifted glyph");
   }
  }
 }
}

void signs(){
 using namespace retail;
 for(int j=0;j<96;j++){
  Mesh complete,coarse;
  float height=3.38f+(j%17)*.41f;
  auto blade=[&](Mesh& m,bool near){
   mountedBlade(m,{},X,j%2?"大藥房":"Restaurant",{0x192258,0xffdca2},hash32(j),height,1.174f,true,near,false,true);
  };
  blade(complete,true);blade(coarse,false);
  auto bounds=[&](vec3 p,vec3 half){
   require(abs(p.x)+half.x<=.1951f&&p.z+half.z<=4.281f,"projecting sign left clearance box");
   require(p.y-half.y>=-.001f&&p.y+half.y<=height+.001f,"sign left storey");
  };
  for(auto& v:complete.v)bounds(v.pos,vec3(0));
  for(auto& box:complete.boxes)bounds(box.center,(abs(box.r)+abs(box.u)+abs(box.n))*.5f);
  require(!complete.lights.empty()&&complete.lights[0].p==coarse.lights.at(0).p,"light moved across LOD");
  require(coarse.boxes.size()<complete.boxes.size(),"missing truss detail level");
 }
 auto f=building({550,-104});Architecture t(f);Edge e(f,0,t);
 int neon=0,local=0;
 for(int j=0;j<64;j++){
  e.id=hash32(j);
  t.street=townscape::Neon;auto a=layout(f,0,e,t);
  t.street=townscape::Local;auto b=layout(f,0,e,t);
  require(a.size()==b.size(),"sign style changed tenant count");
  for(size_t k=0;k<a.size();k++){
   require(a[k].x==b[k].x&&a[k].w==b[k].w&&a[k].kind==b[k].kind&&a[k].name==b[k].name,"sign displaced shop");
   neon+=a[k].project;local+=b[k].project;
  }
 }
 require(neon>local*1.5f,"Mong Kok lost sign density");
 Mesh roadside;
 auto p=db.floorPoint({550,0,-104});
 Shopfront shortBay(roadside,p,X,4.f,3.01f,Grocery,"大藥房",11,2);
 shortBay.identify(true,townscape::Neon);shortBay.fascia(true);
 int overhang=0;
 for(const auto& v:roadside.v)if(v.pos.z>p.z+2.42f){
  require(v.pos.y>=db.ground(v.pos)+4.8f,"projecting tray too low for a double-decker");
  ++overhang;
 }
 require(overhang>0,"tall blade missing over short shop");
 for(auto district:{townscape::Neon,townscape::Market,townscape::Workshop}){
  Mesh low;
  Shopfront shallow(low,p,X,4.f,2.9f,Grocery,"Restaurant",11,2);
  shallow.above=2.4f;shallow.setback=1.174f;
  shallow.identify(true,district);shallow.fascia(true);
  bool tray=false;
  for(auto& box:low.boxes){
   auto half=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
   require(box.center.z+half.z<p.z+2.42f,"low roof projects over traffic");
   require(box.center.y+half.y<=p.y+5.301f,"pavement sign cuts roof");
   tray|=box.center.z>p.z+1.4f;
  }
  require(tray,"low roof lost short pavement sign");
 }
 Mesh m;
 Shopfront observed(m,{},X,4.f,3.8f,Grocery,"7-Eleven",21,2);
 auto chain=observed.color;
 observed.identify(true,townscape::Neon);observed.keepInside(true);observed.build(true);
 require(observed.color.bg==chain.bg&&observed.color.ink==chain.ink,"observed colours changed");
 for(const auto& v:m.v)require(v.pos.z<.001f&&v.pos.y<=3.801f,"station frontage projects");
 Metro station;station.load(db.ids.at("SYP"),false);
 int exits=0;
 for(const auto& door:station.doorways)if(door.label=="C"){
  require(frontage::transit().hit(door.outer(),door.r,.2f,-.1f,.1f,1.f,true),"unprotected Bonham Road landing");
  ++exits;
 }
 require(exits>0,"missing exit C");
}

// Compare the actual simplified distant rings with their full street surveys.
// The ring's first point, centroid and number of vertices can all change.
void scan(){
 Pack sky;sky.open("skyline");
 unordered_map<u32,vec3> colour;
 for(const auto& [key,entry]:sky.index)for(const auto& f:sky.load(key))
  colour[f.id]=townscape::Finish(f).paint;
 size_t count=0,rows=0,longSigns=0,marquees=0,extensions=0;
 float lowest=100,extendedClearance=100;
 for(const auto& [key,entry]:db.blocks.index)for(const auto& f:db.blocks.load(key))if(f.k==1){
  auto it=colour.find(f.id);
  if(it!=colour.end()){
   require(it->second==townscape::Finish(f).paint,"simplified footprint changed district");
   count++;
  }
  if(f.sub>=10)continue;
  Architecture t(f);
  for(int i=0;i<int(f.p.size());i++){
   Edge e(f,i,t);if(!e.shop)continue;
   Mesh m;shopRow(m,f,i,e,t,0);rows++;
   bool longSign=false,marquee=false,extension=false;
   auto check=[&](vec3 p){
    float depth=dot(p-e.center,e.n);
    if(depth<=2.42f)return;
    float clearance=p.y-db.ground(p);
    lowest=min(lowest,clearance);
    longSign=true;
    if(depth>retail::bladeReach+.01f){
     extension=true;
     extendedClearance=min(extendedClearance,clearance);
     require(depth<=retail::marquee::maximum+.005f,"fitted projection exceeded surveyed corridor");
    }
   };
   for(auto& v:m.v){
    check(v.pos);marquee|=(v.color>>24)==NEON_GLASS;
   }
   for(auto& box:m.boxes)for(float x:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})
    check(box.center+box.r*x+box.u*y+box.n*z);
   longSigns+=longSign;marquees+=marquee;extensions+=extension;
  }
 }
 require(count>20000,"empty skyline sample");
 require(longSigns>10000&&lowest>4.7f,"missing or low signs over traffic");
 require(marquees>250&&extensions>100&&extendedClearance>4.8f,"missing or low cantilevered signs");
 std::cout<<count<<" matching skyline and street finishes, "<<rows<<" shop rows, "
          <<longSigns<<" with projecting signs, minimum clearance "<<lowest<<" m\n"
          <<marquees<<" rows with neon and "<<extensions<<" beyond "<<retail::bladeReach
          <<" m, minimum clearance at the extension "<<extendedClearance<<" m\n";
}
}
int main(int argc,char** argv){
 try{
  db.init();geography();cladding();wings();fittings();workplaces();roofPads();elevations();lettering();signs();marquees();
  registration(argc>1);
  if(argc>1)officeCircuits();
  if(argc>1&&string(argv[1])=="--scan")scan();
  std::cout<<"District facade checks passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
