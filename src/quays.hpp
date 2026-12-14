#pragma once
#include "mesh.hpp"

// Decimetre terrain alone rounds a straight quay into steps. Replace just
// the bank cells with triangles intersected against the surveyed plan.
namespace quays{
constexpr int seawall=136;
inline const Pack& data(){
 static const Pack cache=[](){Pack p;p.open("quays");return p;}();
 return cache;
}
struct Strip{
 vector<Feature> segments;
 vector<int> lookup,decks,rails;
 vector<u32> hidden;
 void load(Key k){
  lookup.clear();decks.clear();rails.clear();hidden.clear();
  segments=data().load(k);
  if(segments.empty())return;
  for(size_t j=0;j<segments.size();j++){
   auto&f=segments[j];
   if(f.k==85||f.k==87){
    auto& cells=f.k==85?lookup:decks;
    if(cells.empty())cells.assign(1024,-1);
    cells.at(f.id)=int(j);
   }else if(f.k==88)rails.push_back(int(j));
   else if(f.k==90)hidden.push_back(f.id);
  }
 }
 bool suppresses(const Feature&f)const{
  return f.k==2&&f.sub>=7&&(f.flags&32)&&std::find(hidden.begin(),hidden.end(),f.id)!=hidden.end();
 }
 void filter(vector<Feature>&ways)const{
  if(!hidden.empty())ways.erase(std::remove_if(ways.begin(),ways.end(),[&](const Feature&f){
   return suppresses(f);
  }),ways.end());
 }
 void fit(vector<Feature>&buildings)const{
  for(auto&patch:segments)if(patch.k==91)
   for(auto&f:buildings)if(f.id==patch.id)f.p=patch.p;
 }
 bool replaced(int x,int z)const{return !lookup.empty()&&lookup[x*32+z]>=0;}
 float sample(const vector<int>&cells,vec3 p,float floor,float outside)const{
  if(cells.empty())return floor;
  vec3 local=p-corner(key(p));int i=clamp(int(local.x/5),0,31),j=clamp(int(local.z/5),0,31);
  int index=cells[i*32+j];if(index<0)return floor;
  const auto&t=segments[index].p;
  for(size_t k=2;k<t.size();k+=3){
   vec3 a=t[k-2],u=t[k-1]-a,v=t[k]-a,d=p-a;
   float det=u.x*v.z-u.z*v.x;if(abs(det)<1e-8f)continue;
   float b=(d.x*v.z-d.z*v.x)/det,c=(u.x*d.z-u.z*d.x)/det;
   if(b>=-.00001f&&c>=-.00001f&&b+c<1.00001f)return a.y+u.y*b+v.y*c;
  }
  return outside;
 }
 float onBank(vec3 p,float floor)const{return sample(lookup,p,floor,.61f);}
 float onDeck(vec3 p)const{return sample(decks,p,-1.f,-1.f);}
 float pedestrian(vec3 p,float floor,float lift=0)const{
  float ground=onBank(p,floor)+lift;
  float deck=onDeck(p);
  // A through-deck may pass over a low pier. Keep both surfaces
  // available and never turn a pedestrian boardwalk into a road.
  return deck>0&&(deck-ground<2.1f||ground<.88f||p.y>deck-1.25f)?deck:ground;
 }
 bool guarded(vec3 p,vec3 q,float head)const{
  for(auto j:rails){
   const auto&line=segments[j].p;
   for(size_t i=1;i<line.size();i++){
    auto a=line[i-1],b=line[i];
    if(abs(q.x-a.x)>5.27f||abs(q.z-a.z)>5.27f)continue;
    auto nearest=foot(q,a,b);float gap=dist(q,nearest);
    if(gap<.26f&&q.y<nearest.y+1.12f&&q.y+head>nearest.y-.31f&&
       gap+.0001f<dist(p,foot(p,a,b)))return true;
   }
  }
  return false;
 }
 static void rail(Mesh&g,vec3 a,vec3 b,int lod){
  float run=dist(a,b);if(run<.01f)return;
  auto axis=unit(horiz(b-a));
  Paint frame(0x465b5c,METAL),cap(0xc9a673,METAL);
  g.bar(a-Y*.14f,b-Y*.14f,.125f,.43f,{0x96948a,CONCRETE});
  if(!lod)return;
  g.bar(a+Y*1.08f,b+Y*1.08f,.106f,.071f,cap);
  for(float y:{.23f,.91f})g.bar(a+Y*y,b+Y*y,.045f,.055f,frame);
  int bays=max(1,int(ceil(run/1.82f)));
  for(int j=0;j<bays;j++){
   auto p=mix(a,b,float(j)/bays),q=mix(a,b,float(j+1)/bays);
   g.box(p+Y*.53f,axis,.073f,1.08f,.117f,frame);
   if(lod>=2&&dist(p,q)>.28f){
    g.box(p+Y*.127f,axis,.157f,.128f,.15f,frame);
    g.pane((p+q)*.5f+Y*.571f,q-p-axis*.05f,Y*.67f,{0x698b90,RAILGLASS});
    g.bar(p+Y*.98f,q+Y*.98f,.061f,.023f,{0xffd497,PLAIN,.37f});
   }
  }
  g.box(b+Y*.53f,axis,.073f,1.08f,.117f,frame);
 }
 void detail(Mesh&g,int lod)const{
  for(const auto&f:segments){
   if(f.k>=90)continue; // Survey corrections and map centrelines.
   if(f.k==85||f.k==87){
    auto start=u32(g.v.size());
    bool deck=f.k==87;
    for(auto p:f.p)g.vertex(p,Y,flat(p)*.28f,deck?Paint(0xd0c1a8,STONE):Paint(0xaca7a0,GROUND));
    for(u32 j=0;j<f.p.size();j++)g.idx.push_back(start+j);
    if(deck&&lod)for(size_t j=2;j<f.p.size();j+=3)
     g.tri(f.p[j]-Y*.335f,f.p[j-1]-Y*.335f,f.p[j-2]-Y*.335f,{0x696d69,CONCRETE});
    continue;
   }
   if(f.k==89){
    vec3 p=f.p.front();
    g.box(at(p,p.y*.5f-.18f),X,.85f,p.y-.32f,.85f,{0x918e85,CONCRETE});
    if(lod)g.box(p-Y*.557f,X,1.42f,.47f,1.42f,{0xa7a49b,CONCRETE});
    continue;
   }
   for(size_t j=1;j<f.p.size();j++){
    vec3 a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.012f)continue;
    if(f.k==88){rail(g,a,b,lod);continue;}
    vec3 floorA=at(a,.34f),floorB=at(b,.34f);
    g.quad(floorA,floorB,b,a,{0x969187,seawall},{0,0},{length*.42f,(a.y+b.y)*.21f});
    if(lod==0)continue;
    g.quad(floorB,floorA,a,b,{0x969187,seawall},{0,0},{length*.42f,(a.y+b.y)*.21f});
    if(length<.21f||abs(a.y-b.y)>length*.43f)continue;
    auto d=unit(horiz(b-a));
    g.bar(a-Y*.027f,b-Y*.027f,.265f,.152f,{0xd5cfbf,SLAB});
    // A continuous dark tide band. Recess a small fender at intervals,
    // leaving a smooth cap at the top of the wall.
    g.box(at((a+b)*.5f,.824f),d,length+.018f,.28f,.066f,{0x3e4844,ROCK});
    if(length>2.7f&&lod>=2&&(f.id%4)==1){
     vec3 m=(a+b)*.5f;
     g.box(at(m,(m.y+.65f)*.5f),d,.214f,m.y-.88f,.275f,0x353431);
     g.box(at(m,m.y-.49f),d,.266f,.066f,.306f,{0x545c5c,METAL});
    }
   }
  }
 }
};
// Cross-tile joins and route guidance also query unstreamed tiles.
inline const Strip* cached(Key k){
 if(!data().index.count(k))return nullptr;
 static map<Key,Strip> cache;
 auto it=cache.find(k);
 if(it==cache.end()){
  if(cache.size()>=8)cache.clear();
  it=cache.try_emplace(k).first;it->second.load(k);
 }
 return &it->second;
}
inline float walkHeight(vec3 p,float lift=0){
 float y=db.ground(p);
 auto bank=cached(key(p));
 return bank?bank->pedestrian(p,y,lift):y+lift;
}
// A 2-D pin selects the public deck, even where an industrial pier
// underneath would otherwise catch it at the lower elevation.
inline vec3 mapPoint(vec3 p){
 auto bank=cached(key(p));
 if(!bank)return db.floorPoint(p);
 float deck=bank->onDeck(p);
 return at(p,deck>0?deck:bank->onBank(p,db.ground(p)));
}
// A surveyed bridge can feed a boardwalk from the side. Reserve the
// opening on the actual rail segment, including the bevel at a turn.
template<class Gaps>
void reserve(Gaps&gaps,vec3 a,vec3 b){
 if(max(a.y,b.y)<1.2f||min(a.y,b.y)>11.5f)return;
 if(key(a)==key(b)){
  auto bank=cached(key(a));
  if(!bank||bank->decks.empty())return;
 }
 float l=dist(a,b);if(l<.01f)return;
 int n=max(1,int(ceil(l/.16f)));
 for(int i=0;i<=n;i++){
  float t=float(i)/n;
  auto p=mix(a,b,t);
  if(auto bank=cached(key(p));bank&&abs(bank->onDeck(p)-p.y)<.42f)
   gaps.add(t-.21f/l,t+.21f/l);
 }
}
}
