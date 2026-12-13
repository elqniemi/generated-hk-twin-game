#pragma once
#include "shop_display.hpp"
#include "facade_bays.hpp"
#include "facade_edges.hpp"

struct Architecture {
 vec3 paint,accent;int mat,style;float ac,bayWidth,balcony,retail;int floors;
 bool curtain,arcade,old,publicUse,gallery;
 float opening,spandrel;
 explicit Architecture(const Feature& f){
  RNG rng(f.id);
  float h=f.b-f.a;
  style=f.sub;
  auto has=[&](const char* s){return f.name.find(s)!=string::npos;};
  publicUse=has("學校")||has("醫院")||has("警署")||has("消防局")||has("教堂")||has("School")||has("Hospital")||has("MTR ")||
            has("軍營")||has("宿舍")||has("變電站")||has("學院")||has("書院")||has("大學")||has("水廠")||
            has("公廁")||has("體育館")||has("警察")||has("幼稚園")||has("小學")||has("中學")||has("會堂")||
            has("Church")||has("College")||has("SCHOOL")||has("Government")||has("Substation")||has("Barracks");
  // A podium and the tower it carries often arrive as separate solids. The
  // underside of the tower is not another row of 4.8 metre ground-floor shops.
  bool elevated=!f.p.empty()&&f.a-db.ground(f.p[0])>4.5f;
  arcade=style==2&&(has("商場")||has(" Mall")||has("MALL")||has("中心")||has("CENTRE")||has("LANDMARK")||has("廣場"));
  // A named luxury mall typically has broad glazed shop windows and
  // continuous neutral cladding. Do not populate gaps with market stalls.
  gallery=(style==1||style==2)&&(has("LANDMARK ")||has("置地廣場")||has("海港城")||
           has("太古廣場")||has("國際金融中心商場")||has("圓方")||has("利園一期")||has("利園二期"));
  arcade=arcade||gallery;
  curtain=style==1||(style==2&&h>40.f);
  if(curtain)arcade=false;
  old=style==0&&h<56.f;
  constexpr u32 walls[]={0xcac0ad,0xacc4b9,0xeaded1,0xc0c9cd,0xdbc0ab,0xc3c6b7,0xded3ba,0xcecbb2,0xaab8b4,0xc3b9ab,0xdcd0ca,0xd5d3c8};
  constexpr u32 office[]={0x587381,0x406d72,0x547794,0x527576,0x415963,0x556b82,0x686c71,0x717572,0x4e656a};
  constexpr u32 stripe[]={0x53787c,0x976350,0x656765,0xb07d69,0x869b94,0x44576a,0x967f63,0x708482};
  paint=rgb(curtain?rng.pick(office):rng.pick(walls));
  accent=rgb(rng.pick(stripe));
  constexpr int surfaces[]={PLASTER,FACADE,PLASTER,FACADE,CONCRETE,STAINS};
  mat=curtain?TOWER:arcade?STONE:rng.pick(surfaces);
  ac=curtain||gallery?0.f:arcade?.36f:old?rng.range(.44f,.83f):rng.range(.31f,.68f);
  balcony=curtain||arcade||style==2?0.f:rng.yes(.32f)?.62f:.076f;
  bayWidth=curtain?rng.range(1.31f,1.88f):arcade?rng.range(3.21f,4.41f):rng.range(2.46f,3.54f);
  opening=curtain?.982f:arcade?.93f:rng.range(.725f,.885f);
  spandrel=curtain?rng.range(.155f,.319f):arcade?.326f:rng.range(.28f,.42f);
  retail=elevated?0.f:min(h,style==1||style==2?4.63f:3.85f);
  float tower=h-retail;
  int measured=int(f.flags)-(retail>0.f?1:0);
  float storey=measured>0?tower/measured:0;
  // CSDI storey counts can include basements, or refer to only one part of
  // a composite footprint. Reject implausibly short or double-height repeats.
  bool usable=storey>(curtain?2.74f:2.46f)&&storey<(curtain||arcade?4.94f:4.14f);
  floors=clamp(usable?measured:int(round(tower/(curtain?3.75f:arcade?3.81f:3.08f))),1,120);
 }
};
struct Edge {
 vec3 a,b,r,n,center;float w,g,base,top;
 float podium;int levels;bool clipped=false;const vector<Shop>* transferred=nullptr;
 u32 id;bool shop=false;int cls;
 Edge(const Feature& f,int i,const Architecture& t){
  a=f.p[i];b=f.p[(i+1)%f.p.size()];cls=int(a.y);
  a.y=b.y=0;center=(a+b)*.5f;w=length(a-b);r=unit(a-b);n=out(r);
  base=f.a;top=f.b;g=db.ground(center);
  id=hash32(f.id^hash32(i+174));RNG rng(id);
  podium=f.a+t.retail;levels=t.floors;
  if(cls<=0||w<2.6f||t.style==3)return;
  auto& aliases=frontage::overlaps();
  auto key=frontage::Overlaps::key(f.id,u16(i));
  auto clip=aliases.clips.find(key);
  if(clip!=aliases.clips.end()){
   clipped=true;
   podium=clamp(clip->second,f.a,f.b);
   levels=clamp(int(round((top-podium)/(t.curtain?3.75f:3.08f))),1,t.floors);
   return;
  }
  auto moved=aliases.moved.find(key);
  if(moved!=aliases.moved.end())transferred=&moved->second;
  if(t.retail<=0||f.b-g<=3.06f||f.a-g>=4.5f||g-f.a>12.f)return;
  bool mapped=std::any_of(f.shops.begin(),f.shops.end(),[i](const Shop& s){return s.edge==i;});
  float rate=t.arcade?.96f:cls==6?.28f:f.b-f.a>16?.91f:cls<=4?.48f:.19f;
  shop=mapped||transferred||(!t.publicUse&&cls!=1&&rng.yes(rate));
  if(!shop)return;
  // Survey base height is shared by the whole polygon. On a slope, lift the
  // lintel at this edge and consume buried windows. Never move the roof.
  float ground=max(g,max(db.ground(a),db.ground(b)));
  float band=(top-podium)/levels;
  if(ground+3.06f>podium){
   podium=min(top,min(g+5.25f,ground+3.31f));
   if(top-podium<1.88f)podium=top;
   levels=clamp(int(round((top-podium)/max(band,2.4f))),1,t.floors);
  }
 }
};
void landmark(Mesh&m,const Feature&f){
 vec3 p;vec3 r;float h=f.b-f.a;
 if(f.sub==10){p={-309.4f,f.a,4400.1f};r=unit(vec3(54,0,15));}
 if(f.sub==11){p={-545.4f,f.a,3732.1f};r=unit(vec3(50.68f,0,28.45f));}
 if(f.sub==12){p={-447.7f,f.a,1730.1f};r=unit(vec3(51,0,47));}
 if(f.sub==13){p={923.4f,f.a,4314.2f};r=unit(vec3(73,0,-6));}
 auto n=out(r);Paint rib(0xa6c8d2,METAL,.13f),lit(0xe2f8ff,PLAIN,.84f);
 if(f.sub==10){
  // Bank of China Tower: four triangular prisms, stepped at different levels.
  float peaks[]={.48f,.72f,.87f,1.f};
  vec3 corners[]={p+(-r-n)*26.f,p+(r-n)*26.f,p+(r+n)*26.f,p+(-r+n)*26.f};
  for(int j=0;j<4;j++){
   float b=peaks[j]*h;
   vec3 base[]={p,corners[j],corners[(j+1)%4]};
   for(int i=0;i<3;i++){
    auto a=base[i],v=base[(i+1)%3];float w=dist(a,v);
    m.quad(a,v,v+Y*b,a+Y*b,{0x5684a3,TOWER},{0,0},{w*.35f,b*.25f});
    m.bar(a,a+Y*b,1.35f,1.35f,rib);m.bar(a+Y*b,v+Y*b,1.4f,1.4f,lit);
    int tiers=max(1,int(round(b/w)));
    for(int k=0;k<tiers;k++){
     vec3 low=Y*b*float(k)/float(tiers),high=Y*b*float(k+1)/float(tiers);
     m.bar(a+low,v+high,.83f,.83f,lit);m.bar(v+low,a+high,.83f,.83f,rib);
    }
   }
   m.tri(p+Y*b,base[1]+Y*b,base[2]+Y*b,chrome);
  }
  for(float i:{-1.f,1.f})m.tube(p+n*9.f+r*i*5.f+Y*h,p+n*9.f+r*i*5.f+Y*(h+57),.88f,.28f,lit,8);
 }else{
  int sides=f.sub==13?3:f.sub==11?32:8;
  auto point=[&](int i,float y,float scale){
   float a=2*PI*i/sides;
   float x=cos(a),z=sin(a);
   if(f.sub==11){x=sign(x)*pow(abs(x),.46f);z=sign(z)*pow(abs(z),.46f);}
   if(f.sub==12){x=clamp(x*1.72f,-1.f,1.f);z=clamp(z*1.72f,-1.f,1.f);if(i%2==1){x*=.89f;z*=.89f;}}
   return p+Y*y+(x*r+z*n)*scale*(f.sub==11?28.f:f.sub==12?34.f:41.f);
  };
  for(int i=0;i<sides;i++){
   vec3 a=point(i,0,1),b=point(i+1,0,1);
   int tiers=f.sub==13?2:6;
   for(int j=1;j<=tiers;j++){
    float u=float(j)/tiers;
    float y=h*u,scale=1.f;
    if(f.sub==11)scale=1-.145f*u*u;
    if(f.sub==12)scale=.95f+.055f*sq(1-2*u);
    if(f.sub==13){y=j==1?h*.80f:h*.89f;scale=j==1?1.f:.04f;}
    vec3 c=point(i+1,y,scale),d=point(i,y,scale);
    float w=dist(a,b);m.quad(a,b,c,d,{f.sub==13?0x8c9789u:0x6695abu,TOWER},{0,0},{max(1.f,w*.43f),(d.y-a.y)*.25f});
    m.bar(a,d,.71f,.71f,rib);m.bar(c,d,.54f,.56f,lit);a=d;b=c;
   }
   m.tri(a,b,at(p,a.y),rib);
   if(f.sub==11&&i%4!=3)m.bar(a,a+Y*(i%2?7.f:4.f),1.37f,1.37f,lit);
  }
  if(f.sub==13)m.tube(p+Y*h*.86f,p+Y*h,1.38f,.28f,lit,10);
 }
}
namespace frontage {
int modules(const Edge& e,const Architecture& t){
 return clamp(int(round(e.w/t.bayWidth)),1,160);
}
vec2 phase(u32 id){return vec2((id>>8)%67,(id>>16)%71);}
void tower(Mesh& m,const Edge& e,const Architecture& t,float base,bool far){
 float h=e.top-base,fh=h/e.levels;
 int cols=modules(e,t);
 vec2 uv=phase(e.id);
 vec3 c=at(e.center,base);
 vec3 glass=t.curtain?t.paint:mix(t.accent,vec3(.17f,.28f,.36f),.63f);
 m.rect(c+Y*(h*.5f),e.r*e.w,Y*h,{glass,TOWER},uv,uv+vec2(cols,e.levels));
 if(e.w<3.6f||h<5)return;
 // Bands and fins remain aligned to the same module centres at both LODs.
 // Thin far members are single quads, the near system has solid profiles.
 bool ribs=e.id%3==0;
 Paint trim(mix(t.paint,t.accent,.35f)*.68f,METAL);
 if(!far||e.cls||e.w>18){
  int step=far?max(2,(e.levels+7)/8):1;
  for(int j=0;j<e.levels;j+=step){
   float b=fh*t.spandrel;
   vec3 p=c+Y*(j*fh+b*.5f)+e.n*.044f;
   m.rect(p,e.r*e.w,Y*b,trim);
   if(!far&&j%4==0)m.rect(p+Y*(b*.5f)+e.n*.023f,e.r*e.w,Y*.084f,{t.paint*1.25f,METAL});
  }
 }
 if(!far||e.w>16)for(int j=0;j<cols;j+=ribs?3:6){
  float width=min(e.w/cols*.29f,ribs?.32f:.16f);
  vec3 p=c+e.r*(e.w*(float(j)/cols-.5f)+width*.5f)+e.n*.086f+Y*(h*.5f);
  m.rect(p,e.r*width,Y*h,{mix(t.paint,vec3(.86f),ribs?.45f:.24f),METAL});
 }
}
void flats(Mesh& m,const Edge& e,const Architecture& t,float base,bool far){
 float h=e.top-base,fh=h/e.levels;
 int columns=modules(e,t);
 vec3 c=at(e.center,base);
 // Rephase the four-by-four source grid at floor boundaries only. In particular
 // never restart every block at the same lit corner flat.
 // At most four strips for a distant street wall. Keep a single quad on
 // distant party walls and alleys, where the atlas rarely spans many pixels.
 int group=far?(e.cls?max(4,4*((e.levels+15)/16)):e.levels):4;
 for(int k=0;k<e.levels;k+=group){
  int n=min(group,e.levels-k);
  u32 bits=hash32(e.id+u32(k)*6299u);
  vec2 start=vec2(bits%4,(bits>>6)%4)*.25f;
  vec2 end=start+vec2(columns,n)*.25f;
  if(bits&32)std::swap(start.x,end.x);
  vec3 tint=t.paint*(1.105f+.025f*((bits>>10)&3));
  m.rect(c+Y*((k+n*.5f)*fh),e.r*e.w,Y*(n*fh),{tint,WINDOWS},start,end);
 }
 if(!far&&e.w>4&&e.levels>3){
  for(int j=0;j<columns;j+=3+(e.id%3)){
   float width=e.w/columns*(t.old?.093f:.138f);
   auto p=c+e.r*(e.w*(float(j)/columns-.5f)+width*.5f)+Y*h*.5f;
   m.rect(p+e.n*.029f,e.r*width,Y*h,{t.accent,PLASTER},{0,0},{width*.27f,h*.27f});
  }
 }
}
} // namespace frontage

