#pragma once
#include "nature_data.hpp"
#include "mesh.hpp"

namespace nature {
// Flight geometry is split into short runs at generation time. The owner
// of the original way may be hundreds of metres away from the last step.
// Each occupied tile reads the same source vertices, emits just its own
// runs and keeps the neighbouring treads which cross into its footprint.
struct HillRun {
 vec3 a,b,u,v;
 u32 id;
 float width;
 bool rail,approach;
 vec3 mid()const{return (a+b)*.5f;}
 template<class Emit>static void each(const Feature&f,Emit emit){
  if(f.p.size()<2)return;
  // Share each mitre, including at a change of heading and at the seam
  // between two generated runs. Both arms can shorten their common
  // section without opening a corner.
  vector<vec3> section(f.p.size());
  for(size_t i=0;i<f.p.size();i++){
   auto incoming=i?horiz(f.p[i]-f.p[i-1]):vec3(0);
   auto outgoing=i+1<f.p.size()?horiz(f.p[i+1]-f.p[i]):vec3(0);
   auto u=out(unit(incoming,unit(outgoing,X))),v=out(unit(outgoing,unit(incoming,X)));
   auto axis=unit(u+v,u);
   section[i]=axis*(.5f*f.a/max(.62f,dot(axis,u)));
  }
  for(size_t i=1;i<f.p.size();i++){
   auto d=horiz(f.p[i]-f.p[i-1]);if(length(d)<.07f)continue;
   auto&u=section[i-1];auto&v=section[i];
   // The oriented area of both end triangles has to stay positive.
   // Limiting only the centre-line projection misses a concave turn.
   float shear=abs(cross(u,v).y),limit=.89f*min(dot(u,out(d)),dot(v,out(d)));
   if(shear>limit&&limit>0){float factor=limit/shear;u*=factor;v*=factor;}
  }
  for(size_t j=1;j<f.p.size();j++){
   auto a=horiz(f.p[j-1]),b=horiz(f.p[j]);float l=dist(a,b);if(l<.07f)continue;
   auto left=section[j-1],right=section[j];
   int n=max(1,int(ceil(l/9.f)));
   for(int i=0;i<n;i++){
    float s=float(i)/n,t=float(i+1)/n;
    emit(HillRun{mix(a,b,s),mix(a,b,t),mix(left,right,s),mix(left,right,t),f.id,f.a,f.b>0,
                 f.id==99294548u&&j==1});
   }
  }
 }
};
struct Tread {
 vec3 a,b,c,d;
 float end;
 // Near the edge of the survey a metre-scale tread has vertices rounded
 // to about 2 mm. Apply a distance tolerance to the half-plane tests so
 // short treads and both sides of a turn share continuous contact.
 static constexpr float margin=.0025f;
 bool contains(vec3 p)const{
  auto side=[&](vec3 from,vec3 to){
   auto edge=to-from;
   float area=cross(edge,p-from).y;
   return area>=0||area*area<=sq(margin)*dot(edge,edge);
  };
  return side(a,b)&&side(b,c)&&side(c,d)&&side(d,a);
 }
};
struct HillFlight {
 vec2 lo,hi;
 vector<Tread> steps;
 void build(const HillRun&run){
  // Lay out risers with the actual rise along the path. Long, nearly
  // level landings and steeper pitches can occur in the same survey
  // section. Dividing the run into equal distances makes tiny steps at
  // one end and tall ones at the other. Bound the shortest tread too.
  float length=dist(run.a,run.b);
  array<float,49> advance{};
  int samples=clamp(int(ceil(length/.195f)),1,int(advance.size())-1);
  float previous=db.ground(run.a);
  for(int i=1;i<=samples;i++){
   float h=db.ground(mix(run.a,run.b,float(i)/samples));
   advance[i]=advance[i-1]+clamp(abs(h-previous)/.152f,length/(samples*1.35f),1.f);
   previous=h;
  }
  int n=int(ceil(advance[samples]));
  lo=hi=flat(run.a);steps.reserve(n);
  float from=0;int cursor=1;
  for(int j=0;j<n;j++){
   float target=advance[samples]*((j+1.f)/n);
   while(cursor<samples&&advance[cursor]<target)cursor++;
   float fraction=(target-advance[cursor-1])/(advance[cursor]-advance[cursor-1]);
   float to=j+1==n?1.f:(cursor-1+fraction)/samples;
   auto p=mix(run.a,run.b,from),q=mix(run.a,run.b,to);
   auto u=mix(run.u,run.v,from),v=mix(run.u,run.v,to);
   // Resolve the high side at each tread, rather than sloping a step
   // all the way across a steep hillside. On a near-vertical rock cut
   // terminate the tread in the bank instead of raising the centreline
   // by metres to reach a distant contour at the edge.
   float base=max(db.ground(p),db.ground(q));
   float summit=max(base,db.ground((p+q)*.5f));
   auto limit=[&](float sign){
    auto level=[&](float t){
     auto a=p+u*(t*sign),b=q+v*(t*sign);
     return max(max(db.ground(a),db.ground(b)),db.ground((a+b)*.5f));
    };
    float h=level(1);if(h<=base+.13f){summit=max(summit,h);return 1.f;}
    float l=0,r=1;
    for(int i=0;i<7;i++){
     float m=.5f*(l+r);if(level(m)>base+.13f)r=m;else l=m;
    }
    summit=max(summit,level(l));return l;
   };
   float left=limit(-1),right=limit(1);
   float top=summit+.065f;
   Tread step{at(p-u*left,top),at(p+u*right,top),at(q+v*right,top),at(q-v*left,top),to};
   for(auto point:{step.a,step.b,step.c,step.d}){
    lo=min(lo,flat(point));hi=max(hi,flat(point));
   }
   steps.push_back(step);
   from=to;
  }
 }
 float support(vec3 p,float floor)const{
  if(p.x<lo.x-Tread::margin||p.z<lo.y-Tread::margin||p.x>hi.x+Tread::margin||p.z>hi.y+Tread::margin)return floor;
  for(auto&t:steps)if(t.a.y>floor&&t.contains(p))floor=t.a.y;
  return floor;
 }
 void draw(Mesh&m,const HillRun&run)const{
  bool ascending=db.ground(run.a)<=db.ground(run.b);
  auto finish=habitat().finish(run.id);
  bool cutStone=finish==Finish::Stone||finish==Finish::Setts||finish==Finish::Pavers;
  int tread=cutStone?STONE_TREAD:HILL_TREAD;
  if(finish==Finish::Gravel)tread=PATH_GRAVEL;
  if(finish==Finish::Earth)tread=PATH_EARTH;
  if(finish==Finish::Timber)tread=PATH_TIMBER;
  for(int j=0;j<int(steps.size());j++){
   auto&t=steps[j];
   float width=.5f*(dist(t.a,t.b)+dist(t.c,t.d));
   float length=dist(run.a,run.b)*(t.end-(j?steps[j-1].end:0.f));
   if(width<.008f)continue;
   u32 tint=cutStone?0x9f9e97:hash32(run.id+u32(j))%3?0xc0b29d:0xaca38f;
   Paint stone(tint,tread,-width);
   m.quad(t.a,t.b,t.c,t.d,stone,{0,ascending?length:0},{width,ascending?0:length});
   auto face=[&](vec3 a,vec3 b,float adjacent=-1e6f){
    float span=dist(a,b);if(span<.008f)return;
    float bottom=min(min(db.ground(a),db.ground(b)),db.ground((a+b)*.5f))-.085f;
    bottom=max(bottom,adjacent);
    float h=a.y-bottom;if(h<.002f)return;
    m.quad(at(a,bottom),at(b,bottom),b,a,{cutStone?0x76746du:0x887866u,cutStone?STONE_RISER:HILL_RISER},{0,0},{span,-h});
   };
   auto riser=[&](vec3 a,vec3 b,int k){
    if(k<0||k>=int(steps.size()))return face(a,b);
    // At a rock cut two neighbours need not extend equally far into
    // the bank. Close any exposed return down to the actual ground.
    auto&other=steps[k];
    auto left=k<j?other.d:other.b,right=k<j?other.c:other.a;
    auto x=foot(left,a,b),y=foot(right,a,b);
    face(a,x);face(x,y,other.a.y);face(y,b);
   };
   riser(t.a,t.b,j-1);riser(t.c,t.d,j+1);face(t.b,t.c);face(t.d,t.a);
  }
 }
};
struct HillSteps {
 vector<HillFlight> runs;
 float support(vec3 p,float y)const{
  for(auto&run:runs)y=run.support(p,y);
  return y;
 }
 static const map<Key,vector<Key>>& sources(){
  static const auto all=[](){
   map<Key,vector<Key>> table;
   auto raw=db.grade.decode({1000,3});Reader r(raw);
   while(r.more()){
    Key k{r.get<int16_t>(),r.get<int16_t>()},source{r.get<int16_t>(),r.get<int16_t>()};
    table[k].push_back(source);
   }
   return table;
  }();
  return all;
 }
 template<class Emit>void load(Key k,int lod,Emit emit){
  auto&table=sources();auto source=table.find(k);
  if(source==table.end()||lod<1)return;
  auto l=corner(k),h=l+vec3(T);
  for(auto tile:source->second){
   auto raw=habitat().pack.decode(tile);Reader r(raw);
   array<u8,1089> mask;r.bytes(mask.data(),mask.size());
   while(r.more()){
    Feature f(r);if(f.sub!=1)continue;
    HillRun::each(f,[&](const HillRun&run){
     auto low=min(run.a,run.b)-run.width,high=max(run.a,run.b)+run.width;
     if(low.x>h.x||high.x<l.x||low.z>h.z||high.z<l.z)return;
     // Keep the first mapped segment off the Mount Austin carriageway.
     if(run.approach)return;
     auto*flight=lod==2?&runs.emplace_back():nullptr;
     if(flight)flight->build(run);
     if(key(run.mid())==k)emit(run,flight);
    });
   }
  }
 }
};
}
