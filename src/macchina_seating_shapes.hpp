#pragma once
#include "mesh.hpp"

namespace macchina::seating {
constexpr int steel=71, glass=73, hide=74, walnut=75, cloth=76, lacquer=77;
inline const Paint chrome(0xe4e1dc,steel,.155f);
inline const Paint black(0x161518,lacquer,.31f);

// Chair coordinates are measured across the seat, up and towards the sitter's knees.
struct Frame {
 vec3 p,r,f;
 Frame(vec3 origin,vec3 facing):p(origin),r(rightOf(facing)),f(facing){}
 vec3 operator()(float x,float y,float z)const{return p+x*r+y*Y+z*f;}
};
inline Paint shade(Paint c,float tone){return {c.c*tone,c.m,c.e};}
inline float bell(float x){return exp(-x*x);}

struct Sample {vec3 p;float tone=1;};
// Shared vertices give the continuous highlight across a cushion. Average unit
// tangents on each side so a tight seam isn't flattened by a longer interval.
// Return the sampled grid so trim can follow the same folds without resampling.
template<class Eval>
inline vector<Sample> surface(Mesh&m,int w,int h,Paint c,Eval eval,bool loopX=false,bool loopY=false){
 vector<Sample> s;
 s.reserve(w*h);
 for(int j=0;j<h;++j)for(int i=0;i<w;++i)s.push_back(eval(i,j));
 u32 start=m.v.size();
 for(int j=0;j<h;++j)for(int i=0;i<w;++i){
  int k=j*w+i;
  vec3 p=s[k].p;
  int l=i?k-1:loopX?k+w-1:k, r=i+1<w?k+1:loopX?k+1-w:k;
  int a=j?k-w:loopY?k+(h-1)*w:k,b=j+1<h?k+w:loopY?k-(h-1)*w:k;
  vec3 u=unit(p-s[l].p,vec3(0))+unit(s[r].p-p,vec3(0));
  vec3 v=unit(p-s[a].p,vec3(0))+unit(s[b].p-p,vec3(0));
  m.vertex(p,unit(cross(u,v),Y),{float(i)/(w-1),float(j)/(h-1)},shade(c,s[k].tone));
  if(r!=k&&b!=k){
   u32 q=start+k,x=start+r,y=start+b,d=start+(b+r-k);
   m.idx.insert(m.idx.end(),{q,x,d,q,d,y});
  }
 }
 return s;
}

// Sweep a single tube through tangent bends. Transport the cross section over
// each change of direction, including the two out-of-plane bends at the feet.
inline void rail(Mesh&m,const vector<vec3>&path,float radius,Paint c,int sides=8){
 vec3 prev=unit(path[1]-path[0]);
 vec3 r=unit(cross(Y,prev),X);
 for(size_t i=0;i<path.size();++i){
  vec3 t=i?unit(path[i]-path[i-1]):prev;
  if(i+1<path.size())t=unit(t+unit(path[i+1]-path[i]));
  r=unit(r-(t+prev)*(dot(t,r)/(1+dot(t,prev))));
  vec3 up=cross(t,r);
  u32 base=m.v.size();
  for(int j=0;j<sides;++j){
   float a=2*PI*j/sides;
   vec3 n=cos(a)*r+sin(a)*up;
   m.vertex(path[i]+radius*n,n,{float(j)/sides,float(i)},c);
   if(i){
    u32 a=base+j,b=base+(j+1)%sides;
    m.idx.insert(m.idx.end(),{a-sides,b-sides,b,a-sides,b,a});
   }
  }
  prev=t;
 }
}
struct Bend {vec3 p;float setback=0;};
inline void bent(Mesh&m,const vector<Bend>&points,float radius,Paint c,int steps=4,int sides=8){
 vector<vec3> path;
 for(size_t i=0;i<points.size();++i){
  auto [p,d]=points[i];
  if(d==0){path.push_back(p);continue;}
  vec3 a=p+d*unit(points[i-1].p-p),b=p+d*unit(points[i+1].p-p);
  for(int j=0;j<=steps;++j){
   float t=float(j)/steps;
   path.push_back(mix(mix(a,p,t),mix(p,b,t),t));
  }
 }
 rail(m,path,radius,c,sides);
}

// A turned profile (height, radius), bottom to top. Caps are independent
// so their planar normals don't soften a polished lip.
inline void lathe(Mesh&m,vec3 p,const vector<vec2>&profile,Paint c,int sides=16,bool caps=true){
 surface(m,sides,int(profile.size()),c,[&](int i,int j){
  float t=2*PI*i/sides;
  return Sample{p+Y*profile[j].x+(cos(t)*X-sin(t)*Z)*profile[j].y};
 },true);
 if(caps){
  vec2 a=profile.front(),b=profile.back();
  m.circle(p+a.x*Y,X*a.y,Z*a.y,c,sides);
  m.circle(p+b.x*Y,X*b.y,-Z*b.y,c,sides);
 }
}
inline void contact(Mesh&m,vec3 p,vec3 width,vec3 depth,u32 tint=0x251916){
 m.pane(p+Y*.002f,width,depth,{tint,SHADOW,1});
}
} // namespace macchina::seating
