#pragma once
#include "metro.hpp"

namespace frontage {
// Interior curtains, blind slats, reflected towers and lit rooms sampled inside
// the panes of the existing 1254 px atlas. Exclude its outer sills, ACs, laundry
// and piers because here they are built at their actual depths.
struct Pane { int x,y,u,v; };
constexpr Pane dayGlass[]={
 {340,99,463,232},{480,97,592,229},{1048,44,1141,177},{964,49,1025,226},
 {31,419,144,537},{168,419,283,536},{654,427,811,513},{836,420,905,546},
 {349,742,452,857},{551,739,600,855},{719,726,838,833},{968,719,1141,807},
 {33,1030,90,1166},{174,1030,241,1164},{989,993,1115,1155},{1060,995,1114,1167}
};
constexpr Pane warmGlass[]={
 {105,103,196,231},{170,117,277,231},{787,89,848,222},{445,354,539,538},
 {1029,417,1153,532},{170,714,219,833},{414,1030,537,1155},{1133,984,1189,1114}
};
void inset(Mesh& m,vec3 center,vec3 across,vec3 up,Pane crop,vec3 tint,float emit=0.f,bool flip=false){
 if(flip)std::swap(crop.x,crop.u);
 m.rect(center,across,up,{tint,WINDOWS,emit},vec2(crop.x,crop.y)/1254.f,vec2(crop.u,crop.v)/1254.f);
}
} // namespace frontage

