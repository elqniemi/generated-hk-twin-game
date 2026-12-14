#pragma once
#include "mesh.hpp"
#include "lamp_catalog.hpp"

namespace streets {
// Code bits 0..2 are an inferred family per street, 3..4 the fitted arm.
// All views, including the night billboard, share one physical aperture.
struct Luminaire {
 vec3 p,n,r,top;
 int model,arm;
 Luminaire(vec3 base,vec3 face,float mast,int code):
  p(base),n(unit(horiz(face),Z)),r(rightOf(n)),top(p+Y*mast),model(code&7),arm((code>>3)&3){}
 bool bowl()const{return model<=2;}
 bool strip()const{return model==7;}
 bool postTop()const{return arm==3;}
 float length()const{return arm==2?.61f:strip()?.92f:bowl()?.86f:.77f;}
 float width()const{return bowl()?.369f:strip()?.287f:.33f;}
 vec3 centre()const{return top+n*LampArm::offset(arm);}
 vec3 lens()const{
  if(postTop())return top+n*.165f-Y*.234f;
  return centre()-Y*(bowl()?.237f:strip()?.201f:.163f);
 }
 u32 hue()const{
  constexpr u32 color[]={0xffc270,0xffd69a,0xffe6b5,0xffebcc,0xe3f6ff,0xd4eaff,0xfff1d8,0xffdfac};
  return color[model];
 }
 vec3 flux()const{
  static constexpr vec3 spectrum[]={{2.31f,1.43f,.64f},{2.18f,1.51f,.82f},{2.1f,1.55f,.93f},
   {1.98f,1.59f,1.21f},{1.6f,1.71f,1.91f},{1.47f,1.66f,1.97f},{1.93f,1.64f,1.31f},{2.12f,1.53f,.91f}};
  return spectrum[model]*(postTop()?.65f:arm==2?.82f:1.f);
 }
 float radius()const{return postTop()?10.8f:arm==2?12.4f:arm==1?14.5f:15.5f;}
 Paint lensPaint(bool on,float energy)const{
  return on?Paint(hue(),LUMINAIRE,energy):Paint(0x687375,METAL);
 }
 Paint shaft()const{
  constexpr u32 finish[]={0x969b96,0x829293,0x98a0a0,0x869090,0xa0a6a4,0xb0b6b5,0x708287,0x8e9b9d};
  return {finish[model],METAL};
 }
 static Paint trim(){return {0x353d40,METAL};}
 static Paint alloy(){return {0xbfc4c1,METAL};}
 static Paint sleeve(){return {0x545e60,METAL};}

 // Shared ring vertices keep the pole smooth and carry a continuous
 // highlight around the elbow with no intersecting cylinders or caps.
 void section(Mesh&m,int sides,vec3 a,float ra,vec3 b,float rb,Paint finish)const{
   u32 base=m.v.size();
   for(int i=0;i<sides;i++){
    float angle=i*(2*PI/sides);
    auto normal=r*cos(angle)+n*sin(angle);
    m.vertex(a+normal*ra,normal,{0,0},finish);
    m.vertex(b+normal*rb,normal,{1,1},finish);
    u32 j=base+2*i,k=base+2*((i+1)%sides);
    m.idx.insert(m.idx.end(),{j,j+1,k,k,j+1,k+1});
   }
 }
 void column(Mesh&m,int quality)const{
  int sides=quality>1?10:7;
  section(m,sides,p-Y*.095f,.138f,p+Y*.582f,.122f,sleeve());
  section(m,sides,p+Y*.582f,.122f,p+Y*.681f,.092f,shaft());
  auto a=top-Y*(postTop()?.27f:.672f);
  section(m,sides,p+Y*.681f,.092f,a,.05f,shaft());
  if(postTop())return;
  float reach=LampArm::offset(arm);
  float curve=arm==2?.36f:arm==1?.56f:bowl()?.86f:.68f;
  // Tangents form the local cross sections of the swan neck.
  vec3 bend[]={a,a+n*(curve*.13f)+Y*.356f,a+n*(curve*.54f)+Y*.55f,
               a+n*curve+Y*.586f,a+n*(reach-.21f)+Y*.586f};
  vec3 tangent[]={Y,unit(n*(curve*.54f)+Y*.55f),unit(n*(curve*.87f)+Y*.23f),n,n};
  sides=quality>1?7:5;
  u32 base=m.v.size();
  for(int j=0;j<5;j++){
   auto u=cross(r,tangent[j]);
   for(int i=0;i<sides;i++){
    float angle=i*(2*PI/sides);
    auto normal=r*cos(angle)+u*sin(angle);
    float radius=.05f-.0033f*j;
    m.vertex(bend[j]+normal*radius,normal,{0,0},shaft());
    if(!j)continue;
    u32 h=base+(j-1)*sides+i,k=base+(j-1)*sides+(i+1)%sides;
    m.idx.insert(m.idx.end(),{h,h+sides,k,k,h+sides,k+sides});
   }
  }
 }

