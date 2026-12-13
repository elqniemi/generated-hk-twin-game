#pragma once
#include "directory.hpp"

// A north-up neighbourhood map derived directly from street lines and the
// footprint polygons. Cache the clipped triangles until the selection moves.
struct DirectoryMap {
 struct Fill {vector<vec2> shape;vector<u32> tris;u32 paint;};
 struct Road {vec2 a,b;float w;u32 paint;};
 vector<Fill> polys;
 vector<Road> roads;
 int shown=-1;
 vec2 area{},focus{};
 float scale=1;
 static string distanceText(float d){
  if(d<1000)return to_string(int(round(d)))+" m";
  int k=int(round(d*.01f));return to_string(k/10)+"."+to_string(k%10)+" km";
 }
 vec2 project(vec3 p)const{return area*.5f+(flat(p)-focus)*scale;}
 void polygon(const Feature&f,u32 c){
  vector<vec2> q;
  for(vec3 p:f.p)q.push_back(project(p));
  // Clip in the map plane, preserving the selected site's real outline
  // even when a neighbouring podium straddles the viewport.
  for(int axis:{0,1})for(int sign:{1,-1}){
   if(q.empty())return;
   vector<vec2> edge;auto a=q.back();float limit=sign>0?0.f:area[axis];
   for(auto b:q){
    bool first=sign*(a[axis]-limit)>=0,last=sign*(b[axis]-limit)>=0;
    if(first!=last)edge.push_back(mix(a,b,(limit-a[axis])/(b[axis]-a[axis])));
    if(last)edge.push_back(b);
    a=b;
   }
   q.swap(edge);
  }
  if(q.size()<3)return;
  vector<vector<array<float,2>>> ring(1);
  for(auto t:q)ring[0].push_back({t.x,t.y});
  polys.push_back({std::move(q),mapbox::earcut<u32>(ring),c});
 }
 void road(vec2 a,vec2 b,float w,u32 c){
  vec2 d=b-a;float p=0,q=1;
  for(int i:{0,1}){
   if(abs(d[i])<.0001f){if(a[i]<w*.5f||a[i]>area[i]-w*.5f)return;continue;}
   float m=(w*.5f-a[i])/d[i],n=(area[i]-w*.5f-a[i])/d[i];
   p=max(p,min(m,n));q=min(q,max(m,n));
  }
  if(p<q)roads.push_back({a+p*d,a+q*d,w,c});
 }
 void build(const Directory::Row&v,int index,vec2 extent){
  shown=index;area=extent;focus=flat(v.p);
  polys.clear();roads.clear();
  auto source=db.blocks.load(v.tile);const auto&f=source.at(v.part);
  vec2 lo=flat(f.p[0]),hi=lo;
  for(auto p:f.p){lo=min(lo,flat(p));hi=max(hi,flat(p));}
  focus=(lo+hi)*.5f;
  scale=min(area.y/169.f,min(area.x/(hi.x-lo.x+70.f),area.y/(hi.y-lo.y+70.f)));
  Key base=key(xyz(focus));
  int reach=clamp(int(ceil(area.x/(2*T*scale)))+1,2,4);
  for(int j=-reach;j<=reach;j++)for(int i=-reach;i<=reach;i++){
   Key k={base.first+i,base.second+j};
   for(auto&r:db.streets.load(k)){
    if(r.k==5&&r.p.size()>=3)polygon(r,r.sub==2?0x19405a:0x183e3c);
    if(r.k!=2||r.sub>9||r.flags&64)continue;
    for(size_t n=1;n<r.p.size();n++)
     road(project(r.p[n-1]),project(r.p[n]),clamp(r.a*scale,1.f,24.f),r.sub>6?0x2a424d:0x39505a);
   }
   auto blocks=db.blocks.load(k);
   for(size_t j=0;j<blocks.size();j++){
    auto&o=blocks[j];if(o.p.size()<3||(k==v.tile&&j==v.part))continue;
    polygon(o,o.b-o.a>35?0x486573:0x324d5d);
   }
  }
  polygon(f,amber);
 }
 void draw(Canvas&c,Directory&dir,vec2 pos,vec2 extent){
  auto&v=*dir.current();int id=dir.results.at(dir.selection).idx;
  if(shown!=id||area!=extent)build(v,id,extent);
  c.rect(pos.x,pos.y,area.x,area.y,0x102632);
  auto paint=[&](const Fill&p){
   for(size_t j=0;j+2<p.tris.size();j+=3)
    c.m.tri(vec3(pos+p.shape[p.tris[j]],0),vec3(pos+p.shape[p.tris[j+1]],0),vec3(pos+p.shape[p.tris[j+2]],0),{p.paint,UI,1});
  };
  for(auto&f:polys)if(f.paint!=amber)paint(f);
  for(auto&t:roads)c.line(pos+t.a,pos+t.b,t.w,t.paint);
  for(auto&f:polys)if(f.paint==amber)paint(f);
  for(auto&st:db.stations){
   vec2 at=project(st.street);
   if(at.x>15&&at.y>15&&at.x<area.x-15&&at.y<area.y-15)c.icon(pos.x+at.x,pos.y+at.y,10);
  }
  vec2 here=project(dir.origin),pick=project(v.p);
  if(here.x>6&&here.y>6&&here.x<area.x-6&&here.y<area.y-6){c.dot(pos+here,6,paper);c.dot(pos+here,4,0x29b5ee);}
  if(pick.x>10&&pick.y>10&&pick.x<area.x-10&&pick.y<area.y-10){
   c.dot(pos+pick,8.5f,ink);c.dot(pos+pick,5,amber);
  }
  c.round(pos.x+12,pos.y+12,39,55,7,ink,.91f);
  c.center(pos.x+31.5f,pos.y+27,15,"N",paper);c.mark(pos+vec2(31.5f,50),9,amber,0);
  float unit=scale<.62f?100:scale<2.6f?50:20,span=unit*scale;
  vec2 a=pos+vec2(20,area.y-19);
  c.round(a.x-9,a.y-18,span+78,29,5,ink,.92f);
  c.line(a,a+vec2(span,0),2,paper);c.line(a,a-vec2(0,6),2,paper);
  c.line(a+vec2(span,0),a+vec2(span,-6),2,paper);
  c.text(a.x+span+9,a.y-3,14,distanceText(unit),paper);
 }
};
