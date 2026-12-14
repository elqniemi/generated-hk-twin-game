#pragma once
#include "mesh.hpp"

namespace ferry::pier {
// The contactless reader and the swing barrier share a wide passage.
// The reader housings are fixed obstacles. The two leaves open away
// from an arriving passenger, including from the harbour side.
struct Gate {
 static constexpr float hinge=1.074f,side=1.326f,length=.846f;
 vec3 p,d,r;
 float slope=0,signCenter=0,signHeight=0;

 void place(const vector<vec3>&line,bool hall){
  size_t end=hall?3:line.size()-1;
  auto a=line[end-1],b=line[end];
  float run=dist(a,b);
  float inset=hall?run*.5f:clamp(run*.477f,3.28f,5.51f);
  d=unit(horiz(b-a));r=rightOf(d);slope=(b.y-a.y)/run;
  p=mix(a,b,1.f-inset/run);
  signCenter=hall?2.395f:2.537f;signHeight=hall?.432f:.642f;
 }
 vec3 floor(float x,float z)const{return p+r*x+(d+Y*slope)*z;}
 bool blocks(vec3 from,vec3 q)const{
  if(abs(p.y-from.y)>.75f||len2(horiz(q-p))>5.76f)return false;
  auto gap=[&](vec3 at){
   float x=abs(dot(at-p,r)),z=abs(dot(at-p,d));
   float dx=max(0.f,abs(x-side)-.212f);
   float dz=max(0.f,z-length);
   return dx*dx+dz*dz;
  };
  auto near=gap(q);
  return near<sq(.298f)&&near+.00001f<gap(from);
 }
 static void arrow(Mesh&m,vec3 p,vec3 r,float size,Paint color){
  m.tri(p+Y*(size*.5f),p-r*(size*.465f),p+r*(size*.465f),color);
  m.rect(p-Y*(size*.211f),r*(size*.306f),Y*(size*.488f),color);
 }

