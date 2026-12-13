#pragma once
#include "mesh.hpp"
#include <initializer_list>

namespace macchina::bar_detail {
// In the café shaders E carries roughness, except on clear glass (opacity).
inline Paint steel(u32 tint=0xc6c2bc,float rough=.25f){return {tint,71,rough};}
inline Paint lacquer(u32 tint,float rough=.32f){return {tint,77,rough};}
inline Paint clearGlass(float opacity=.16f){return {0xc9dce1,73,opacity};}
inline const Paint bright=steel(0xe3e2dd,.16f),satin=steel(0xb2ada7,.36f),
                   gunmetal=steel(0x514f50,.31f),enamel=lacquer(0x1b1b1d),
                   rubber(0x151416),ivory(0xf1eee2);
inline void print(Mesh&m,vec3 p,float h,const string&s,u32 color,float w,vec3 r=X,vec3 u=Y){
 if(db.glyphs.empty())return; // Geometry-only builds may precede atlas loading.
 m.text(p,r,u,h,s,{color,LABEL,.12f},w);
}
inline void contact(Mesh&m,vec3 p,float w,float d){
 m.pane(p+Y*.0012f,X*w,-Z*d,{0x211c19,SHADOW});
}

// A section is a sequence of (axial distance, radius) pairs in metres.
// Blend the section tangents as well as the azimuth for curved highlights.
// Start a new section at a crease. Collapse poles to fans without zero-area
// triangles. Curved glass joins the same deferred pass as Mesh::pane.
inline void turn(Mesh&m,vec3 p,vec3 axis,int sides,Paint finish,std::initializer_list<vec2> section){
 vec3 r=unit(cross(Y,axis),X),s=cross(axis,r);
 auto&indices=finish.m==73?m.transparent:m.idx;
 u32 start=m.v.size();
 const vec2* a=section.begin();
 int count=int(section.size());
 for(int i=0;i<sides;i++){
  float t=2*PI*i/sides;
  vec3 radial=r*cos(t)+s*sin(t);
  for(int j=0;j<count;j++){
   vec2 slope(0);
   if(j)slope+=normalize(a[j]-a[j-1]);
   if(j+1<count)slope+=normalize(a[j+1]-a[j]);
   vec3 norm=a[j].y==0?axis*(-sign(slope.y)):unit(radial*slope.x-axis*slope.y);
   m.vertex(p+axis*a[j].x+radial*a[j].y,norm,{t*a[j].y,a[j].x},finish);
   if(!j)continue;
   u32 b=start+i*count+j-1,c=start+((i+1)%sides)*count+j-1;
   if(a[j-1].y>0)indices.insert(indices.end(),{b,c,c+1});
   if(a[j].y>0)indices.insert(indices.end(),{b,c+1,b+1});
  }
 }
}
inline void disc(Mesh&m,vec3 p,vec3 n,float r,Paint c,int sides=12){
 // Shared rim and explicit normal, even for millimetre-scale screws.
 vec3 a=unit(cross(Y,n),X),b=cross(n,a);
 u32 center=m.v.size();
 m.vertex(p,n,{.5f,.5f},c);
 auto&indices=c.m==73?m.transparent:m.idx;
 for(int i=0;i<sides;i++){
  float t=2*PI*i/sides;
  vec2 u(cos(t),sin(t));
  m.vertex(p+(a*u.x+b*u.y)*r,n,u*.5f+.5f,c);
  indices.insert(indices.end(),{center,center+1+i,center+1+(i+1)%sides});
 }
}
// Straight barrel with a separate flat face on the visible end.
inline void drum(Mesh&m,vec3 a,vec3 b,float r,Paint c,int sides=12,bool bottom=false){
 vec3 axis=unit(b-a);
 turn(m,a,axis,sides,c,{{0,r},{length(b-a),r}});
 disc(m,b,axis,r,c,sides);
 if(bottom)disc(m,a,-axis,r,c,sides);
}

// A single tube swept through the bends of a spout, handle or glass coil.
// Transport the section frame between rings so elbow joints are watertight.
inline void pipe(Mesh&m,float radius,Paint finish,const vector<vec3>&path,int sides=6){
 auto&indices=finish.m==73?m.transparent:m.idx;
 vec3 r=unit(cross(Y,path[1]-path[0]),X);
 u32 first=m.v.size();
 for(int i=0;i<int(path.size());i++){
  vec3 tangent(0);
  if(i)tangent+=unit(path[i]-path[i-1]);
  if(i+1<int(path.size()))tangent+=unit(path[i+1]-path[i]);
  tangent=unit(tangent);
  vec3 s=unit(cross(tangent,r),Z);r=cross(s,tangent);
  for(int j=0;j<sides;j++){
   float t=2*PI*j/sides;
   vec3 n=cos(t)*r+sin(t)*s;
   m.vertex(path[i]+n*radius,n,{t*radius,float(i)*radius},finish);
   if(!i)continue;
   u32 a=first+(i-1)*sides+j,b=first+(i-1)*sides+(j+1)%sides;
   indices.insert(indices.end(),{a,b,b+sides,a,b+sides,a+sides});
  }
 }
}

// Rounded rectangular extrusion. The planar faces retain hard normals.
inline void roundCase(Mesh&m,vec3 center,vec3 right,vec3 up,float w,float h,float depth,float radius,Paint finish,int steps=3){
 vec3 axis=cross(right,up),end=axis*(depth*.5f);
 auto&indices=finish.m==73?m.transparent:m.idx;
 u32 start=m.v.size();
 int count=4*(steps+1);
 for(int i=0;i<count;i++){
  int corner=i/(steps+1);
  float angle=.5f*PI*(corner+float(i%(steps+1))/steps);
  vec3 n=cos(angle)*right+sin(angle)*up;
  vec3 a=center+right*((w*.5f-radius)*(corner==0||corner==3?1.f:-1.f))
               +up*((h*.5f-radius)*(corner<2?1.f:-1.f))+radius*n;
  m.vertex(a-end,n,{0,0},finish);
  m.vertex(a+end,n,{0,depth},finish);
  u32 b=start+i*2,c=start+((i+1)%count)*2;
  indices.insert(indices.end(),{b,c,c+1,b,c+1,b+1});
 }
 u32 cap=m.v.size();
 for(int i=0;i<count;i++){
  vec3 a=m.v[start+i*2].pos;
  vec2 uv(dot(a-center,right)/w+.5f,dot(a-center,up)/h+.5f);
  m.vertex(a,-axis,uv,finish);
  m.vertex(a+end*2.f,axis,uv,finish);
  if(i>=2){
   u32 b=cap+i*2;
   indices.insert(indices.end(),{cap,b,b-2,cap+1,b-1,b+1});
  }
 }
}
}
