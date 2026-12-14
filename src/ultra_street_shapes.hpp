#pragma once
#include "mesh.hpp"

namespace ultra_street {
// The profile runs from bottom to top. Adjacent slices share vertices, with
// a single vertex for a pole. Use the profile slope for smooth highlights and
// a separate colour at each height for baked occlusion, glaze and rolled lips.
struct Ring {float y,r;Paint finish;};
struct Bench {
 Mesh& m;
 vec3 p,r,n;
 Bench(Mesh& mesh,vec3 origin,vec3 right):m(mesh),p(origin),r(right),n(out(right)){}
 vec3 at(float x,float y,float z)const{return p+r*x+Y*y+n*z;}
 void box(float x,float y,float z,float w,float h,float d,Paint c)const{
  m.box(at(x,y,z),r,w,h,d,c);
 }
 void face(float x,float y,float z,float w,float h,Paint c)const{
  m.rect(at(x,y,z),r*w,Y*h,c);
 }
 void label(float x,float y,float z,float w,float h,const string& name,u32 ink,float glow=.14f)const{
  m.text(at(x,y,z),r,Y,h,name,{ink,LABEL,glow},w);
 }
 void turn(vec3 center,vec3 axis,int sides,std::initializer_list<Ring> profile)const{
  sides=clamp(sides,3,16);
  auto across=unit(cross(Y,axis),r),back=cross(axis,across);
  vec3 ray[16];
  for(int j=0;j<sides;j++){
   float t=(2*PI/sides)*j;
   ray[j]=across*cos(t)+back*sin(t);
  }
  u32 prev=0;
  for(auto a=profile.begin();a!=profile.end();++a){
   u32 base=m.v.size();
   vec3 c=center+axis*a->y;
   if(a->r==0)m.vertex(c,a==profile.begin()?-axis:axis,{},a->finish);
   else{
    auto l=a==profile.begin()?a:a-1,h=a+1==profile.end()?a:a+1;
    float slope=h->r-l->r,rise=h->y-l->y;
    for(int j=0;j<sides;j++){
     vec3 normal=unit(ray[j]*rise-axis*slope,ray[j]);
     m.vertex(c+ray[j]*a->r,normal,{float(j)/sides,a->y},a->finish);
    }
   }
   if(a!=profile.begin())for(int j=0;j<sides;j++){
    int k=(j+1)%sides;
    if((a-1)->r>0)m.idx.insert(m.idx.end(),{prev+j,prev+k,a->r?base+j:base});
    if(a->r>0)m.idx.insert(m.idx.end(),{base+j,(a-1)->r?prev+k:prev,base+k});
   }
   prev=base;
  }
 }
 void oval(vec3 c,vec3 axis,float radius,float height,vec3 color,int sides=7)const{
  turn(c,axis,sides,{{-height,0,color*.52f},{-.43f*height,radius*.91f,color*.77f},
                      {.37f*height,radius,color},{height,0,color*1.13f}});
 }
};
} // namespace ultra_street
