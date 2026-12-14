#pragma once
#include "mesh.hpp"

namespace nature {
constexpr int foliage=34, bark=35, trail=36, granite=37, soil=38;

// The stem sits at the centre of the bottom UV edge. Torsion across the
// growing tip and smoothly varying radial normals break up grazing views.
// Larger limbs have a central ridge, with two wings on either side.
inline void spray(Mesh&m,vec3 base,vec3 w,vec3 h,int cell,vec3 tint,float twist,float bow){
 if(cell==7)cell=5;
 vec2 uv=vec2(cell%4,cell/4)*.25f;
 vec3 side=unit(w),lean=unit(horiz(h),out(side));
 vec3 axis=unit(cross(side,h),out(side));
 if(axis.y<0)axis=-axis;
 vec3 n=lean*.49f+Y*.09f;
 float trim=cell==3||cell==10?.35f:cell<3?.2f:.09f;
 int sections=bow!=0?2:1;
 for(int k=0;k<=sections;k++){
  float u=float(k)/sections,t=u*2.f-1.f;
  float root=t*(1.f-trim);
  vec3 b=base+w*(root*.5f);
  vec3 q=base+w*(t*.5f)+h+axis*(bow*(1-t*t)+twist*t);
  vec3 normal=n+side*(t*.72f);
  m.vertex(b,normal,uv+vec2(.125f+root*.122f,.247f),{tint*.51f,foliage});
  m.vertex(q,normal+Y*.66f,uv+vec2(.003f+u*.244f,.003f),{tint,foliage});
  if(k){
   u32 j=m.v.size()-4;
   m.idx.insert(m.idx.end(),{j,j+2,j+3,j,j+3,j+1});
  }
 }
}
inline void shoot(Mesh&m,vec3 base,vec3 w,vec3 h,int cell,vec3 tint){
 spray(m,base,w,h,cell,tint,length(w)*.084f,0);
}
}
