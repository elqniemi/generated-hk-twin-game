#pragma once
#include "pavement.hpp"
#include "highways.hpp"
#include "roadside.hpp"
#include "scenery_field.hpp"

// Clip castings to the surveyed paving, then drape both. A grate straddling a
// raised kerb must never project a horizontal shelf into the roadway.
// Everything here belongs to the existing close-detail batches. The
// height grid and pedestrian/bicycle clearance stay exactly as surveyed.
namespace streets {
inline vector<u32> streetTriangles(const vector<vec3>&p,const vector<u16>&ends){
  vector<vector<array<float,2>>> rings;
  int start=0;
  for(int end:ends){
   auto&ring=rings.emplace_back();ring.reserve(end-start);
   for(int j=start;j<end;j++)ring.push_back({p[j].x,p[j].z});
   start=end;
  }
  return mapbox::earcut<u32>(rings);
}
struct Drainage {
 struct Plate {
  array<vec2,4> rim;
  vec2 origin,axis,lo,hi;
  float phase,kind;
  int tested=0,mask=-1;
  bool paintOnly=false;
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
 using Wall=array<vec2,3>;
 vector<vector<Wall>> masks;
 vector<array<vec2,4>> stencils;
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
 void index(const Map&map){
  plates.reserve(map.counts[Channel]*3+map.counts[Drain]);
  for(auto&f:map.paths){
   if(f.layer==Channel)channel(f);
   if(f.layer==Land&&map.counts[Drain])indexEdges(f);
  }
 }
 template<class Layout>void cover(const Layout&layout,const vector<Feature>&ways,const Mark&obs){
  vec2 p=flat(obs.p),d=nearby(obs.p,.78f,true);
  if(!dot(d,d))d=nearby(obs.p,1.5f,false);
  if(!dot(d,d))d=flat(out(layout.towardRoad(obs.p,ways)));
  bool round=obs.type==1;
  vec2 r=normal(d)*(round?.347f:.27f),l=d*(round?.347f:.307f);
  float kind=round?-3.f:-1.f;
  add(p,d,p-l,p+l,r,r,0,kind);
 }
 Drainage(vec2 corner,Groups&details):origin(corner),close(details){}
 // A stroke in this tile may touch a casting owned by the adjacent one.
 // Cache just the boundary frames and reconstruct their exact bearing
 // from the owner's geometry. Never draw the neighbouring metal twice.
 template<class Layout>void borderStencils(const Layout&layout){
  auto&map=layout.map;
  if(!map.counts[PaintLine]&&!map.counts[YellowBox]&&!map.counts[Crossing]&&!map.counts[Arrow])return;
  auto owner=key(map.origin);
  std::set<Key> needs;
  auto touch=[&](vec3 p,float reach){
   auto v=flat(p)-origin;
   if(min(v.x,v.y)>reach&&max(v.x,v.y)<T-reach)return;
   auto a=key(xyz(flat(p)-reach)),b=key(xyz(flat(p)+reach));
   for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++)
    if(Key{x,z}!=owner)needs.emplace(x,z);
  };
  // Allow for the wider double lines and for a 3.15 m arrow tip.
  for(auto&f:map.paths)if(f.layer==PaintLine||f.layer==YellowBox||f.layer==Crossing)
   for(auto p:f.p)touch(p,.85f);
  for(auto&m:map.marks)if(m.layer==Arrow)touch(m.p,3.8f);
  static std::map<Key,vector<Plate>> cache;
  for(auto k:needs){
   auto it=cache.find(k);
   if(it==cache.end()){
    if(cache.size()>=256)cache.clear();
    vector<Plate> frames;
    Map next;next.load(k,Map::Part::Vectors);
    Drainage rim(flat(next.origin),close);
    vector<Feature> ways;
    for(auto&m:next.marks)if(m.layer==Drain){
     auto v=flat(m.p)-rim.origin;
     if(min(v.x,v.y)>3.8f&&max(v.x,v.y)<T-3.8f)continue;
     if(frames.empty()){rim.index(next);ways=highways::load(k);}
     rim.cover(layout,ways,m);
     frames.push_back(rim.plates.back());
    }
    it=cache.emplace(k,std::move(frames)).first;
   }
   for(auto frame:it->second){
    auto v=frame.origin-origin;
    if(min(v.x,v.y)<-3.8f||max(v.x,v.y)>T+3.8f)continue;
    frame.paintOnly=true;
    visit(frame.lo,frame.hi,[&](Bin&bin){bin.plates.push_back(int(plates.size()));});
    plates.push_back(frame);
   }
  }
 }
 template<class Layout>Drainage(const Layout&layout,const vector<Feature>&ways,Groups&details,
                               const vector<Post>&posts,const vector<scenery::Building>*walls=nullptr)
 :origin(flat(layout.map.origin)),close(details){
  auto&map=layout.map;
  if(!map.counts[Channel]&&!map.counts[Drain]){borderStencils(layout);return;}
  index(map);
  // An existing lamp can occupy the edge of a channel. Keep the
  // surveyed positions and replace the slots at its foot with a collar.
  if(map.counts[Channel])for(auto&post:posts)if(post.kind==Lamp){
   auto p=flat(post.p),d=nearby(post.p,.19f+post.radius(),true);
   if(!dot(d,d))continue;
   auto r=normal(d)*.222f;
   add(p,d,p-d*.222f,p+d*.222f,r,r,0,-4);
  }
  for(auto&obs:map.marks)if(obs.layer==Drain)cover(layout,ways,obs);
  resolveOverlaps();
  if(walls)for(auto&wall:*walls)mask(wall);
  // Unclassified plots have no Land geometry to receive a decal.
  // Where a survey patch partially covers this bed its higher
  // triangles hide the corresponding part of the fallback.
  for(auto&f:plates)if(f.kind==-1||f.kind==-3){
   bool bare=!map.atPoint(xyz(f.origin));
   for(auto q:f.rim)bare|=!map.atPoint(xyz(q));
   if(bare){
    polygon.clear();
    for(auto q:f.rim)polygon.push_back(xyz(q));
    project(f,f.kind,.006f);
   }
  }
  // A point observation has one owner even if the cover straddles
  // two or four terrain tiles. Draw its other half on the adjoining
  // survey. No neighbours are loaded for interior observations.
  for(auto k:borders){
   Map next;next.load(k,Map::Part::Boundary);
   for(auto&f:next.paths){
    auto idx=streetTriangles(f.p,f.ends);
    for(size_t j=0;j<idx.size();j+=3)
     overlay(f.p[idx[j]],f.p[idx[j+1]],f.p[idx[j+2]],f.type,true);
   }
  }
  borderStencils(layout);
 }
 // Four sides clipped by three half-planes leave at most seven corners.
 static int trim(const Plate&f,array<vec2,8>&ring,vec2 a,vec2 b,vec2 c){
  // Keep the intermediate splits local. Clipping a long, narrow stroke
  // in world coordinates can round its two edges to the same point.
  for(int j=0;j<4;j++)ring[j]=f.rim[j]-f.origin;
  a-=f.origin;b-=f.origin;c-=f.origin;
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
  for(int j=0;j<count;j++)ring[j]+=f.origin;
  return count;
 }
 void cut(Plate&f,vec2 a,vec2 b,vec2 c,const scenery::Building*wall=nullptr){
  if(area(b-a,c-a)<0)std::swap(a,b);
  array<vec2,8> ring;
  int n=trim(f,ring,a,b,c);if(!n)return;
  float overlap=0;
  for(int k=2;k<n;k++)overlap+=abs(area(ring[k-1]-ring[0],ring[k]-ring[0]));
  if(overlap<.00002f)return;
  if(wall){
   vec2 centre(0);
   for(int k=0;k<n;k++)centre+=ring[k];
   float floor=db.ground(xyz(centre/float(n)));
   if(wall->lo.y>floor+.51f||wall->hi.y<floor+.05f)return;
  }
  if(f.mask<0){f.mask=int(masks.size());masks.emplace_back();}
  masks[f.mask].push_back({a,b,c});
 }
 // At a junction the wider collector replaces the channel slots.
 // A fixed collar takes precedence over either, and coincident
 // observations of the same kind draw only once in survey order.
 void resolveOverlaps(){
  for(int i=0;i<int(plates.size());i++){
   auto&f=plates[i];
   ++serial;
   visit(f.lo,f.hi,[&](const Bin&bin){
    for(int j:bin.plates){
     auto&other=plates[j];
     if(j>=i||other.tested==serial)continue;
     other.tested=serial;
     if(f.hi.x<=other.lo.x||f.hi.y<=other.lo.y||f.lo.x>=other.hi.x||f.lo.y>=other.hi.y)continue;
     auto&below=f.kind<other.kind?other:f;
     auto&rim=f.kind<other.kind?f.rim:other.rim;
     cut(below,rim[0],rim[1],rim[2]);
     cut(below,rim[0],rim[2],rim[3]);
    }
   });
  }
 }
 // The channel and building surveys come from different sources.
 // Cut only their actual overlap at pedestrian height. A podium or
 // upper floor spanning the alley must leave its drains untouched.
 void mask(const scenery::Building&wall){
  auto lo=flat(wall.lo),hi=flat(wall.hi);
  vector<int> candidates;
  ++serial;
  visit(lo,hi,[&](const Bin&bin){
   for(int j:bin.plates){
    auto&f=plates[j];if(f.tested==serial)continue;
    f.tested=serial;
    if(f.hi.x>lo.x&&f.hi.y>lo.y&&f.lo.x<hi.x&&f.lo.y<hi.y)candidates.push_back(j);
   }
  });
  if(candidates.empty())return;
  auto&p=wall.outline;
  auto idx=streetTriangles(p,{u16(p.size())});
  for(size_t i=0;i<idx.size();i+=3){
   vec2 a=flat(p[idx[i]]),b=flat(p[idx[i+1]]),c=flat(p[idx[i+2]]);
   lo=min(a,min(b,c));hi=max(a,max(b,c));
   for(auto j:candidates){
    auto&f=plates[j];
    if(f.hi.x<=lo.x||f.hi.y<=lo.y||f.lo.x>=hi.x||f.lo.y>=hi.y)continue;
    cut(f,a,b,c,&wall);
   }
  }
 }
 // Only a casting that meets a wall needs this second clip. Split
 // the visible pieces from the hidden centre of one triangle at a
 // time, keeping each visible piece convex for terrain projection.
 void project(const Plate&f,float kind,float lift){
  auto emit=[&](const vector<vec3>&piece){
   vec3 centre(0);for(auto p:piece)centre+=p;
   auto&m=close.get(db.floorPoint(centre/float(piece.size())),19);
   size_t start=m.v.size();
   Surface::groundPoly(m,piece,{0x686966,DRAIN_IRON,kind},lift,1);
   finish(m,start,f);
  };
  if(f.mask<0)emit(polygon);
  else subtract(polygon,masks[f.mask],emit);
 }
 template<size_t N,class Emit>
 static void subtract(const vector<vec3>&polygon,const vector<array<vec2,N>>&cuts,Emit emit){
  vector<vector<vec3>> pieces{polygon},next;
  vector<vec3> inside,outside;
  for(auto&wall:cuts){
   next.clear();
   for(auto&piece:pieces){
    auto a=wall.back();
    bool separate=false;
    for(auto b:wall){
     if(std::none_of(piece.begin(),piece.end(),[&](vec3 p){return area(b-a,flat(p)-a)>0;})){
      separate=true;break;
     }
     a=b;
    }
    if(separate){next.push_back(std::move(piece));continue;}
    for(auto b:wall){
     if(piece.size()<3)break;
     inside.clear();outside.clear();
     auto from=piece.back();float s=area(b-a,flat(from)-a);
     for(auto to:piece){
      float t=area(b-a,flat(to)-a);
      if((s<0&&t>0)||(s>0&&t<0)){
       vec3 q=from+(to-from)*(s/(s-t));
       inside.push_back(q);outside.push_back(q);
      }
      if(t>=0)inside.push_back(to);
      if(t<=0)outside.push_back(to);
      from=to;s=t;
     }
     if(outside.size()>=3)next.push_back(std::move(outside));
     piece.swap(inside);a=b;
    }
   }
   pieces.swap(next);
   if(pieces.empty())return;
  }
  for(auto&piece:pieces){
   // The two sides of a shared wall diagonal can round to slightly
   // different floats. Discard slivers below the survey precision.
   float size=0;
   for(size_t i=2;i<piece.size();i++)size+=abs(area(flat(piece[i-1]-piece[0]),flat(piece[i]-piece[0])));
   if(size>2.e-5f)emit(piece);
  }
 }
 // Interrupt road markings at the metal frame while retaining the
 // measured stroke, dash phase and ground projection on either side.
 void paint(Mesh&m,std::initializer_list<vec3> points,Paint color,float lift,float scale=.235f){
  polygon.assign(points);
  auto emit=[&](const vector<vec3>&piece){Surface::groundPoly(m,piece,color,lift,scale);};
  if(plates.empty()){emit(polygon);return;}
  auto lo=flat(polygon.front()),hi=lo;
  for(auto q:polygon){lo=min(lo,flat(q));hi=max(hi,flat(q));}
  stencils.clear();
  // Test the same bedding margin we cut out. At the western islands
  // world-coordinate rounding can move a grazing stroke by a millimetre.
  lo-=.024f;hi+=.024f;
  ++serial;
  visit(lo,hi,[&](const Bin&bin){
   for(int j:bin.plates){
    auto&f=plates[j];
    if(f.tested==serial||(f.kind!=-1&&f.kind!=-3))continue;
    f.tested=serial;
    if(f.hi.x<=lo.x||f.hi.y<=lo.y||f.lo.x>=hi.x||f.lo.y>=hi.y)continue;
    array<vec2,8> ring;
    Plate bed=f;
    for(auto&q:bed.rim)q=f.origin+(q-f.origin)*1.046f;
    for(size_t i=2;i<polygon.size();i++){
     if(!trim(bed,ring,flat(polygon[0]),flat(polygon[i-1]),flat(polygon[i])))continue;
     std::reverse(bed.rim.begin(),bed.rim.end());
     stencils.push_back(bed.rim);
     break;
    }
   }
  });
  if(stencils.empty())emit(polygon);
  else subtract(polygon,stencils,emit);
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
    if(f.paintOnly||f.tested==serial||((!pedestrian||border)&&!f.kind))continue;
    f.tested=serial;
    if(f.hi.x<=lo.x||f.hi.y<=lo.y||f.lo.x>=hi.x||f.lo.y>=hi.y)continue;
    array<vec2,8> ring;
    int count=trim(f,ring,a,b,c);if(!count)continue;
    polygon.clear();
    for(int k=0;k<count;k++)polygon.push_back(xyz(ring[k]));
    float kind=!f.kind&&land==8?-2.f:f.kind;
    float lift=kind==-4.f?.011f:kind==-3.f?.0095f:kind==-1.f?.008f:.004f;
    project(f,kind,top(land)+lift);
   }
  });
 }
};
}
