#pragma once
// Software OpenGL spends substantial time on triangles that disappear in
// clipping. Cull short, contiguous groups of indices using the same walls
// and lens as the tile culler. Keep static vertex buffers in place. The
// native GPU and WebGL path can submit the full groups directly.
struct PacketBounds{
 vec3 lo,hi;
 unsigned end;
 vec3 area;
 u32 facing;
};
struct PacketList{
 vector<PacketBounds> bounds;
 vector<u32> elements;
 vector<vec3> positions;
 vector<Instance> boxes;
 enum Kind{General,Block,Ground,Skyline};
 Kind kind=General;
 static inline bool enabled=false,llvmpipe=false;
 void build(const Mesh&m){
  positions.clear();bounds.clear();elements.clear();boxes.clear();
  if(!enabled)return;
  if(m.idx.size()>=48){
   if(llvmpipe&&kind!=Skyline){
    positions.reserve(m.v.size());
    for(auto&v:m.v)positions.push_back(v.pos);
   }
   elements=m.idx;
   bounds.reserve((elements.size()+17)/18);
   for(size_t start=0;start<elements.size();){
    vec3 lo=m.v[elements[start]].pos,hi=lo;
    size_t i=start;vec3 area(0);
    auto facing=m.v[elements[start]].normal;
    for(;i<elements.size()&&i<start+18;i+=3){
     vec3 a=m.v[elements[i]].pos,b=m.v[elements[i+1]].pos,c=m.v[elements[i+2]].pos;
     if(i>start&&len2(a-clamp(a,lo,hi))>6.25f)break;
     // Keep a run on a single side of the block together. Here the
     // generator emits exterior walls with a consistent outward normal.
     if(kind==Block&&m.v[elements[i]].normal!=facing)break;
     area+=.5f*abs(cross(b-a,c-a));
     lo=min(lo,min(a,min(b,c)));hi=max(hi,max(a,max(b,c)));
    }
    bounds.push_back({lo,hi,unsigned(i),area,facing});
    start=i;
   }
  }
  if(m.boxes.size()>=4)boxes=m.boxes;
 }
 // A packet can span several narrow strips of a road or shop sign.
 // Retain every triangle whose projected bounds cover a pixel centre.
 // Main scene FBOs are single-sampled. Give rasterizer rounding an extra
 // .08 pixel on each side and leave near-plane clipping to GL.
 template<class Camera> bool sampled(const Camera&c,const u32*tri)const{
  auto project=[&](u32 i){return c.vp*vec4(positions[i]-c.eye,1.f);};
  vec4 a=project(tri[0]),b=project(tri[1]),d=project(tri[2]);
  if(min(a.w,min(b.w,d.w))<.5f)return true;
  vec2 p=vec2(a)/a.w,q=vec2(b)/b.w,r=vec2(d)/d.w;
  vec2 lo=clamp(min(p,min(q,r)),-1.f,1.f),hi=clamp(max(p,max(q,r)),-1.f,1.f);
  auto l=ivec2((lo+1.f)*c.halfViewport+.42f);
  auto h=ivec2((hi+1.f)*c.halfViewport+.58f);
  return l.x!=h.x&&l.y!=h.y;
 }
 template<class Camera> int trim(const Camera&c,vector<u32>&target)const{
  target.clear();
  if(target.capacity()<elements.size())target.reserve(elements.size());
  unsigned start=0;
  for(auto&packet:bounds){
   unsigned first=start;start=packet.end;
   vec3 delta=(packet.lo+packet.hi)*.5f-c.eye;
   float z=dot(delta,c.dir);
   if(z>11.f){
    // Upper bound on the projected area of a packet of tilted triangles.
    // A broad sliver of distant road can approach zero screen coverage.
    auto extent=(packet.hi-packet.lo)*.5f;
    auto furthest=abs(delta)+extent;
    float zMin=z-dot(abs(c.dir),extent);
    if(dot(furthest,packet.area)*sq(c.focal)<.91f*zMin*sq(zMin))continue;
    if(kind==Block){
     vec3 n=vec3(unpackSnorm4x8(packet.facing));
     if(abs(n.y)<.1f&&dot(delta,n)>1.3f)continue;
    }
    if(kind==Skyline&&dot(flat(furthest),flat(furthest))<sq(252.f))continue;
    if(kind==Ground&&packet.hi.y<.665f&&c.eye.y>1.f)continue;
   }
   if(!c.intersects(packet.lo,packet.hi))continue;
   // Coverage is active for close views. The distant cache can have
   // a different viewport and draws without it.
   if(positions.empty()||!c.coverage.used){
    target.insert(target.end(),elements.data()+first,elements.data()+packet.end);
   }else for(unsigned i=first;i<packet.end;i+=3){
    auto tri=elements.data()+i;
    if(sampled(c,tri))target.insert(target.end(),tri,tri+3);
   }
  }
  return target.size();
 }
 template<class Camera> int instances(const Camera&c,vector<Instance>&target)const{
  target.clear();
  if(target.capacity()<boxes.size())target.reserve(boxes.size());
  for(auto&box:boxes){
   // Once the second widest dimension drops below a fraction of a
   // pixel, a railing or hairline frame only produces temporal sparkle.
   float z=dot(box.center-c.eye,c.dir);
   if(z>8.f){
    float limit=sq(.54f*z/c.focal);
    if((len2(box.r)>limit)+(len2(box.u)>limit)+(len2(box.n)>limit)<2)continue;
   }
   vec3 extent=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
   if(!c.intersects(box.center-extent,box.center+extent))continue;
   target.push_back(box);
  }
  return target.size();
 }
};
