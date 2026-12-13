#pragma once
#include "interior_plan.hpp"

namespace indoor {
// Seat bases are shared by the close models, the distant silhouettes and
// the citizens. 'forward' points from the chair toward the table.
struct ChairPlace{
 vec3 p,forward;
 float rise;
 int slot;
};
template<class Emit> void chairs(const Fixture&f,Emit emit){
 vec3 n=out(f.r);
 if(f.type==Table||f.type==Booth){
  float x=f.type==Booth?f.w*.3815f:min(f.w*.482f,.941f)*.5f+.205f;
  for(float s:{-1.f,1.f})emit(ChairPlace{f.p+f.r*(s*x),-f.r*s,.031f,s>0});
 }else if(f.type==Desk||f.type==SchoolDesk){
  emit(ChairPlace{f.p+n*.309f,-n,f.type==Desk?.048f:.031f,0});
 }else if(f.type==GuestChair)emit(ChairPlace{f.p,n,.048f,0});
 else if(f.type==Conference){
  int count=max(1,int((f.w-.09f)/.88f));
  float z=min(1.02f,f.d*.46f)*.5f+.31f;
  for(int i=0;i<count;i++)for(float s:{-1.f,1.f}){
   float x=(f.w-.09f)*((i+.5f)/count-.5f);
   emit(ChairPlace{f.p+f.r*x+n*(s*z),-n*s,.048f,2*i+(s>0)});
  }
 }
}
// Reuse the city material and type atlases. Every object is built in a local
// frame and instanced through Mesh, including its stock, handles and feet.
struct FixtureFrame {
 Mesh&m;
 const Fixture&f;
 bool detail,glass;
 vec3 p,r,n;
 float w,d;
 u32 id;
 Paint wood,trim,cloth;
 FixtureFrame(Mesh&mesh,const Fixture&obj,bool close,bool glazing=true):m(mesh),f(obj),detail(close),glass(glazing),
   p(obj.p),r(obj.r),n(out(r)),w(obj.w),d(obj.d),id(obj.id){
  constexpr u32 upholstery[]={0x56686c,0x437471,0x9d694f,0x838579,0xae987a,0x566882};
  constexpr u32 timber[]={0x996543,0x916244,0xc1996c,0x976f55,0xba8d68};
  wood=Paint(timber[pick(f.owner?f.owner:id,0)%5],PLASTER);trim=Paint(wood.c*.51f);
  cloth=Paint(upholstery[pick(id,2)%6],PLASTER);
 }
 vec3 pos(float x,float y,float z)const{return p+r*x+Y*y+n*z;}
 void box(float x,float y,float z,float width,float height,float depth,Paint c){
  if(width>.001f&&height>.001f&&depth>.001f)m.box(pos(x,y,z),r,width,height,depth,c);
 }
 void rect(float x,float y,float z,float width,float height,Paint c){
  m.rect(pos(x,y,z),r*width,Y*height,c);
 }
 void image(float x,float y,float z,float width,float height,int cell){
  m.image(pos(x,y,z),r*width,Y*height,POSTER,cell);
 }
 void label(float x,float y,float z,float width,float height,const string&s,u32 color=0xfffaf0,float emit=.24f){
  m.sign(pos(x,y,z),r,width,height,s,color,emit);
 }
 void soft(vec3 c,vec3 axis,float width,float height,float depth,Paint color){
  // A bevel catches the interior lights along cushion and mattress seams.
  if(!detail){m.box(c,axis,width,height,depth,color);return;}
  vec3 dir=out(axis);
  float e=min(.046f,min(min(width,depth),height)*.26f);
  vec3 ring[4][8];
  for(int j=0;j<4;j++){
   float inset=j==0||j==3?e:0;
   float x=width*.5f-inset,z=depth*.5f-inset,a=e*.78f;
   vec2 corners[]={{-x+a,-z},{x-a,-z},{x,-z+a},{x,z-a},{x-a,z},{-x+a,z},{-x,z-a},{-x,-z+a}};
   vec3 q=c+Y*((height*.5f-e+inset)*(j<2?-1.f:1.f));
   for(int k=0;k<8;k++)ring[j][k]=q+axis*corners[k].x+dir*corners[k].y;
  }
  for(int k=0;k<8;k++){
   int next=(k+1)%8;
   for(int j=0;j<3;j++)m.quad(ring[j][k],ring[j][next],ring[j+1][next],ring[j+1][k],color);
   m.tri(c+Y*(height*.5f),ring[3][k],ring[3][next],color);
   m.tri(c-Y*(height*.5f),ring[0][k],ring[0][next],color);
  }
 }
 void pot(vec3 q,float size,u32 key){
  float h=.49f*size;
  m.tube(q,q+Y*h,size*.15f,size*.225f,{0xd9cdb6,PLASTER},12);
  m.tube(q+Y*(h-.036f*size),q+Y*h,size*.228f,size*.232f,trim,12);
  m.circle(q+Y*(h+.003f),r*.202f*size,n*.202f*size,0x42342b,12);
  for(int i=0;i<(detail?22:9);i++){
   vec3 a=forward(i*2.39f+fraction(key,i)*.28f);
   float t=i/22.f;
   vec3 b=q+Y*h+a*(.09f*size),c=b+(Y*(.3f+t*.68f)+a*(.36f-t*.2f))*size;
   vec3 e=c+(a*.137f-Y*(.044f+.109f*fraction(key,80+i)))*size;
   vec3 green=mix(rgb(0x183f2c),rgb(0x86a346),fraction(key,41+i));
   vec3 side=out(a)*((.044f+.034f*fraction(key,i+130))*size),mid=mix(b,c,.62f)+Y*(.069f*size);
   if(!detail){
    m.tri(b,mid+side,c,green);m.tri(b,c,mid-side,green);
    m.tri(mid+side,e,c,green);m.tri(c,e,mid-side,green);continue;
   }
   // Each blade rises from its own stem, bends over the centre vein
   // and twists down at the tip. Shade the two sides independently.
   vec3 stem=mix(b,mid,.53f);
   m.bar(b,stem,.008f*size,.009f*size,0x54723c);
   for(float sign:{-1.f,1.f}){
    vec3 u=mid+side*sign-Y*(.012f*size);
    vec3 v=c+side*(sign*.682f)-a*(.018f*size)-Y*((.02f+.017f*sign)*size);
    Paint tint(green*(sign>0?1.061f:.827f));
    m.tri(stem,u,mid,tint);m.quad(mid,u,v,c,tint);
    m.tri(c,v,e,green*(sign>0?.914f:.763f));
   }
   if(i%3==0)m.bar(mid,c,.004f*size,.004f*size,green*1.418f);
  }
 }
 void chair(vec3 q,vec3 facing,bool office=false){
  vec3 axis=rightOf(facing);
  if(office){
   // Pivot column, five-star base and casters. Leave room for knees
   // below the worktop and taper the back away from the table.
   m.tube(q+Y*.081f,q+Y*.392f,.038f,.032f,chrome,8);
   for(int i=0;i<5;i++){
    vec3 a=q+(axis*cos(i*2*PI/5)+facing*sin(i*2*PI/5))*.269f;
    m.bar(q+Y*.133f,a+Y*.072f,.033f,.037f,dark);
    m.box(a+Y*.043f,axis,.055f,.08f,.067f,rubber);
   }
   m.box(q+Y*.382f,axis,.395f,.054f,.387f,dark);
   soft(q+Y*.449f,axis,.474f,.107f,.461f,{0x3e4b54,PLASTER});
   vec3 mid=q+Y*.786f-facing*.238f;
   m.box3(mid,axis*.437f,Y*.506f-facing*.066f,facing*.068f,{0x39464d,PLASTER});
   m.bar(q-facing*.202f+Y*.374f,mid-facing*.06f,.065f,.058f,dark);
   for(float s:{-1.f,1.f}){
    m.box(q+axis*s*.23f+Y*.549f,axis,.027f,.294f,.036f,chrome);
    m.box(q+axis*s*.23f+Y*.674f,axis,.052f,.04f,.324f,dark);
    m.box3(mid+axis*s*.207f,axis*.028f,Y*.539f-facing*.072f,facing*.089f,dark);
   }
   for(int i=-3;i<=3;i++)
    m.rect(mid-facing*(.037f+i*.0066f)+Y*(i*.053f),axis*.397f,Y*.009f,0x26373e);
   return;
  }
  for(float a:{-1.f,1.f})for(float b:{-1.f,1.f}){
   vec3 foot=axis*a+facing*b;
   m.bar(q+foot*.221f,q+Y*.42f+foot*.162f,.035f,.035f,trim);
  }
  m.box(q+Y*.441f,axis,.48f,.093f,.47f,cloth);
  m.box3(q+Y*.685f-facing*.217f,axis*.45f,Y*.443f-facing*.057f,facing*.068f,wood);
 }
 void monitor(vec3 q,vec3 axis,float size){
  vec3 fwd=out(axis);
  m.box(q+Y*.017f,axis,.26f,.034f,.19f,rubber);
  m.box(q+Y*.166f,axis,.059f,.31f,.059f,chrome);
  vec3 mid=q+Y*(.146f+size*.3f);
  m.box(mid,axis,size,size*.6f,.054f,rubber);
  if(!detail)return;
  // A rear hub, vents, cable and a proper bezel are visible at the
  // near row of desks when approaching from a glazed corridor.
  m.box(mid-fwd*.039f,axis,size*.374f,size*.263f,.061f,dark);
  m.bar(mid-fwd*.072f,q+Y*.046f-fwd*.089f,.011f,.011f,dark);
  for(int j=0;j<4;j++)m.rect(mid-fwd*.032f+Y*(size*(.161f+j*.018f)),axis*size*.713f,Y*.004f,0x343b3c);
  if(size<.363f)return;
  mid+=fwd*.03f;
  bool light=pick(id,614)%2;
  m.rect(mid,axis*(size-.03f),Y*(size*.6f-.032f),{light?0xb7d2d7U:0x102e48U,PLAIN,.43f});
  m.rect(mid+fwd*.003f+Y*(.221f*size),axis*size*.927f,Y*.029f,{0x286a83,PLAIN,.39f});
  m.rect(mid+fwd*.003f-axis*(.391f*size)-Y*.011f,axis*size*.144f,Y*(size*.42f),{0x233d52,PLAIN,.38f});
  for(int i=0;i<7;i++){
   float length=size*(.193f+.425f*fraction(id,30+i));
   m.rect(mid+axis*(-size*.273f+length*.5f)+fwd*.004f+Y*((.133f-i*.049f)*size),axis*length,Y*.007f,
          {i==0?0x5bc8daU:light?0x305165U:0xd9e6daU,PLAIN,.29f});
  }
 }
 void cup(vec3 q){
  if(!detail)return;
  m.tube(q,q+Y*.108f,.036f,.048f,0xf4eee2,9);
  m.circle(q+Y*.111f,r*.041f,n*.041f,0x553826,9);
  m.bar(q+n*.04f+Y*.02f,q+n*.074f+Y*.031f,.009f,.01f,0xe3dbce);
  m.bar(q+n*.074f+Y*.031f,q+n*.074f+Y*.078f,.01f,.009f,0xe3dbce);
  m.bar(q+n*.074f+Y*.078f,q+n*.04f+Y*.084f,.009f,.01f,0xe3dbce);
 }
};
} // namespace indoor