namespace retail {
// At a convex corner a pair of full-depth rectangular reveals would cross
// each other's displays. Leave a tiled return on the secondary frontage.
Edge run(const Feature& f,int i,const Edge& e,const Architecture& t){
 if(e.w<4.45f)return e;
 int count=int(f.p.size());
 auto margin=[&](int j,float side){
  if(f.p[j].y<=0)return 0.f;
  Edge other(f,j,t);
  if(!other.shop)return 0.f;
  if(other.w>=4.45f&&(e.w>other.w||(e.w==other.w&&i<j)))return 0.f;
  float sine=side*dot(e.r,other.n);
  if(sine<.61f)return 0.f;
  return 1.79f/sine;
 };
 float a=margin((i+count-1)%count,1),b=margin((i+1)%count,-1);
 float scale=min(1.f,(e.w-2.59f)/max(.001f,a+b));
 Edge result=e;
 result.a-=e.r*(scale*a);
 result.b+=e.r*(scale*b);
 result.center=(result.a+result.b)*.5f;
 result.w=e.w-scale*(a+b);
 return result;
}
void corner(Mesh& m,vec3 a,vec3 b,vec3 r,float low,float top,const Architecture& t){
 float w=dist(a,b);if(w<.03f||top<=low)return;
 vec3 n=out(r),p=at((a+b)*.5f,(low+top)*.5f);
 m.box(p+n*.034f,r,w,top-low,.158f,{t.paint,FACADE});
 m.rect(p+n*.126f,r*(w*.84f),Y*((top-low)*.84f),{t.accent,STONE},{0,0},{w*.68f,(top-low)*.47f});
 m.box(at(p,top-.159f)+n*.116f,r,w,.254f,.196f,{t.accent,METAL});
}
} // namespace retail
void shell(Mesh& m,const Feature& f,const Architecture& t,bool far,bool economical=false){
 if(f.sub>=10){landmark(m,f);return;}
 auto roof=f.p;
 for(auto& p:roof)p.y=f.b;
 m.polygon(roof,{},{0x979b99,SLAB});
 for(size_t i=0;i<f.p.size();i++){
  Edge e(f,i,t);if(e.w<.04f)continue;
  vec3 a=e.b,b=e.a;
  float floorH=e.podium;
  float low=f.a>e.g+4.5f?f.a-.3f:min(f.a-.26f,min(db.ground(a),db.ground(b))-.72f);
  Paint material(t.curtain?mix(t.paint,vec3(.62f),.5f):t.paint,t.curtain?STONE:t.mat);
  if(e.clipped)low=floorH;
  if(e.shop&&!far){
   low=min(low,e.g-.5f);
   auto run=retail::run(f,int(i),e,t);
   retail::corner(m,a,run.b,e.r,low,floorH,t);
   retail::corner(m,run.a,b,e.r,low,floorH,t);
   a=run.b;b=run.a;
   vec3 depth=e.n*1.73f;
   m.quad(at(a,low),at(a,low)-depth,at(a,floorH)-depth,at(a,floorH),material);
   m.quad(at(b,low),at(b,low)-depth,at(b,floorH)-depth,at(b,floorH),material);
   m.quad(at(a,floorH),at(b,floorH),at(b,floorH)-depth,at(a,floorH)-depth,dark);
   m.quad(at(a,low)-depth,at(b,low)-depth,at(b,floorH)-depth,at(a,floorH)-depth,{0x4e514c,GLASS});
  }else if(floorH>low){
   m.quad(at(a,low),at(b,low),at(b,floorH),at(a,floorH),e.shop?Paint(0x456169,TOWER):material,
          {0,0},e.shop?vec2(max(1.f,round(e.w*.46f)),1):vec2(e.w*.24f,(floorH-low)*.24f));
  }
  if(f.b<=floorH+.01f)continue;
  if(t.style==3||e.w<1.6f){
   m.quad(at(a,floorH),at(b,floorH),at(b,f.b),at(a,f.b),material,{0,0},{e.w*.28f,(f.b-floorH)*.28f});
  }else if(t.curtain||t.arcade)frontage::tower(m,e,t,floorH,far||economical);
  else frontage::flats(m,e,t,floorH,far||economical);
  if(!far&&!economical&&e.w>4)m.box(at(e.center,f.b-.135f),e.r,e.w,.34f,.34f,{t.paint,CONCRETE});
 }
 if(!far&&!economical&&f.b-f.a>20){
  RNG rng(f.id+3);vec3 c(0);for(auto p:roof)c+=p;c/=float(roof.size());
  m.block(c+Y*1.32f,4.6f,2.64f,4.4f,{0x989d9a,CONCRETE});
  if(rng.yes(.68f))m.tube(c+Y*2.7f,c+Y*4.9f,1.36f,1.36f,chrome,10);
  if(rng.yes(.3f))m.bar(c,c+Y*8.f,.092f,.092f,dark);
 }
}
namespace retail {
struct Slot {
 float x,w;
 int kind;
 string name;
 u32 id;
 bool project;
};
vector<Slot> layout(const Feature& f,int i,const Edge& e,const Architecture& t){
 RNG rng(e.id);
 vector<Shop> shops;
 std::set<string> names;
 auto add=[&](const Shop& s){
  if(s.edge!=i||s.name.empty())return;
  auto label=readableLabel(s.name);
  if(label.empty()||!names.insert(label).second)return;
  Shop business=s;
  business.name=label;
  business.type=u8(kindFor(s.name,s.type));
  // A mapped polygon and entrance node sometimes supply bilingual and
  // monolingual versions of the same business. Keep the more complete label.
  auto lines=split(label,'|');
  for(auto& prev:shops){
   auto old=split(prev.name,'|');
   if(old.size()>1&&lines.size()>1)continue;
   for(auto& a:lines)for(auto& b:old)if(!a.empty()&&upperAscii(a)==upperAscii(b)){
    if(lines.size()>old.size())prev=business;
    return;
   }
  }
  shops.push_back(std::move(business));
 };
 for(const auto& s:f.shops)add(s);
 if(e.transferred)for(const auto& s:*e.transferred)add(s);
 bool modern=t.style==1||t.style==2;
 int capacity=max(1,int(e.w/2.57f));
 if(int(shops.size())>capacity){
  // Extremely dense nodes sometimes represent entire indoor floor plans.
  // Reserve the available street bays for bilingual observations first.
  std::stable_partition(shops.begin(),shops.end(),[](const Shop& s){return s.name.find('|')!=string::npos;});
  shops.resize(capacity);
 }
 std::stable_sort(shops.begin(),shops.end(),[](const auto& a,const auto& b){return a.t>b.t;});
 float typical=t.gallery?rng.range(7.21f,9.37f):modern?rng.range(4.84f,6.52f):rng.range(3.92f,5.75f);
 int count=clamp(max(int(shops.size()),int(round(e.w/typical))),1,capacity);
 vector<Slot> slots;slots.reserve(count);
 float end=0;
 for(int k=0;k<count;k++){
  // Jitter only the interior boundaries. Even a narrow mapped shop retains
  // enough frontage for a door, and the final boundary lands on the corner.
  float avg=e.w/count;
  float edge=k+1==count?e.w:(k+1)*avg+rng.range(-1.f,1.f)*min(avg*.165f,(avg-2.57f)*.49f);
  slots.push_back({(edge+end)*.5f,edge-end,-1,{},hash32(e.id+7919u*(k+1)),false});
  end=edge;
 }
 int start=0;
 for(int j=0;j<int(shops.size());j++){
  auto& s=shops[j];int last=count-int(shops.size())+j;
  float target=dot(mix(f.p[i],f.p[(i+1)%f.p.size()],clamp(s.t,0.f,1.f))-e.b,e.r);
  while(start<last&&abs(slots[start+1].x-target)<abs(slots[start].x-target))start++;
  auto& slot=slots[start++];
  slot.kind=s.type;slot.name=s.name;
 }
 int portal=-1;
 if(count>=3&&!f.name.empty()&&!names.count(readableLabel(f.name))&&rng.yes(modern?.74f:.35f))portal=rng.i(count);
 // A shuffled cyclic ordering avoids cloned neighbours, even on long podiums.
 constexpr int boutique[]={Jewellery,Fashion,Fashion,Jewellery,Bakery,Fashion,Jewellery,Fashion};
 constexpr int highStreet[]={Diner,Pharmacy,Roast,Grocery,Bakery,Fashion,Fruit,Electronics,Diner,Jewellery,Pharmacy,Fashion,Grocery};
 constexpr int arcade[]={Fashion,Jewellery,Bakery,Electronics,Pharmacy,Fashion,Diner,Grocery,Jewellery,Electronics,Bakery};
 int offset=rng.i(137),family=rng.i(int(std::size(families)));
 for(int j=0;j<count;j++){
  auto& slot=slots[j];
  RNG local(slot.id+301);
  bool real=slot.kind>=0;
  if(!real&&j==portal){slot.name=readableLabel(f.name);if(!slot.name.empty())slot.kind=Lobby;}
  if(slot.kind<0){
   if(t.gallery){
    int prev=j?slots[j-1].kind:-1,next=j+1<count?slots[j+1].kind:-1;
    for(size_t k=0;k<std::size(boutique);k++){
     slot.kind=boutique[(offset+j+k)%std::size(boutique)];
     if(slot.kind!=prev&&slot.kind!=next)break;
    }
   }else slot.kind=modern?arcade[(offset+j)%std::size(arcade)]:highStreet[(offset+j)%std::size(highStreet)];
   for(int a=0;a<8;a++){
    slot.name=nameFor(family+17*j+a,slot.kind,local);
    if(names.insert(slot.name).second)break;
   }
  }
  // Adjacent diners can be different tenants even if they share the same
  // cuisine. Alternate the interiors if the hashes select identical variants.
  if(j&&slot.kind==Diner&&slots[j-1].kind==Diner&&((slot.id^slots[j-1].id)&1u)==0)slot.id^=1u;
  slot.project=!t.gallery&&local.yes(real?.55f:t.arcade?.49f:modern?.27f:.46f);
 }
 return slots;
}
} // namespace retail

