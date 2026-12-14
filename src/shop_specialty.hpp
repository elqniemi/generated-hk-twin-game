#pragma once
#include "shop_goods.hpp"

namespace retail {
// Products with a silhouette that cannot be conveyed by the packaged
// goods atlas. The same fixture envelope is used at every detail level.
struct Specialty:Goods {
 using Goods::Goods;
 void trainer(vec3 p,float sign,vec3 tone,bool high,int lod)const{
  // Five cross-sections describe the heel, collar, tongue and toe.
  const float x[]={-.134f,-.076f,-.029f,.051f,.116f,.139f};
  const float h[]={.097f,.086f,high?.154f:.116f,.078f,.058f,.044f};
  const float width[]={.031f,.044f,.039f,.056f,.049f,.026f};
  vec3 axis=(r*.967f+n*.255f)*sign;
  vec3 front=n*.967f-r*.255f;
  Paint white(0xece7dd),sole(0xc9c5be),lace(0xfffcf4);
  if(!lod){
   m.box(p+Y*.037f,axis,.261f,.062f,.096f,tone);
   m.box(p+Y*.012f,axis,.259f,.024f,.098f,sole);return;
  }
  auto rim=[&](int i,float s){return p+axis*x[i]+front*(s*width[i]);};
  auto top=[&](int i,float s){return rim(i,s*.77f)+Y*h[i];};
  for(int i=1;i<6;i++){
   auto j=i-1;
   auto a=rim(j,1),b=rim(i,1);
   m.quad(a,b,b+Y*.024f,a+Y*.024f,sole);
   for(float s:{-1.f,1.f})
    m.quad(rim(j,s)+Y*.024f,rim(i,s)+Y*.024f,top(i,s),top(j,s),tone*(i==1?.76f:1.f));
   m.quad(top(j,-1),top(i,-1),top(i,1),top(j,1),i==1?Paint(0x2d2726):Paint(tone*.84f));
  }
  for(int i:{0,5})m.quad(rim(i,-1),rim(i,1),top(i,1),top(i,-1),tone*.81f);
  auto a=rim(1,1)+Y*.043f,b=rim(3,1)+Y*.046f;
  m.quad(a,b,b+Y*.009f,a+Y*.019f,white);
  if(lod>=2)for(float t:{.223f,.461f,.693f}){
   auto across=[&](float side){return mix(top(2,side),top(3,side),t)+Y*.003f;};
   m.bar(across(-.926f),across(.926f),.006f,.004f,lace);
  }
 }
 void shoes(float w,float d,u32 id,int lod)const{
  constexpr u32 colors[]={0x283538,0xb84729,0x18477d,0x6a4830,0xebe4d6,0x946151,0x428470};
  RNG rng(id);
  float front=.5f*d;
  int count=clamp(int(w/.375f),1,9);
  box(0,.141f,0,w,.278f,d,{0x725440,PLASTER});
  box(0,1.123f,-front+.03f,w,2.088f,.057f,{0xb79b80,PLASTER});
  for(int row=0;row<5;row++){
   float y=.426f+.345f*row;
   box(0,y,-.021f,w-.031f,.036f,d-.055f,0x644733);
   box(0,y-.027f,front-.082f,w-.081f,.017f,.033f,{0xffe6bc,PLAIN,1.061f});
   for(int j=0;j<count;j++){
    float x=(j+.5f-.5f*count)*(w-.055f)/count;
    int price=298+50*rng.i(10);
    bool high=rng.yes(.32f);
    trainer(at(x,y+.019f,front-.151f),(id&1)?-1.f:1.f,rgb(rng.pick(colors)),high,lod);
    if(lod){
     face(x,y,front-.045f,.119f,.055f,0xf5ebd2);
     label(x,y,front-.041f,.108f,.041f,"$"+to_string(price),0x642e1c);
    }
   }
  }
 }
 void plush(vec3 c,float a,vec3 color,int lod)const{
  if(!lod){oval(c,Y,a,a,color,5);return;}
  oval(c,Y,.96f*a,.986f*a,color,7);
  vec3 face=c+Y*(.874f*a)+n*(.169f*a);
  oval(face,Y,1.076f*a,.992f*a,color,8);
  for(float s:{-1.f,1.f}){
   if(lod>=2){
    auto hand=c+r*(s*.87f*a)+n*(.301f*a);
    oval(hand,Y,.392f*a,.5f*a,color*.832f,6);
    oval(face+r*(s*.718f*a)+Y*(.628f*a),Y,.455f*a,.516f*a,color*.89f,6);
   }
   m.circle(face+r*(s*.384f*a)+n*a,r*(.117f*a),Y*(.137f*a),0x242027,6);
  }
  m.circle(face+n*(1.105f*a)-Y*(.224f*a),r*(.317f*a),Y*(.232f*a),0xffe7c7,8);
  m.circle(face+n*(1.113f*a)-Y*(.17f*a),r*(.105f*a),Y*(.087f*a),0x513338,6);
 }
 void prizes(float w,float d,u32 id,int lod)const{
  // Glass crane cabinets, each with a lit header, token panel, joystick,
  // suspended claw and a bed of soft toys behind the acrylic edge.
  static constexpr u32 hues[]={0xffbf50,0x83aacc,0xffafad,0xead8ac,0x93654d,0xa9d3be};
  RNG rng(id);
  int count=clamp(int(round(w/.867f)),1,6);
  float span=(w-.034f)/count,front=d*.5f,z=front-.126f;
  for(int j=0;j<count;j++){
   float x=(j+.5f-.5f*count)*span;
   bool pink=(j+id)&1u;
   Paint trim(pink?0xda497e:0x16859d,PLAIN,.18f),strip(pink?0xff95bc:0x86fdff,PLAIN,1.13f);
   box(x,.42f,0,span-.016f,.817f,d-.047f,trim);
   face(x,.417f,front-.018f,span*.717f,.423f,0x232938);
   label(x,.571f,front-.013f,span*.63f,.04f,"PRIZE OUT",0xf1fffa);
   box(x,.35f,front-.016f,span*.537f,.151f,.029f,0x4b4450);
   box(x,.821f,0,span-.009f,.073f,d,0xf4f0e2);
   box(x,1.394f,-front+.022f,span-.01f,1.161f,.042f,0x6b5481);
   box(x,2.02f,-.054f,span-.006f,.216f,d-.12f,trim);
   label(x,2.021f,z+.023f,span-.084f,.12f,"CATCH!",0xfff2d5,1.103f);
   box(x,1.911f,z-.078f,span-.019f,.035f,.09f,strip);
   for(float s:{-.5f,.5f}){
    box(x+s*(span-.046f),1.389f,z-.019f,.041f,1.086f,.056f,trim);
    box(x+s*(span-.046f),1.389f,z+.011f,.025f,1.082f,.012f,strip);
   }
   m.pane(at(x,1.39f,z),r*(span-.078f),Y*1.031f,{0xaebec9,47});
   float a=std::min({.097f,.146f*span,(d-.149f)*.245f});
   int toys=clamp(int((span-.03f)/(a*2.7f)),1,4);
   for(int i=0;i<toys;i++){
    float px=x+(i+.5f-.5f*toys)*(span-.084f)/toys;
    plush(at(px,.857f+a,z-1.42f*a),a,rgb(rng.pick(hues)),lod);
    if(d>.544f)plush(at(px,.864f+2.01f*a,z-3.156f*a),a*.93f,rgb(rng.pick(hues)),min(1,lod));
   }
   float crane=x+rng.range(-.21f,.21f)*span;
   auto hub=at(crane,rng.range(1.465f,1.723f),-.056f);
   m.bar(at(crane,1.968f,-.056f),hub,.016f,.018f,dark);
   if(!lod)continue;
   m.rod(hub-Y*.034f,hub+Y*.031f,.046f,chrome,7);
   for(float s:{-1.f,1.f}){
    auto elbow=hub+r*(.092f*s)-Y*.117f;
    m.bar(hub,elbow,.019f,.023f,chrome);
    m.bar(elbow,elbow-r*(s*.046f)-Y*.056f,.019f,.023f,chrome);
   }
   auto stick=at(x-.237f*span,.856f,front-.058f);
   m.rod(stick,stick+Y*.081f,.011f,chrome,6);
   oval(stick+Y*.093f,Y,.036f,.037f,rgb(0xe72e64),7);
   auto button=at(x+.228f*span,.858f,front-.061f);
   m.rod(button,button+Y*.024f,.044f,strip,8);
   face(x,.718f,front-.021f,.152f,.111f,chrome);
   face(x-.012f,.724f,front-.017f,.009f,.054f,dark);
  }
  m.light(at(0,1.836f,front+.048f),id&1u?vec3(.39f,.08f,.184f):vec3(.04f,.269f,.31f),1.82f);
 }
};
} // namespace retail
