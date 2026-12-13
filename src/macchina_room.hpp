#pragma once
#include "macchina_layout.hpp"
#include "mesh.hpp"
#include "macchina_bar.hpp"
#include "macchina_seating.hpp"
#include "macchina_car.hpp"

namespace macchina {
namespace room {
constexpr int steel=71,perf=72,glazing=73,leather=74,walnut=75,fabric=76,enamel=77;
constexpr int floorTile=80,opal=81,screen=82,oak=83,shade=84,glassBlock=85;
inline const Paint satin(0x989893,steel,.31f),trim(0x393834,steel,.29f),black(0x242323,steel,.44f);
inline const Paint silver(0xbbbbb3,steel,.18f),peg(0xb2b1ab,perf,.38f),light(0xfff4dd,opal,1.8f);
inline const Paint rail(0x2d2622,steel,.37f),slate(0x554f49,PLAIN),grey(0x686661,PLAIN);
inline void placeMesh(Mesh&outMesh,const Mesh&item,vec3 p,mat3 axes=mat3(1.f)){
 size_t start=outMesh.v.size();
 for(auto v:item.v){
  v.pos=p+axes*v.pos;
  v.normal=packSnorm4x8(vec4(axes*vec3(unpackSnorm4x8(v.normal)),0));
  outMesh.v.push_back(v);
 }
 for(auto j:item.idx)outMesh.idx.push_back(start+j);
 for(auto j:item.transparent)outMesh.transparent.push_back(start+j);
 for(auto b:item.boxes){
  b.center=p+axes*b.center;
  b.r=axes*b.r;b.n=axes*b.n;b.u=axes*b.u;
  outMesh.boxes.push_back(b);
 }
}
inline void frame(Mesh&m,vec3 p,vec3 r,float w,float h,float t,float depth,Paint style){
 for(float k:{-.5f,.5f}){
  m.box(p+r*((w-t)*k),r,t,h,depth,style);
  m.box(p+Y*((h-t)*k),r,w-2*t,t,depth,style);
 }
}
// Fine rim on each ceiling cup. The light rail is suspended below the opal
// diffuser so a grazing view of the ceiling reads as a deep installation.
inline void spot(Mesh&m,vec3 p,vec3 dir,bool detail){
 vec3 d=unit(dir),r=unit(cross(d,Z)),n=cross(d,r);
 p.y=ceiling-.012f;
 m.rod(p,p-Y*.073f,.018f,satin,7);
 p.y-=.063f;
 vec3 q=p+d*.146f;
 m.rod(p,q,.039f,silver,detail?14:7);
 m.circle(q+d*.002f,r*.032f,n*.032f,0x231e14,10);
 m.circle(q+d*.003f,r*.025f,n*.025f,{0xffedc4,opal,1.84f},10);
}
inline void lightbox(Mesh&m,vec2 origin,vec2 size,int nx,int nz,bool detail){
 const vec3 mid(origin.x,ceiling-.013f,origin.y);
 float width=size.x/nx,depth=size.y/nz;
 m.box(mid-Y*.014f,X,size.x+.07f,.074f,size.y+.07f,rail);
 for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
  vec3 c=mid+X*width*(i+.5f-.5f*nx)+Z*depth*(j+.5f-.5f*nz);
  m.box(c-Y*.048f,X,width-.059f,.024f,depth-.072f,{0xfff2d9,opal,1.39f});
  for(float k:{-.5f,.5f}){
   m.box(c+X*(width-.026f)*k-Y*.07f,Z,depth,.054f,.038f,rail);
   m.box(c+Z*(depth-.028f)*k-Y*.07f,X,width-.026f,.054f,.034f,rail);
  }
  if(width>1.92f)m.box(c-Y*.067f,Z,depth-.071f,.015f,.012f,trim);
 }
 for(int j=0;j<=nz;j++){
  vec3 q=mid+Z*depth*(j-.5f*nz);
  m.box(q-Y*.107f,X,size.x+.05f,.046f,.054f,black);
  if(!detail)continue;
  for(int i=0;i<nx;i++){
   vec3 c=q+X*width*(i+.28f-.5f*nx)-Y*.083f;
   m.box(c-Y*.06f,X,.077f,.148f,.049f,black);
   spot(m,c-Y*.117f,{.025f,-1,.29f*(i%2?1.f:-1.f)},true);
  }
 }
}
inline void shell(Mesh&m,bool detail){
 float whole=high-low,center=(low+high)*.5f;
 // Staggered matte bricks, a steel reveal, and the polished apron in front
 // of the coffee station. The seam follows the edge of the service counter.
 m.box({center,-.091f,back*.5f+.074f},X,whole+.02f,.182f,back-.14f,{0xbea991,floorTile,0});
 m.rect({13.69f,.003f,8.514f},X*8.755f,Z*3.411f,{0xc4b9a8,STONE});
 m.box({13.69f,.003f,6.81f},X,8.755f,.009f,.018f,silver);
 m.box({center,ceiling+.521f,back*.5f},X,whole+.1f,1.04f,back+.28f,grey);
 m.box({center,ceiling+.48f,-.11f},X,whole+.1f,1.11f,.19f,trim);
 m.box({center,ceiling*.5f,back+.075f},X,whole,.108f+ceiling,.15f,trim);
 for(float x:{low-.075f,high+.075f})m.box({x,ceiling*.5f,back*.5f},Z,back+.01f,ceiling+.17f,.15f,trim);
 for(int i=0;i<13;i++){
  float x=low+(i+.5f)*(whole/13);
  m.box({x,1.725f,back-.03f},X,whole/13-.009f,3.44f,.06f,i<7?satin:peg);
 }
 for(float x:{low+.032f,high-.032f})for(int j=0;j<10;j++){
  float z=back*(j+.5f)/10;
  for(int k=0;k<2;k++)
   m.box({x,k?2.16f:.432f,z},Z,back*.1f-.009f,k?2.556f:.861f,.064f,j==9?satin:peg);
 }
 for(int i=1;i<13;i++){
  float x=low+i*(whole/13);
  m.box({x,ceiling-.006f,back*.5f},Z,back,.019f,.011f,0x302d28);
 }
 for(int j=0;j<10;j++){
  float z=back*(j+.5f)/10;
  m.box({center,ceiling-.007f,z},X,whole,.019f,.014f,0x302d28);
  if(j%2)m.box({center,ceiling-.038f,z},X,whole,.044f,.054f,rail);
 }
 lightbox(m,{13.72f,8.12f},{8.66f,4.0f},4,2,detail);
 lightbox(m,{13.14f,1.77f},{7.26f,3.36f},3,2,detail);
 lightbox(m,{21.38f,8.1f},{5.84f,4.03f},3,2,detail);
 m.box({18.54f,1.726f,7.88f},X,.77f,3.46f,.77f,satin);
 for(int i=0;i<10;i++){
  spot(m,{high-.435f,ceiling,back*(i+.44f)/10},{.5,-1,0},detail);
  if(i>=3&&i<=5)spot(m,{low+.39f,ceiling,back*(i+.41f)/10},{-.43,-1,0},detail);
 }
 for(float x:{10.12f,12.12f,14.01f,15.95f,17.92f,19.84f,21.8f,23.93f}){
  for(float z:{3.675f,5.615f}){
   spot(m,{x,ceiling,z},{.13f,-1,.017f},detail);
   m.circle({x-.4f,ceiling-.036f,z-.59f},X*.082f,Z*.082f,silver,14);
   m.circle({x-.4f,ceiling-.039f,z-.59f},X*.063f,Z*.063f,light,14);
  }
 }
 for(float x:{11.f,15.27f,19.56f,23.45f})
  m.circle({x,ceiling-.044f,4.765f},X*.138f,Z*.138f,black,22);
}
inline void frontage(Mesh&m,bool close){
 float a=door-opening*.5f,b=door+opening*.5f;
 for(float x:{low,a,b,high}){
  m.box({x,1.77f,.039f},X,.14f,3.59f,.24f,satin);
  m.box({x,1.68f,-.093f},X,.027f,3.34f,.045f,silver);
 }
 for(auto ext:{vec2(low,a),vec2(b,high)}){
  float w=ext.y-ext.x,step=w/3;
  for(int i=0;i<3;i++){
   float x=ext.x+(i+.5f)*step;
   m.pane({x,1.73f,-.013f},X*(step-.041f),Y*3.391f,{0x5d7179,glazing,.089f});
   m.box({x,3.035f,.09f},X,step-.014f,.364f,.18f,satin);
   m.box({x,.082f,.063f},X,step,.162f,.174f,trim);
   if(i)m.box({x-step*.5f,1.72f,.015f},X,.024f,3.4f,.076f,silver);
   float cutoff=ext.x==low?.41f:2.f-.20f*(i%2);
   // A screen weave, rolled clear of the entrance. The generated view
   // through it is still the actual street and its vehicles.
   float h=2.868f-cutoff;
   m.pane({x,cutoff+h*.5f,.137f},X*(step-.032f),Y*h,{0x90949a,glazing,.245f});
   m.box({x,cutoff,.137f},X,step-.028f,.021f,.031f,silver);
  }
 }
 for(float sign:{-1.f,1.f}){
  float x=door+sign*(opening*.5f+.57f);
  frame(m,{x,1.452f,-.144f},X,1.046f,2.883f,.051f,.048f,trim);
  m.pane({x,1.452f,-.124f},X*.954f,Y*2.79f,{0x40525c,glazing,.095f});
  m.box({x-sign*.361f,1.26f,-.206f},X,.034f,.772f,.041f,silver);
 }
 m.box({door,3.16f,.034f},X,opening,.541f,.186f,trim);
 m.box({door,2.933f,.154f},X,.43f,.175f,.055f,{0x1ea4bb,PLAIN,.64f});
 m.text({door,2.934f,.19f},X,Y,.123f,"EXIT 出口",{0xeeffff,LABEL,1.65f},.393f);
 float center=(low+high)*.5f;
 m.box({center,3.91f,-.149f},X,high-low+.21f,1.256f,.35f,{0x494945,steel,.38f});
 m.box({center,3.241f,-.398f},X,high-low+.28f,.127f,.89f,black);
 m.box({center,3.157f,-.678f},X,high-low-.09f,.028f,.064f,light);
 m.text({center,3.89f,-.337f},-X,Y,.739f,"M A C C H I N A",{0xf6f1dc,LABEL,1.24f},5.71f);
 m.text({high-.61f,3.8f,-.342f},-X,Y,.224f,"04",{0xf6f1dc,LABEL,.66f});
 m.text({low+1.04f,3.77f,-.342f},-X,Y,.146f,"C A F E",{0xe5e2d9,LABEL,.64f});
 for(float u:{-.5f,.5f}){
  m.box({door+u*(opening+.253f),.51f,.024f},X,.135f,1.06f,.224f,black);
  m.box({door+u*(opening+.253f),1.012f,-.11f},X,.119f,.427f,.051f,silver);
 }
 float margin=opening*.56f;
 m.quad({door-margin,-.183f,-.76f},{door+margin,-.183f,-.76f},{door+margin,.004f,.161f},
        {door-margin,.004f,.161f},{0xb7ad9e,STONE});
 m.box({door,.008f,.155f},X,opening+.06f,.022f,.071f,silver);
 if(!close)return;
 for(float x:{door-1.6f,door+1.6f}){
  m.box({x,1.526f,-.192f},X,.493f,.223f,.021f,black);
  m.text({x,1.554f,-.205f},-X,Y,.055f,"MACCHINA",{0xf5ebca,LABEL,.68f});
  m.text({x,1.476f,-.205f},-X,Y,.031f,"09:00 - 19:00",{0xfff3d9,LABEL,.54f});
 }
}
} // namespace room
} // namespace macchina
