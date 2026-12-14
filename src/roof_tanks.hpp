#pragma once
#include "mesh.hpp"

namespace roofs {
// A rectangular mounting area aligned with the longest roof edge. The
// machinery sits inside the head house or an inscribed patch of flat roof.
struct Deck {
 vec3 p;
 vec2 half;
 static Deck inscribed(vec3 p,float radius){
  return {p,min(vec2(2.94f,2.32f),radius*vec2(.748f,.617f))};
 }
 // Set aside a continuous service strip before sizing the water plant.
 // Even the aerial's cross arms lie entirely in that strip.
 vec3 reserveAerial(vec3 r){
  vec3 root=p-r*(half.x-.228f);
  p+=r*.276f;half.x-=.276f;
  return root;
 }
};

inline void aerial(Mesh&m,vec3 p,vec3 r,float height,u32 id,bool close){
 Paint iron(0x697778,METAL),cap(0xb9c3be,METAL);
 auto d=out(r),tip=p+Y*height;
 m.box(p+Y*.093f,r,.328f,.186f,.432f,{0x5f615c,CONCRETE});
 m.bar(p+Y*.16f,tip,.071f,.071f,iron);
 if(id&1){
  for(float sign:{-1.f,1.f}){
   auto panel=tip-Y*.712f+d*(.29f*sign);
   m.box(panel,r,.183f,1.18f,.126f,cap);
   for(float h:{-.381f,.381f})
    m.box(panel-d*(.144f*sign)+Y*h,d,.269f,.063f,.059f,iron);
  }
  if(close)m.box(p+Y*.774f-d*.155f,r,.183f,.36f,.239f,cap);
 }else{
  m.box(tip-Y*.12f,d,.846f,.037f,.045f,cap);
  if(close)for(int k=1;k<5;k++)m.box(tip-Y*(k*.272f+.12f),d,.85f-.11f*k,.037f,.045f,iron);
 }
}

// Small drum, paired vertical reservoirs and reinforced panel tanks.
// Keep the pipe run outside the casing and clip the supports to the same
// deck as the reservoir. The distant version drops bands and pipework.
struct Storage {
 enum Layout{Drum,Pair,Panel};
 Deck deck;
 Layout layout;
 float height;
 Paint casing,edge;
 Storage(Deck bay,u32 id):deck(bay),layout(id%4==0?Panel:id%4==1?Pair:Drum){
  RNG rng(id^0x63ac2deu);
  constexpr u32 colours[]={0x9ca7a9,0x737d80,0xa6a99b,0x768984,0x868d8e,0xb7b9b2};
  casing=Paint(rng.pick(colours),METAL);
  edge=Paint(casing.c*rng.range(.45f,.68f),METAL);
  height=rng.range(1.48f,2.23f)*(layout==Pair?.84f:layout==Panel?.95f:1.f);
 }
 void draw(Mesh&m,vec3 r,bool close)const{
  auto p=deck.p,d=out(r),base=p+Y*.334f,top=base+Y*height;
  auto half=deck.half;
  auto support=[&](float x,float z){
   for(float side:{-1.f,1.f})
    m.box(p+d*(z*side)+Y*.167f,r,2*x,.334f,.194f,{0x606966,CONCRETE});
  };
  auto feed=[&](vec3 start,vec3 end){
   // The centre of a twin tank pair is clear for a common riser.
   auto a=start+Y*(height+.71f),b=at(end,a.y);
   m.bar(start,a,.072f,.072f,edge);
   m.bar(a,b,.072f,.072f,casing);
   m.bar(b,end,.072f,.072f,edge);
  };
  if(layout==Panel){
   float x=half.x-.286f,z=min(1.57f,half.y-.152f);
   auto c=base+Y*(height*.5f);
   support(x*.89f,z*.72f);
   m.box(c,r,x*2,height,z*2,casing);
   m.box(top+Y*.049f,r,x*2+.128f,.098f,z*2+.128f,edge);
   m.box(top+Y*.139f,r,.571f,.091f,.538f,casing);
   if(!close)return;
   for(float side:{-1.f,1.f}){
    auto face=c+d*(side*(z+.028f));
    auto end=c+r*(side*(x+.028f));
    m.rect(face,r*(2*x),Y*.06f,edge);
    m.rect(end,d*(2*z),Y*.06f,edge);
    int panels=clamp(int(round(x*2.35f)),2,7);
    for(int j=0;j<=panels;j++){
     float u=float(j)/panels*2.f-1.f;
     m.rect(face+r*(x*u)+d*(side*.009f),r*.049f,Y*height,edge);
    }
    for(float u:{-.95f,0.f,.95f})m.rect(end+d*(z*u)+r*(side*.009f),d*.049f,Y*height,edge);
   }
   feed(p+r*(x+.171f),top+Y*.12f);
   return;
  }
  bool pair=layout==Pair;
  float radius=pair?min(.989f,(half.x-.268f)*.5f):min(1.57f,min(half.x-.257f,half.y-.116f));
  float offset=pair?radius+.124f:0.f;
  support(offset+.81f*radius,.564f*radius);
  int sides=close?(pair?12:16):(pair?8:10);
  for(int j=0;j<(pair?2:1);j++){
   vec3 shift=r*(j?offset:-offset);
   auto foot=base+shift,head=top+shift,lid=head+Y*.149f;
   m.rod(foot,head,radius,casing,sides);
   m.tube(head,lid,radius,.274f*radius,casing,sides,false);
   m.circle(lid,r*(.274f*radius),-d*(.274f*radius),edge,8);
   if(!close)continue;
   for(float t:{.067f,.51f,.946f}){
    auto q=foot+Y*(height*t);
    m.rod(q,q+Y*.054f,radius+.027f,edge,sides);
   }
   auto entry=lid;
   if(!j)feed(pair?p:p+r*(radius+.167f),entry);
   else{
    auto q=p+Y*(height+.71f);
    m.bar(q,at(entry,q.y),.072f,.072f,casing);
    m.bar(at(entry,q.y),entry,.072f,.072f,edge);
   }
  }
 }
};
}
