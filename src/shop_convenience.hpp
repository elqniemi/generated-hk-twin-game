#pragma once
#include "mesh.hpp"

// Hong Kong 7-Eleven lightboxes. These are coloured vinyl shapes on
// translucent acrylic. Keep the artwork in metres on the physical sign
// so even a narrow branch gets a round shoulder and full-height lettering.
namespace retail::convenience {
constexpr u32 orange=0xf36c25,green=0x007957,red=0xe52e3e;
constexpr u32 surround=0xe85020;
struct Mark {
 Mesh&m;
 vec3 p,r;
 float size;
 void paint(bool detail)const{
  Paint vermilion(red,PLAIN,.481f),jade(0x005940,PLAIN,.379f);
  auto q=[&](float x,float y){return p+(r*x+Y*y)*size;};
  auto rect=[&](float x,float y,float a,float b,Paint c){
   m.rect(q(x+a*.5f,y+b*.5f),r*(a*size),Y*(b*size),c);
  };
  // Two separately applied colours leave a narrow diagonal white keyline.
  m.quad(q(-.358f,.234f),q(.014f,.234f),q(.279f,.483f),q(-.358f,.483f),
         {orange,PLAIN,.524f});
  int count=detail?9:4;
  vec3 a=q(-.054f,.015f),b=q(.179f,.015f);
  for(int j=1;j<=count;j++){
   float t=float(j)/count;
   auto c=q(.179f+.045f*t+.159f*t*t,.015f+.311f*t-.086f*t*t);
   auto d=q(-.054f+.101f*t+.336f*t*t,.015f+.697f*t-.26f*t*t);
   m.quad(a,b,c,d,vermilion);
   a=d;b=c;
  }
  rect(-.082f,-.486f,.242f,.265f,vermilion);
  if(!detail){
   m.text(q(.005f,-.101f),r,Y,.221f,"ELEVEn",{0x005940,LABEL,.349f},size*.823f);
   return;
  }
  // Condensed block letters, including the small arch at the end.
  float y=-.188f;
  for(float x:{-.389f,-.134f,.136f}){
   rect(x,y,.039f,.168f,jade);
   for(float h:{0.f,.067f,.134f})
    rect(x+.039f,y+h,h==.067f?.062f:.071f,.034f,jade);
  }
  rect(-.258f,y,.04f,.168f,jade);rect(-.218f,y,.064f,.035f,jade);
  m.quad(q(.026f,y),q(.054f,y),q(.033f,y+.168f),q(-.012f,y+.168f),jade);
  m.quad(q(.054f,y),q(.083f,y),q(.12f,y+.168f),q(.076f,y+.168f),jade);
  rect(.267f,y,.039f,.168f,jade);rect(.349f,y,.039f,.107f,jade);
  vec3 u=q(.349f,-.081f),v=q(.388f,-.081f);
  for(int j=1;j<=5;j++){
   float t=PI*.5f*j/5.f;
   vec3 inner=q(.306f+.043f*cos(t),-.081f+.024f*sin(t));
   vec3 outer=q(.306f+.082f*cos(t),-.081f+.064f*sin(t));
   m.quad(u,v,outer,inner,jade);u=inner;v=outer;
  }
 }
};

// The order of the stripes is orange, green, red. The strips continue
// around both returns of the aluminium tray instead of ending in mid-air.
inline void lightbox(Mesh&m,vec3 p,vec3 r,float w,float h,float z,bool near){
 auto n=out(r),face=p+n*(z+.009f);
 float width=w-.031f,height=h-.057f;
 Paint white(0xfafaf6,PLAIN,.528f);
 m.rect(face,r*width,Y*height,white);
 float size=min(height*.894f,width*.531f);
 Mark{m,face+n*.009f,r,size}.paint(near);
 float span=(width-size*1.22f)*.5f;
 for(float s:{-1.f,1.f}){
  auto center=face+n*.008f+r*(s*(width-span)*.5f);
  auto end=p+r*(s*(w*.5f-.009f))+n*(z*.5f);
  if(near)m.rect(end,-n*(s*z),Y*height,white);
  int k=0;
  for(auto tint:{orange,green,red}){
   float t=height*(k==1?.187f:.123f);
   vec3 y=Y*(height*.295f*(1-k));
   Paint colour(tint,PLAIN,k==1?.423f:.52f);
   m.rect(center+y,r*span,Y*t,colour);
   if(near)m.rect(end+y+r*(.003f*s),-n*(s*z),Y*t,colour);
   k++;
  }
 }
 // Recessed strip lights run along the sliding entrance. The weather
 // lip shades the top and the opal diffusers remain visible underneath.
 int lamps=clamp(int(round(width/1.26f)),2,9);
 float run=(width-.189f)/lamps;
 auto base=p-Y*(h*.5f+.013f)+n*(z*.689f);
 Paint light(0xfffcf0,PLAIN,1.385f);
 m.box(base,r,width-.135f,.032f,min(z*.54f,.146f),{0x969b96,METAL});
 if(!near){
  m.rect(base-Y*.019f,r*(width-.236f),n*.069f,light);
  return;
 }
 for(int j=0;j<lamps;j++){
  auto center=base+r*(run*(j+.5f-.5f*lamps))-Y*.037f;
  auto half=r*((run-.062f)*.5f);
  m.rod(center-half,center+half,.017f,light,7);
  for(float s:{-1.f,1.f})
   m.box(center+(half+r*.006f)*s+Y*.006f,r,.026f,.052f,.052f,0xbfbeb2);
 }
}

// A compact square flag projects from the return on two steel pins.
inline void flag(Mesh&m,vec3 p,vec3 r,float span,float z,bool near){
 vec3 n=out(r),q=p+n*(z+.143f+span*.5f);
 for(float t:{-.246f,.246f})
  m.box(p+n*((z+.169f)*.5f)+Y*(span*t),r,.05f,.041f,z+.178f,{0x444c4c,METAL});
 m.box(q,r,.158f,span,span,{0x1d2b2b,METAL});
 for(float s:{-1.f,1.f}){
  auto a=q+r*(s*.081f),dir=-s*n;
  m.rect(a,dir*(span-.021f),Y*(span-.021f),{green,PLAIN,.288f});
  m.rect(a+r*(s*.004f),dir*(span*.847f),Y*(span*.847f),{0xfffbf1,PLAIN,.57f});
  Mark{m,a+r*(s*.01f),dir,span*.722f}.paint(near);
 }
}
}
