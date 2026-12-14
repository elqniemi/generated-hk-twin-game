#include "facade_light.hpp"

namespace {
void require(bool condition,const char* why){if(!condition)throw std::runtime_error(why);}

void reflection(){
 using frontage::Reflection;
 Reflection hit;
 auto segment=[&](float x,float z,float h,u32 id){
  hit.test({{x,z},{5,0},h,4,id,h>50},vec2(0),vec2(0,1),1234);
 };
 segment(-2,-30,42,71); // behind the pane
 segment(-2,17,26,1234); // own building
 segment(3,10,26,8);     // adjacent parcel
 segment(-2,.6f,12,22);  // overlapping podium
 require(hit.depth==0,"reflected own wall or off-ray facade");
 segment(-2,54,60,55);
 segment(-2,14,12,3);
 segment(-2,14.4f,107,4);
 require(hit.depth==14&&hit.top==107&&hit.glazed,"did not see the tower over the nearest podium");
 auto data=unpackUnorm4x8(Paint(hit.code()).pack())*255.f;
 require(round(data.x)==29&&round(data.y)==54&&round(data.z)==4,"reflection packed bytes");
 for(int h=0;h<510;h+=7)for(int d=0;d<120;d+=3){
  hit.depth=d;hit.top=h;
  int code=int(-hit.tower(.289f));
  require(abs(2*((code>>5)&63)-d)<=1&&abs(4*(code>>11)-h)<=2&&
          abs(float(code&31)/64.f-.289f)<.009f,"tower reflection tag");
 }
 auto a=Reflection::sample({549.8f,0,-104},X,0);
 require(a.depth>1.f&&a.depth<62.f&&a.top>7.f,"missing opposite Mong Kok frontage");
 for(int i=1;i<12;i++)Reflection::sample({549.8f+T*7*i,0,-104},X,0);
 auto b=Reflection::sample({549.8f,0,-104},X,0);
 require(a.code()==b.code(),"evicted street returned a different reflection");
}

Feature house(){
 auto f=db.blocks.load({3,-1}).at(0);
 f.id=0x9b5b1d07;f.k=1;f.sub=0;f.flags=12;f.a=5.1f;f.b=43.6f;
 f.p={{530,4,-117},{556,4,-117},{556,4,-91},{530,4,-91}};
 f.name.clear();f.shops.clear();return f;
}
void registration(){
 auto f=house();
 Architecture t(f);
 Edge e(f,0,t);
 Mesh shell,near,medium;
 frontage::flats(shell,e,t,e.podium,true);
 detailBays(near,f,0,e,t,2);
 detailBays(medium,f,0,e,t,1);
 auto origin=shell.v.at(3).uv*4.f-vec2(512*int(t.skin),0);
 require(origin==frontage::roomGrid(e),"upper floors use another circuit grid");
 auto panes=[&](const Mesh& m){
  map<pair<int,int>,Vertex> rooms;
  for(size_t j=0;j<m.v.size();j++)if((m.v[j].color>>24)==WINDOWS&&m.v[j].emit<-.5f){
   const auto& a=m.v[j],&b=m.v.at(j+1),&d=m.v.at(j+3);
   auto key=std::make_pair(int(d.uv.x),int(d.uv.y));
   int tag=int(-a.emit);
   require(b.uv==d.uv+vec2(1)&&d.uv.x>=origin.x&&d.uv.y>=origin.y&&
           d.uv.x<origin.x+frontage::modules(e,t)&&d.uv.y<origin.y+e.levels,"out-of-range cell");
   require(abs(length(a.pos-b.pos)-.1f*float(tag&63))<.055f&&
           abs(length(a.pos-d.pos)-.1f*float((tag>>6)&63))<.055f,"room aperture metric");
   require(rooms.emplace(key,d).second,"multiple unrelated images in a room");
   j+=3;
  }
  return rooms;
 };
 auto close=panes(near),mid=panes(medium);
 require(mid.size()>16&&close.size()>=mid.size(),"missing fitted interiors");
 for(const auto& item:mid){
  auto& a=item.second;auto& b=close.at(item.first);
  require(a.pos==b.pos&&a.color==b.color&&a.emit==b.emit,"room jumped at detail boundary");
 }
 f.sub=1;t=Architecture(f);e=Edge(f,0,t);
 Mesh glass;
 frontage::tower(glass,e,t,e.podium,false,f.id);
 require(glass.v.at(3).uv==frontage::towerGrid(e,t)&&glass.v.front().emit<0,"missing surveyed tower section");
}


// Check complete mesh extents including the ends of angled stays, folded
// sills, floating panes and the corners of instanced compressor cases.
void fittings(){
 size_t glass=0,cages=0,flush=0;
 std::set<int> profiles;
 for(int i=1;i<=4096;i++){
  u32 id=hash32(i);
  RNG rng(id);
  bool balcony=rng.yes(.51f);
  float w=rng.range(2.42f,3.54f),h=rng.range(2.46f,4.14f);
  float opening=rng.range(.725f,.885f),span=rng.range(.28f,.42f);
  frontage::BayFinish finish{balcony?0:rng.range(.21f,.493f),true,true,true,townscape::Skin(i%6),rgb(0x337760)};
  finish.clearance=rng.range(.082f,1.596f);
  finish.bracket=i%2;finish.top=true;finish.stack=id*72;finish.cell=vec2(324,i%47);
  Mesh m;
  frontage::fittedCasement(m,{},X,w,h,vec3(.8f),id,2,.75f,balcony,opening,span,chrome,finish);
  require(m.idx.size()>=6,"lost window in a tight opening");
  auto check=[&](vec3 p){
   require(p.y>=-.01f&&p.y<=h+.001f,"fitting cuts fascia or roof");
   require(abs(p.x)<=.5f*w+.001f&&p.z<=finish.clearance+.001f,"fitting outside available bay");
  };
  for(auto&v:m.v)check(v.pos);
  for(auto&b:m.boxes){
   auto half=(abs(b.r)+abs(b.n)+abs(b.u))*.5f;
   check(b.center-half);check(b.center+half);
  }
  if(finish.clearance<.374f){require(m.v.size()==4&&m.boxes.empty(),"tight wall should be flush");flush++;}
  glass+=!m.transparent.empty();
  if(i<128){
   Mesh bars;
   frontage::grille(bars,{},X,2.38f,1.43f,.51f,id,chrome);
   if(!bars.boxes.empty())cages++;
   profiles.insert(int(bars.v.size()));
   for(auto&v:bars.v)require(v.pos.z<.51f&&abs(v.pos.x)<=1.191f,"grille folded outside frame");
  }
 }
 require(glass>25&&flush>500&&cages>100&&profiles.size()>5,"missing fitted glazing or cage styles");
 std::cout<<"4096 fitted bays, "<<glass<<" glazed guards, "<<flush<<" flush openings, "<<profiles.size()<<" grille meshes\n";
}

void transport(){
 auto f=house();
 auto source=[&](vec3 at,float night){
  Irradiance v;v.start(at,2);
  v.building(f.p,f.a,f.b,vec3(.8f));
  facadeEmission(v,f,night);
  vec3 total(0);
  for(auto& c:v.cells){
   require(!c.solid||c.source==vec3(0),"lamp inside solid");
   require(all(lessThanEqual(c.source,vec3(1)))&&all(greaterThanEqual(c.source,vec3(0))),"unbounded room power");
   total+=c.source;
  }
  return total;
 };
 vec3 at(544,7,-102);
 u32 original=seed;
 for(int style:{0,1}){
  f.sub=style;
  require(source(at,0)==vec3(0),"daytime windows emitting");
  require(source(at+Y*160.f,1)==vec3(0),"light outside local volume");
  vec3 a=source(at,1);
  require(a.r>1&&a.b>1&&length(a*.25f-source(at,.5f))<.001f,"night window energy");
  seed=8127;
  auto other=source(at,1);
  seed=original;
  require(other!=a&&source(at,1)==a,"unstable light circuits");
 }
}
}
int main()try{
 db.init();
 reflection();registration();fittings();transport();
 std::cout<<"Facade survey, apartment registration and diffuse lamp checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
