#pragma once
#include "mesh.hpp"

namespace frontage {
// Shared drape for a shop rack and a household drying frame. Alternating
// tucks at the shoulder open into wider folds and an uneven lower edge.
enum class Cut {Trousers,Towel,Shirt,Dress};
void garment(Mesh& m,vec3 top,vec3 hem,vec3 axis,float width,vec3 color,Cut cut,int pattern=-1){
 vec3 n=out(axis);
 vec3 across=axis*width;
 if(cut==Cut::Trousers){
  vec3 seam=mix(top,hem,.26f);
  for(float s:{-1.f,1.f}){
   auto fold=hem+across*.208f*s+n*.043f;
   m.quad(hem+across*.053f*s,fold,top+across*.19f*s,top,color*.78f);
   m.quad(fold,hem+across*.349f*s+Y*.018f,top+across*.358f*s,top+across*.19f*s,color);
  }
  m.tri(top-across*.316f,top+across*.316f,seam+n*.011f,color*.93f);
  m.rect(top-Y*.014f+n*.008f,across*.719f,Y*.032f,color*.74f);
  return;
 }
 bool shirt=cut==Cut::Shirt,towel=cut==Cut::Towel;
 float shoulder=towel?.448f:shirt?.328f:.251f,skirt=shirt?.302f:.447f;
 // Small textile-only crops from the project's garment shop atlas cell.
 constexpr vec4 fabric[]={{351,191,392,304},{35,203,72,303},{115,213,137,284},{38,136,68,171}};
 bool print=pattern>=0;
 vec4 crop=fabric[print?pattern%4:0]+vec4(418,836,418,836);
 vec3 lastTop=top,lastHem=hem;
 for(int k=0;k<=5;k++){
  float t=k*.2f,x=2*t-1;
  float fold=k%2?.021f:-.013f;
  auto a=top+across*(x*shoulder)+n*fold+Y*(towel?0.f:.052f*(1.f-abs(x)));
  auto b=hem+across*(x*skirt)+n*(fold*1.67f)+Y*((k%3)*.013f);
  if(k){
   float shade=k%2?.99f:.804f;
   if(print){
    float u=mix(crop.x,crop.z,t-.2f),v=mix(crop.x,crop.z,t);
    m.quad(lastHem,b,a,lastTop,{vec3(shade),SHOP,.31f},vec2(u,crop.y)/1254.f,vec2(v,crop.w)/1254.f);
   }else m.quad(lastHem,b,a,lastTop,color*shade);
  }
  lastTop=a;lastHem=b;
 }
 if(towel){
  m.rect(top+n*.027f-Y*.063f,across*.872f,Y*.026f,color*.69f);
  return;
 }
 m.tri(top+Y*.008f+n*.034f,top+across*.12f+Y*.041f+n*.031f,top-across*.12f+Y*.041f+n*.031f,color*.46f);
 if(shirt)for(float s:{-1.f,1.f}){
  vec3 a=top+across*(.298f*s),b=a+across*(.189f*s)-Y*.057f;
  m.quad(a-Y*.156f,b-Y*.147f-across*(.041f*s),b,a,color*.91f);
 }
}
} // namespace frontage
