#pragma once
#include "mesh.hpp"

namespace macchina::car_detail {

// Coordinates are metres, with the point of the nose at negative X.
// Keep the material numbers local so this header can also be used by the
// stand-alone geometry test, without loading the scene or compiling GLSL.
inline Paint enamel(u32 colour,float roughness=.23f){return {colour,77,roughness};}
inline Paint rubber(u32 colour=0x262528){return {colour,78};}
inline Paint carbon(u32 colour=0x1e1e22){return {colour,79};}
inline const Paint white=enamel(0xfaf9f4),red=enamel(0xff141e),ink(0x101014),
                   alloy(0xbab9b5,METAL),steel(0x605e5c,METAL),shadow(0x100e10,SHADOW,1);
inline constexpr float frontAxle=-1.284f,rearAxle=1.78f,turn=2.f*PI;

inline vec3 normal(vec3 a,vec3 fallback=Y){
 return dot(a,a)>1.e-19f?normalize(a):fallback;
}
inline void cell(Mesh&m,u32 a,u32 b,u32 c,u32 d){
 m.idx.insert(m.idx.end(),{a,b,c,a,c,d});
}

// Indexed patches. Average unit tangents rather than area-weighted faces
// so tightly spaced shoulder rounds do not inherit the adjacent flat normal.
// A closed direction repeats the seam vertex to preserve metric UVs.
template<class Point>
inline void patch(Mesh&m,int nu,int nv,Paint paint,Point point,bool wrapU=false,bool wrapV=false,
                  vec2 span={1,1}){
 u32 start=m.v.size(),stride=nu+1;
 for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
  m.vertex(point(i,j),Y,span*vec2(float(i)/nu,float(j)/nv),paint);
  if(i&&j){
   u32 k=m.v.size()-1;
   cell(m,k-stride-1,k-stride,k,k-1);
  }
 }
 auto get=[&](int i,int j){return m.v[start+j*stride+i].pos;};
 for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
  vec3 p=get(i,j);
  auto tangent=[&](vec3 a,vec3 b){return normal(p-a,vec3(0))+normal(b-p,vec3(0));};
  vec3 u=tangent(get(i?i-1:wrapU?nu-1:0,j),get(i<nu?i+1:wrapU?1:nu,j));
  vec3 v=tangent(get(i,j?j-1:wrapV?nv-1:0),get(i,j<nv?j+1:wrapV?1:nv));
  m.v[start+j*stride+i].normal=packSnorm4x8(vec4(normal(cross(u,v)),0));
 }
}

// Sweep a round section down a bent path. Transport the starting basis
// from ring to ring to keep the weave continuous over changes of direction.
inline void hose(Mesh&m,const vector<vec3>&path,float radius,Paint paint,int sides=7){
 int count=int(path.size())-1;
 vector<vec3> right,up;
 vec3 r=unit(cross(Y,path[1]-path[0]),X);
 for(int j=0;j<=count;j++){
  vec3 t=unit(path[min(count,j+1)]-path[max(0,j-1)]);
  vec3 u=unit(cross(t,r),Z);r=cross(u,t);
  right.push_back(r);up.push_back(u);
 }
 patch(m,sides,count,paint,[&](int i,int j){
  float a=turn*i/sides;
  return path[j]+radius*(cos(a)*right[j]+sin(a)*up[j]);
 },true);
}
inline void disc(Mesh&m,vec3 center,vec3 r,vec3 u,Paint paint,int n=16){
 vec3 axis=normal(cross(r,u));
 u32 k=m.v.size();
 m.vertex(center,axis,vec2(.5f),paint);
 for(int j=0;j<n;j++){
  float a=turn*j/n;
  m.vertex(center+r*cos(a)+u*sin(a),axis,.5f+.5f*vec2(cos(a),sin(a)),paint);
  m.idx.insert(m.idx.end(),{k,k+1+u32(j),k+1+u32((j+1)%n)});
 }
}
inline void stud(Mesh&m,vec3 center,vec3 axis,float radius,Paint paint,int n=8){
 vec3 r=unit(cross(Y,axis),X);
 disc(m,center,r*radius,cross(axis,r)*radius,paint,n);
}

