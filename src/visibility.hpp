#pragma once
// Software OpenGL spends substantial time on triangles that disappear in
// clipping. Cull short, contiguous groups of indices using the same walls
// and lens as the tile culler. Keep static vertex buffers in place. The
// native GPU and WebGL path can submit the full groups directly.
struct PacketBounds{
 vec3 lo,hi;
 unsigned end;
};
struct PacketList{
 vector<PacketBounds> bounds;
 vector<u32> elements;
 vector<Instance> boxes;
 static inline bool enabled=false;
 void build(const Mesh&m){
  bounds.clear();elements.clear();boxes.clear();
  if(!enabled)return;
  if(m.idx.size()>=48){
   elements=m.idx;
   bounds.reserve((elements.size()+17)/18);
   for(size_t start=0;start<elements.size();){
    vec3 lo=m.v[elements[start]].pos,hi=lo;
    size_t i=start;
    for(;i<elements.size()&&i<start+18;i+=3){
     vec3 a=m.v[elements[i]].pos,b=m.v[elements[i+1]].pos,c=m.v[elements[i+2]].pos;
     if(i>start&&len2(a-clamp(a,lo,hi))>6.25f)break;
     lo=min(lo,min(a,min(b,c)));hi=max(hi,max(a,max(b,c)));
    }
    bounds.push_back({lo,hi,unsigned(i)});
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
   if(c.intersects(packet.lo,packet.hi)){
    target.insert(target.end(),elements.data()+start,elements.data()+packet.end);
   }
   start=packet.end;
  }
  return target.size();
 }
 template<class Camera> int instances(const Camera&c,vector<Instance>&target)const{
  target.clear();
  if(target.capacity()<boxes.size())target.reserve(boxes.size());
  for(auto&box:boxes){
   vec3 extent=(abs(box.r)+abs(box.u)+abs(box.n))*.5f;
   if(!c.intersects(box.center-extent,box.center+extent))continue;
   target.push_back(box);
  }
  return target.size();
 }
};
