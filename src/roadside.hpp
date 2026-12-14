#pragma once
#include "terrain.hpp"
#include "lamp_fixture.hpp"
#include "mobility.hpp"

namespace streets {
// Static tiles and the driving neighbourhood both enumerate these records.
// Use the anchor, not a feature index, so a streamed tile can be rebuilt in
// any order. Several signal heads can share one mast.
enum { CrossingPost=38, Bin=39 };
using PostKey=array<int,3>;
inline PostKey postKey(vec3 p,int kind){
 return {int(round(p.x*100)),int(round(p.z*100)),kind};
}
struct Post {
 vec3 p,face;
 int kind,type=0;
 string name;
 float mast=6.3f;
 vec3 halfSpan{};
 static Post railing(vec3 a,vec3 b,bool last){
  Post panel{(a+b)*.5f,unit(out(b-a)),Fence,int(last)};
  panel.halfSpan=(b-a)*.5f;
  return panel;
 }
 PostKey id()const{return postKey(p,kind);}
 float height()const{
  if(kind==Lamp)return mast;
  if(kind==NamePlate)return 2.83f;
  if(kind==Bin)return .94f;
  if(kind==Fence)return .99f;
  if(kind==CrossingPost)return 3.36f;
  return type==2?2.78f:3.76f;
 }
 float radius()const{return kind==Fence?.055f:kind==Bin?.28f:kind==NamePlate?.075f:kind==Lamp?.14f:.116f;}
 float threshold()const{return kind==Fence?5.1f:kind==Bin?.85f:kind==NamePlate?2.3f:kind==Lamp?4.6f:3.5f;}
 void grille(Mesh&m,Mesh&detail,int quality,bool fixed)const{
  vec3 a=p-halfSpan,b=p+halfSpan,axis=unit(horiz(halfSpan));
  Paint finish(0x999d99,METAL);
  for(auto q:{a,b}){
   if(q==b&&!type&&fixed)continue;
   m.box(q+Y*(fixed?.405f:.482f),axis,.066f,fixed?1.08f:.926f,.082f,finish);
  }
  m.bar(a+Y*.956f,b+Y*.956f,.068f,.067f,finish);
  m.bar(a+Y*.249f,b+Y*.249f,.041f,.047f,finish);
  int bars=clamp(int(round(dist(a,b)/.14f)),1,20);
  for(int k=1;k<bars;k++){
   auto base=mix(a,b,float(k)/bars);
   detail.box(base+Y*.603f,axis,.023f,.707f,.027f,finish);
  }
  if(quality>0){
   if(fixed)detail.box(a+Y*.069f,axis,.119f,.235f,.127f,{0x595d5a,METAL});
   detail.box(a+Y*.884f,axis,.091f,.092f,.102f,chrome);
   for(float s:{-1.f,1.f})
    detail.box(a+Y*.87f+face*.053f*s,axis,.036f,.06f,.007f,{0xe9ddd2,PLAIN,.18f});
  }
 }
 void signal(Mesh&m,int quality,bool on)const{
  auto n=face,r=rightOf(n);
  bool pedestrian=type==2;
  float height=pedestrian?2.36f:3.34f;
  m.tube(p-Y*(on?.22f:0.f),p+Y*(height+.42f),.078f,.058f,chrome,7);
  m.tube(p-Y*(on?.067f:0.f),p+Y*.53f,.122f,.113f,dark,7);
  vec3 center=p+n*.205f+Y*height;
  int count=pedestrian?2:3;
  float w=pedestrian?.272f:.37f,step=w*.91f;
  m.box(center,r,w+.088f,count*step+.097f,.236f,rubber);
  m.box(center+n*.125f,r,w,count*step+.042f,.052f,dark);
  bool crossStreet=abs(n.x)>abs(n.z);
  for(int j=0;j<count;j++){
   auto c=center+Y*((.5f*(count-1)-j)*step)+n*.16f;
   m.circle(c,r*w*.364f,Y*w*.364f,{0x040807,PLAIN},12);
   u32 tint=j==0?0xff2b10:j+1==count?0x25ff9c:0xff9f14;
   // The scalar specifies the lamp aspect and axis, the game clock drives
   // the cycle in the shader. Signal timing is illustrative.
   float phase=(crossStreet!=pedestrian?4.f:0.f)+float(j==0?0:j+1==count?2:1);
   m.circle(c+n*.006f,r*w*.313f,Y*w*.313f,on?Paint(tint,58,phase):Paint(0x151c1c,GLASS),14);
   m.box(c+Y*(w*.373f)+n*.084f,r,w*.79f,.018f,.207f,rubber);
   if(quality>0)for(float s:{-1.f,1.f})
    m.box(c+r*(w*.377f*s)+n*.079f+Y*.054f,r,.019f,w*.442f,.193f,rubber);
  }
  if(pedestrian){
   auto c=p+Y*1.092f+n*.131f;
   m.box(c,r,.205f,.313f,.124f,{0xf2bc2d,PLAIN});
   m.box(c+n*.067f,r,.18f,.224f,.024f,0x15181b);
   m.circle(c+n*.085f,r*.049f,Y*.049f,{0xe7be58,METAL},12);
  }
 }
 void lamp(Mesh&m,Mesh*detail,int quality,bool on=true)const{
  Luminaire{p,face,mast,type}.build(m,detail,quality,on,name);
 }
 void build(Mesh&m,int quality,bool on=true)const{
  if(kind==Fence)grille(m,m,quality,on);
  else if(kind==Lamp)lamp(m,&m,quality,on);
  else if(kind==NamePlate)roadSign(m,p,face,name);
  else if(kind==Signal)signal(m,quality,on);
  else if(kind==Bin){
   m.tube(p,p+Y*.94f,.28f,.24f,0xff8423);
   m.tube(p+Y*.76f,p+Y*.83f,.26f,.26f,rubber);
  }else{
   auto q=p,r=out(face);
   bool signals=type!=1;
   m.tube(q,q+Y*3.36f,.063f,.059f,0x444a4a,8);
   m.tube(q+Y*.05f,q+Y*.52f,.116f,.116f,0x57595a);
   if(signals){
    auto n=face;
    auto c=q+Y*2.85f+n*.154f;
    m.box(c,r,.39f,1.14f,.28f,rubber);
    for(int i=0;i<3;i++){
     auto l=c+n*.15f+Y*(.345f-i*.345f);
     m.circle(l,r*.137f,Y*.137f,i==0&&on?Paint(0xff2917,PLAIN,1.6f):Paint(i==1?0x4c3522:0x124539));
     m.box(l+Y*.159f+n*.058f,r,.32f,.026f,.21f,rubber);
    }
    m.box(q+Y*1.13f,r,.22f,.33f,.2f,0xf5c62a);
    if(on)m.light(c+n*.2f,vec3(.55,.025,.02),4.f);
   }
   else m.tube(q+Y*2.8f,q+Y*3.1f,.165f,.165f,on?Paint(0xf6c84a,PLAIN,.82f):dark,9);
  }
 }
};
}