 // The bowl's cast housing and glass use separate normals at the gasket.
 // Elliptical sections make the diffuser read correctly from below, along
 // the road, and from a window overlooking the rear of the lamp.
 void bowlHead(Mesh&m,bool on)const{
  vec3 c=centre();
  auto part=[&](float start,float end,float w,float l,float scale,Paint paint){
   constexpr int count=10;
   u32 base=m.v.size();
   for(int i=0;i<count;i++){
    float angle=i*(2*PI/count),x=cos(angle),z=sin(angle);
    vec3 ray=r*(w*x)+n*(l*z);
    vec3 norm=unit(r*(x*l)+n*(z*w));
    float side=end>start?1.f:-1.f;
    m.vertex(c-Y*start+ray,norm,{0,0},paint);
    m.vertex(c-Y*end+ray*scale,unit(norm-Y*(side*2.f)),{1,1},paint);
    u32 j=base+2*i,k=base+2*((i+1)%count);
    if(side>0)m.idx.insert(m.idx.end(),{j,k,j+1,j+1,k,k+1});
    else m.idx.insert(m.idx.end(),{j,j+1,k,k,j+1,k+1});
    if(i>0&&i<count-1){
     if(side>0)m.idx.insert(m.idx.end(),{base+1,j+1,k+1});
     else m.idx.insert(m.idx.end(),{base+1,k+1,j+1});
    }
   }
  };
  part(.123f,.019f,width()*.5f,length()*.5f,.69f,shaft());
  part(.123f,.237f,width()*.5f,length()*.5f,.59f,lensPaint(on,1.19f));
 }
 void head(Mesh&m,bool on)const{
  auto c=centre();
  if(postTop()){
   section(m,8,c-Y*.345f,.085f,c-Y*.295f,.121f,trim());
   section(m,8,c-Y*.295f,.121f,c-Y*.108f,.172f,lensPaint(on,1.16f));
   section(m,8,c-Y*.108f,.211f,c-Y*.012f,.047f,sleeve());
   m.circle(c-Y*.012f,r*.047f,-n*.047f,sleeve(),8);
  }else if(bowl())bowlHead(m,on);
  else{
   m.box(c-Y*.08f,r,width(),.103f,length(),shaft());
   m.box(c-Y*.131f,r,width()*.955f,.034f,length()*.965f,trim());
   if(strip()){
    for(float side:{-1.f,1.f})
     m.box(c-Y*.164f+r*(side*.059f),r,.099f,.074f,length()*.912f,lensPaint(on,1.29f));
   }else{
    for(float side:{-1.f,1.f})
     m.box(c-Y*.152f+n*(side*length()*.225f),r,.257f,.022f,length()*.41f,lensPaint(on,1.35f));
   }
  }
 }
 void trimHead(Mesh&m,bool on,int quality)const{
  vec3 c=centre();
  if(postTop()){
   for(auto d:{r,-r,n,-n})m.bar(c+d*.122f-Y*.298f,c+d*.172f-Y*.107f,.017f,.018f,sleeve());
   return;
  }
  vec3 join=c-n*(length()*.5f+.056f)-Y*.086f;
  m.box(join,r,.117f,.105f,.141f,trim());
  m.box(join-n*.059f,r,.128f,.116f,.027f,alloy());
  if(arm<2){
   m.tube(top-Y*.724f,top-Y*.617f,.062f,.059f,trim(),8,false);
   if(bowl()||strip()){
    auto back=top-Y*.687f,front=top+n*(LampArm::offset(arm)*.59f)-Y*.099f;
    m.rod(back,front,.022f,sleeve(),6);
    m.bar(front-Y*.014f,front+Y*.022f,.071f,.086f,trim());
   }
  }
  if(bowl()){
   m.rect(lens()-Y*.003f,r*.089f,n*(length()*.44f),lensPaint(on,1.62f));
   for(float side:{-1.f,1.f})
    m.box(c+r*(side*width()*.491f)-Y*.12f,r,.02f,.068f,.081f,trim());
  }else if(strip()){
   for(float k:{-.39f,.39f})m.box(c+n*(length()*k)-Y*.166f,r,.278f,.082f,.018f,sleeve());
  }else{
   // Die-cast heat sink above, two prismatic optical trays below.
   for(int i=-3;i<=3;i++)
    m.box(c+n*(float(i)*.089f)-Y*.021f,r,.284f,.026f,.019f,trim());
   if(quality>1)for(float side:{-1.f,1.f})for(int j=-1;j<=1;j++){
    auto q=lens()+n*(side*length()*.225f+float(j)*.082f)-Y*.003f;
    for(float x:{-.087f,0.f,.087f})m.rect(q+r*x,r*.054f,n*.056f,lensPaint(on,1.64f));
   }
  }
  if(quality>1)for(float side:{-1.f,1.f})
   m.box(join+r*(side*.061f),r,.011f,.027f,.035f,alloy());
 }
 void columnDetail(Mesh&m,const string&number,int quality)const{
  // Flush door, lock and electrical warning on the pavement side.
  auto a=p-n*.119f+Y*.343f;
  m.box(a,r,.143f,.403f,.023f,trim());
  m.box(a-n*.014f,r,.128f,.385f,.016f,shaft());
  m.box(a-n*.023f+Y*.139f,r,.047f,.033f,.009f,trim());
  auto warning=a-n*.024f+Y*.034f;
  auto triangle=[&](vec3 base,float size,Paint paint){
   m.tri(base-r*size-Y*size*.78f,base+Y*size,base+r*size-Y*size*.78f,paint);
  };
  triangle(warning,.051f,0x191f21);
  triangle(warning-n*.002f,.044f,0xffca2f);
  auto bolt=warning-n*.003f;
  m.tri(bolt+r*.01f+Y*.018f,bolt-r*.007f-Y*.005f,bolt+r*.008f-Y*.003f,0x171d1f);
  m.tri(bolt-r*.006f,bolt-r*.01f-Y*.024f,bolt+r*.008f,0x171d1f);
  for(float y:{.074f,.557f})m.tube(p+Y*y,p+Y*(y+.027f),.14f-y*.023f,.14f-y*.023f,trim(),9,false);
  if(!number.empty()){
   // Preserve the actual survey characters, including leading zeroes.
   for(float side:{-1.f,1.f}){
    if(quality==1&&side>0)continue;
    auto front=n*side,across=r*side;
    vec3 q=p+Y*1.419f+front*.089f;
    float h=.061f*number.size()+.055f;
    m.box(q,across,.102f,h,.015f,trim());
    m.rect(q+front*.009f,across*.095f,Y*(h-.012f),{0xf6f5eb,PLAIN,.053f});
    for(int j=0;j<int(number.size());j++){
     vec3 line=q+front*.012f+Y*((float(number.size()-1)*.5f-j)*.061f);
     m.text(line,across,Y,.081f,string(1,number[j]),{0x101923,LABEL},.081f);
    }
    m.rect(q+front*.012f+Y*(h*.5f-.019f),across*.087f,Y*.017f,{0xf1ad27,PLAIN,.087f});
   }
  }
  if(quality<2)return;
  // Bands trap a thin cable against the back of the column. Show the
  // retaining boots and fasteners only inside the small detail group.
  for(float h:{1.14f,1.71f}){
   auto base=p+Y*h;
   float rad=.101f-h*.006f;
   section(m,10,base,rad,base+Y*.026f,rad,alloy());
   m.box(base+r*rad+Y*.013f,r,.024f,.03f,.031f,trim());
  }
  m.bar(p+r*.104f+Y*.619f,p+r*.087f+Y*1.741f,.017f,.013f,trim());
  for(float side:{-1.f,1.f}){
   m.box(a+r*(side*.063f)-n*.011f-Y*.121f,r,.012f,.061f,.016f,alloy());
   m.box(a+r*(side*.065f)-n*.013f+Y*.124f,r,.014f,.043f,.018f,alloy());
  }
 }
 void build(Mesh&m,Mesh*detail,int quality,bool on,const string&number)const{
  column(m,quality);head(m,on);
  if(on)m.streetLamp(lens()-Y*.066f,flux(),radius(),n);
  if(detail&&quality>0){columnDetail(*detail,number,quality);trimHead(*detail,on,quality);}
 }
 // The through-window view has a separate scene cache. Keep the same
 // shape and illuminated diffuser without duplicating dynamic lights.
 void proxy(Mesh&m)const{
  vec3 a=top-Y*(postTop()?.22f:.45f),b=centre()-Y*.081f;
  m.bar(p,a,.124f,.124f,shaft());
  if(!postTop())m.bar(a,b,.076f,.073f,shaft());
  float w=postTop()?.33f:width(),l=postTop()?.34f:length();
  m.box(b,r,w,.109f,l,shaft());
  float depth=postTop()?.147f:bowl()?.113f:.061f;
  m.box(b-Y*(.054f+depth*.5f),r,w*.85f,depth,l*.89f,lensPaint(true,1.21f));
 }
};
}
