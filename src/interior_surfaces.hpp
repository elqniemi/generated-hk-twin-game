#pragma once
#include "interior_domestic.hpp"

namespace indoor {
// Room-local texture coordinates prevent the paving joints from running
// diagonally through a room after a block is rotated into the street grid.
struct Surfaces {
 const Plan&p;
 explicit Surfaces(const Plan&plan):p(plan){}
 vec2 uv(vec3 q,float scale)const{
  vec3 v=q-p.origin;
  return vec2(dot(v,p.r),dot(v,p.n))*scale;
 }
 void slab(Mesh&m,const vector<vec3>&outline,Paint mat,float y,float scale)const{
  auto first=m.v.size();m.polygon(outline,{},mat,y);
  for(;first<m.v.size();first++)m.v[first].uv=uv(m.v[first].pos,scale);
 }
 void boards(Mesh&m,const Unit&u)const{
  float w=u.w-.093f,d=u.d-.105f;
  int count=clamp(int(round(w/.179f)),1,44);
  float step=w/count;
  constexpr u32 floors[]={0xd1a073,0xc79974,0xcfac87,0xb48864};
  vec3 timber=rgb(floors[pick(p.id,117)%4]);
  m.rect(u.local(0,u.d*.5f)+Y*.008f,u.r*w,u.n*d,Paint(timber*.417f));
  for(int j=0;j<count;j++){
   u32 code=pick(u.id,j+633);
   float x=(j+.5f-count*.5f)*step,along=.053f;
   for(int i=0;i<18&&along<u.d-.06f;i++){
    float l=min(u.d-.053f-along,i==0?.357f+fraction(code,i)*1.264f:1.393f+fraction(code,i)*.654f);
    if(l<.012f)break;
    float shade=.976f+.157f*fraction(code,i+32);
    if(j==0||j==count-1)shade*=.84f;
    vec2 shift(fraction(code,74+i),fraction(code,119+i));
    vec3 c=u.local(x,along+l*.5f)+Y*.011f;
    m.rect(c,u.r*(step-.0036f),u.n*(l-.004f),Paint(timber*shade,PLASTER),shift,shift+vec2(.495f,l*.153f));
    along+=l;
   }
  }
 }
 void carpet(Mesh&m,const Unit&u)const{
  constexpr u32 fabric[]={0x56646c,0x646e6d,0x626671,0x5b6468};
  vec3 dye=rgb(fabric[pick(u.id,327)%4]);
  float w=u.w-.133f,d=u.d-.135f;
  int nx=clamp(int(round(w/.597f)),1,25),nz=clamp(int(round(d/.597f)),1,28);
  for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
   float shade=.944f+.117f*fraction(u.id,514+i*31+j);
   if(!i||!j||i==nx-1||j==nz-1)shade*=.897f;
   vec3 c=u.local(w*((i+.5f)/nx-.5f),.066f+d*((j+.5f)/nz))+Y*.011f;
   bool across=(i+j)%2;
   vec2 shift=vec2(.164f*i,.423f*j);
   m.rect(c,u.r*(w/nx+.001f),u.n*(d/nz+.001f),Paint(dye*shade,PLASTER),shift,
          shift+(across?vec2(1.69f,.153f):vec2(.153f,1.69f)));
  }
 }
 void floor(Mesh&m,const Unit&u,bool close)const{
  if(u.open||u.w<1.46f||u.d<1.27f)return;
  bool study=u.kind==Work||u.kind==Meeting||u.kind==Library;
  bool lounge=u.kind==Living||u.kind==Bed||u.kind==Lounge;
  if(!u.mapped&&close&&lounge)boards(m,u);
  else if(!u.mapped&&close&&study)carpet(m,u);
  else if(study||lounge)slab(m,u.p,{study?0x57616aU:0xbc976fU,PLASTER},.009f,.641f);
  else if(u.kind==Washroom||u.kind==Kitchen){
   slab(m,u.p,{u.kind==Kitchen?0x96948aU:0x527471U,TERRAZZO},u.ensuite?.016f:.009f,.583f);
  }else if(u.kind<=Bakery){
   u32 shade=meals(u.kind)?0xc5ac88:u.kind==Jeweller?0xb7a388:u.kind==Fashion?0xc1b49c:0xc2c5bd;
   slab(m,u.p,{shade,TERRAZZO},.009f,meals(u.kind)?.349f:.279f);
  }
 }
 void mat(Mesh&m,const Unit&u)const{
  if(u.w<2.66f||u.d<2.53f||u.mapped||u.open)return;
  bool bed=u.kind==Bed;
  if(u.kind!=Living&&u.kind!=Lounge&&!bed&&u.kind!=Washroom)return;
  bool bath=u.kind==Washroom;
  float width=min(u.w-.48f,bath?1.147f:bed?2.54f:2.08f);
  float depth=min(u.d-.7f,bath?.73f:bed?2.54f:2.651f);
  vec3 c=u.local(0,u.d*(bed?.594f:.51f))+Y*.017f;
  if(bed&&u.service==Guest)for(auto&v:p.units)if(v.ensuite&&v.suite==u.number){
   depth=min(depth,u.d-v.w-.413f);
   c=u.local(0,u.d-.146f-depth*.5f)+Y*.017f;
   break;
  }
  constexpr u32 colours[]={0xa47759,0x607a77,0x84655d,0xa5ad95,0xbba588};
  vec3 fabric=rgb(colours[pick(u.id,368)%5]);
  m.rect(c,u.r*width,u.n*depth,Paint(fabric,PLASTER),{0,0},{width*.873f,depth*.873f});
  for(float s:{-1.f,1.f}){
   m.rect(c+Y*.003f+u.r*s*(width*.5f-.068f),u.r*.027f,u.n*(depth-.136f),0xe1d6b6);
   m.rect(c+Y*.003f+u.n*s*(depth*.5f-.068f),u.r*(width-.136f),u.n*.027f,0xe1d6b6);
   for(int i=0;i<23;i++){
    vec3 a=c+u.r*width*((i+.5f)/23.f-.5f)+u.n*(s*depth*.5f);
    m.rect(a+Y*.001f,u.r*(width*.024f),u.n*.092f,Paint(fabric*1.092f));
   }
  }
  int rows=bath?2:6;
  for(int i=0;i<rows;i++){
   vec3 q=c+u.n*((i+.5f-rows*.5f)*(depth-.369f)/rows)+Y*.004f;
   if(pick(u.id,371)%2||bath){
    m.rect(q,u.r*(width-.37f),u.n*(i%3?.016f:.037f),Paint(fabric*1.158f));
    continue;
   }
   for(int j=-2;j<=2;j++){
    vec3 a=q+u.r*(j*(width-.398f)*.196f);
    vec3 dx=u.r*(width-.442f)*.085f,dz=u.n*(depth-.371f)*.071f;
    m.rect(a,dx+dz,dz-dx,Paint(fabric*(j%2?.76f:1.197f)));
    m.rect(a+Y*.002f,(dx+dz)*.55f,(dz-dx)*.55f,Paint(fabric*.911f));
   }
  }
 }
 void dado(Mesh&m,const Unit&u,vec3 q,vec3 r,float w)const{
  vec3 n=out(r);
  bool bath=u.kind==Washroom;
  u32 tint=bath?0xa9cdc3:0x9bb7ad;
  float top=bath?min(2.237f,p.h-.162f):1.57f;
  m.rect(q+n*.069f+Y*((top+.126f)*.5f),r*(w-.027f),Y*(top-.126f),{tint,MOSAIC,.138f},
         {0,0},{w*.355f,top*.349f});
  for(float y:{top,top-.084f})
   m.box(q+n*.082f+Y*y,r,w-.031f,.029f,.027f,bath?Paint(0x375955):chrome);
  if(w<2.45f||abs(dot(n,u.n))>.3f)return;
  if(bath){
   vec3 a=q+Y*1.424f+n*.167f;
   if(!p.free(q+n*.277f,.115f))return;
   m.rod(a-r*.531f,a+r*.531f,.017f,chrome,9);
   for(float s:{-1.f,1.f}){
    m.bar(a+r*s*.507f,a+r*s*.507f-n*.113f,.036f,.036f,chrome);
    vec3 t=a+r*(s*.228f)-Y*(s>0?.253f:.317f);
    m.box(t,r,.38f,s>0?.513f:.643f,.053f,s>0?Paint(0xb68a62,PLASTER):Paint(0xe4ddca,PLASTER));
    for(float y:{.147f,.174f})m.rect(t+n*.03f-Y*y,r*.371f,Y*.012f,0xa59479);
   }
  }else{
   vec3 c=q+n*.092f+Y*1.954f;
   if(dot(n,u.r)<0){
    // A tear-off calendar with seven columns, on a fairly shallow hook.
    m.box(c,r,.364f,.536f,.039f,0xe4dbba);
    m.rect(c+n*.023f+Y*.206f,r*.353f,Y*.117f,0x992d21);
    m.sign(c+n*.029f+Y*.208f,r,.305f,.077f,"香港   HK",0xfff0ce,.25f);
    for(int j=0;j<5;j++)for(int i=0;i<7;i++)
     m.rect(c+n*.024f+r*((i-3)*.045f)+Y*(.089f-j*.067f),r*.024f,Y*.033f,i?0x574939:0xab3e2f);
   }else{
    m.box(c,r,.962f,.049f,.052f,chrome);
    for(int j=-2;j<=2;j++){
     vec3 a=c+r*(j*.16f)+n*.033f;
     m.rod(a,a-Y*.239f,.013f,chrome,6);
     if(j%2)m.circle(a-Y*.28f,r*.049f,Y*.069f,chrome,9);
     else m.box(a-Y*.284f,r,.087f,.119f,.012f,0x514339);
    }
   }
  }
 }
};
} // namespace indoor
