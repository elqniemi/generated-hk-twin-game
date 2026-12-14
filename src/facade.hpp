#pragma once
#include "shop_display.hpp"
#include "houses.hpp"
#include "macchina_layout.hpp"
#include "facade_bays.hpp"
#include "facade_edges.hpp"
#include "facade_services.hpp"
#include "facade_districts.hpp"
#include "facade_workplaces.hpp"

namespace retail {
// Preserve the original default survey layout when the world seed changes.
// The state is local to this row. Style, stock and unmapped shop streams
// still use the player's seed, and no global seed needs to be exchanged.
RNG registeredLayout(u32 id){
 constexpr u32 surveySeed=852;
 RNG rng(id);
 rng.s=hash32(id^hash32(surveySeed));
 return rng;
}
}

struct Architecture : townscape::Finish {
 int mat,style;float ac,bayWidth,balcony,retail;int floors;
 bool curtain,arcade,old,publicUse,gallery,house=false;
 float opening,spandrel;
 explicit Architecture(const Feature& f):Finish(f){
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
  curtain=townscape::curtainWall(f);
  if(curtain)arcade=false;
  old=style==0&&h<56.f;
  constexpr int surfaces[]={PLASTER,FACADE,PLASTER,FACADE,CONCRETE,STAINS};
  mat=curtain?TOWER:arcade?STONE:rng.pick(surfaces);
  ac=curtain||gallery?0.f:arcade?.36f:old?rng.range(.44f,.83f):rng.range(.31f,.68f);
  balcony=curtain||arcade||style==2?0.f:rng.yes(.32f)?.62f:.076f;
  bayWidth=curtain?rng.range(1.31f,1.88f):arcade?rng.range(3.21f,4.41f):rng.range(2.46f,3.54f);
  opening=curtain?.982f:arcade?.93f:rng.range(.725f,.885f);
  spandrel=curtain?rng.range(.155f,.319f):arcade?.326f:rng.range(.28f,.42f);
  if(gallery){
   screen=townscape::Grid;street=townscape::Boutique;
   accent=rgb(0x9d805f);
   if(!curtain)paint=rgb(0xd6cbb8);
  }
  if(publicUse){street=townscape::Local;skin=townscape::Plain;balcony=0;}
  if(curtain&&!gallery){
   if(screen==townscape::Fluted){bayWidth=rng.range(1.22f,1.53f);spandrel=.174f;}
   if(screen==townscape::Visor)spandrel=.296f;
   if(screen==townscape::Frame)bayWidth=rng.range(1.59f,1.98f);
  }else if(!curtain&&!arcade&&style==0){
   bayWidth=residentialPitch(bayWidth,rng);
   switch(skin){
    case townscape::Canvas:
     balcony=.09f;opening=.764f;spandrel=.39f;break;
    case townscape::Loggia:
     balcony=.64f;opening=.841f;spandrel=.29f;break;
    case townscape::Ribbon:
     balcony=.02f;opening=.884f;spandrel=.413f;break;
    case townscape::Ceramic:mat=MOSAIC;opening=.793f;spandrel=.34f;break;
    case townscape::Piers:opening=.738f;spandrel=.304f;break;
    case townscape::Plain:break;
   }
  }
  if(curtain)bayWidth=towerPitch();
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
  id=hash32(f.id^hash32(i+174));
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
  shop=mapped||transferred;
  if(!shop&&!t.publicUse&&!t.house&&cls!=1){
   // A changing shop on the adjacent wall would change the return width
   // of a measured corner, sometimes removing its narrowest tenant.
   int edges=int(f.p.size()),prev=(i+edges-1)%edges,next=(i+1)%edges;
   bool corner=std::any_of(f.shops.begin(),f.shops.end(),[&](const Shop& s){return s.edge==prev||s.edge==next;})||
               aliases.moved.count(frontage::Overlaps::key(f.id,u16(prev)))||
               aliases.moved.count(frontage::Overlaps::key(f.id,u16(next)));
   shop=(corner?retail::registeredLayout(id):RNG(id)).yes(rate);
  }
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
namespace frontage {
// The shell builder already classifies every edge. Keep its immutable style
// and one byte per edge in the near tile. Store indices so neither growing
// the table nor moving a tile invalidates references into a building survey.
struct Elevations {
 enum class Band : u8 { Skip, Party, Wall, Shops };
 struct Host {
  u32 parcel,first;
  vec2 lo,hi;
  Architecture style;
  bool near(vec3 eye,float range)const{
   // Pad for float round-off in the exact segment test at large coordinates.
   vec2 p=flat(eye),d=p-clamp(p,lo,hi);
   return dot(d,d)<=(range+.0625f)*(range+.0625f);
  }
 };
 vector<Host> rows;
 vector<Band> hints;
 Band* record(size_t parcel,const Feature&f,const Architecture&t){
  if(f.sub==3||f.sub>=10||f.p.empty())return nullptr;
  vec2 lo=flat(f.p.front()),hi=lo;
  for(vec3 p:f.p){lo=min(lo,flat(p));hi=max(hi,flat(p));}
  size_t first=hints.size();
  rows.push_back({u32(parcel),u32(first),lo,hi,t});
  hints.resize(first+f.p.size());
  return hints.data()+first;
 }
 static Band band(const Edge&e){
  return e.w<1.9f?Band::Skip:!e.cls?Band::Party:e.shop?Band::Shops:Band::Wall;
 }
};
} // namespace frontage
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
vec2 roomGrid(const Edge& e){return phase(e.id)*4.f+vec2(256,0);}
vec2 towerGrid(const Edge& e,const Architecture& t){
 // Leave the bottom 256 repeats for other uses of the TOWER material.
 // Upper V addresses encode the screen profile and count from the roof.
 return t.towerAddress(e.id);
}
vec3 towerGlass(const Architecture& t){
 return t.curtain?t.paint:mix(t.accent,vec3(.17f,.28f,.36f),.63f);
}
vec2 flatOrigin(const Architecture& t){
 // Phase is at most 66, with at most 160 quarter-width bays. An integer
 // shift of 128 per treatment is invisible to the repeating lite atlas.
 return vec2(64+128*int(t.skin),0);
}
vec3 railColour(const Architecture& t){
 return mix(t.paint,t.accent,t.skin==townscape::Loggia?.74f:t.skin==townscape::Ceramic?.54f:.22f);
}
vec3 mullionColour(const Architecture& t){
 if(t.screen==townscape::Frame)return mix(t.accent,rgb(0xf1dfbf),.67f);
 if(t.screen==townscape::Fluted)return mix(t.paint,rgb(0xd0e6ea),.76f);
 return mix(t.paint,t.accent,.49f);
}
vec3 glassBand(const Architecture& t){
 if(t.screen==townscape::Visor)return mix(t.paint,vec3(.88f),.41f);
 if(t.screen==townscape::Lantern)return t.paint*.52f;
 return mix(t.paint,t.accent,.27f)*.72f;
}
void tower(Mesh& m,const Edge& e,const Architecture& t,float base,bool far,u32 owner=0){
 float h=e.top-base,fh=h/e.levels;
 int cols=modules(e,t);
 vec2 uv=towerGrid(e,t);
 vec3 c=at(e.center,base);
 vec3 glass=towerGlass(t);
 float tag=t.spandrel;
 if(!far&&e.cls&&owner&&e.w>3.6f)tag=Reflection::sample(c,e.n,owner).tower(tag);
 m.rect(c+Y*(h*.5f),e.r*e.w,Y*h,{glass,TOWER,tag},uv,uv+vec2(cols,e.levels));
 // Beyond the local street, an entire face is just the original quad.
 // The filtered ribs, setbacks, refuge floors and crown share its address.
 if(far||e.w<3.6f||h<5)return;
 bool flutes=t.screen==townscape::Fluted,frame=t.screen==townscape::Frame;
 bool visor=t.screen==townscape::Visor,lit=t.screen==townscape::Lantern;
 vec3 metal=mullionColour(t);
 int stride=t.screenStride();
 float module=e.w/cols;
 // Deep vertical fins have folded returns. Flat spandrels live in the
 // glass shader, so no distant geometry fights a coplanar window strip.
 for(int j=0;j<cols;j+=stride){
  float width=min(module*.29f,frame?.349f:lit?.268f:flutes?.163f:.119f);
  vec3 p=c+e.r*(module*j-e.w*.5f+width*.5f)+Y*(h*.5f);
  if(flutes){
   auto tip=p+e.n*.376f,left=p-e.r*width*.5f,right=p+e.r*width*.5f;
   m.rect((left+tip)*.5f,tip-left,Y*h,{metal,METAL});
   m.rect((tip+right)*.5f,right-tip,Y*h,{metal*.81f,METAL});
  }else{
   float reach=(frame||lit)?.327f:.086f;
   m.rect(p+e.n*reach,e.r*width,Y*h,{metal,METAL});
   if(frame||lit){
    for(float side:{-.5f,.5f})
     m.rect(p+e.r*(width*side)+e.n*(reach*.5f),e.n*reach,Y*h,{metal*.73f,METAL});
    if(lit&&j%(stride*2)==0)m.rect(p+e.n*(reach+.012f),e.r*(width*.24f),Y*h,{t.trimLight(),PLAIN,.43f});
   }
  }
 }
 if(visor||frame){
  int step=visor?1:4;
  for(int j=step;j<e.levels;j+=step){
   vec3 lip=c+Y*(h-fh*(j-t.spandrel));
   float depth=visor?.434f:.372f,apron=visor?.116f:.281f;
   m.rect(lip+e.n*depth,e.r*e.w,Y*apron,{metal,METAL});
   m.rect(lip+e.n*(depth*.5f)-Y*(apron*.5f),e.r*e.w,e.n*depth,{metal*.57f,SLAB});
  }
 }
 // A recessed ventilation floor breaks long runs of curtain wall. The
 // shader supplies its louvres and the inset lights between the outrigger
 // shelves. Count down from the roof even on a sloping podium.
 for(int j=t.firstRefuge();j<e.levels-2;j+=t.refugePitch()){
  vec3 centre=c+Y*(h-fh*(j+.5f));
  for(float sign:{-1.f,1.f}){
   auto ledge=centre+Y*(fh*.435f*sign);
   m.rect(ledge+e.n*.45f,e.r*e.w,Y*(fh*.098f),{metal,METAL});
   m.rect(ledge+e.n*.225f-Y*(fh*.049f),e.r*e.w,e.n*.45f,{metal*.48f,SLAB});
  }
 }
 if(e.levels<5)return;
 float cap=min(fh*.57f,lit?1.67f:frame?.86f:flutes?.57f:.29f);
 auto crown=c+Y*(h-cap*.5f)+e.n*.456f;
 m.rect(crown,e.r*e.w,Y*cap,{lit?t.paint*.5f:metal,METAL});
 m.rect(crown-e.n*.228f-Y*(cap*.5f),e.r*e.w,e.n*.456f,{metal*.59f,SLAB});
 if(lit||frame||(t.pattern&1))
  m.rect(crown+e.n*.011f-Y*(cap*.32f),e.r*e.w,Y*(cap*.116f),{t.trimLight(),PLAIN,lit?.94f:.33f});
}
Paint shellWindows(const Architecture& t){
 int width=clamp(int(round((t.opening-.72f)*18)),0,3);
 int span=clamp(int(round((t.spandrel-.28f)*21)),0,3);
 return {t.paint,WINDOWS,.001f*(1+width+4*span+(t.old?16:0))};
}
// Group one or two stacks into a projecting upper wing. Its front stays on
// the measured room grid, so individual casements can move out to meet it
// when the close face streams in. Everything below the sign zone is flush.
struct Wings {
 int start[2]={-1,-1},span=0,first=0;
 float reach=0;
 Wings(const Edge& e,const Architecture& t,int count,bool economical=false,u32 owner=0){
  if(economical||t.house||t.publicUse||e.clipped||count<3||e.levels<6||
     t.skin==townscape::Plain||t.skin==townscape::Ribbon||(!e.cls&&e.w<14.f))return;
  float fh=(e.top-e.podium)/e.levels;
  if(fh<2.35f||fh>4.5f)return;
  first=e.shop?int(ceil(townscape::signZone(t.street)/fh)):2;
  if(e.levels-first<4)return;
  RNG rng(e.id^0x2fab163u);
  if(!rng.yes(e.cls?.88f:.55f))return;
  bool broad=t.skin==townscape::Loggia||t.skin==townscape::Piers;
  span=clamp(broad?2+rng.i(2):1+rng.i(2),1,count-2);
  reach=e.cls?rng.range(.638f,broad?1.16f:.894f):.45f;
  if(count>=span*2+3&&rng.yes(.72f)){
   start[0]=rng.i((count-2*span+1)/2);
   start[1]=count-span-start[0];
  }else start[0]=rng.i(count-span+1);
  if(owner){
   float module=e.w/count;
   for(auto&slot:start)if(slot>=0){
    vec3 back=at(e.b,e.podium+first*fh)+e.r*(module*(slot+span*.5f));
    float room=Projection(back,e.r,module*span-.036f,e.top-back.y,reach+.148f).fit(owner);
    if(room<reach+.147f)slot=-1;
   }
   if(start[0]<0)std::swap(start[0],start[1]);
   if(start[0]<0)span=0;
  }
 }
 bool contains(int j)const{
  for(int x:start)if(x>=0&&j>=x&&j<x+span)return true;
  return false;
 }
 void build(Mesh& m,const Edge& e,const Architecture& t,int count,vec2 origin)const{
  if(!span)return;
  float bw=e.w/count,fh=(e.top-e.podium)/e.levels;
  float width=bw*span,rise=fh*(e.levels-first);
  auto r=e.r,n=e.n;
  bool recessed=t.skin==townscape::Loggia;
  bool tile=t.skin==townscape::Ceramic;
  vec3 trim=tile?mix(t.paint,rgb(0xf8ebd3),.64f):mix(t.paint,t.accent,.74f);
  for(int x:start)if(x>=0){
   auto back=at(e.center,e.podium+first*fh)+r*(bw*(x+span*.5f)-e.w*.5f);
   auto face=back+n*reach;
   vec2 uv=origin+vec2(x*.25f,0);
   m.rect(face+Y*(rise*.5f),r*width,Y*rise,shellWindows(t),uv,uv+vec2(span,e.levels-first)*.25f);
   for(float sign:{-1.f,1.f}){
    auto corner=face+r*(width*.5f*sign);
    auto side=corner+Y*(rise*.5f);
    m.rect(side-n*(reach*.5f),-n*reach*sign,Y*rise,{trim*.77f,tile?MOSAIC:FACADE},{0,0},{reach*.27f,rise*.27f});
    m.rect(side-r*(.116f*sign)+n*.017f,r*.232f,Y*rise,{trim,PLASTER},{0,0},{.078f,rise*.29f});
   }
   for(float y:{0.f,rise})
    m.rect(back+n*(reach*.5f)+Y*y,r*width,n*reach,{trim*.72f,SLAB});
   // Bands tie the outer piers together. The balcony edge casts a short
   // shadow under each group, even after the railings have streamed out.
   int step=recessed?max(1,(e.levels+15)/16):max(4,e.levels/5);
   float apron=recessed?.39f:.231f;
   for(int k=first;k<e.levels;k+=step){
    auto ledge=face+Y*(fh*(k-first));
    m.rect(ledge+n*.143f+Y*(apron*.5f),r*width,Y*apron,{railColour(t),CONCRETE});
    m.rect(ledge+n*.072f,r*width,n*.144f,{trim*.6f,SLAB});
   }
  }
 }
};
void flats(Mesh& m,const Edge& e,const Architecture& t,float base,bool far,u32 owner=0){
 float h=e.top-base;
 int columns=modules(e,t);
 vec3 c=at(e.center,base);
 // One continuous grid per elevation. The integer atlas offset survives
 // GL_REPEAT in the lite renderer. Full quality uses it as a stable cell
 // address and varies the crops without breaking the floor datum.
 vec2 start=phase(e.id)+flatOrigin(t);
 m.rect(c+Y*(h*.5f),e.r*e.w,Y*h,shellWindows(t),start,start+vec2(columns,e.levels)*.25f);
 if(far||e.w<4||e.levels<4)return;
 // The same pier interval used by detailBays. Keep it inside the
 // lower solid profiles, with a folded return for oblique street views.
 int stride=t.skin==townscape::Piers?2:3+(e.id%3);
 float bw=e.w/columns;
 float width=clamp((1.f-t.opening)*bw*.65f,.113f,.46f);
 for(int j=0;j<columns;j+=stride){
  auto p=c+e.r*(j*bw-e.w*.5f+width*.5f)+Y*h*.5f;
  float depth=e.cls?(t.skin==townscape::Piers?.38f:.179f):.044f;
  int material=t.skin==townscape::Ceramic?MOSAIC:PLASTER;
  m.rect(p+e.n*depth,e.r*width,Y*h,{mix(t.paint,t.accent,.68f),material},{0,0},{width*.27f,h*.27f});
  for(float k:{-.5f,.5f})m.rect(p+e.r*width*k+e.n*depth*.5f,e.n*depth,Y*h,{t.accent*.71f,CONCRETE});
 }
 if(e.cls){
  float fh=h/e.levels;
  bool ribbon=t.skin==townscape::Ribbon;
  int interval=ribbon?max(1,e.levels/18):max(3,e.levels/6);
  float size=ribbon?.32f:.121f,reach=ribbon?.339f:.178f;
  for(int k=interval;k<e.levels;k+=interval){
   auto p=c+Y*(fh*k+size*.5f);
   m.rect(p+e.n*reach,e.r*e.w,Y*size,{t.accent,CONCRETE});
   m.rect(p+e.n*reach*.5f-Y*size*.5f,e.r*e.w,e.n*reach,{t.paint*.56f,SLAB});
  }
 }
 Wings(e,t,columns,false,owner).build(m,e,t,columns,start);
}
// Continue an occupied stack above the individually fitted storeys.
// Four faces cover the whole rise. The front shares the exact upper wall
// UV grid, so no apartment changes occupant as the close mesh streams in.
void upperBay(Mesh& m,const Edge& e,const Architecture& t,vec3 q,float bw,float fh,
              int column,int high,float depth,bool balcony){
 int levels=e.levels-high;
 if(!e.cls||levels<=0||bw<2.f||(!balcony&&depth<=0))return;
 auto r=e.r,n=e.n;
 float width=bw*(balcony?.952f:t.opening+.053f);
 float reach=balcony?.68f:depth+.093f;
 vec3 bottom=q+Y*(fh*high)-n*.064f,front=bottom+n*(reach+.064f),rise=Y*(levels*fh);
 vec2 uv=phase(e.id)+flatOrigin(t)+vec2(column*.25f,0);
 m.rect(front+rise*.5f,r*width,rise,shellWindows(t),uv,uv+vec2(1,levels)*.25f);
 for(float s:{-.5f,.5f}){
  vec3 a=front+r*width*s,b=bottom+r*bw*s;
  m.quad(a,b,b+rise,a+rise,{t.paint*.73f,FACADE},{0,0},{reach*.32f,rise.y*.32f});
 }
 for(float roof:{0.f,1.f}){
  auto a=bottom+rise*roof,b=front+rise*roof;
  m.quad(a-r*bw*.5f,a+r*bw*.5f,b+r*width*.5f,b-r*width*.5f,{t.paint*.76f,SLAB});
 }
 if(balcony&&levels<=17)for(int j=0;j<levels;j++){
  vec3 ledge=front+Y*(j*fh);
  m.rect(ledge+n*.203f+Y*.224f,r*width,Y*.448f,{railColour(t),CONCRETE});
  m.rect(ledge+n*.102f,r*width,n*.205f,{t.paint*.72f,SLAB});
  m.rect(ledge+n*.204f+Y*.431f,r*width,Y*.041f,{t.accent,METAL});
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
void shell(Mesh& m,const Feature& f,const Architecture& t,bool far,bool economical=false,
           const roofs::Profile*profile=nullptr,const Feature*survey=nullptr,
           const roofs::Front*front=nullptr,frontage::Elevations::Band*hints=nullptr){
 if(f.sub>=10){landmark(m,f);return;}
 auto use=t.house?frontage::Workplace::Plain:frontage::workplace(f,t.publicUse,t.street);
 int letter=-1;
 if(use!=frontage::Workplace::Plain){
  float longest=11.f;
  for(size_t j=0;j<f.p.size();j++)if(f.p[j].y>0){
   float span=dist(f.p[j],f.p[(j+1)%f.p.size()]);
   if(span>longest){letter=int(j);longest=span;}
  }
 }
 if(profile)profile->cover(m,survey?*survey:f);
 else{
  auto top=f.p;for(auto&v:top)v.y=f.b;
  m.polygon(top,{},{0x979b99,SLAB});
 }
 for(size_t i=0;i<f.p.size();i++){
  Edge e(f,i,t);
  if(hints)hints[i]=frontage::Elevations::band(e);
  if(e.w<.04f)continue;
  vec3 a=e.b,b=e.a;
  float floorH=e.podium;
  float low=f.a>e.g+4.5f?f.a-.3f:min(f.a-.26f,min(db.ground(a),db.ground(b))-.72f);
  Paint material(t.curtain?mix(t.paint,vec3(.62f),.5f):t.paint,t.curtain?STONE:t.mat);
  if(use!=frontage::Workplace::Plain)material={t.paint,use==frontage::Workplace::School?MOSAIC:CONCRETE};
  if(f.id==macchina::block&&i==0){
   // The gallery is a contiguous part of the street. Open its ground floor
   // along the surveyed wall instead of carving into it with a shader.
   low=floorH;e.shop=false;
  }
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
   frontage::backing(m,a,b,e.r,low,floorH,material,economical);
  }else if(floorH>low){
   m.quad(at(a,low),at(b,low),at(b,floorH),at(a,floorH),e.shop?Paint(0x456169,TOWER):material,
          {0,0},e.shop?vec2(max(1.f,round(e.w*.46f)),1):vec2(e.w*.24f,(floorH-low)*.24f));
  }
  if(front&&!far)front->lower(m,int(i),e,t,false);
  if(f.b<=floorH+.01f)continue;
  if(use!=frontage::Workplace::Plain&&e.w>4.6f&&f.b-floorH>3.3f){
   frontage::workElevation(m,f,e,t,use,far||economical,int(i)==letter);
  }else if(t.style==3||e.w<1.6f){
   m.quad(at(a,floorH),at(b,floorH),at(b,f.b),at(a,f.b),material,{0,0},{e.w*.28f,(f.b-floorH)*.28f});
  }else if(t.curtain||t.arcade)frontage::tower(m,e,t,floorH,far||economical,f.id);
  else frontage::flats(m,e,t,floorH,far||economical,f.id);
  if(!far&&!economical&&e.w>4)m.box(at(e.center,f.b-.135f),e.r,e.w,.34f,.34f,{t.paint,CONCRETE});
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
 RNG rng=shops.empty()?RNG(e.id):registeredLayout(e.id);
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
  float chance=real?.55f:t.arcade?.49f:modern?.27f:.46f;
  if(t.street==townscape::Neon)chance=modern?.8f:.94f;
  if(t.street==townscape::Market)chance+=.13f;
  slot.project=!t.gallery&&local.yes(chance);
 }
 return slots;
}
} // namespace retail

namespace frontage {
// A public stair can rise through a retail edge without the station
// renderer's shaft mask. Keep this part of the reveal open to the rear of
// the recess. The canopy and steps themselves belong to the passage mesh.
void stairBay(Mesh& m,vec3 p,vec3 r,float width,float height,vec3 paint){
 vec3 n=out(r);
 float cap=min(.87f,max(.093f,height-3.13f));
 vec3 soffit=p+Y*(height-cap);
 m.rect(soffit+Y*cap*.5f-n*.031f,r*width,Y*cap,{paint,FACADE},{0,0},{width*.41f,cap*.31f});
 m.rect(soffit-n*.861f,r*width,n*1.67f,{0xb7b6ac,PLATE});
 if(width>.52f){
  m.box(soffit-n*.471f-Y*.045f,r,width-.17f,.076f,.137f,{0x4c5051,METAL});
  m.rect(soffit-n*.471f-Y*.086f,r*(width-.23f),n*.095f,{0xffedcd,PLAIN,1.108f});
 }
}
}

void shopRow(Mesh& m,const Feature& f,int i,const Edge& e,const Architecture& t,int lod,
             const vector<u32>&walkIns={}){
 auto run=retail::run(f,i,e,t);
 float previous=-100.f;
 int previousKind=-1,previousVariant=-1;
 std::set<string> observed;
 for(const auto& s:f.shops)if(s.edge==i)observed.insert(retail::readableLabel(s.name));
 if(e.transferred)for(const auto& s:*e.transferred)observed.insert(retail::readableLabel(s.name));
 int count=frontage::modules(e,t);
 float module=e.w/count;
 for(const auto& slot:retail::layout(f,i,run,t)){
  vec3 p=db.floorPoint(run.b+run.r*slot.x,.132f);
  // Survey terrain is sometimes above the nominal shop lintel on the
  // uphill end of a long wall. Never lift a fascia through the flats above.
  float total=e.podium-p.y;
  float h=clamp(total,2.88f,5.08f);
  if(total>h)m.rect(p+Y*((total+h)*.5f),e.r*slot.w,Y*(total-h),{t.paint,FACADE});
  if(total<h)p.y=e.podium-h;
  const auto& zones=frontage::transit();
  auto free=zones.frontageSpan(p,e.r,slot.w,h);
  bool trimmed=free.second<slot.w-.001f;
  bool stair=trimmed&&zones.stair(p,e.r,slot.w,h);
  float width=slot.w;
  if(trimmed&&free.second>=2.4f){
   // Clad only the strip behind the portal. The station mask cuts the
   // actual opening at its own angle, independent of this presentation.
   for(float side:{-1.f,1.f}){
    float gap=.5f*(slot.w-free.second)-free.first*side;
    if(gap<=.01f)continue;
    auto center=p+e.r*side*((slot.w-gap)*.5f);
    if(stair&&zones.stair(center,e.r,gap,h))frontage::stairBay(m,center,e.r,gap,h,t.paint);
    else m.rect(center+Y*h*.5f-e.n*.017f,e.r*gap,Y*h,{t.paint,FACADE});
   }
   p+=e.r*free.first;width=free.second;
  }
  retail::Shopfront bay(m,p,e.r,width,h,slot.kind,slot.name,slot.id,lod);
  bay.aged=t.old;bay.owner=f.id;
  if(slot.kind==previousKind&&bay.variant==previousVariant)bay.variant=(bay.variant+1)%3;
  bay.identify(observed.count(slot.name)>0,t.street);
  previousKind=slot.kind;previousVariant=bay.variant;
  bay.above=e.top-p.y-h;
  if(trimmed||total<2.65f||zones.hit(p,e.r,width,0,1.78f,h))
   bay.keepInside(free.second<2.4f);
  bool project=slot.project&&!bay.restricted;
  if(project){
   // Anchor to the closest pier inside this tenant's boundary. A secondary
   // blade may be omitted where two neighbours need the same bracket.
   float center=dot(p-e.b,e.r),x=round((center+bay.mountX)/module)*module;
   float limit=width*.5f-.191f;
   if(abs(x-center)>limit)x+=x<center?module:-module;
   if(abs(x-center)<=limit)bay.mountX=x-center;
   float axis=center+bay.mountX;
   bay.setback=t.curtain?.49f:t.arcade?.84f:1.174f;
   float height=townscape::signZone(t.street);
   auto reach=retail::marquee::request(t.street,slot.id);
   if(axis-previous<1.17f||zones.hit(p+e.r*bay.mountX,e.r,.39f,0,reach,h+height))project=false;
   else previous=axis;
  }
  if(t.gallery){
   bay.gallery=true;
   bay.closed=slot.kind==retail::Workshop;
   bay.frame={0x332f2c,METAL};bay.trim={0xb19773,METAL};
   bay.color=slot.id%3==0?SignColors{0xd5cdbb,0x231e19}:SignColors{0x242221,0xffedce};
  }
  if(!stair&&!trimmed&&std::find(walkIns.begin(),walkIns.end(),slot.id)!=walkIns.end()){
   // The retained room supplies the entire glazed opening, sill and stock.
   // Keep the sign and awning in this face's shadow and irradiance pass.
   bay.closed=false;
   bay.fascia(project);bay.canopy();
   bay.spill();
  }else if(bay.entrance&&stair){
   if(bay.observed)bay.fascia(false);
   else frontage::stairBay(m,p,e.r,width,h,t.paint);
  }else if(lod==0)bay.fascia(project);else bay.build(project);
 }
}
namespace frontage {
void plinth(Mesh& m,const Feature& f,const Edge& e,const Architecture& t,int lod){
 if(!e.cls||e.shop||e.clipped||t.retail<2.8f||e.w<2.46f||e.podium-e.g<2.51f||abs(e.g-f.a)>3.f)return;
 if(transit().hit(at(e.center,e.g),e.r,e.w,0,.65f,max(4.f,e.podium-e.g)))return;
 RNG rng(e.id+4179);
 vec3 r=e.r,n=e.n;
 float w=min(e.w-.3f,t.curtain?4.6f:3.72f);
 float x=(e.w-w)*rng.range(-.36f,.36f);
 vec3 p=db.floorPoint(e.center+r*x,.04f)+n*.064f;
 if(e.podium-p.y<2.46f)return;
 float h=clamp(e.podium-p.y-.15f,2.38f,3.54f);
 bool gate=!t.publicUse&&!t.curtain&&rng.yes(.44f);
 bool residential=!t.publicUse&&!t.curtain&&!t.arcade;
 bool lobby=residential&&lod>=2&&!gate;
 Paint frame(t.accent,METAL);
 if(gate)m.box(p-n*.052f+Y*h*.5f,r,w,h,.092f,frame);
 else m.box(p+Y*h*.5f,r,w,h,.134f,frame);
 if(lobby)vestibule(m,p,r,w,h,frame,e.id);
 else if(gate)Roller(m,p+n*.022f,r).build(w-.154f,h-.042f,e.id,t.old?0x858b85:0x9ca5a1,lod>=2,true);
 else m.rect(p+n*.081f+Y*h*.5f,r*(w-.158f),Y*(h-.189f),{0x334444,GLASS},{0,0},{w*.34f,h*.43f});
 m.box(p+Y*h+n*.188f,r,w+.157f,.123f,.704f,{t.paint,CONCRETE});
 if(gate)m.box(p+Y*.029f+n*.011f,r,w,.102f,.119f,frame);
 else{
  m.box(p+Y*.081f+n*.104f,r,w,.153f,.232f,frame);
  float z=lobby?.201f:.103f;
  for(float k:{-.5f,0.f,.5f})m.box(p+r*k*(w*.473f)+Y*min(h,2.17f)*.5f+n*z,r,.047f,min(h,2.17f),.072f,chrome);
  m.box(p+Y*2.166f+n*(z+.016f),r,w,.063f,.097f,frame);
  if(lod>=2)for(float s:{-.094f,.094f}){
   auto q=p+r*s+Y*1.14f+n*(z+.09f);
   m.box(q,r,.034f,.65f,.041f,chrome);
   for(float end:{-.282f,.282f})m.box(q+Y*end-n*.058f,r,.034f,.033f,.122f,chrome);
  }
  string label=retail::readableLabel(f.name);
  if(!label.empty()&&h>2.65f){
   vec3 sign=p+Y*((2.17f+h)*.5f)+n*.161f;
   m.box(sign,r,w-.05f,h-2.25f,.118f,dark);
   retail::signText(m,sign+n*.071f,r,w-.24f,h-2.37f,label,{0xe5d6b3,LABEL,.52f});
  }
 }
 // Recessed strip windows over broad stretches of otherwise blank plinth.
 for(float side:{-1.f,1.f}){
  float available=e.w*.5f-w*.5f-side*x-.43f;
  if(available<1.6f)continue;
  vec3 c=p+r*side*(w*.5f+available*.5f+.21f)+Y*min(1.69f,e.podium-p.y-.938f);
  m.box(c,r,available,1.66f,.11f,frame);
  u32 id=e.id+(side>0?7117:3011);
  if(residential)serviceWindows(m,c,r,available,e.podium,t.paint,frame,id,gate,lod>=2,t.old);
  else if(!t.curtain&&gate)m.rect(c+n*.067f,r*(available-.12f),Y*1.53f,{0x565853,SHUTTER},{0,0},{available*.31f,.8f});
  else{
   auto uv=phase(id);
   m.rect(c+n*.067f,r*(available-.12f),Y*1.53f,{mix(t.accent,vec3(.21f,.31f,.34f),.61f),TOWER},uv,uv+vec2(max(1.f,round(available/1.53f)),1));
  }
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
 if(!t.gallery&&t.screen!=townscape::Grid){
  mullion={mullionColour(t),METAL};
  band={glassBand(t),t.screen==townscape::Frame?STONE:METAL};
 }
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
   if(t.arcade&&!t.gallery){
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
   if(t.gallery&&lod>=2){
    // Wide shopping centres retain their upper glazed returns, without
    // using the domestic curtain and security grille atlas crops.
    for(float side:{-.313f,.313f})
     m.box(center+r*(side*bw)+n*.043f,r,.027f,wh,.109f,mullion);
    m.box(center+Y*wh*.332f+n*.094f,r,bw-.062f,.061f,.204f,mullion);
   }
   if(t.arcade&&local.yes(t.ac)){
    float width=min(.91f,bw*.339f),y=k?bandH*.52f:max(bandH*.52f,.327f+width*.37f);
    auto unit=q+r*bw*.291f+Y*(fh*k+y)+n*.24f;
    if(k||!transit().hit(unit-Y*.65f,r,width+.24f,-.21f,.631f,1.14f))
     acUnit(m,unit,r,width,lod>=2&&k<3,local);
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
 constexpr u32 pvc[]={0x857a66,0xb6b8a7,0x897f73,0x655e52,0xa5aa9b};
 Paint pipe(rng.pick(pvc),METAL);
 m.rect(p+Y*h*.5f+n*.167f,r*.144f,Y*h,{0x483e30,STAINS},{0,0},{.064f,h*.28f});
 if(lod<2){
  m.box(p+Y*h*.5f+n*.241f,r,.09f,h,.096f,pipe);
  return;
 }
 vec3 start=p+n*.267f;
 m.rod(start,start+Y*h,.052f,pipe,7);
 bool pair=rng.yes(.62f)&&w>2.f;
 if(pair){
  auto second=p+n*.244f-r*.11f;
  m.rod(second,second+Y*h,.03f,{0x857969,METAL},6);
 }
 for(int k=0;k<high;k++){
  vec3 q=start+Y*(k*fh+.316f);
  m.box(q-n*.043f,r,pair?.24f:.134f,.091f,.213f,pipe);
  if(k>=5)continue;
  m.rect(q+n*.069f,r*.137f,Y*.019f,dark);
  if(pair&&k%2==0)m.bar(q-r*.11f,q-r*.25f-Y*.175f-n*.218f,.047f,.045f,pipe);
  if(rng.yes(.57f)){
   vec3 elbow=q+Y*(fh*.34f);
   auto bend=elbow-r*.226f+Y*.212f;
   m.bar(elbow,bend,.061f,.063f,pipe);
   m.bar(bend,bend-n*.287f,.064f,.061f,pipe);
  }
 }
}
void cableRun(Mesh& m,vec3 p,vec3 r,float w,u32 id,int columns){
 RNG rng(id+511);
 vec3 n=out(r);
 // Match the brackets to the masonry piers. Keep the highest wire below
 // the first AC shelf, even for a four-wire run on a compact storey.
 int spans=clamp(int(ceil(w/6.1f)),1,min(columns,16));
 auto anchor=[&](int i){
  float x=w*(round(float(i*columns)/spans)/columns-.5f);
  return clamp(x,.14f-w*.5f,w*.5f-.14f);
 };
 int wires=2+rng.i(3);
 float elevation=rng.range(.171f,.208f);
 for(int i=0;i<=spans;i++){
  vec3 start=p+r*anchor(i)+n*.572f+Y*elevation;
  m.box(start-n*.284f,r,.046f,.207f,.608f,chrome);
  m.box(start+n*.027f,r,.073f,.289f,.054f,dark);
  if(i==spans)break;
  float span=anchor(i+1)-anchor(i);
  if(rng.yes(.64f)){
   auto c=start+r*.179f-n*.154f-Y*.022f;
   m.box(c,r,.244f,.233f,.324f,{0x787970,METAL});
   m.rect(c+n*.171f,r*.221f,Y*.199f,{0xb7b8ab,PLATE});
   m.rect(c+n*.178f+Y*.049f,r*.142f,Y*.036f,0xebc259);
   m.bar(c+Y*.104f,c+Y*.363f-n*.252f-r*.147f,.033f,.037f,rubber);
  }
  for(int wire=0;wire<wires;wire++){
   float sag=rng.range(.053f,elevation-.047f);
   float up=wire*.021f;
   float gauge=wire?.014f:.027f;
   vec3 last=start+Y*up;
   for(int k=1;k<=5;k++){
    float s=k/5.f;
    vec3 q=start+r*(span*s)+Y*(up-4*s*(1-s)*sag)+n*(.107f*s*(1-s));
    m.bar(last,q,gauge,gauge,rubber);last=q;
   }
  }
 }
}
void cables(Mesh& m,vec3 p,vec3 r,float w,u32 id){
 cableRun(m,p,r,w,id,max(1,int(round(w/2.97f))));
}
} // namespace frontage
void detailBays(Mesh& m,const Feature& f,int i,const Edge& e,const Architecture& t,int lod,bool economical=false){
 if(lod>=2&&t.old&&e.shop){
  auto run=retail::run(f,i,e,t);
  frontage::utilityReturn(m,e.b,run.b,e.r,e.podium,e.id);
  frontage::utilityReturn(m,run.a,e.a,e.r,e.podium,e.id+9551);
 }
 if(lod>=2&&!e.cls&&!e.clipped&&t.old&&e.w>3.64f&&t.retail>2.6f)
  frontage::passage(m,at(e.center,e.g),e.r,e.w,e.podium,t.paint,t.accent,e.id);
 if(!t.house&&!(f.id==macchina::block&&i==0)){
  if(!e.cls&&!e.clipped&&!e.shop&&t.style!=3&&t.retail>2.62f&&abs(e.g-f.a)<3.f)
   frontage::serviceWall(m,at(e.center,e.g),e.r,e.w,e.podium,t.paint,f.id,e.id,t.old,lod>=2&&!economical);
  else frontage::plinth(m,f,e,t,lod);
 }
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
 // Avoid a thin strip of flat windows on the last few residential floors.
 if(level>1&&e.levels-high<=3)high=e.levels;
 int count=frontage::modules(e,t);
 frontage::Wings wings(e,t,count,economical,f.id);
 frontage::WindowClearance openings(at(e.center,low),r,e.w,height,count,e.levels,
                                    wings.span?wings.reach:0.f,f.id);
 frontage::Reflection street;
 if(!economical&&e.cls)street=frontage::Reflection::sample(e.center,e.n,f.id);
 float bw=e.w/count,h=high*fh;
 vec3 p=at(e.center,low)+n*.059f;
 vec2 offset=frontage::phase(e.id)*.127f;
 m.rect(p+Y*h*.5f,r*e.w,Y*h,{t.paint,t.mat},offset,offset+vec2(e.w*.34f,h*.34f));
 m.box(p+Y*.062f,r,e.w,.211f,.484f,{t.paint*.83f,CONCRETE});
 RNG rng(f.id+1709);
 Paint frame(rng.yes(.48f)?0xafb6b0:rng.yes(.68f)?0x777e7a:0x514f4a,METAL);
 bool ledge=t.skin==townscape::Ribbon||rng.yes(.65f);
 for(int k=0;k<high;k++)if(ledge||k%3==0){
  vec3 q=p+Y*(fh*k+.107f);
  m.box(q+n*.089f,r,e.w,.157f,.273f,{t.accent,CONCRETE});
  m.rect(q+n*.017f-Y*.126f,r*e.w,Y*.098f,{t.paint*.49f,PLASTER});
 }
 for(int j=0;j<count;j++){
  vec3 q=p+r*((j+.5f)*bw-e.w*.5f);
  RNG local(hash32(e.id+u32(j)*17431u));
  bool balcony=local.yes(t.balcony);
  if(t.skin==townscape::Loggia&&t.balcony>.5f&&count>=3)
   balcony=(j+int(e.id%3))%3!=1;
  RNG profile(hash32(e.id+u32(j)*8191u));
  float depth=!balcony&&e.cls&&bw>2.f&&profile.yes(t.old?.39f:.67f)?profile.range(.219f,.493f):0.f;
  float projection=wings.contains(j)?wings.reach:0.f;
  float free=openings.sweep(j,0,e.levels);
  if(high<e.levels&&(balcony||depth>0.f)){
   float need=projection+.059f+(balcony?.912f:depth+.134f);
   float above=free>=need?free:openings.sweep(j,high,e.levels-high);
   if(above>=need)frontage::upperBay(m,e,t,q+n*projection,bw,fh,j,high,depth,balcony);
  }
  float pier=clamp((1.f-t.opening)*bw*.65f,.113f,.46f);
  vec3 pierColor=local.yes(.24f)?t.accent:t.paint;
  if(t.skin==townscape::Ceramic&&j%5>=3)pierColor=mix(t.paint,rgb(0xf6e9ce),.59f);
  if(t.skin==townscape::Piers&&j%2==0)pierColor=mix(t.paint,t.accent,.66f);
  auto pillar=q-r*((bw-pier)*.5f)+n*.067f;
  int straight=projection>0?min(wings.first,high):high;
  Paint surface(pierColor,t.skin==townscape::Ceramic?MOSAIC:FACADE);
  m.box(pillar+Y*(straight*fh*.5f),r,pier,straight*fh,.18f,surface);
  if(straight<high)m.box(pillar+n*projection+Y*((high+straight)*fh*.5f),r,pier,(high-straight)*fh,.18f,surface);
  if(local.yes(t.old?.41f:.211f)||(t.old&&j==count-1&&e.cls)){
   auto pipe=q+r*(bw*.5f-.153f);
   // Terminate on a clear floor band above high canopies or stair roofs.
   int start=0;
   while(start<straight&&frontage::transit().hit(pipe+Y*(fh*start),r,.593f,-.044f,.352f,fh))++start;
   if(start<straight&&(free>.444f||openings.sweep(j,start,straight-start)>.444f))
    frontage::services(m,pipe+Y*(fh*start),r,bw,(straight-start)*fh,fh,straight-start,level,e.id+u32(j)*42677u);
  }
  for(int k=0;k<high;k++){
   u32 id=hash32(e.id^u32(j+4)*0x9e3779b9u^u32(k+1)*17171u);
   int detail=level>=2&&k<5?2:1;
   auto ground=q+Y*(fh*k)+n*(k>=straight?projection:0.f);
   bool clearance=k<2&&frontage::transit().hit(ground-Y*.13f,r,bw,0,1.47f,fh);
   if(clearance&&frontage::transit().hit(ground-Y*.13f,r,bw,0,1.47f,fh,true))continue;
   frontage::BayFinish finish{depth,t.old,!t.publicUse,k==0,e.cls?t.skin:townscape::Plain,t.accent};
   finish.street=street;
   finish.cell=frontage::roomGrid(e)+vec2(j,e.levels-k-1);
   finish.top=k+1==high;
   finish.stack=hash32(e.id+u32(j)*432937u);
   finish.bracket=e.shop&&k*fh<townscape::signZone(t.street);
   finish.clearance=openings.opening(j,k,free,.059f+(k>=straight?projection:0.f));
   // A high bus flag can reach a low residential apron. Retain the window
   // and omit projecting fittings where the roof or flag needs the space.
   if(clearance){
    finish.depth=0;finish.clothes=false;finish.skin=townscape::Plain;
    finish.clearance=min(finish.clearance,.359f);
   }
   frontage::fittedCasement(m,ground,r,bw,fh,t.paint,id,detail,clearance?0.f:t.ac,balcony&&!clearance,t.opening,t.spandrel,frame,finish);
  }
 }
 if(level>=2&&e.w>3.9f&&t.old&&!frontage::transit().hit(p,r,e.w,0,.68f,.95f)&&
    (openings.room>.79f||frontage::Projection(p,r,e.w-.03f,.95f,.71f).fit(f.id)>.70f))
  frontage::cableRun(m,p,r,e.w,e.id,count);
}