 void hardware(Mesh&m,int lod,Paint shell,Paint stripe)const{
  Paint steel(0xb8bcb7,METAL),cap(0x42494a,METAL),black(0x171f24);
  Paint pad(0xf0af31,PLAIN,.18f),glass(0x173238,PLAIN,.09f);
  for(float sign:{-1.f,1.f}){
   auto base=p+r*(side*sign);
   auto inner=-r*sign;
   m.box(base+Y*.078f,r,.391f,.209f,1.598f,black);
   m.box(base+Y*.499f,r,.405f,.789f,1.667f,steel);
   m.box(base+Y*.896f,r,.426f,.075f,1.704f,shell);
   m.box(base+Y*.949f,r,.424f,.052f,1.685f,cap);
   if(!lod)continue;
   auto face=base+inner*.206f;
   m.rect(face+Y*.507f,d*.163f,Y*.684f,black);
   m.rect(face+Y*.773f,d*1.624f,Y*.026f,stripe);
   m.rod(face+inner*.038f+Y*.166f,face+inner*.038f+Y*.894f,.046f,cap,9);
   for(float h:{.195f,.84f})m.box(face+inner*.033f+Y*h,d,.143f,.053f,.107f,steel);
   for(float end:{-1.f,1.f}){
    auto n=d*end,right=rightOf(n);
    auto nose=base+n*.839f;
    m.box(nose+Y*.502f,r,.328f,.653f,.031f,black);
    m.rect(nose+n*.019f+Y*.648f,right*.252f,Y*.244f,glass);
    auto top=base+Y*.976f;
    auto reader=top+n*.585f;
    m.box(reader,r,.318f,.031f,.369f,black);
    m.rect(reader+Y*.017f,right*.294f,n*.329f,pad);
    if(lod==1)continue;
    m.rect(nose+n*.018f+Y*.227f,right*.231f,Y*.023f,stripe);
    for(float side:{-.324f,-.175f,.175f,.324f})
     m.rect(nose+n*.021f+Y*(.485f+side),right*.21f,Y*.008f,steel);
    // A recessed circular tap target, wave mark and a tilted LCD.
    auto target=reader+Y*.021f;
    m.circle(target,right*.123f,-n*.123f,{0x7d581a,METAL},20);
    m.circle(target+Y*.003f,right*.116f,-n*.116f,{0xffc33e,PLAIN,.24f},20);
    m.rect(target+Y*.006f-right*.056f,right*.019f,n*.044f,black);
    for(int curve=0;curve<3;curve++){
     float radius=.063f+curve*.024f;
     auto point=[&](float t){
      float a=mix(-.688f,.688f,t);
      return target+Y*.006f-right*.053f+radius*(right*cos(a)+n*sin(a));
     };
     for(int j=0;j<5;j++){
      auto a=point(j*.2f),b=point((j+1)*.2f);
      m.rect((a+b)*.5f,b-a,unit(out(b-a))*.009f,black);
     }
    }
    auto display=top+n*.253f+Y*.086f;
    m.box(display-n*.041f-Y*.006f,r,.301f,.164f,.158f,cap);
    auto up=unit(Y-n*.58f),normal=unit(n+Y*.58f);
    display+=n*.083f;
    m.rect(display,right*.276f,up*.163f,black);
    m.rect(display+normal*.004f,right*.236f,up*.112f,{0x96edcc,PLAIN,.51f});
    if(!db.glyphs.empty())
     m.text(display+normal*.007f,right,up,.069f,"八達通",{0x132d2b,LABEL},.224f);
    auto panel=face+n*.495f;
    m.rect(panel+Y*.452f,d*.499f,Y*.486f,cap);
    m.rect(panel+Y*.452f+inner*.004f,d*.483f,Y*.471f,steel);
    m.rect(panel+Y*.582f+inner*.008f,d*.195f,Y*.057f,glass);
    for(int i=0;i<5;i++)
     m.rect(panel+inner*.01f+Y*(.297f+i*.023f),d*.294f,Y*.009f,cap);
   }
  }
  // Pause marks stand outside the swing envelope on both sides.
  if(lod==2)for(float end:{-1.f,1.f}){
   auto q=floor(0,1.318f*end)+Y*.011f;
   for(float side:{-1.f,1.f})
    m.rect(q+r*(side*.63f),r*.901f,d*.044f,stripe);
  }
 }
};

struct GateMotion {
 float open=0,previous=-1e6f,hold=-1e6f,swing=-1;
 void update(const Gate&gate,vec3 eye,float time){
  auto v=eye-gate.p;
  float along=dot(v,gate.d),lateral=abs(dot(v,gate.r));
  float dt=time-previous;
  if(dt<0||dt>3.f){open=0;hold=-1e6f;dt=0;}
  previous=time;
  bool active=abs(along)<3.18f&&lateral<1.46f&&v.y>-.11f&&v.y<2.71f;
  if(active){
   if(open<=0)swing=along<0?1.f:-1.f;
   hold=time+1.24f;
   // The spatial minimum also handles teleporting, fast motion and
   // sparse frames. A passenger may stop or back up in either direction.
   open=max(1.f-smoothstep(1.48f,3.18f,abs(along)),min(1.f,open+dt/.43f));
  }else if(time>hold)open=max(0.f,open-min(dt,time-hold)/.592f);
 }
 void draw(Mesh&m,const Gate&g,bool detail=true)const{
  float a=smoothstep(0.f,1.f,open)*PI*.5f;
  Paint edge(0xa6c0bd,METAL),frost(0xd2dbce,PLAIN,.102f);
  Paint light(open>.83f?0x53ffacu:0xffbd3bu,PLAIN,1.29f);
  for(float sign:{-1.f,1.f}){
   auto start=g.p+g.r*(Gate::hinge*sign)+Y*.533f;
   auto axis=g.d*(sin(a)*swing)-g.r*(cos(a)*sign);
   auto width=axis*(Gate::hinge-.025f),center=start+width*.5f;
   m.pane(center,width,Y*.634f,{0x42807d,RAILGLASS});
   m.box(center+Y*.318f,axis,Gate::hinge-.02f,.026f,.034f,edge);
   m.box(start+width,axis,.021f,.638f,.039f,edge);
   m.box(center+Y*.185f,axis,Gate::hinge-.026f,.091f,.016f,0x325258);
   m.box(center+Y*.185f,axis,Gate::hinge-.026f,.064f,.022f,frost);
   m.box(center+Y*.112f,axis,Gate::hinge-.026f,.018f,.024f,frost);
   if(!detail)continue;
   // A screen-printed safety pattern makes the free edge legible
   // against sunlit concrete and a dark water background alike.
   for(int j=0;j<7;j++){
    auto c=start+width*(.32f+j*.094f)-Y*.04f;
    m.box3(c,axis*.04f-Y*.02f,Y*.102f+axis*.051f,out(axis)*.014f,frost);
   }
   m.box(center-Y*.31f,axis,Gate::hinge-.025f,.016f,.018f,edge);
   m.box(start+width+axis*.009f,axis,.018f,.522f,.041f,light);
   auto base=g.p+g.r*(Gate::side*sign);
   for(float side:{-1.f,1.f}){
    auto n=g.d*side;
    Gate::arrow(m,base+n*.866f+Y*.648f,rightOf(n),.172f,{0x53ffac,PLAIN,1.19f});
    m.rect(base+n*.859f+Y*.895f,rightOf(n)*.32f,Y*.032f,light);
   }
  }
 }
};
}
