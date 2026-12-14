#pragma once
#include "terrain.hpp"

// A seasonal layout inferred from the 2025 TDOP image of the event space.
// These are image coordinates in the 725 x 407.8 m crop at (-481.5,3612).
// Any dimension not visible in plan is a reconstruction.
struct FairCourt {
 static vec3 plot(float u,float v){return {-481.5f+.90625f*u,0,3612.f+.90625f*v};}
 static vec3 ground(float u,float v){return db.floorPoint(plot(u,v));}
 static constexpr vec3 centre{-182,6,3862};
 static constexpr float PI2=2.f*PI;
 struct Circle{float x,z,r,h;int type;};
 static constexpr Circle tents[]={
  {219,304,20.8f,18.3f,0},{284,232,8.35f,8.9f,1},{426,364,8.25f,7.6f,1},
  {183,168,7.1f,6.6f,2},{370,366,6.3f,5.75f,1},{454,345,5.4f,5.4f,1}
 };
 struct Row{float x,z,d,w,h,bearing;int count;};
 static constexpr Row rows[]={
  {246,190,6.8f,6.4f,3.8f,-.21f,4},{279,182,6.4f,6.4f,4.1f,1.19f,4},
  {300,212,7.1f,6.4f,3.6f,1.17f,5},{244,229,6.f,5.9f,3.f,1.15f,3},
  {239,264,6.f,5.8f,3.7f,.78f,5},{265,241,5.6f,6.f,4.9f,.89f,4},
  {265,275,6.6f,6.f,3.4f,.55f,7},{303,244,6.4f,5.8f,3.9f,.6f,5},
  {339,252,6.7f,6.6f,4.8f,.55f,6},{357,283,7.3f,7.5f,4.1f,.56f,6},
  {389,301,6.55f,6.f,4.1f,.4f,8},{412,329,6.f,5.9f,3.9f,.47f,5},
  {253,319,6.4f,6.4f,4.8f,.47f,6},{259,348,6.f,6.f,3.3f,.33f,10},
  {304,357,6.4f,6.2f,3.5f,.28f,8},{346,373,6.8f,6.f,3.2f,.34f,7},
  {402,399,6.8f,6.5f,3.2f,.09f,4},{470,354,5.8f,6.4f,3.3f,.26f,5},
  {230,163,6.6f,6.f,4.f,-.29f,5},{180,69,5.9f,5.6f,3.1f,.32f,4}
 };
 struct Vehicle{float x,z,w,d,a;};
 static constexpr Vehicle tables[]={
  {272,213,18,14,-.27f},{315,298,31,16,.47f},{305,320,23,11,.3f},
  {328,330,11,22,.31f},{365,341,26,13,.44f},{386,276,24,12,.51f},
  {449,329,27,9,.34f},{445,376,17,11,.37f},{298,376,22,6,.34f}
 };
 static vec3 edge(float a){return vec3(cos(a),0,sin(a));}
 template<class F>static void stalls(F fn){
  int i=0;
  for(auto&a:rows){
   vec3 r=edge(a.bearing);
   for(int j=0;j<a.count;j++){
    vec3 p=plot(a.x,a.z)+r*(float(j)-(a.count-1)*.5f)*(a.w+.28f);
    fn(p,r,a.w,a.d,a.h,i++);
   }
  }
 }
 static bool blocked(vec3 q){
  if(abs(q.x-centre.x)>185||abs(q.z-centre.z)>205||q.y>16||q.y<1)return false;
  auto hit=[&](vec3 p,vec3 r,float w,float d){
   vec3 v=q-p;
   return abs(dot(v,r))<w*.5f+.17f&&abs(dot(v,out(r)))<d*.5f+.17f;
  };
  for(auto&c:tents){
   vec3 v=q-plot(c.x,c.z);float s=length(horiz(v));
   if(c.type==0){
    // Leave the two opposite entrances under the cloth flaps open.
    if(abs(c.r-s)<.36f&&abs(dot(v,edge(.84f)))>2.7f)return true;
    if(s<c.r*.48f)return true;
   }else if(c.type==1&&s<c.r*.91f)return true;
  }
  for(auto&a:tables)if(hit(plot(a.x,a.z),edge(a.a),a.w,a.d))return true;
  for(auto&a:rows)if(hit(plot(a.x,a.z),edge(a.bearing),a.count*(a.w+.28f),a.d))return true;
  return false;
 }
 static void tent(Mesh&m,Circle c,int lod,float lights){
  vec3 p=ground(c.x,c.z);
  bool big=c.type==0;
  int panels=big?40:20;
  float eave=c.h*(big?.421f:.54f);
  Paint canvas(0xf6e7c9,PLAIN,.076f+.13f*lights);
  Paint stripe(c.type==2?0x227e90:0xcd2533,PLAIN,.034f+.18f*lights);
  Paint cream(0xffc77d,PLAIN,lights*1.72f+.21f);
  Paint metal(0x714842,METAL),dark(0x622932,PLAIN);
  for(int j=0;j<panels;j++){
   float theta=(j-.5f)*PI2/panels+.84f;
   vec3 a=edge(theta),b=edge(theta+PI2/panels);
   auto f=[&](vec3 dir,float offset,float h){return p+dir*(c.r*offset)+Y*h;};
   Paint cloth=j%2?stripe:canvas;
   vec3 lip0=f(a,1,eave),lip1=f(b,1,eave);
   vec3 joint0=f(a,.33f,c.h*.66f),joint1=f(b,.33f,c.h*.66f);
   m.quad(lip0,lip1,joint1,joint0,cloth);
   m.tri(joint0,joint1,p+Y*c.h,cloth);
   m.quad(lip0,lip1,lip1-Y*.64f,lip0-Y*.64f,cloth);
   if(lod>0){
    m.tri(lip0-Y*.61f,lip1-Y*.61f,(lip0+lip1)*.5f-Y*1.22f,cloth);
    m.bar(lip0,lip1,.073f,.062f,cream);
    if(lod>1)m.bar(lip0,joint0,.045f,.055f,canvas);
   }
   if(big){
    if(j==10||j==30||j==9||j==29)continue;
    auto u=f(a,.965f,-2.f),v=f(b,.965f,-2.f);
    m.quad(u,v,f(b,.965f,eave-.61f),f(a,.965f,eave-.61f),j%4?stripe:dark);
    if(lod&&j%2==0){
     vec3 peg=db.floorPoint(p+a*c.r*1.135f);
     m.bar(peg,lip0,.031f,.031f,0xd7d0c0);
     m.bar(u,u+Y*(eave+1.55f),.087f,.087f,metal);
    }
   }else if(j%2==0){
    m.bar(f(a,.87f,-.5f),f(a,.87f,eave),.122f,.122f,0xf2bd74);
    if(lod&&c.type==1)m.box(f(a,.84f,eave*.56f),out(a),1.1f,1.19f,.22f,j%4?dark:stripe);
   }
  }
  m.tube(p+Y*(c.h-.36f),p+Y*(c.h+(big?3.11f:1.75f)),.092f,.082f,metal,6);
  vec3 flag=p+Y*(c.h+(big?3.1f:1.76f));
  m.tri(flag,flag-Y*(big?1.77f:.91f),flag+X*(big?4.06f:2.f)+Z*.75f-Y*.64f,stripe);
  if(big){
   m.tube(p-Y*.8f,p+Y*.64f,c.r*.472f,c.r*.476f,dark,28);
   for(int i=0;i<4;i++){
    auto u=p+forward(i*.5f*PI+.18f)*c.r*.325f;
    m.bar(u,u+Y*(c.h*.662f),.27f,.27f,metal);
    m.bar(u+Y*6.f,p+Y*(c.h-.6f),.106f,.106f,cream);
   }
  }else if(c.type==1){
   m.tube(p-Y*1.9f,p+Y*.63f,c.r*.855f,c.r*.866f,stripe,20);
   m.tube(p,p+Y*eave,1.34f,1.04f,dark,12);
   if(lod)for(int j=0;j<14;j++){
    vec3 r=edge(j*PI2/14),s=out(r);
    vec3 q=p+r*(c.r*.635f);
    m.bar(q,q+Y*eave,.06f,.06f,cream);
    m.box(q+Y*(j%2?1.65f:1.99f),s,.79f,.74f,1.28f,j%2?0xe77951:0x24908e);
   }
  }else m.tube(p-Y*.6f,p+Y*c.h,.37f,.19f,metal,6);
 }
 static void pagoda(Mesh&m,vec3 p,vec3 r,float w,float d,float h,int slot,int lod,float lights){
  auto n=out(r);
  RNG roll(913365u+slot);
  const u32 cloth[]={0xf4e8d7,0xf6e3bc,0xc13138,0xc03c43,0x356a77,0x356990,0xe29b50,0x763449};
  Paint trim(cloth[roll.next()%8],PLAIN,.12f*lights);
  Paint roof(slot%3?0xefeadc:trim.pack()&0xffffff,PLAIN,.079f*lights);
  p=db.floorPoint(p);auto c=p+Y*(h-.17f);
  auto a=r*(w*.506f),b=n*(d*.529f);
  auto high=c+Y*(1.41f+roll.range(.05f,1.126f));
  if(lod||slot%2==0){
   m.tri(c-a-b,c+a-b,high,roof);m.tri(c+a-b,c+a+b,high,trim);
   m.tri(c+a+b,c-a+b,high,roof);m.tri(c-a+b,c-a-b,high,trim);
  }
  m.box(c-Y*.26f,r,w*1.035f,.531f,d*1.055f,trim);
  if(!lod){m.box(at(c,p.y+h*.34f),r,w-.13f,h+1.3f,d-.15f,0x864949);return;}
  m.box(p-Y*.08f,r,w-.095f,2.1f,d,trim);
  m.box(p+Y*1.45f-n*(d*.29f),r,w-.16f,3.47f,d*.4f,0x4c3738);
  for(float side:{1.f,-1.f}){
   auto t=p+side*r*(w*.48f);
   m.bar(t+b-Y*.37f,t+b+Y*h,.13f,.13f,0xd2c6af);
   m.box(t+Y*1.53f,r,.158f,3.61f,d,trim);
  }
  m.box(p+Y*.99f+n*(d*.365f),r,w,.162f,d*.29f,{0xe4c690,SLAB});
  m.box(c+n*(d*.534f)-Y*.50f,r,w-.35f,.078f,.09f,{0xffca71,PLAIN,.4f+lights*2.f});
  if(lod<2)return;
  for(int j=0;j<6;j++){
   vec3 q=p+r*((j-2.5f)*w*.145f)+n*(d*.282f)+Y*1.115f;
   m.box(q,r,.55f,.13f,.41f,0xa36341);
   for(int k=0;k<3;k++){
    Paint tint(cloth[roll.next()%8],PLAIN,.22f);
    m.box(q+Y*.178f+r*(k-1.f)*.159f,r,.13f,roll.range(.15f,.34f),.18f,tint);
   }
   m.box(c+Y*(.211f*(j%2)-.82f)+r*((j-2.5f)*w*.155f)+b,r,.114f,.157f,.11f,{0xffe6a3,PLAIN,lights*2.f+.3f});
  }
 }
 static void strand(Mesh&m,vec3 a,vec3 b,int lod,float lights){
  float length=dist(a,b);auto r=unit(horiz(b-a));int seg=max(int(length/2.05f),5);
  a=db.floorPoint(a);b=db.floorPoint(b);
  for(vec3 end:{a,b})m.bar(end-Y,end+Y*6.37f,.165f,.164f,{0x3c3934,METAL});
  vec3 last=a+Y*6.35f;
  for(int i=1;i<=seg;i++){
   float t=i/float(seg);vec3 p=mix(a,b,t)+Y*(6.35f-1.6f*sin(t*PI));
   if(lod)m.bar(last,p,.035f,.035f,0x272324);
   if(i%2==0)m.tri(p-r*.38f,p+r*.38f,p-Y*.722f+out(r)*.138f,{i%4?0xf9ca60u:0xd43a3cu,PLAIN,.19f*lights});
   else m.box(p-Y*.094f,r,.158f,.21f,.158f,{0xffda7c,PLAIN,.27f+lights*3.1f});
   last=p;
  }
 }
 static void build(Mesh&m,int lod,float lights){
  for(auto&c:tents)tent(m,c,lod,lights);
  stalls([&](vec3 p,vec3 r,float w,float d,float h,int i){pagoda(m,p,r,w,d,h,i,lod,lights);});
  for(auto&a:tables){
   vec3 p=ground(a.x,a.z),r=edge(a.a),u=r*(a.w*.5f),v=out(r)*(a.d*.5f);
   Paint cloth(0xfff0d7,PLAIN,lights*.22f);
   m.box(p+Y*1.12f,r,a.w,5.4f,a.d,{0x90614b,SLAB});
   for(float s:{-1.f,1.f}){
    vec3 q=p+Y*5.38f,t=p+Y*3.79f+v*s;
    m.quad(t-u,t+u,q+u,q-u,cloth);
    m.tri(t-u,p+Y*3.79f-u,q-u,cloth);
    m.tri(t+u,p+Y*3.79f+u,q+u,cloth);
    m.box(t-Y*.3f,r,a.w,.51f,.19f,0x843536);
    if(lod)for(float w=-a.w*.46f;w<a.w*.49f;w+=2.38f)m.box(t+r*w-Y*1.99f,r,1.94f,2.48f,.093f,{0xf6ce88,PLAIN,lights*.69f});
   }
  }
  if(lod){
   for(int j=0;j<8;j++){
    vec3 a=plot(275.f+j*24.f,249.f+j*11.06f);
    strand(m,a,a+vec3(-12,0,30),lod,lights);
   }
   for(int j=0;j<4;j++)strand(m,plot(195,j*21+82),plot(242,j*21+76),lod,lights);
  }
  // Frame the promenade with small groups of palms around the railings.
  for(int j=0;j<24;j++){
   float u=316+6.6f*j,v=221+.67f*(u-316)-.00133f*sq(u-316);
   auto p=ground(u,v);if(p.y<2.66f)continue;
   RNG gen(j+5900);
   nature::Tree t(p,88451+j,gen.range(3.41f,6.17f));
   t.width=gen.range(2.51f,3.76f);if(t.fit())t.crown(m,lod?1:0);
  }
 }
 GPU mesh;int geometry=-1,weather=-1;u32 world=0;
 void render(Renderer&r){
  const auto&cam=r.cam;
  float d=distance(cam.eye,centre);
  if(d>2470||!cam.intersects({-362,-1,3651},{-6,29,4000}))return;
  int lod=d<231&&r.quality?2:d<(r.quality?724.f:252.f)?1:0;
  if(geometry!=lod||weather!=r.weather||world!=seed){
   Mesh m;build(m,lod,1.f-presets[r.weather].day);
   mesh.upload(m);geometry=lod;weather=r.weather;world=seed;
  }
  r.draw(mesh);
 }
};
