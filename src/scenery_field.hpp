#pragma once
#include "nature_data.hpp"
#include "metro.hpp"

// Static reservations are independent of draw distance, scene construction
// order and seed. Assemble them lazily from the compact survey packs. The
// large majority of vegetation queries touch only one small spatial bin.
namespace scenery {
enum Kind:u8 {Link,Path,Stair,Deck,Street,Viaduct,Fixture,Tree};
struct Span {
 vec3 a,b;
 float half;
 Kind kind;
 u32 id;
 float height=0;
 bool walk()const{return kind<=Deck;}
 bool elevated()const{return kind==Deck||kind==Viaduct;}
 bool traffic()const{return kind==Street||kind==Viaduct;}
 // Walking lines are not curb surveys. Preserve measured roadside trees
 // and furniture wherever one person still fits on the centre of a route.
 float width(bool surveyed)const{
  if(!surveyed||kind>=Deck)return half;
  return min(half,kind==Stair?.63f:.405f);
 }
 float floor(vec3 q)const{
  return elevated()?q.y:db.ground(q);
 }
 float clearance()const{
  if(height>0)return height;
  if(traffic())return 4.86f;
  return kind==Fixture?2.45f:2.28f;
 }
 float underside()const{return kind==Viaduct?.89f:kind==Deck?.46f:.16f;}
 bool crosses(vec3 p,float height,vec3 nearest)const{
  float level=floor(nearest);
  return p.y<level+clearance()&&p.y+height>level-underside();
 }
};
constexpr vec3 peakBoard{-1559.86f,0,5279.16f},cecilBoard{3394.8f,0,4148.1f};
inline const Pack& parkSurvey(){static const auto survey=[](){Pack p;p.open("parks");return p;}();return survey;}
// Retain the occupied floor interval, so a clear space below a concourse
// or a genuinely elevated podium is available for planting and signs.
struct Building {
 vec3 lo,hi;
 u32 id;
 vector<vec3> outline;
 explicit Building(Feature&f):lo(f.p.front()),hi(lo),id(f.id),outline(std::move(f.p)){
  for(auto p:outline){lo=min(lo,p);hi=max(hi,p);}
  lo.y=f.a-.14f;hi.y=f.b;
 }
 bool blocks(vec3 p,float margin,float height)const{
  if(p.y+height<=lo.y||p.y>=hi.y||p.x+margin<lo.x||p.z+margin<lo.z||
     p.x-margin>hi.x||p.z-margin>hi.z)return false;
  bool inside=false;
  vec3 a=outline.back();
  for(auto b:outline){
   if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)inside=!inside;
   if(len2(horiz(foot(p,a,b)-p))<=sq(margin))return true;
   a=b;
  }
  return inside;
 }
};
struct Chunk {
 Key id{1<<28,0};
 vector<Span> spans;
 vector<Building> mass;
 void read(Key k){
  id=k;spans.clear();mass.clear();
  for(auto&f:highways::streetBlocks(k))
   if(f.id!=1103118632u&&f.p.size()>=3)mass.emplace_back(f);
  auto add=[&](vec3 p,float radius,Kind kind,u32 tag,float height=0){
   spans.push_back({p,p,radius,kind,tag,height});
  };
  auto line=[&](const Feature&f,float half,Kind kind){
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];
    if(len2(horiz(b-a))>.002f)spans.push_back({a,b,half,kind,f.id});
   }
  };
  for(auto&f:db.paths.load(k)){
   // Covered and grade-separated approaches use their fitted Strip below.
   if((f.flags&15)!=1||f.sub==10||f.sub==14)continue;
   line(f,f.sub==12?.77f:f.sub==24?.48f:.64f,Link);
  }
  for(auto&f:highways::load(k)){
   if(f.k==4&&!f.p.empty()){
    if(f.sub==4)add(f.p.front(),.21f,Fixture,f.id);
    continue;
   }
   if(f.k!=2||(f.flags&64))continue;
   bool bridge=(f.flags&32)&&f.id!=nature::lugardViaduct;
   bool drive=f.sub<=6;
   float half=f.a*.5f;
   if(!drive&&!bridge&&f.sub<=8){
    auto&ways=nature::habitat().ways;
    if(auto it=ways.find(f.id);it!=ways.end())
     half=it->second==3?1.69f:clamp(half,.39f,2.5f);
   }
   if(!bridge){line(f,half,drive?Street:Path);continue;}
   auto plan=highways::plan(f);
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];
    if(!(f.flags&2048)){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
    float width=half;
    if(plan){
     vec3 side=out(unit(horiz(b-a)));
     float l=plan->gain(j-1),r=plan->gain(j);
     a+=side*(.5f*l);b+=side*(.5f*r);
     width+=.5f*max(abs(l),abs(r));
    }
    spans.push_back({a,b,width,drive?Viaduct:Deck,f.id});
   }
  }
  auto& walks=walkway::network();
  for(auto i:walks.near(k)){
   auto&s=walks.strips[i];
   if(s.tube()||key(s.a)!=k)continue;
   auto fit=s.footprint();
   spans.push_back({fit.a,fit.b,fit.half+.06f,Deck,s.id,s.covered()?3.4f:2.28f});
  }
  auto raw=nature::habitat().pack.decode(k);
  if(!raw.empty()){
   if(raw.size()<1089)throw std::runtime_error("Truncated habitat mask");
   Reader r(raw);r.cur+=1089;
   while(r.more()){
    Feature f(r);
    if(f.sub==1)line(f,f.a*.5f,Stair);
    else if(!f.p.empty())add(f.p.front(),f.sub==3?1.2f:f.sub==2?.43f:.21f,Fixture,f.id);
   }
  }
  for(auto p:{peakBoard,cecilBoard})if(key(p)==k)add(p,.52f,Fixture,0);
  streets::Map survey;survey.load(k,true);
  for(auto&m:survey.marks){
   if(m.layer==streets::Tree)add(m.p,clamp(m.radius,.041f,.66f),Tree,m.id,clamp(m.type*.25f,1.72f,28.f));
   if(m.layer==streets::Lamp||m.layer==streets::NamePlate||m.layer==streets::Signal)
    add(m.p,.121f,Fixture,m.id,m.layer==streets::Lamp?10.3f:m.layer==streets::Signal?4.5f:2.97f);
  }
  for(auto&f:parkSurvey().load(k))if(f.k==70)
   add(f.p[0],clamp(.0005f*f.flags,.045f,.62f),Tree,f.id,f.a);
 }
};
inline const Chunk& source(Key k){
 static array<Chunk,128> cache;
 auto& slot=cache[(k.first&15)+16*(k.second&7)];
 if(slot.id!=k)slot.read(k);
 return slot;
}
// The ownership key is the first point, sometimes kilometres from the final
// segment. scenery.hk adds only keys beyond the usual 3x3 neighbourhood.
inline const Pack& remoteLinks(){
 static const auto links=[](){Pack p;p.open("scenery");return p;}();
 return links;
}
template<class Visit> inline void owners(Key k,Visit visit){
 for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++)visit(Key{k.first+x,k.second+z});
 auto bytes=remoteLinks().decode(k);Reader r(bytes);
 while(r.more()){
  int x=r.get<int16_t>(),z=r.get<int16_t>();
  visit(Key{x,z});
 }
}
struct Field {
 static constexpr int side=10;
 static constexpr float reach=15.f;
 Key id{1<<28,0};
 vector<Span> spans;
 array<vector<u32>,side*side> bins;
 vector<Building> mass;
 int cell(float x)const{return clamp(int(floor(x*(side/T))),0,side-1);}
 void add(const Span& s){
  vec3 a=min(s.a,s.b)-corner(id)-(reach+s.half),b=max(s.a,s.b)-corner(id)+reach+s.half;
  if(a.x>T||a.z>T||b.x<0||b.z<0)return;
  for(int x=cell(a.x);x<=cell(b.x);x++)for(int z=cell(a.z);z<=cell(b.z);z++)
   bins[x+z*side].push_back(u32(spans.size()));
  spans.push_back(s);
 }
 void read(Key k){
  id=k;spans.clear();
  for(auto&b:bins)b.clear();
  mass.clear();
  vec3 origin=corner(k);
  owners(k,[&](Key owner){
   const auto& chunk=source(owner);
   for(auto&s:chunk.spans)add(s);
   for(auto&b:chunk.mass)
    if(b.hi.x>=origin.x-reach&&b.hi.z>=origin.z-reach&&
       b.lo.x<=origin.x+T+reach&&b.lo.z<=origin.z+T+reach)mass.push_back(b);
  });
 }
 // Visit the actual closest point on each swept segment. Vertical checks
 // come after the inexpensive horizontal test, important on dense grades.
 template<class Predicate> bool test(vec3 p,float radius,Predicate accept)const{
  vec3 local=p-corner(id);
  for(auto j:bins[cell(local.x)+cell(local.z)*side]){
   auto&s=spans[j];
   auto q=foot(p,s.a,s.b);
   float d2=len2(horiz(q-p));
   if(d2<sq(s.half+radius)&&accept(s,q,d2))return true;
  }
  return false;
 }
 bool built(vec3 p,float radius,float height,u32 ignore=0)const{
  for(const auto&b:mass)if((!ignore||b.id!=ignore)&&b.blocks(p,radius,height))return true;
  return false;
 }
 bool path(vec3 p,float margin,float height,bool surveyed)const{
  return test(p,margin,[&](const Span&s,vec3 q,float d2){
   return s.walk()&&d2<sq(s.width(surveyed)+margin)&&s.crosses(p,height,q);
  });
 }
};
inline const Field& local(vec3 p){
 static array<Field,32> cache;
 auto k=key(p);
 auto& slot=cache[(k.first&7)+8*(k.second&3)];
 if(slot.id!=k)slot.read(k);
 return slot;
}
inline bool blocked(vec3 p,float radius,float height,u32 ignore=0){
 auto& field=local(p);
 return field.built(p,radius,height,ignore)||field.test(p,radius,[&](const Span&s,vec3 nearest,float){
  if((ignore&&s.id==ignore)||(s.kind!=Fixture&&s.kind!=Tree))return false;
  return s.crosses(p,height,nearest);
 });
}
}
