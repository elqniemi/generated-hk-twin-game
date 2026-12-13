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
 vector<Instance> boxes;
 enum Kind{General,Block,Ground,Skyline};
 Kind kind=General;
 static inline bool enabled=false;
 void build(const Mesh&m){
  bounds.clear();elements.clear();boxes.clear();
  if(!enabled)return;
  if(m.idx.size()>=48){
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
   if(c.intersects(packet.lo,packet.hi))
    target.insert(target.end(),elements.data()+first,elements.data()+packet.end);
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
