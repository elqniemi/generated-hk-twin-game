#pragma once
#include "macchina_bar_espresso.hpp"

namespace macchina::bar_detail {
inline void roaster(Mesh&m){
 // Small horizontal drum roaster with a ventilated motor bell, sample
 // trier, sight glass and an open cooling basket below the dump chute.
 vec3 p(1.364f,workY,.357f),n=unit(vec3(-.864f,0,.504f)),r=rightOf(n);
 vec3 axle=p+Y*.331f,face=axle+n*.213f;
 contact(m,p,.84f,.59f);
 for(float s:{-1.f,1.f}){
  vec3 b=p+n*(s*.163f);
  for(float t:{-1.f,1.f}){
   vec3 foot=b+r*(t*.114f);
   m.block(foot+Y*.013f,.058f,.026f,.061f,rubber);
   m.bar(foot+Y*.024f,b+r*(t*.078f)+Y*.234f,.037f,.041f,enamel);
  }
  m.box(b+Y*.029f,r,.279f,.022f,.062f,gunmetal);
 }
 roundCase(m,p+Y*.078f,r,Y,.194f,.122f,.438f,.025f,enamel);
 turn(m,axle,n,24,lacquer(0x19191b,.27f),{{-.239f,.11f},{-.23f,.131f},{-.207f,.147f},{.179f,.147f},{.198f,.141f},{.213f,.131f}});
 turn(m,axle,n,24,gunmetal,{{-.159f,.148f},{-.151f,.148f}});
 turn(m,axle,n,24,rubber,{{.166f,.148f},{.173f,.148f}});
 disc(m,axle-n*.239f,-n,.111f,{0x282929,72,.5f},20);
 disc(m,face,n,.131f,enamel,24);
 drum(m,face,face+n*.009f,.117f,lacquer(0x27282b),20);
 for(int j=0;j<8;j++){
  float t=j*PI*.25f;
  disc(m,face+(r*cos(t)+Y*sin(t))*.124f+n*.002f,n,.005f,bright,6);
 }
 vec3 port=face-Y*.009f+n*.011f;
 drum(m,port,port+n*.008f,.064f,gunmetal,16);
 disc(m,port+n*.009f,n,.05f,{0x1e1b18,GLASS},16);
 turn(m,port,n,18,bright,{{.009f,.054f},{.013f,.053f},{.013f,.047f}});
 vec3 dial=face+Y*.096f-r*.063f;
 drum(m,dial,dial+n*.051f,.071f,enamel,18,true);
 gauge(m,dial+n*.051f,r,Y,.059f,-.89f,"°C");
 vec3 trier=face+r*.064f+Y*.043f;
 drum(m,trier,trier+n*.047f,.012f,bright,10);
 turn(m,trier,n,12,{0x8c4e2a,75,.35f},{{.042f,.013f},{.053f,.021f},{.09f,.02f},{.097f,0}});
 m.tri(face+r*.084f+n*.011f,face+r*.107f+n*.011f,face+r*.095f+Y*.024f+n*.011f,0xedb635);
 vec3 chute=face-Y*.105f+n*.048f;
 m.box3(chute,r*.148f,(Y+n)*.009f,(n-Y)*.047f,gunmetal);
 for(float s:{-1.f,1.f})
  m.box3(chute+r*(s*.074f)+Y*.012f,r*.006f,(Y+n)*.023f,(n-Y)*.046f,enamel);
 vec3 tray=p+n*.269f;
 turn(m,tray,Y,20,lacquer(0x222326),{{.005f,.119f},{.027f,.139f},{.125f,.139f},{.128f,.131f},{.061f,.128f}});
 turn(m,tray,Y,20,steel(),{{.118f,.14f},{.124f,.14f}});
 disc(m,tray+Y*.063f,Y,.129f,{0x473225,72,.7f},20);
 drum(m,tray+Y*.06f,tray+Y*.121f,.018f,satin,10);
 m.box(tray+Y*.092f,r,.248f,.02f,.009f,steel());
 // Electrical box and indicator on the near side.
 vec3 panel=p+r*.11f+Y*.09f;
 m.box(panel,-n,.144f,.082f,.041f,enamel);
 m.rect(panel+r*.022f,-n*.078f,Y*.044f,0x0d1113);
 print(m,panel+r*.024f,.023f,"180",0xe4723f,.059f,-n);
 drum(m,panel+n*.054f+r*.02f,panel+n*.054f+r*.034f,.012f,bright,9);
}
inline void bottle(Mesh&m,vec3 p,float h,u32 tint,bool paper=false){
 float r=h*.189f;
 contact(m,p,r*2.9f,r*2.9f);
 turn(m,p,Y,10,lacquer(tint,.21f),{{0,r*.91f},{.03f*h,r},{h*.697f,r},{h*.748f,r*.91f},
  {h*.816f,r*.54f},{h*.932f,r*.53f}});
 drum(m,p+Y*(h*.892f),p+Y*h,r*.63f,gunmetal,10);
 if(paper){
  label(m,p+Y*(h*.386f),r+.001f,r*1.94f,h*.38f,ivory);
  wrapText(m,p+Y*(h*.387f),r+.0025f,h*.067f,"M",0x352f28,r*1.12f);
 }
}
inline void tapTower(Mesh&m,vec3 p){
 contact(m,p,.39f,.39f);
 m.block(p+vec3(0,.011f,.069f),.36f,.022f,.227f,steel());
 m.rect(p+vec3(0,.023f,.098f),X*.32f,-Z*.148f,{0x393636,72,.49f});
 for(int j=-7;j<=7;j++)m.rect(p+vec3(.021f*j,.024f,.098f),X*.004f,-Z*.148f,satin);
 for(float side:{-1.f,1.f}){
  vec3 a=p+X*(side*.081f),b=a+Y*.39f;
  turn(m,a,Y,12,bright,{{.022f,.042f},{.034f,.042f},{.04f,.029f},{.364f,.029f},{.391f,.033f},{.407f,.029f},{.419f,0}});
  turn(m,a,Y,12,gunmetal,{{.334f,.03f},{.344f,.03f}});
  vec3 v=b+Z*.086f;
  drum(m,b,v,.024f,steel(),10);
  turn(m,v,Y,10,bright,{{-.032f,.012f},{-.019f,.029f},{.017f,.029f},{.032f,.012f},{.048f,.01f}});
  turn(m,v,Y,10,enamel,{{.045f,.014f},{.057f,.018f},{.137f,.018f},{.144f,.013f},{.146f,0}});
  vec3 tip=v+vec3(0,-.076f,.025f);
  m.rod(v,tip,.01f,bright,8);
  disc(m,tip,-Y,.009f,gunmetal,8);
 }
}
inline void rinse(Mesh&m){
 vec3 p(-1.307f,workY,.389f);
 // Rim and perforated drain mat with a square-neck mixer.
 roundCase(m,p+Y*.012f,X,-Z,.39f,.394f,.024f,.025f,steel(),2);
 m.rect(p+Y*.025f,X*.346f,-Z*.334f,{0x43403e,72,.5f});
 for(int j=-6;j<=6;j++)
  m.rect(p+Y*.026f+X*(j*.024f),X*.007f,-Z*.32f,satin);
 vec3 v=p+vec3(.135f,.024f,-.124f);
 drum(m,v,v+Y*.098f,.023f,steel());
 m.rod(v+Y*.071f,v+vec3(.051f,.105f,0),.007f,bright,8);
 pipe(m,.013f,bright,{v+Y*.091f,v+Y*.249f,v+vec3(-.012f,.28f,.008f),v+vec3(-.038f,.29f,.026f),
   v+vec3(-.168f,.29f,.123f),v+vec3(-.19f,.28f,.139f),v+vec3(-.199f,.259f,.146f),v+vec3(-.199f,.223f,.146f)},10);
 drum(m,v+vec3(-.199f,.241f,.146f),v+vec3(-.199f,.214f,.146f),.016f,satin,10);
 vec3 pump(-1.635f,workY,.553f);
 bottle(m,pump,.237f,0x231e1f);
 drum(m,pump+Y*.23f,pump+Y*.272f,.009f,bright,8);
 m.block(pump+vec3(.02f,.273f,0),.067f,.011f,.022f,enamel);
}
inline void pitcher(Mesh&m,vec3 p,float h,Paint finish){
 float r=.401f*h;
 contact(m,p,3*r,3*r);
 // Pull a continuous pouring lip out of the side wall. A smooth
 // normal change along the two ridges keeps the spout in the highlight.
 size_t start=m.v.size();
 turn(m,p,Y,20,finish,{{0,r*.87f},{h*.079f,r},{h*.61f,r*.856f},{h*.913f,r*.759f},{h,r*.8f}});
 turn(m,p,Y,20,bright,{{h,r*.8f},{h*1.011f,r*.779f},{h,r*.756f}});
 turn(m,p,Y,20,gunmetal,{{h,r*.756f},{h*.913f,r*.717f},{h*.61f,r*.809f},{h*.36f,r*.88f}});
 for(size_t i=start;i<m.v.size();i++){
  auto&v=m.v[i];
  vec3 q=v.pos-p;
  float t=clamp((q.y/h-.61f)/.39f,0.f,1.f);
  float lip=max(0.f,-unit(horiz(q)).x);
  float pull=pow(lip,21.f)*t*t;
  v.pos+=vec3(-.171f,.082f,0)*(pull*h);
  vec3 n=vec3(unpackSnorm4x8(v.normal));
  n.z-=n.x*pull*(q.z/h)*24.f;
  n.y+=n.x*pull*.42f;
  v.normal=packSnorm4x8(vec4(unit(n),0));
 }
 disc(m,p+Y*(h*.363f),Y,r*.891f,0x302d28);
 pipe(m,h*.041f,finish,{p+vec3(.29f,.85f,0)*h,p+vec3(.537f,.86f,0)*h,
    p+vec3(.583f,.814f,0)*h,p+vec3(.589f,.75f,0)*h,p+vec3(.57f,.388f,0)*h,
    p+vec3(.522f,.311f,0)*h,p+vec3(.361f,.218f,0)*h},6);
}
inline void backBar(Mesh&m){
 roaster(m);
 rinse(m);
 tapTower(m,{-.875f,workY,.344f});
 m.block({.221f,workY+.012f,.361f},1.347f,.024f,.312f,gunmetal);
 for(int i=0;i<12;i++)
  bottle(m,{-.377f+i*.108f,workY+.024f,.317f},i%5==1?.207f:.186f,i%3?0x211c1a:0x303030,i==1||i==7);
 for(float x:{-.573f,.289f,.715f})
  pitcher(m,{x,workY,x>0?.588f:.576f},x>0?.145f:.167f,x>.5f?enamel:steel());
 vec3 scale(-.165f,workY+.024f,.461f);
 m.block(scale+Y*.013f,.18f,.026f,.165f,enamel);
 m.block(scale+Y*.115f,.028f,.208f,.028f,satin);
 roundCase(m,scale+Y*.208f,X,Y,.163f,.103f,.04f,.018f,enamel,2);
 m.rect(scale+Y*.208f+Z*.021f,X*.138f,Y*.072f,0x272a29);
 print(m,scale+Y*.208f+Z*.023f,.028f,"0.00",0xcad3be,.105f);
}
}