void acUnit(Mesh& m,vec3 p,vec3 r,float w,bool near,RNG rng){
 vec3 n=out(r);
 bool condenser=rng.yes(.62f);
 float h=w*(condenser?.662f:.731f),dep=w*(condenser?.431f:.544f);
 vec3 c=p+n*(dep*.5f+.039f);
 constexpr u32 shell[]={0xc1beb1,0xb5bdb9,0xcac9be,0x939b95,0xb7b19e,0x98a9af};
 Paint tint(rng.pick(shell),METAL);
 m.box(c,r,w,h,dep,tint);
 auto front=c+n*(dep*.5f+.01f);
 if(!near||!condenser){
  // Window box compressors have a fine grille and a narrow casing.
  frontage::inset(m,front,r*w*.93f,Y*h*.865f,{220,37,284,86},vec3(.96f));
  if(!near)return;
  for(float y:{-.32f,0.f,.32f})m.box(front+Y*y*h+n*.014f,r,w*.96f,.013f,.019f,chrome);
  m.box(front-r*w*.322f+n*.015f,r,.024f,h*.89f,.019f,tint);
 }else{
  auto fan=front-r*w*.139f;
  m.circle(fan,r*h*.449f,Y*h*.449f,rubber,14);
  for(int i=0;i<5;i++){
   float a=i*PI*.4f;
   vec3 v=r*cos(a)+Y*sin(a),u=Y*cos(a)-r*sin(a);
   m.tri(fan+n*.006f,fan+v*h*.402f+n*.008f,fan+(v*.16f+u*.247f)*h+n*.009f,0x646e6d);
  }
  for(int j=-4;j<=4;j++)m.box(fan+Y*h*float(j)*.093f+n*.022f,r,h*.93f,.012f,.02f,chrome);
  for(float s:{-.203f,.203f})m.box(fan+r*s*h+n*.031f,r,.014f,h*.866f,.019f,tint);
  m.box(front+r*w*.343f,r,w*.252f,h*.948f,.037f,tint);
  m.rect(front+r*w*.341f+n*.029f+Y*h*.282f,r*w*.182f,Y*.054f,0x31516a);
  m.bar(c+r*w*.5f,c+r*(w*.5f+.089f)-Y*.04f,.05f,.046f,rubber);
  m.bar(c+r*(w*.5f+.089f)-Y*.04f,p+r*(w*.5f+.093f)-Y*.36f,.044f,.039f,chrome);
 }
 // Angle irons are mounted to the wall, not to an imaginary floating plate.
 for(float s:{-.36f,.36f}){
  vec3 b=c+r*w*s-Y*(h*.5f+.025f);
  m.box(b,r,.036f,.044f,dep+.139f,dark);
  m.bar(b+n*dep*.39f,b-n*(dep*.5f+.044f)-Y*.237f,.035f,.034f,dark);
 }
}
namespace frontage {
void balcony(Mesh& m,vec3 p,vec3 r,float width,vec3 wall,bool near,u32 id){
 RNG rng(id+156);vec3 n=out(r);
 vec3 c=p+n*.477f;
 m.box(c,r,width,.163f,1.02f,{wall,SLAB});
 m.box(c+n*.454f+Y*1.014f,r,width,.048f,.061f,chrome);
 m.box(c+n*.457f+Y*.321f,r,width,.515f,.092f,{wall*.92f,FACADE});
 for(float s:{-.5f,.5f}){
  auto q=c+r*(width-.059f)*s;
  m.box(q+Y*.541f,r,.053f,.943f,.965f,{wall*.86f,CONCRETE});
  m.box(q+Y*1.02f,r,.062f,.037f,.967f,chrome);
 }
 int bars=near?clamp(int(width/.187f),6,17):4;
 for(int j=0;j<bars;j++)m.box(c+n*.457f+r*width*((j+.5f)/bars-.5f)+Y*.784f,r,.023f,.452f,.026f,dark);
 if(!near||!rng.yes(.56f))return;
 vec3 line=c+n*.39f+Y*1.96f;
 m.box(line,r,width*.88f,.022f,.023f,chrome);
 for(float s:{-.434f,.434f})m.bar(line+r*width*s,line+r*width*s-n*.9f,.024f,.024f,chrome);
 constexpr u32 cloth[]={0xc9d2d2,0x384556,0xc58b7f,0x628293,0xc7b99d,0x585464,0xedece0};
 for(int j=0;j<3;j++){
  auto top=line+r*float(j-1)*width*.226f;
  float len=rng.range(.57f,1.05f),w=min(.48f,width*.202f);
  auto color=rgb(rng.pick(cloth));
  vec3 a=top-r*w*.5f,b=top+r*w*.5f,drop=Y*len+n*rng.range(.035f,.116f);
  // Two facets give the hanging linen a folded edge.
  m.quad(a-drop,top-drop+n*.059f,top,a,color*.85f);
  m.quad(top-drop+n*.059f,b-drop+Y*.039f,b,top,color);
 }
}
void casement(Mesh& m,vec3 p,vec3 r,float w,float h,vec3 wall,u32 sid,int lod,float acRate,bool hasBalcony,float opening,float span,Paint frame){
 RNG rng(sid);vec3 n=out(r);
 bool lit=rng.yes(.337f),bars=rng.yes(.29f),box=rng.yes(acRate),near=lod>=2;
 float ww=w*opening,wh=h*(1-span);
 vec3 c=p+Y*h*.536f;
 vec3 glass=c+n*.047f;
 // Dark jambs, marble ledge and powder-coated aluminium perimeter.
 m.rect(c+n*.022f,r*(ww+.166f),Y*(wh+.154f),0x212728);
 if(!near){
  auto crop=lit?rng.pick(warmGlass):rng.pick(dayGlass);
  inset(m,glass,r*ww,Y*wh,crop,vec3(.97f),lit?.37f:.08f);
  m.box(c+n*.113f,r,.052f,wh,.077f,frame);
  m.box(c+n*.114f+Y*wh*.247f,r,ww,.047f,.079f,frame);
  m.box(c-Y*(wh*.5f+.081f)+n*.116f,r,ww+.184f,.115f,.287f,{wall*.84f,CONCRETE});
 }else{
  int divisions=ww<1.88f?2:ww<2.61f?3:4;
  float pane=ww/divisions;
  auto darkPane=rng.pick(dayGlass),warmPane=rng.pick(warmGlass);
  int left=rng.i(divisions);
  bool shutter=rng.yes(.235f);
  for(int j=0;j<divisions;j++){
   vec3 center=glass+r*((j+.5f)*pane-ww*.5f);
   bool glow=lit&&(j==left||(j==left+1&&rng.yes(.67f)));
   bool reflective=!glow&&rng.yes(.19f);
   if(reflective){
    vec3 tint=vec3(.09f,.173f,.21f)*rng.range(.61f,1.18f);
    m.rect(center,r*pane,Y*wh,{tint,ROOM,.07f});
   }else{
    auto crop=glow?warmPane:(rng.yes(.4f)?rng.pick(dayGlass):darkPane);
    vec3 tint=glow?vec3(1,.94f,.87f):vec3(.85f,.95f,1)*rng.range(.74f,1.04f);
    inset(m,center,r*pane,Y*wh,crop,tint,glow?.4f:.06f,(j&1)!=0);
   }
   if(j)m.box(center-r*pane*.5f+n*.062f,r,.046f,wh,.079f,frame);
  }
  for(float s:{-.5f,.5f}){
   m.box(c+r*(ww+.048f)*s+n*.106f,r,.068f,wh+.1f,.169f,frame);
   m.box(c+Y*(wh+.052f)*s+n*.098f,r,ww+.069f,.072f,.154f,frame);
  }
  m.box(c-Y*(wh*.5f+.103f)+n*.14f,r,ww+.215f,.126f,.349f,{wall*.84f,CONCRETE});
  m.box(c+Y*wh*.239f+n*.114f,r,ww,.049f,.077f,frame);
  if(shutter&&!bars){
   vec3 a=c+Y*wh*.49f+r*(ww*.5f-pane*.5f)+n*.16f,d=n*.324f-Y*wh*.253f;
   m.rect(a+d*.5f,r*(pane-.029f),d,{0x3e5762,GLASS});
   m.box(a+d,r,pane,.034f,.038f,frame);
   for(float s:{-.48f,.48f})m.bar(a+r*pane*s,a+r*pane*s+d,.031f,.033f,frame);
  }
  if(bars){
   Paint grille=rng.yes(.4f)?frame:dark;
   vec3 b=c+n*.221f-Y*wh*.126f;
   int count=clamp(int(ww/.194f),5,14);
   for(int j=1;j<count;j++)m.box(b+r*ww*(float(j)/count-.5f),r,.015f,wh*.744f,.023f,grille);
   for(float y:{-.257f,.216f})m.box(b+Y*wh*y,r,ww,.022f,.038f,grille);
  }
 }
 if(hasBalcony&&w>2.f)balcony(m,p,r,w-.05f,wall,near,sid);
 else if(box){
  float size=clamp(w*.302f,.559f,.938f);
  float x=min(ww*.266f,ww*.5f-size*.5f-.06f);
  float y=wh*.5f+size*.338f+.121f;
  vec3 unit=c+r*x-Y*y+n*.055f;
  if(near){
   inset(m,unit-n*.021f-Y*(size*.344f+.128f),r*(size*.91f),Y*.32f,{1095,254,1191,304},wall*.89f);
  }
  acUnit(m,unit,r,size,near,RNG(sid+7667));
 }
}
} // namespace frontage

void bay(Mesh& m,vec3 p,vec3 r,float w,float h,int type,vec3 wall,u32 sid,int lod,float acRate,bool balcony){
 if(type==1){
  m.rect(p+Y*h*.52f+out(r)*.05f,r*w,Y*(h*.78f),{wall,TOWER});
  if(lod)m.box(p+Y*h*.5f+out(r)*.096f,r,.054f,h,.13f,chrome);
 }else frontage::casement(m,p,r,w,h,wall,sid,lod,acRate,balcony,.82f,.36f,chrome);
}