void shopRow(Mesh& m,const Feature& f,int i,const Edge& e,const Architecture& t,int lod){
 auto run=retail::run(f,i,e,t);
 for(const auto& slot:retail::layout(f,i,run,t)){
  vec3 p=db.floorPoint(run.b+run.r*slot.x,.015f);
  float total=e.podium-p.y;
  float h=clamp(total,2.88f,5.08f);
  if(total>h)m.rect(p+Y*((total+h)*.5f),e.r*slot.w,Y*(total-h),{t.paint,FACADE});
  if(t.gallery){
   retail::Shopfront bay(m,p,e.r,slot.w,h,slot.kind,slot.name,slot.id,lod);
   bay.gallery=true;
   bay.closed=slot.kind==retail::Workshop;
   bay.frame={0x332f2c,METAL};bay.trim={0xb19773,METAL};
   bay.color=slot.id%3==0?SignColors{0xd5cdbb,0x231e19}:SignColors{0x242221,0xffedce};
   if(lod==0)bay.fascia(false);else bay.build(false);
  }else store(m,p,e.r,slot.w,h,slot.kind,slot.name,slot.id,lod,slot.project);
 }
}
namespace frontage {
void plinth(Mesh& m,const Feature& f,const Edge& e,const Architecture& t,int lod){
 if(!e.cls||e.shop||e.clipped||t.retail<2.8f||e.w<2.46f||e.podium-e.g<2.51f||abs(e.g-f.a)>3.f)return;
 RNG rng(e.id+4179);
 vec3 r=e.r,n=e.n;
 float w=min(e.w-.3f,t.curtain?4.6f:3.72f);
 float x=(e.w-w)*rng.range(-.36f,.36f);
 vec3 p=db.floorPoint(e.center+r*x,.04f)+n*.064f;
 float h=clamp(e.podium-p.y-.15f,2.38f,3.54f);
 bool gate=!t.publicUse&&!t.curtain&&rng.yes(.44f);
 Paint frame(t.accent,METAL);
 m.box(p+Y*h*.5f,r,w,h,.134f,frame);
 m.rect(p+n*.081f+Y*h*.5f,r*(w-.158f),Y*(h-.189f),gate?Paint(0x9ca5a1,SHUTTER):Paint(0x334444,GLASS),{0,0},{w*.34f,h*.43f});
 m.box(p+Y*h+n*.188f,r,w+.157f,.123f,.704f,{t.paint,CONCRETE});
 m.box(p+Y*.081f+n*.104f,r,w,.153f,.232f,frame);
 if(!gate){
  for(float k:{-.5f,0.f,.5f})m.box(p+r*k*(w*.473f)+Y*h*.5f+n*.103f,r,.047f,h,.072f,chrome);
  m.box(p+Y*2.166f+n*.119f,r,w,.063f,.097f,frame);
  if(lod>=2)for(float s:{-.094f,.094f})m.box(p+r*s+Y*1.14f+n*.193f,r,.034f,.65f,.083f,chrome);
  string label=retail::readableLabel(f.name);
  if(!label.empty()&&h>2.65f){
   vec3 sign=p+Y*((2.17f+h)*.5f)+n*.161f;
   m.box(sign,r,w-.05f,h-2.25f,.118f,dark);
   retail::signText(m,sign+n*.071f,r,w-.24f,h-2.37f,label,{0xe5d6b3,LABEL,.52f});
  }
 }else if(lod>=2){
  for(float s:{-.44f,.44f})m.box(p+r*w*s+Y*.287f+n*.129f,r,.18f,.051f,.103f,dark);
 }
 // Recessed strip windows over broad stretches of otherwise blank plinth.
 for(float side:{-1.f,1.f}){
  float available=e.w*.5f-w*.5f-side*x-.43f;
  if(available<1.6f)continue;
  vec3 c=p+r*side*(w*.5f+available*.5f+.21f)+Y*1.69f;
  m.box(c,r,available,1.66f,.11f,frame);
  if(!t.curtain&&gate)m.rect(c+n*.067f,r*(available-.12f),Y*1.53f,{0x565853,SHUTTER},{0,0},{available*.31f,.8f});
  else m.rect(c+n*.067f,r*(available-.12f),Y*1.53f,{t.accent,TOWER},{0,0},{max(1.f,round(available/1.53f)),1});
  m.box(c-Y*.876f+n*.063f,r,available+.081f,.083f,.28f,{t.paint,CONCRETE});
 }
}
void curtainWall(Mesh& m,const Feature& f,const Edge& e,const Architecture& t,int high,int lod){
 int count=modules(e,t);
 float base=e.podium,fh=(f.b-base)/e.levels,h=high*fh,bw=e.w/count;
 vec3 r=e.r,n=e.n,p=at(e.center,base);
 RNG rng(f.id+93);
 bool stone=rng.yes(t.arcade?.67f:.27f);
 Paint mullion(rng.yes(.62f)?0x9ca6a2:0x363f43,METAL);
 Paint band(stone?t.paint*.93f:t.paint*.67f,stone?STONE:METAL);
 float bandH=fh*t.spandrel;
 for(int k=0;k<high;k++){
  vec3 seam=p+Y*(k*fh+bandH*.5f);
  m.box(seam+n*.09f,r,e.w-.015f,bandH,.214f,band);
  m.box(seam+n*.154f+Y*(bandH*.5f),r,e.w,.061f,.287f,mullion);
  m.box(seam+n*.181f-Y*(bandH*.5f-.023f),r,e.w,.052f,.213f,dark);
  if(lod>=2&&t.arcade){
   m.box(seam+n*.241f-Y*(bandH*.5f-.07f),r,e.w,.052f,.167f,mullion);
   m.box(seam+n*.144f+Y*(fh*.815f-bandH*.5f),r,e.w,.046f,.091f,mullion);
  }
 }
 for(int j=0;j<count;j++){
  RNG local(hash32(e.id+u32(j)*13469u));
  vec3 q=p+r*(bw*(j+.5f)-e.w*.5f);
  float thick=t.arcade?.217f:j%4==0?.127f:.059f;
  m.box(q-r*(bw*.5f-thick*.5f)+Y*h*.5f+n*.125f,r,thick,h,t.arcade?.332f:.248f,stone&&t.arcade?band:mullion);
  if(t.arcade){
   for(float s:{-.163f,.163f})m.box(q+r*bw*s+Y*h*.5f+n*.126f,r,.052f,h,.113f,mullion);
  }
  for(int k=0;k<high;k++){
   auto center=q+Y*(k*fh+(fh+bandH)*.5f)+n*.107f;
   float wh=fh-bandH-.055f;
   if(t.arcade||local.yes(.43f)){
    // Secondary layer behind the aluminium grid. Roller blinds lowered by
    // different amounts, occasional interior lighting left on in one suite.
    bool lit=local.yes(.34f);
    auto crop=lit?local.pick(warmGlass):local.pick(dayGlass);
    inset(m,center,r*(bw-.062f),Y*wh,crop,lit?vec3(.96f,.99f,1):vec3(.78f,.91f,.98f),lit?.29f:.038f);
    if(local.yes(.47f)){
     float drop=wh*local.range(.15f,.84f);
     m.rect(center+Y*((wh-drop)*.5f)+n*.014f,r*(bw-.067f),Y*drop,{lit?0xc1b599u:0x5d7073u,SHUTTER,lit?.29f:.035f},{0,0},{bw*.29f,drop*.47f});
    }
   }
   if(t.arcade&&local.yes(t.ac)){
    acUnit(m,q+r*bw*.291f+Y*(fh*k+bandH*.52f)+n*.24f,r,min(.91f,bw*.339f),lod>=2&&k<3,local);
   }
  }
 }
 if(!t.arcade||f.name.empty()||!e.shop||e.w<13.f||high<2)return;
 for(const auto& s:f.shops)if(s.name==f.name)return;
 string title=retail::readableLabel(f.name);if(title.empty())return;
 // Give a shopping centre one identity on the longest street face. Its name
 // comes from the building, independently of the businesses at pavement level.
 for(size_t j=0;j<f.p.size();j++)if(f.p[j].y>0&&dist(f.p[j],f.p[(j+1)%f.p.size()])>e.w+.01f)return;
 float w=min(12.4f,e.w*.66f),height=clamp(bandH+.168f,1.f,1.67f);
 vec3 c=p+Y*(fh+bandH*.5f)+n*.537f;
 m.box(c,r,w,height,.45f,{0x263336,METAL});
 m.rect(c+n*.235f,r*(w-.094f),Y*(height-.082f),{0x293d3b,PLAIN,.18f});
 retail::outline(m,c+n*.251f,r,w-.18f,height-.16f,.022f,{0xc49962,METAL,.44f});
 retail::signText(m,c+n*.277f,r,w-.39f,height-.17f,title,{0xffe6aa,LABEL,1.f});
}
void services(Mesh& m,vec3 p,vec3 r,float w,float h,float fh,int high,int lod,u32 key){
 RNG rng(key);
 vec3 n=out(r);
 Paint pipe(rng.yes(.55f)?0x72695e:0xa7a699,METAL);
 m.rect(p+Y*h*.5f+n*.017f,r*.119f,Y*h,0x353837);
 if(lod<2){
  m.box(p+Y*h*.5f+n*.241f,r,.09f,h,.096f,pipe);
  return;
 }
 vec3 start=p+n*.241f;
 m.rod(start,start+Y*h,.048f,pipe,7);
 bool pair=rng.yes(.4f)&&w>2.f;
 if(pair){
  auto second=p+n*.227f-r*.11f;
  m.rod(second,second+Y*h,.028f,pipe,6);
 }
 for(int k=0;k<high;k++){
  vec3 q=p+Y*(k*fh+.316f)+n*.241f;
  m.box(q,r,.124f,.094f,.132f,pipe);
  if(pair&&k%2==0)m.bar(q-r*.11f,q-r*.25f-Y*.175f-n*.218f,.047f,.045f,pipe);
 }
}
void cables(Mesh& m,vec3 p,vec3 r,float w,u32 id){
 RNG rng(id+511);
 vec3 n=out(r);
 int spans=clamp(int(ceil(w/7.f)),1,16);
 float span=w/spans;
 for(int i=0;i<spans;i++){
  vec3 start=p+r*(i*span-w*.5f)+n*.417f+Y*.321f;
  float sag=rng.range(.072f,.251f);
  m.box(start,r,.047f,.25f,.2f,chrome);
  for(int wire=0;wire<2;wire++){
   vec3 last=start+Y*(wire*.074f);
   for(int k=1;k<=5;k++){
    float s=k/5.f;
    vec3 q=start+r*(span*s)+Y*(wire*.074f-4*s*(1-s)*sag);
    m.bar(last,q,.017f,.018f,rubber);last=q;
   }
  }
 }
}
} // namespace frontage
void detailBays(Mesh& m,const Feature& f,int,const Edge& e,const Architecture& t,int lod){
 frontage::plinth(m,f,e,t,lod);
 float low=e.podium,height=f.b-low;
 if(height<1.65f||e.w<1.55f||f.sub>=10||t.style==3)return;
 vec3 r=e.r,n=e.n;
 float fh=height/e.levels;
 // A side or party wall can be within a few metres of the player through an
 // adjoining building. Keep the recess and AC bodies but avoid hidden grilles.
 int level=e.cls?lod:1;
 float limit=!e.cls?10.f:level>1?27.f:15.f;
 int high=clamp(int(ceil(limit/fh)),1,e.levels);
 if(t.curtain||t.arcade){
  frontage::curtainWall(m,f,e,t,high,level);return;
 }
 int count=frontage::modules(e,t);
 float bw=e.w/count,h=high*fh;
 vec3 p=at(e.center,low)+n*.059f;
 vec2 offset=frontage::phase(e.id)*.127f;
 m.rect(p+Y*h*.5f,r*e.w,Y*h,{t.paint,t.mat},offset,offset+vec2(e.w*.34f,h*.34f));
 m.box(p+Y*.062f,r,e.w,.211f,.484f,{t.paint*.83f,CONCRETE});
 RNG rng(f.id+1709);
 Paint frame(rng.yes(.48f)?0xafb6b0:rng.yes(.68f)?0x777e7a:0x514f4a,METAL);
 bool ledge=rng.yes(.65f);
 for(int k=0;k<high;k++)if(ledge||k%3==0){
  vec3 q=p+Y*(fh*k+.107f);
  m.box(q+n*.089f,r,e.w,.157f,.273f,{t.accent,CONCRETE});
  m.rect(q+n*.017f-Y*.126f,r*e.w,Y*.098f,{t.paint*.49f,PLASTER});
 }
 for(int j=0;j<count;j++){
  vec3 q=p+r*((j+.5f)*bw-e.w*.5f);
  RNG local(hash32(e.id+u32(j)*17431u));
  bool balcony=local.yes(t.balcony);
  float pier=clamp((1.f-t.opening)*bw*.65f,.113f,.46f);
  vec3 pierColor=local.yes(.24f)?t.accent:t.paint;
  m.box(q-r*((bw-pier)*.5f)+Y*h*.5f+n*.067f,r,pier,h,.18f,{pierColor,FACADE});
  if(local.yes(t.old?.36f:.19f)){
   auto pipe=q+r*(bw*.5f-.085f);
   frontage::services(m,pipe,r,bw,h,fh,high,level,e.id+u32(j)*42677u);
  }
  for(int k=0;k<high;k++){
   u32 id=hash32(e.id^u32(j+4)*0x9e3779b9u^u32(k+1)*17171u);
   int detail=level>=2&&k<5?2:1;
   frontage::casement(m,q+Y*(fh*k),r,bw,fh,t.paint,id,detail,t.ac,balcony,t.opening,t.spandrel,frame);
  }
 }
 if(level>=2&&e.w>3.9f&&t.old)frontage::cables(m,p,r,e.w,e.id);
}
