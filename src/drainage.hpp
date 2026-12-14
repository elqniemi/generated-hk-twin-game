#pragma once
#include "pavement.hpp"
#include "roadside.hpp"

// Clip castings to the surveyed paving, then drape both. A grate straddling a
// raised kerb must never project a horizontal shelf into the roadway.
// Everything here belongs to the existing close-detail batches. The
// height grid and pedestrian/bicycle clearance stay exactly as surveyed.
namespace streets {
inline vector<u32> streetTriangles(const Shape&f){
  vector<vector<array<float,2>>> rings;
  int start=0;
  for(int end:f.ends){
   auto&ring=rings.emplace_back();ring.reserve(end-start);
   for(int j=start;j<end;j++)ring.push_back({f.p[j].x,f.p[j].z});
   start=end;
  }
  return mapbox::earcut<u32>(rings);
}
struct Drainage {
 struct Plate {
  array<vec2,4> rim;
  vec2 origin,axis,lo,hi;
  float phase,kind;
  int tested=0;
 };
 static constexpr int side=16;
 static constexpr float channelHalf=.217f;
 vec2 origin;
 Groups& close;
 vector<Plate> plates;
 struct Bin {vector<int> plates,edges;};
 array<Bin,side*side> bins;
 vector<std::pair<vec3,vec3>> edges;
 std::set<Key> borders;
 vector<vec3> polygon;
 int serial=0;
 static vec2 normal(vec2 v){return {-v.y,v.x};}
 static float area(vec2 a,vec2 b){return a.x*b.y-a.y*b.x;}
 int cell(float x)const{return clamp(int(floor(x*(side/T))),0,side-1);}
 template<class Fn>void visit(vec2 lo,vec2 hi,Fn fn){
  lo-=origin;hi-=origin;
  for(int x=cell(lo.x);x<=cell(hi.x);x++)for(int y=cell(lo.y);y<=cell(hi.y);y++)
   fn(bins[x*side+y]);
 }
 void add(vec2 p,vec2 axis,vec2 a,vec2 b,vec2 l,vec2 r,float phase,float kind){
  Plate f{{a-l,a+l,b+r,b-r},p,axis,a,b,phase,kind};
  for(auto q:f.rim){f.lo=min(q,f.lo);f.hi=max(q,f.hi);}
  visit(f.lo,f.hi,[&](Bin&bin){bin.plates.push_back(int(plates.size()));});
  if(kind)for(auto q:f.rim){
   auto k=key(xyz(q));
   if(k!=key(xyz(origin)))borders.insert(k);
  }
  plates.push_back(f);
 }
 // Mitre each pair of neighbouring strips with a shared end face.
 // Cap the extension on very short segments and tight switchbacks.
 static vec2 joint(vec2 prev,vec2 next,vec2 fallback){
  float a=length(prev),b=length(next);
  if(min(a,b)<.012f)return normal(fallback)*channelHalf;
  vec2 u=prev/a,v=next/b;
  if(dot(u,v)<-.85f)return normal(fallback)*channelHalf;
  vec2 r=normal(u+v)*(channelHalf/(1.f+dot(u,v)));
  float extra=abs(dot(u,r));
  if(extra>.44f*min(a,b))r*=.44f*min(a,b)/extra;
  return r;
 }
 void channel(const Shape&f){
  float phase=f.phase;
  auto&line=f.p;
  for(size_t j=1;j<line.size();j++){
   vec2 a=flat(line[j-1]),b=flat(line[j]),v=b-a;
   float len=length(v);if(len<.012f)continue;
   vec2 d=v/len,r=normal(d)*channelHalf;
   vec2 l=j>1?joint(a-flat(line[j-2]),v,d):r;
   if(j+1<line.size())r=joint(v,flat(line[j+1])-b,d);
   // Continue a boundary cut far enough to span both sides of the
   // centreline. The owner tile's paving clips the mitre at the seam.
   auto extra=[&](vec2 p){
    vec2 gap=abs(p-origin-T*.5f);
    if(gap.x>T*.5f-.012f)return channelHalf/max(.1f,abs(d.x));
    if(gap.y>T*.5f-.012f)return channelHalf/max(.1f,abs(d.y));
    return 0.f;
   };
   add(a,d,j==1?a-d*extra(a):a,j+1==line.size()?b+d*extra(b):b,l,r,phase,0);
   phase+=len;
  }
 }
 // The survey point gives a centre, not a pose. Align to a measured
 // channel or curb when available. Skip artificial tile clipping edges.
 void indexEdges(const Shape&f){
  int start=0;
  for(int end:f.ends){
   int prev=end-1;
   for(int i=start;i<end;prev=i++){
    vec3 a=f.p[prev],b=f.p[i];if(dist(a,b)<.26f)continue;
    vec2 u=flat(a)-origin,v=flat(b)-origin;
    if((u.x==v.x&&(u.x<.012f||u.x>T-.012f))||(u.y==v.y&&(u.y<.012f||u.y>T-.012f)))continue;
    visit(flat(min(a,b)),flat(max(a,b)),[&](Bin&bin){bin.edges.push_back(int(edges.size()));});
    edges.emplace_back(a,b);
   }
   start=end;
  }
 }
 vec2 nearby(vec3 p,float radius,bool channel){
  vec2 axis{};
  auto check=[&](vec3 a,vec3 b){
   if(min(a.x,b.x)>p.x+radius||max(a.x,b.x)<p.x-radius||
      min(a.z,b.z)>p.z+radius||max(a.z,b.z)<p.z-radius)return;
   float d=dist(foot(p,a,b),p);
   if(d<radius){radius=d;axis=flat(unit(b-a));}
  };
  visit(flat(p)-radius,flat(p)+radius,[&](const Bin&bin){
   if(channel){
    for(int i:bin.plates){
     auto&f=plates[i];if(f.kind)continue;
     check(xyz((f.rim[0]+f.rim[1])*.5f),xyz((f.rim[2]+f.rim[3])*.5f));
    }
   }else for(int i:bin.edges)check(edges[i].first,edges[i].second);
  });
  return axis;
 }
 static void finish(Mesh&m,size_t start,const Plate&f){
  for(size_t j=start;j<m.v.size();j++){
   auto&v=m.v[j];vec2 q=flat(v.pos)-f.origin;
   v.uv={dot(q,normal(f.axis)),dot(q,f.axis)+f.phase};
  }
 }
 template<class Layout>Drainage(const Layout&layout,const vector<Feature>&ways,Groups&details,const vector<Post>&posts)
 :origin(flat(layout.map.origin)),close(details){
  auto&map=layout.map;
  if(!map.counts[Channel]&&!map.counts[Drain])return;
  plates.reserve(map.counts[Channel]*3+map.counts[Drain]);
  for(auto&f:map.paths){
   if(f.layer==Channel)channel(f);
   if(f.layer==Land&&map.counts[Drain])indexEdges(f);
  }
  // An existing lamp can occupy the edge of a channel. Keep the
  // surveyed positions and replace the slots at its foot with a collar.
  if(map.counts[Channel])for(auto&post:posts)if(post.kind==Lamp){
   auto p=flat(post.p),d=nearby(post.p,.19f+post.radius(),true);
   if(!dot(d,d))continue;
   auto r=normal(d)*.222f;
   add(p,d,p-d*.222f,p+d*.222f,r,r,0,-4);
  }
  for(auto&obs:map.marks)if(obs.layer==Drain){
   vec2 p=flat(obs.p),d=nearby(obs.p,.78f,true);
   if(!dot(d,d))d=nearby(obs.p,1.5f,false);
   if(!dot(d,d))d=flat(out(layout.towardRoad(obs.p,ways)));
   bool round=obs.type==1;
   vec2 r=normal(d)*(round?.347f:.27f),l=d*(round?.347f:.307f);
   float kind=round?-3.f:-1.f;
   add(p,d,p-l,p+l,r,r,0,kind);
   // Unclassified plots have no Land geometry to receive a decal.
   // Where a survey patch partially covers this bed its higher
   // triangles hide the corresponding part of the fallback.
   auto&f=plates.back();
   bool bare=!map.atPoint(obs.p);
   for(auto q:f.rim)bare|=!map.atPoint(xyz(q));
   if(bare){
    auto&m=close.get(db.floorPoint(obs.p),19);
    size_t start=m.v.size();
    Surface::groundPoly(m,{xyz(f.rim[0]),xyz(f.rim[1]),xyz(f.rim[2]),xyz(f.rim[3])},
                        {0x686966,DRAIN_IRON,kind},.006f,1);
    finish(m,start,f);
   }
  }
  // A point observation has one owner even if the cover straddles
  // two or four terrain tiles. Draw its other half on the adjoining
  // survey. No neighbours are loaded for interior observations.
  for(auto k:borders){
   Map next;next.load(k,false,true);
   for(auto&f:next.paths){
    auto idx=streetTriangles(f);
    for(size_t j=0;j<idx.size();j+=3)
     overlay(f.p[idx[j]],f.p[idx[j+1]],f.p[idx[j+2]],f.type,true);
   }
  }
 }
 // Four sides clipped by three half-planes leave at most seven corners.
 static int trim(const Plate&f,array<vec2,8>&ring,vec2 a,vec2 b,vec2 c){
  std::copy(f.rim.begin(),f.rim.end(),ring.begin());
  int count=4;
  if(area(b-a,c-a)<0)std::swap(a,b);
  for(auto end:{b,c,a}){
   array<vec2,8> clipped;int n=0;
   auto start=ring[count-1];float s=area(end-a,start-a);
   for(int i=0;i<count;i++){
    auto p=ring[i];float t=area(end-a,p-a);
    if((s<0&&t>0)||(s>0&&t<0))clipped[n++]=start+(p-start)*(s/(s-t));
    if(t>=0)clipped[n++]=p;
    start=p;s=t;
   }
   if(n<3)return 0;
   std::copy_n(clipped.begin(),n,ring.begin());count=n;
   a=end;
  }
  return count;
 }
 void overlay(vec3 p,vec3 q,vec3 r,int land,bool border=false){
  if(plates.empty())return;
  // H3156B covers pedestrian surfaces only. Gully and inspection
  // covers are separate observations, including on carriageways.
  bool pedestrian=land==10||land==8||(land>=3&&land<=6);
  vec2 a=flat(p),b=flat(q),c=flat(r);
  auto lo=min(a,min(b,c)),hi=max(a,max(b,c));
  if(border&&(lo.x>origin.x+T+.5f||lo.y>origin.y+T+.5f||hi.x<origin.x-.5f||hi.y<origin.y-.5f))return;
  ++serial;
  visit(lo,hi,[&](const Bin&bin){
   for(int j:bin.plates){
    auto&f=plates[j];
    if(f.tested==serial||((!pedestrian||border)&&!f.kind))continue;
    f.tested=serial;
    if(f.hi.x<=lo.x||f.hi.y<=lo.y||f.lo.x>=hi.x||f.lo.y>=hi.y)continue;
    array<vec2,8> ring;
    int count=trim(f,ring,a,b,c);if(!count)continue;
    polygon.clear();
    vec2 centre(0);
    for(int k=0;k<count;k++){polygon.push_back(xyz(ring[k]));centre+=ring[k];}
    float kind=!f.kind&&land==8?-2.f:f.kind;
    auto&m=close.get(db.floorPoint(xyz(centre/float(count))),19);
    size_t start=m.v.size();
    float lift=kind==-4.f?.011f:kind==-3.f?.0095f:kind==-1.f?.008f:.004f;
    Surface::groundPoly(m,polygon,{0x686966,DRAIN_IRON,kind},top(land)+lift,1);
    finish(m,start,f);
   }
  });
 }
};
}