// A small sign may lie on a plane, a visor, a sidewall or a curved cowling.
// Supply the mapping from drawing coordinates directly, avoiding floating
// billboards at the narrow angles seen when walking past the display.
using Map=std::function<vec3(float,float)>;
inline Map plane(vec3 p,vec3 r,vec3 u){
 return [=](float x,float y){return p+x*r+y*u;};
}
inline Map scaleMap(const Map&f,float x,float y,float w,float h,float shear=0){
 return [=](float a,float b){return f(x+a*w+shear*b,y+b*h);};
}
using Outlines=vector<vector<array<float,2>>>;
inline void projectDecal(Mesh&m,const Map&f,Paint p,const Outlines&outline){
 u32 k=m.v.size();
 for(auto&loop:outline)for(auto xy:loop){
  vec2 q{xy[0],xy[1]};
  vec3 a=f(q.x,q.y);
  vec3 n=normal(cross(f(q.x+.001f,q.y)-a,f(q.x,q.y+.001f)-a));
  m.vertex(a,n,q,p);
 }
 // Bisect across broad curves, never down through the paint beneath.
 // Equal edge tests on neighbouring triangles give matching split points.
 auto triangles=mapbox::earcut<u32>(outline);
 auto project=[&](auto&&self,u32 a,u32 b,u32 c,int depth)->void{
  u32 corners[]={a,b,c,a,b};
  float worst=.00046f;
  int edge=-1;
  for(int j=0;j<3&&depth<7;j++){
   const auto&v=m.v[corners[j]];const auto&w=m.v[corners[j+1]];
   vec2 t=(v.uv+w.uv)*.5f;
   float error=distance(f(t.x,t.y),(v.pos+w.pos)*.5f);
   if(error>worst){worst=error;edge=j;}
  }
  if(edge<0){m.idx.insert(m.idx.end(),{a,b,c});return;}
  u32 l=corners[edge],r=corners[edge+1],q=corners[edge+2],mid=m.v.size();
  vec2 t=(m.v[l].uv+m.v[r].uv)*.5f;vec3 pos=f(t.x,t.y);
  vec3 n=normal(cross(f(t.x+.001f,t.y)-pos,f(t.x,t.y+.001f)-pos));
  m.vertex(pos,n,t,p);
  self(self,l,mid,q,depth+1);self(self,mid,r,q,depth+1);
 };
 for(size_t j=0;j<triangles.size();j+=3)
  project(project,k+triangles[j],k+triangles[j+1],k+triangles[j+2],0);
}
inline void decal(Mesh&m,const Map&f,Paint p,const vector<vec2>&points){
 Outlines outline(1);
 outline.front().reserve(points.size());
 for(vec2 q:points)outline.front().push_back({q.x,q.y});
 projectDecal(m,f,p,outline);
}
inline void strip(Mesh&m,const Map&f,Paint p,float l,float b,float r,float t,int n=1){
 patch(m,n,1,p,[&](int i,int j){return f(mix(l,r,float(i)/n),j?t:b);});
}
inline void line(Mesh&m,const Map&f,Paint paint,float w,const vector<vec2>&path){
 vector<vec2> offsets;
 for(int i=0;i<int(path.size());i++){
  vec2 a=path[i]-path[max(i-1,0)],b=path[min(i+1,int(path.size())-1)]-path[i];
  if(!i)a=b;
  if(i==int(path.size())-1)b=a;
  vec2 t=normalize(normalize(a)+normalize(b));
  offsets.push_back(vec2(-t.y,t.x)*(.5f*w/max(.44f,dot(t,normalize(a)))));
 }
 patch(m,int(path.size())-1,1,paint,[&](int i,int j){
  vec2 q=path[i]+offsets[i]*(j?1.f:-1.f);return f(q.x,q.y);
 });
}
inline void panel(Mesh&m,vec3 p,vec3 r,vec3 u,float thickness,const vector<vec2>&points,
                  Paint face,Paint edge,Paint back){
 vec3 d=normal(cross(r,u))*thickness;
 auto outer=plane(p,r,u),inner=plane(p-d,r,u);
 decal(m,outer,face,points);decal(m,inner,back,points);
 vec2 a=points.back();
 for(vec2 b:points){
  vec3 q=outer(a.x,a.y),v=outer(b.x,b.y);
  m.quad(q,v,v-d,q-d,edge);a=b;
 }
}

// Re-use the world's existing Latin glyphs for the small print. Work with
// cap height and advance width in the local drawing, including on arcs.
inline void label(Mesh&m,const Map&f,float x,float y,float w,float h,const string&s,
                  u32 colour=0x121115,float italic=0,int nu=1,int nv=1){
 if(db.glyphs.empty()||s.empty())return;
 float scale=w/width(s),cursor=x-w*.5f;
 for(unsigned char c:s){
  auto g=db.glyphs.at(c);
  float step=g.width*scale;
  if(c!=' '){
   u32 k=m.v.size();
   for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
    float u=float(i)/nu,v=float(j)/nv;
    float q=cursor+.5f*step+(u-.5f)*scale;
    float t=(.75f-v)*h/.60f;
    vec3 a=f(q+italic*t,y+t);
    vec3 n=normal(cross(f(q+italic*t+.001f,y+t)-a,f(q+italic*t,y+t+.001f)-a));
    m.vertex(a,n,g.uv+vec2(u,v)*db.glyphSize,{colour,LABEL,0});
    if(i&&j){u32 a=k+j*(nu+1)+i;cell(m,a-1,a,a-nu-1,a-nu-2);}
   }
  }
  cursor+=step;
 }
}
} // namespace macchina::car_detail
