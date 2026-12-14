#pragma once
#include "metro.hpp"
#include "facade_cloth.hpp"
#include "facade_districts.hpp"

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
  // The grille wires are millimetres thick. A single strip is enough per
  // wire, leaving the budget for real brackets, casing returns and pipework.
  for(int j=-4;j<=4;j++){
   float y=h*float(j)*.093f;
   m.rect(fan+Y*y+n*.022f,r*sqrt(max(.001f,h*h*.84f-4*y*y)),Y*.012f,chrome);
  }
  for(float s:{-.203f,.203f})m.rect(fan+r*s*h+n*.031f,r*.014f,Y*h*.83f,tint);
  m.box(front+r*w*.343f,r,w*.252f,h*.948f,.037f,tint);
  m.rect(front+r*w*.341f+n*.029f+Y*h*.282f,r*w*.182f,Y*.054f,0x31516a);
  m.bar(c+r*w*.5f,c+r*(w*.5f+.089f)-Y*.04f,.05f,.046f,rubber);
  auto elbow=p+r*(w*.5f+.093f)-Y*.356f;
  m.bar(c+r*(w*.5f+.089f)-Y*.04f,elbow,.044f,.039f,chrome);
  m.bar(elbow,elbow-n*.253f-Y*.032f,.041f,.039f,rubber);
 }
 // Louvre cutouts on the return and a folded cover seam on the underside.
 float side=rng.yes(.5f)?1.f:-1.f;
 frontage::inset(m,c+r*(side*(w*.5f+.007f)),n*(side*dep*.69f),Y*h*.73f,{226,40,265,80},vec3(.76f));
 m.rect(c-Y*(h*.5f+.004f),r*w*.938f,n*dep*.81f,{tint.c*.86f,PLASTER});
 m.rect(c-Y*(h*.5f+.006f)+n*dep*.344f,r*w*.96f,n*.014f,dark);
 // Angle irons are mounted to the wall, not to an imaginary floating plate.
 for(float s:{-.36f,.36f}){
  vec3 b=c+r*w*s-Y*(h*.5f+.025f);
  m.box(b-n*.074f,r,.036f,.044f,dep+.287f,dark);
  m.bar(b+n*dep*.39f,b-n*(dep*.5f+.214f)-Y*.237f,.035f,.034f,dark);
 }
}
namespace frontage {
// A rail may be on a balcony or bracketed directly below a window head.
// Keep the line outside the grille. Leave a gap between adjacent garments.
void drying(Mesh& m,vec3 p,vec3 r,float width,float depth,u32 id){
 RNG rng(id+11871);vec3 n=out(r);
 vec3 line=p+n*depth;
 m.box(line,r,width,.024f,.024f,chrome);
 for(float s:{-.482f,.482f}){
  vec3 top=line+r*width*s;
  m.bar(top,top-n*depth,.026f,.027f,chrome);
  m.bar(top-n*.126f,top-n*depth-Y*.291f,.018f,.019f,dark);
 }
 constexpr u32 cloth[]={0xc9d2d2,0x354455,0xc58b7f,0x628293,0xc7b99d,0x585464,0xedece0,0x777e97,
                       0xddd7cd,0x596668,0xdee6e4,0xe3b6b2};
 int count=clamp(int(width/.494f),2,5),last=-1;
 for(int j=0;j<count;j++){
  float cell=width/count,w=min(.49f,cell*.86f);
  vec3 pin=line+r*((j+.5f)*cell-.5f*width);
  vec3 top=pin-Y*rng.range(.038f,.133f);
  float len=rng.range(.52f,.91f);
  vec3 hem=top-Y*len+n*rng.range(.022f,.134f)+r*rng.range(-.045f,.045f);
  vec3 color=rgb(rng.pick(cloth));
  int kind=rng.i(4);
  if(kind==last)kind=(kind+1)%4;
  last=kind;
  m.bar(pin,top,.013f,.014f,chrome);
  if(kind<=1){
   float span=kind==1?.763f:.642f;
   m.box(top,r,w*span,.016f,.016f,chrome);
   for(float end:{-.45f,.45f})m.rect(top+r*(w*span*end)+n*.023f,r*.026f,Y*.056f,0xae8559);
  }
  garment(m,top,hem,r,w,color,Cut(kind),kind==3&&((id+j)%3==0)?int((id+j)%4):-1);
 }
}
struct BayFinish {
 float depth=0;
 bool old=false;
 bool clothes=true;
 bool first=false;
 townscape::Skin skin=townscape::Plain;
 vec3 accent=vec3(0);
};
// A folding fabric hood, separate from the long awning on the shop below.
// Bolt it to the head of the sash (including a projecting bay's depth).
void windowHood(Mesh& m,vec3 head,vec3 r,float w,vec3 pigment,bool near,u32 id){
 RNG rng(id^0xaf67315u);
 float reach=rng.range(.46f,.683f),drop=rng.range(.218f,.397f);
 vec3 n=out(r),fall=n*reach-Y*drop;
 vec3 tint=rng.yes(.62f)?pigment:rgb(rng.yes(.5f)?0x337b71:0xb74d38);
 bool striped=rng.yes(.69f);
 int panels=striped?(clamp(int(w/.27f),5,11)|1):1;
 float width=w/panels;
 for(int j=0;j<panels;j++){
  auto top=head+r*(width*(j+.5f-panels*.5f));
  auto cloth=j%2?rgb(0xe5d1a7):tint;
  m.rect(top+fall*.5f,r*width,fall,{cloth,PLAIN,.034f});
  m.rect(top+fall-Y*.057f,r*width,Y*.114f,{cloth*.88f,PLAIN,.034f});
 }
 if(!near)return;
 m.box(head+fall,r,w,.036f,.029f,chrome);
 for(float s:{-.472f,.472f}){
  auto a=head+r*s*w;
  m.bar(a-Y*.54f,a+fall,.026f,.024f,chrome);
  m.bar(a,a+fall,.025f,.034f,dark);
 }
}
void planter(Mesh& m,vec3 p,vec3 r,u32 id){
 RNG rng(id^0x7ffc3122u);
 auto n=out(r);
 Paint pot(rng.yes(.44f)?0x98603f:0xc2b39a,PLASTER);
 m.box(p-Y*.081f,r,.695f,.203f,.283f,pot);
 m.box(p+Y*.018f,r,.733f,.058f,.314f,pot);
 m.rect(p+Y*.051f,r*.67f,n*.248f,0x44332b);
 for(int j=0;j<9;j++){
  auto stem=p+Y*.05f+r*rng.range(-.297f,.297f);
  float lean=rng.range(-.14f,.14f),height=rng.range(.13f,.425f),reach=rng.range(-.124f,.206f);
  auto tip=stem+r*lean+Y*height+n*reach;
  vec3 axis=unit(cross(tip-stem,n))*.06f;
  auto leaf=mix(stem,tip,.45f)+Y*.065f;
  vec3 tint=mix(rgb(0x356846),rgb(0x92ac54),rng.f());
  m.tri(stem,leaf+axis,leaf-axis,tint*.74f);
  m.tri(leaf-axis,leaf+axis,tip,tint);
 }
}
void balcony(Mesh& m,vec3 p,vec3 r,float width,vec3 wall,bool near,u32 id,const BayFinish& finish){
 RNG rng(id+156);vec3 n=out(r);
 vec3 c=p+n*.477f;
 bool glass=finish.skin==townscape::Loggia;
 bool tiled=finish.skin==townscape::Ceramic;
 vec3 apron=glass||tiled?mix(wall,finish.accent,glass?.74f:.54f):wall*.92f;
 m.box(c,r,width,.163f,1.02f,{wall,SLAB});
 m.box(c+n*.454f+Y*1.014f,r,width,.048f,.061f,chrome);
 m.box(c+n*.457f+Y*.321f,r,width,.515f,.092f,{apron,tiled?MOSAIC:FACADE});
 if(glass)m.rect(c+n*.457f+Y*.784f,r*width,Y*.457f,{mix(apron,vec3(.23f,.476f,.512f),.61f),RAILGLASS});
 for(float s:{-.5f,.5f}){
  auto q=c+r*(width-.059f)*s;
  m.box(q+Y*.541f,r,.053f,.943f,.965f,{wall*.86f,CONCRETE});
  m.box(q+Y*1.02f,r,.062f,.037f,.967f,chrome);
 }
 int bars=glass?3:near?clamp(int(width/.16f),6,20):5;
 for(int j=0;j<bars;j++){
  auto b=c+n*.468f+r*width*((j+.5f)/bars-.5f)+Y*.784f;
  m.rect(b,r*.026f,Y*.452f,dark);
 }
 if(near&&rng.yes(.59f))drying(m,p+Y*2.091f,r,width*.874f,.881f,id);
 else if(near&&(glass||tiled)&&rng.yes(.68f))
  planter(m,c+n*.276f+Y*1.123f+r*(width*.21f)*(id%2?1.f:-1.f),r,id);
}
void fittedCasement(Mesh& m,vec3 base,vec3 r,float w,float h,vec3 wall,u32 sid,int lod,float acRate,bool hasBalcony,float opening,float span,Paint frame,BayFinish finish){
 RNG rng(sid);vec3 n=out(r);
 bool lit=rng.yes(.337f),bars=rng.yes(.29f),box=rng.yes(acRate),near=lod>=2;
 float ww=w*opening,wh=h*(1-span);
 vec3 p=base+n*finish.depth;
 vec3 c=p+Y*h*.536f;
 RNG fixtures(sid+1643);
 float sill=h*.536f-wh*.5f;
 bool projected=finish.depth>.01f;
 bool highBox=box&&!hasBalcony&&((sill<.64f&&finish.first)||fixtures.yes(finish.old?.43f:.14f));
 bool hood=finish.skin==townscape::Canvas&&!highBox&&!hasBalcony&&h>2.31f&&ww>1.46f&&RNG(sid+315u).yes(.41f);
 bool dryingRail=near&&!hood&&h>2.31f&&!hasBalcony&&finish.clothes&&ww>1.46f&&fixtures.yes(finish.old?.32f:.116f);
 if(projected){
  // The head and apron close a projecting bay. Both glazed cheek panes
  // slope back to the original wall, with a solid return at the sill.
  float apron=max(.16f,sill-.12f),full=min(w-.029f,ww+.146f);
  m.box(p+Y*apron*.5f-n*finish.depth*.5f,r,full,apron,finish.depth+.026f,{wall*.94f,FACADE});
  m.box(c+Y*(wh*.5f+.085f)-n*(finish.depth*.5f-.078f),r,full+.018f,.134f,finish.depth+.284f,{wall*.9f,CONCRETE});
  for(float s:{-1.f,1.f}){
   auto v=n*(finish.depth+.082f)-r*s*min(.151f,(w-full)*.46f);
   auto cheek=c+r*s*(ww*.5f+.06f)+n*.083f-v*.5f;
   inset(m,cheek,v,Y*wh,fixtures.pick(dayGlass),vec3(.67f,.75f,.79f),.048f);
   if(near)m.bar(cheek-v*.5f-Y*wh*.5f,cheek-v*.5f+Y*wh*.5f,.052f,.05f,frame);
  }
 }
 vec3 glass=c+n*.047f;
 // Dark jambs, marble ledge and powder-coated aluminium perimeter.
 m.rect(c+n*.022f,r*(ww+.166f),Y*(wh+.154f),0x212728);
 if(!near){
  auto crop=lit?rng.pick(warmGlass):rng.pick(dayGlass);
  inset(m,glass,r*ww,Y*wh,crop,vec3(.97f),lit?.37f:.08f);
  m.rect(c+n*.143f,r*.052f,Y*wh,frame);
  m.rect(c+n*.151f+Y*wh*.247f,r*ww,Y*.047f,frame);
  m.box(c-Y*(wh*.5f+.081f)+n*.116f,r,ww+.184f,.115f,.287f,{wall*.84f,CONCRETE});
 }else{
  int divisions=ww<1.88f?2:ww<2.61f?3:4;
  if(finish.old&&ww>1.92f&&fixtures.yes(.41f))divisions++;
  float pane=ww/divisions;
  auto darkPane=rng.pick(dayGlass),warmPane=rng.pick(warmGlass);
  int left=rng.i(divisions);
  bool shutter=rng.yes(.235f)&&!dryingRail&&!highBox&&!hood;
  bool blinds=!shutter&&!lit&&!bars&&fixtures.yes(.29f);
  float drop=wh*fixtures.range(.212f,.837f);
  Paint blind(fixtures.yes(.5f)?0x8c9491:0x75746e,SHUTTER,.057f);
  for(int j=0;j<divisions;j++){
   vec3 center=glass+r*((j+.5f)*pane-ww*.5f);
   bool glow=lit&&(j==left||(j==left+1&&rng.yes(.67f)));
   bool reflective=!glow&&rng.yes(.19f);
   if(reflective){
    vec3 tint=vec3(.65f,.821f,.934f)*rng.range(.72f,1.05f);
    inset(m,center,r*pane,Y*wh,j%2?Pane{335,99,463,224}:Pane{714,715,846,817},tint,.103f);
   }else{
    auto crop=glow?warmPane:(rng.yes(.4f)?rng.pick(dayGlass):darkPane);
    vec3 tint=glow?vec3(1,.94f,.87f):vec3(.85f,.95f,1)*rng.range(.74f,1.04f);
    inset(m,center,r*pane,Y*wh,crop,tint,glow?.4f:.06f,(j&1)!=0);
   }
   if(blinds&&(j!=0||fixtures.yes(.67f))){
    m.rect(center+Y*((wh-drop)*.5f)+n*.018f,r*pane,Y*drop,blind,{0,0},{pane*.32f,drop*.77f});
    m.rect(center+Y*(wh*.5f-drop)+n*.024f,r*pane,Y*.024f,dark);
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
  if(bars&&!highBox){
   Paint grille=rng.yes(.4f)?frame:dark;
   vec3 b=c+n*.221f-Y*wh*.126f;
   int count=clamp(int(ww/.194f),5,14);
   for(int j=1;j<count;j++)m.rect(b+r*ww*(float(j)/count-.5f),r*.018f,Y*(wh*.744f),grille);
   for(float y:{-.257f,.216f})m.box(b+Y*wh*y,r,ww,.022f,.038f,grille);
  }
 }
 if(hood)windowHood(m,c+Y*(wh*.5f+.061f)+n*.176f,r,min(w-.03f,ww+.234f),finish.accent,near,sid);
 if(hasBalcony&&w>2.f)balcony(m,p,r,w-.05f,wall,near&&finish.clothes&&h>2.31f,sid,finish);
 else if(box){
  // The simplified casement omits blinds and curtains. Give the chassis
  // its own draw sequence so these omissions never move the compressor.
  RNG mount(sid+6497);
  float size=clamp(w*mount.range(.263f,.326f),.53f,.918f);
  float x=min(ww*.266f,ww*.5f-size*.5f-.06f)*(mount.yes(.31f)?-1.f:1.f);
  // Keep the entire bracket above the fascia on short tenement storeys.
  // Some casements have a compressor occupying the upper fanlight.
  float center=highBox?sill+wh-size*.39f:sill-size*.374f-.143f;
  center=max(center,size*.37f+(finish.first?.327f:.075f));
  vec3 unit=p+r*x+Y*center+n*(highBox?.17f:.059f);
  if(near&&!highBox&&center>.55f){
   inset(m,unit-n*.021f-Y*(size*.344f+.128f),r*(size*.91f),Y*.32f,{1095,254,1191,304},wall*.89f);
  }
  if(highBox)m.box(unit-n*.044f,r,size+.035f,size*.71f,.192f,dark);
  acUnit(m,unit,r,size,near,RNG(sid+7667));
 }
 if(dryingRail){
  float line=sill+wh*(highBox?.59f:.89f);
  // A fanlight compressor and its angle irons can extend 78 cm from the sash.
  drying(m,p+Y*line,r,min(ww,2.38f),highBox?.856f:.72f,sid);
 }
}
void casement(Mesh& m,vec3 p,vec3 r,float w,float h,vec3 wall,u32 sid,int lod,float acRate,bool hasBalcony,float opening,float span,Paint frame){
 fittedCasement(m,p,r,w,h,wall,sid,lod,acRate,hasBalcony,opening,span,frame,{});
}
} // namespace frontage

void bay(Mesh& m,vec3 p,vec3 r,float w,float h,int type,vec3 wall,u32 sid,int lod,float acRate,bool balcony){
 if(type==1){
  m.rect(p+Y*h*.52f+out(r)*.05f,r*w,Y*(h*.78f),{wall,TOWER});
  if(lod)m.box(p+Y*h*.5f+out(r)*.096f,r,.054f,h,.13f,chrome);
 }else frontage::casement(m,p,r,w,h,wall,sid,lod,acRate,balcony,.82f,.36f,chrome);
}
