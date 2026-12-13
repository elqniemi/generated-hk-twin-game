#pragma once
#include "roofscape.hpp"

// Retain two elevations. The roof and the building's survey use the ridge.
// Wall coverings, window stacks, rain pipes and rooms above doors stop at
// the eaves. Do not edit the surveyed footprint used by interiors or access.
namespace roofs {
struct Front {
 Feature wall;
 bool house=false;
 int entrance=-1;
 string number;
 Front(const Feature&f,const Profile&profile):wall(f),house(profile.house),number(profile.number){
  wall.b-=profile.rise;
  if(!house)return;
  float best=-1e9f;
  for(size_t i=0;i<f.p.size();++i){
   auto a=f.p[i],b=f.p[(i+1)%f.p.size()];
   float w=dist(a,b);if(w<1.46f)continue;
   float error=abs(db.ground((a+b)*.5f)-f.a);
   float score=(a.y>0?8.f:0.f)+min(w*.39f,3.8f)-error*2.f;
   if(score>best){best=score;entrance=int(i);}
  }
 }
 template<class Architecture>void style(Architecture&t)const{
  if(!house)return;
  t.house=true;
  t.curtain=t.arcade=t.old=false;
  float h=wall.b-wall.a;
  int stories=int(wall.flags);
  if(stories<1||h/stories<2.39f||h/stories>4.22f)stories=max(1,int(round(h/3.09f)));
  t.floors=max(1,stories-1);t.retail=h/stories;
  auto p=key(wall.p[0]);
  RNG estate(hash32(u32(p.first)*151u+u32(p.second)*733u));
  RNG age(wall.id^0x927512);
  constexpr u32 paint[]={0xe2dbcd,0xdfd5c1,0xc3b7a4,0xc7c0b7,0xdedacc,0xbecccd,0xe2d1bd};
  constexpr u32 rim[]={0x85745f,0x535f5b,0x574939,0x677478,0x766764};
  t.paint=rgb(estate.pick(paint))*age.range(.88f,1.04f);
  t.accent=rgb(estate.pick(rim));
  t.mat=estate.yes(.62f)?PLASTER:FACADE;
  t.balcony=estate.range(.09f,.29f);
  t.ac=age.range(.22f,.55f);
  t.bayWidth=estate.range(2.4f,3.39f);
  t.opening=estate.range(.622f,.764f);
 }
 template<class Edge,class Architecture>void lower(Mesh&m,int i,const Edge&e,const Architecture&t,bool detail)const{
  if(!house||e.shop||e.clipped||e.w<1.42f||e.podium-e.g<2.18f||abs(e.g-wall.a)>2.7f)return;
  vec3 r=e.r,n=e.n;
  bool entry=entrance==i;
  RNG rng(e.id^0xcc93e5u);
  float h=e.podium-e.g,w=e.w;
  vec3 mid=at(e.center,e.g)+n*.06f;
  float vacant=w;
  if(entry){
   float width=min(1.48f,w-.25f),rise=min(h-.18f,2.32f);
   float offset=-max(0.f,w*.5f-width*.5f-.39f);
   vec3 base=mid+r*offset;
   vacant=max(0.f,w-width-.68f);
   mid+=r*(w-vacant)*.5f;
   if(!detail){
    m.box(base+Y*(rise*.5f),r,width,rise,.135f,{0x283739,METAL});
    m.rect(base+n*.084f+Y*(rise*.5f),r*(width-.14f),Y*(rise-.15f),
      {mix(vec3(.11f,.06f,.034f),t.accent,.35f),PLAIN});
    m.box(base+Y*(rise+.08f)+n*.29f,r,width+.42f,.156f,.84f,{t.paint,STONE});
   }else{
    auto p=base+n*.116f;
    m.box(p-r*(width*.38f)+Y*1.04f,r,.052f,.46f,.051f,{0xb7af8e,METAL});
    for(int k=0;k<4;k++)m.box(p+Y*(rise*(.16f+.215f*k)),r,width*.57f,.017f,.018f,{0x977559,METAL});
    m.box(base+Y*.037f+n*.18f,r,width+.12f,.09f,.59f,{0x918e85,STONE});
    if(!number.empty()){
     p+=Y*(rise-.21f);
     m.box(p,r,.48f,.197f,.041f,{0x1e394b,PLAIN});
     m.text(p+n*.025f,r,Y,.163f,number,{0xf4f3d9,LABEL,.19f},.435f);
    }
    m.box(base+Y*(rise-.021f)+n*.507f,r,.28f,.027f,.087f,{0xffe6cc,PLAIN,1.48f});
   }
  }
  if(vacant<1.4f)return;
  int count=clamp(int(round(vacant/2.98f)),1,9);
  float step=vacant/count;
  for(int j=0;j<count;j++){
   float ww=step*.64f,hh=min(1.62f,h-1.11f);
   vec3 c=mid+r*((j-(count-1)*.5f)*step)+Y*(hh*.5f+.76f);
   vec2 atlas(rng.i(4)*.25f,rng.i(4)*.25f);
   if(!detail){
    m.rect(c,r*(ww+.144f),Y*(hh+.16f),{t.accent*.61f,PLAIN});
    m.rect(c+n*.023f,r*ww,Y*hh,{0x9ca8a3,WINDOWS},atlas,atlas+vec2(.25f));
   }else{
    Paint frame(0x687274,METAL);
    for(float side:{-.5f,.5f}){
     m.box(c+n*.098f+r*(side*ww),r,.073f,hh+.14f,.155f,frame);
     m.box(c+n*.098f+Y*(side*hh),r,ww+.1f,.079f,.155f,frame);
    }
    m.box(c+n*.094f,r,.034f,hh,.058f,frame);
    m.box(c+n*.151f-Y*(hh*.5f+.064f),r,ww+.23f,.11f,.37f,{t.paint,STONE});
    if(e.cls&&step>2.36f&&hash32(e.id+u32(j))%3==1){
     auto p=c-Y*(hh*.5f+.35f)+n*.184f;
     m.box(p,r,ww*.81f,.32f,.38f,{0x7d6754,BRICK});
     for(int k=0;k<8;k++){
      auto stem=p+Y*.13f+r*ww*(k-3.5f)*.09f;
      auto a=forward(float(k)*2.3999f);
      m.bar(stem,stem+Y*(.16f+.04f*(k%3))+a*.18f,.135f,.045f,{k%2?0x455b29u:0x738840u,PLAIN});
     }
    }
   }
  }
 }
};
}
