#pragma once
#include "metro.hpp"
#include "ultra_street_shapes.hpp"

// A label is the face of one product, never a photograph of the aisle.
// The stock is shared by the seamless street rooms and indoor supermarkets.
namespace retail {
constexpr int packageMat=89;
struct LabelUV {
 vec2 lo,hi;
 explicit LabelUV(int cell){
  vec2 origin(114*(cell%11),209*(cell/11));
  // Leave texels for the neighbours at the first two mip levels.
  lo=(origin+vec2(4,5))/1254.f;hi=(origin+vec2(110,204))/1254.f;
 }
};
inline void print(Mesh&m,vec3 p,vec3 w,vec3 h,int cell,float light=.075f,float gain=1.f){
 LabelUV uv(cell);
 m.rect(p,w,h,{vec3(gain),packageMat,light},uv.lo,uv.hi);
}
inline u32 wrapper(int cell){
 constexpr u32 color[]={
  0xf7bb20,0x2b6352,0xd4e5ac,0xf7ead3,0xdb823e,0x352c31,0xed8c92,0x6f3145,0xf7f2ce,0xeab129,0x69201d,
  0x1d8da2,0x79af26,0xd8f6fa,0xf98517,0xb71928,0x4c2b83,0xfaf3e6,0xffb815,0x8fb51b,0x156361,0x182431,
  0xe4b822,0x9c251b,0x114939,0xe6933a,0x145399,0xbe3221,0xf1b199,0x481c19,0xbe265d,0xf79923,0x285081,
  0xb61715,0x121f2b,0xfff1b7,0xf8a91b,0xefe3bf,0x408032,0x198168,0x913523,0x8eb84e,0x034677,0xf3ddd4,
  0xe1f5f2,0xdbf1ff,0xebf0ec,0xf4d8ec,0x184f43,0x125981,0xf2ede1,0xfec368,0xf2edbc,0xf5f0e2,0xf7e4ca
 };
 return color[cell%55];
}

struct Goods:ultra_street::Bench {
 using Bench::Bench;
 // Equal end normals keep the glossy print continuous across each seam.
 // A single shared strip of vertices covers the front half of the can.
 void drink(vec3 base,float width,float height,int cell,bool bottle,float emit)const{
  float rad=min(.043f,width*.5f),body=height*(bottle?.742f:.945f);
  vec3 color=rgb(wrapper(cell));
  auto top=base+Y*body;
  LabelUV patch(cell);
  constexpr int facets=5;
  u32 start=m.v.size();
  for(int j=0;j<=facets;j++){
   float t=float(j)/facets,angle=(t-.5f)*PI;
   auto normal=r*sin(angle)+n*cos(angle);
   float u=mix(patch.lo.x,patch.hi.x,t);
   // Graded crimp darkening keeps even a luminous chiller from looking flat.
   m.vertex(base+normal*rad,normal,{u,patch.hi.y},{vec3(.76f),packageMat,emit});
   m.vertex(top+normal*rad,normal,{u,patch.lo.y},{vec3(1.f),packageMat,emit});
   if(j){
    auto i=start+u32(j-1)*2;
    m.idx.insert(m.idx.end(),{i,i+2,i+3,i,i+3,i+1});
   }
  }
  // With the bottle leaning away from the shelf lip the back and lid
  // can be seen as the walker passes the end of the display.
  auto a=base-r*rad,b=base-n*rad,c=base+r*rad;
  m.quad(a,b,b+Y*body,top-r*rad,color*.66f);
  m.quad(b,c,top+r*rad,b+Y*body,color*.77f);
  if(bottle){
   auto ring=base+Y*(height*.91f);
   m.tube(top,ring,rad,rad*.48f,{mix(color,vec3(.84f),.51f),PLAIN,.083f},6,false);
   m.box(ring+Y*(height*.045f),r,rad*.97f,height*.09f,rad*.97f,color);
  }else{
   auto lid=base+Y*height;
   m.rod(top,lid,rad*.943f,chrome,6);
   m.circle(lid,r*(rad*.943f),n*(rad*.943f),chrome,6);
  }
 }
 void bag(vec3 base,float width,float height,int cell,float emit)const{
  LabelUV patch(cell);
  auto color=rgb(wrapper(cell));
  // A sealed crimp above a pillow-shaped packet. The folded sides
  // catch the neighbouring strip light when viewed along a shelf.
  vec3 low=base,mid=base+Y*(height*.46f)+n*.023f,high=base+Y*height-n*.015f;
  auto a=r*(width*.418f),b=r*(width*.5f);
  vec2 uv=patch.lo+.54f*(patch.hi-patch.lo);
  m.quad(low-a,low+a,mid+b,mid-b,{vec3(.87f),packageMat,emit},{patch.lo.x,uv.y},patch.hi);
  m.quad(mid-b,mid+b,high+a,high-a,{vec3(1.f),packageMat,emit},patch.lo,{patch.hi.x,uv.y});
  m.box(high-Y*.005f,r,width*.874f,.012f,.008f,color);
  for(float s:{-1.f,1.f}){
   auto edge=mid+s*b-n*.065f;
   m.tri(low+s*a,edge,mid+s*b,color*.708f);
   m.tri(mid+s*b,edge,high+s*a,color*.799f);
  }
 }
 // Tapered paper tubs. The printed front wraps round the flared rim,
 // while a small foil tab breaks the otherwise circular lid silhouette.
 void noodles(vec3 base,float w,float h,int cell,float emit)const{
  float radius=w*.5f;
  auto top=base+Y*h;
  LabelUV crop(cell);
  vec3 tint=rgb(wrapper(cell));
  auto first=u32(m.v.size());
  for(int j=0;j<=8;j++){
   float t=j*.125f,a=(t-.5f)*2*PI;
   auto radial=r*sin(a)+n*cos(a);
   auto normal=unit(radial-Y*(.26f*radius/h));
   float u=mix(crop.lo.x,crop.hi.x,clamp(t*2-.5f,0.f,1.f));
   m.vertex(base+radial*(radius*.74f),normal,{u,crop.hi.y},{vec3(.744f),packageMat,emit});
   m.vertex(top+radial*radius,normal,{u,crop.lo.y},{vec3(.96f),packageMat,emit});
   if(j){
    auto i=first+u32(j-1)*2;
    m.idx.insert(m.idx.end(),{i,i+2,i+3,i,i+3,i+1});
   }
  }
  m.circle(top,r*(radius+.004f),n*(radius+.004f),0xf5ebd6,8);
  m.circle(top+Y*.002f,r*(radius-.004f),n*(radius-.004f),tint,8);
  auto corner=top+n*(radius-.003f);
  m.tri(corner-r*.013f,corner+r*.013f,corner+n*.012f-Y*.006f,0xdedbc8);
 }
 // A stable key per shelf controls the sequence of flavours, facing
 // discontinuities, missing items and price tags. It never advances the
 // random state used for planning the entrance or physical fixtures.
 void line(float x,float y,float z,float width,float height,int department,u32 key,int lod,bool cold=false)const{
  RNG rng(key);
  bool cans=department<=1;
  bool bags=department==2;
  float pitch=cans?rng.range(.083f,.102f):bags?rng.range(.135f,.182f):rng.range(.105f,.153f);
  int count=clamp(int(width/pitch),2,18);
  float step=width/count;
  int phase=rng.i(11),group=2+rng.i(3);
  int gap=rng.yes(.433f)&&count>4?rng.i(count):-1;
  bool bottles=cans&&key%3==0;
  float emit=cold?.189f:.062f;
  if(lod>=2){
   // A shadowed second line remains visible between irregular facings.
   for(int j=0;j<count;j+=group){
    int run=min(group,count-j);
    float px=x+step*(j+.5f*run-.5f*count);
    box(px,y+height*.347f,z-.146f,run*step-.009f,height*.696f,.091f,rgb(wrapper(department*11+(phase+j/group)%11))*.583f);
   }
  }
  for(int j=0;j<count;j++){
   int cell=department*11+(phase+j/group)%11;
   float half=step*.5f;
   float px=x+step*(j+.5f-.5f*count);
   float h=min(height*rng.range(.763f,.891f),cans?(bottles?.251f:.174f):step*1.86f);
   float dz=z-rng.range(.004f,.024f);
   float w=min(cans?.086f:.17f,step*(bags?.99f:.914f));
   if(j==gap)continue;
   if(lod>=2&&cans){
    drink(at(px,y,dz-half),w,h,cell,bottles,emit);
   }else if(lod>=2&&bags){
    bag(at(px,y,dz-.023f),w,h,cell,emit);
   }else if(lod>=2&&((cell>=33&&cell<=36)||cell==38)){
    float cup=min(.122f,w-.009f);
    noodles(at(px,y,dz-half),cup,min(h,cup*1.17f),cell,emit);
   }else if(lod>=2&&cell>44&&cell%3==0){
    drink(at(px,y,dz-half),w,h,cell,true,emit);
   }else{
    if(lod>=1)box(px,y+h*.5f,dz-.056f,w,h,.107f,rgb(wrapper(cell))*.841f);
    print(m,at(px,y+h*.5f,dz),r*w,Y*h,cell,emit);
   }
   if(lod&&j%group==0){
    bool promo=rng.yes(.29f);
    float label=min(.108f,step*group*.692f);
    float q=min(x+width*.5f-label*.5f,px+.39f*step);
    face(q,y-.029f,z+.038f,label,.052f,promo?0xf9cb41:0xf8f2e7);
    this->label(q,y-.03f,z+.042f,label-.011f,.042f,"$"+to_string(6+rng.i(24)),promo?0x91200f:0x181e24,.052f);
   }
  }
 }
 // Local front is +n. The fitted cuboid contains plinth, compressor,
 // supports, shelf lips, products and glazing. Keep the handle inboard.
 void shelving(float w,float d,float h,u32 id,int lod,bool cold,int department=-1,bool glass=true)const{
  RNG rng(id+3143);
  float front=.5f*d;
  float foot=cold?.216f:.152f;
  float top=h-(cold?.194f:.083f);
  int rows=clamp(int(round((top-foot)/(cold?.272f:.317f))),3,7);
  float pitch=(top-foot)/rows;
  int doors=clamp(int(round(w/(cold?.742f:1.027f))),1,8);
  float span=(w-.047f)/doors;
  Paint frame(cold?0x273238:0xe1ddd3,METAL),rim(cold?0x69757c:0xe1dacf,METAL);
  Paint base(cold?0x22292c:0x5c6264,METAL),liner(cold?0x314147:0x74746b);
  box(0,.046f,-.025f,w-.024f,.092f,d-.052f,base);
  box(0,foot*.5f,0,w,foot,d-.012f,frame);
  box(0,(top+foot)*.5f,-front+.03f,w-.025f,top-foot,.053f,liner);
  box(0,(top+h)*.5f,0,w,h-top,d-.011f,frame);
  if(cold){
   box(0,h-.107f,front-.016f,w-.042f,.138f,.028f,{0xeaf5f9,PLAIN,.576f});
   label(0,h-.105f,front+.004f,w-.117f,.097f,"凍飲   COLD DRINKS",0x14426a,.117f);
   if(lod)for(int j=0;j<5;j++)face(0,.069f+.022f*j,front-.003f,w-.125f,.011f,0x11191e);
   box(0,top-.026f,front-.123f,w-.061f,.03f,.043f,{0xd0f5ff,PLAIN,1.447f});
  }else if(lod){
   box(0,top+.036f,front-.015f,w-.045f,.017f,.026f,0x8c877a);
  }
  for(int k=0;k<=doors;k++){
   float x=(k-.5f*doors)*span;
   box(x,(top+foot)*.5f,0,.03f,top-foot,d-.054f,frame);
   if(lod&&cold){
    face(x,(top+foot)*.5f,front-.016f,.038f,top-foot,0x181d22);
    face(x,(top+foot)*.5f,front-.076f,.017f,top-foot-.075f,{0xd3f7ff,PLAIN,.809f});
   }
  }
  for(int row=0;row<rows;row++){
   float y=foot+pitch*row;
   float lip=front-(cold?.086f:.034f);
   float thickness=cold?.027f:.035f;
   box(0,y,-.5f*(front-lip),w-.019f,thickness,d-(front-lip),rim);
   box(0,y+.004f,lip,w-.028f,.055f,.019f,cold?Paint(0x586367,METAL):Paint(0x415159));
   if(lod&&!cold)face(0,y+.023f,lip+.012f,w-.041f,.009f,0xcac0a5);
   for(int k=0;k<doors;k++){
    int group=department>=0?department:cold?(row+k)%2:2+int((id+u32(k+row))%2);
    u32 key=hash32(id^u32(row*273+k*3171));
    float x=(k+.5f-doors*.5f)*span;
    line(x,y+.024f,lip-.021f,span-.046f,pitch-.036f,group,key,lod,cold);
   }
  }
  if(cold)for(int k=0;k<doors;k++){
   float x=(k+.5f-doors*.5f)*span;
   if(glass)m.pane(at(x,(top+foot)*.5f,front-.037f),r*(span-.025f),Y*(top-foot-.031f),{0x74a7b3,47});
   box(x+span*.38f,h*.513f,front-.013f,.024f,.429f,.042f,chrome);
   if(lod)for(float s:{-.192f,.192f})box(x+span*.38f,h*.513f+s,front-.046f,.025f,.034f,.064f,frame);
  }
 }
 void produce(float w,float d,u32 id,int lod)const{
  float front=d*.5f;
  RNG rng(id);
  float limit=min(d,.81f);
  int bins=clamp(int(round(w/.515f)),1,7);
  float pitch=w/bins;
  constexpr u32 skin[]={0xeb7023,0xa6231d,0x92b846,0xffc149,0x794729,0xb6cb43};
  constexpr const char*names[]={"ORANGE","APPLE","PEAR","MANGO","KIWI","LIME"};
  box(0,.21f,0,w,.419f,d-.014f,{0x435d4b,PLATE});
  box(0,.97f,-front+.039f,w,1.94f,.066f,{0x696b50,PLASTER});
  box(0,1.923f,0,w,.166f,d,0x32594e);
  label(0,1.92f,front+.011f,w-.093f,.092f,"鮮果   FRUIT",0xffedb5,.53f);
  box(0,1.818f,front-.098f,w-.097f,.023f,.051f,{0xffe4bd,PLAIN,1.21f});
  int phase=rng.i(6);
  for(int j=0;j<3;j++)for(int k=0;k<bins;k++){
   float x=(k+.5f-.5f*bins)*pitch,y=.459f+.428f*j,z=limit*(.273f-.247f*j);
   float b=limit*.38f;
   int type=(phase+2*j+k)%6;
   box(x,y,z,pitch-.025f,.13f,b,{j==1?0x7d5431u:0x305b42u,PLATE});
   box(x,y+.062f,z+b*.489f,pitch-.016f,.028f,.018f,0xb59860);
   if(lod)for(int i=-2;i<=2;i++)face(x+i*pitch*.169f,y,z+b*.51f,pitch*.106f,.021f,0x16271c);
   int columns=clamp(int((pitch-.037f)/.117f),2,7);
   int rows=lod&&b>.21f?2:1;
   for(int row=0;row<rows;row++)for(int i=0;i<columns;i++){
    auto c=at(x+(i+.5f-.5f*columns)*(pitch-.053f)/columns,y+.116f+row*.046f,z+.038f-.112f*row);
    float rad=min(.054f,(pitch-.048f)*.459f/columns)*rng.range(.87f,1.09f);
    oval(c,unit(Y+r*rng.range(-.21f,.21f)),rad,rad*(type==2?1.34f:.94f),rgb(skin[type])*rng.range(.84f,1.08f),lod>=2?7:4);
    if(lod>=2&&type&&i%2){
     auto bud=c+Y*(rad*.83f);
     m.tri(bud,bud+r*.037f+Y*.018f,bud+n*.021f+Y*.006f,0x527833);
    }
   }
   if(k%2==0){
    float px=x-.045f;
    box(px,y-.026f,z+b*.513f,.219f,.125f,.011f,0xffd564);
    label(px,y+.005f,z+b*.514f+.012f,.186f,.043f,names[type],0x742315);
    label(px,y-.05f,z+b*.514f+.012f,.185f,.059f,"$"+to_string(8+2*rng.i(10)),0x962112);
   }
  }
 }
 void showcase(float w,float d,u32 id,int lod,bool jewelry,bool glass=true)const{
  float front=d*.5f;
  Paint backing(jewelry?0x40252c:0x1d303a),trim(jewelry?0xd4b071:0x82959c,METAL);
  RNG rng(id);
  box(0,.296f,0,w,.59f,d,backing);
  box(0,1.314f,-front+.037f,w,1.46f,.067f,backing);
  box(0,2.067f,0,w,.073f,d,trim);
  for(int k=0;k<3;k++){
   float y=.611f+k*.476f;
   box(0,y,0,w,.033f,d,trim);
   box(0,y+.428f,front-.049f,w-.069f,.013f,.058f,{jewelry?0xffe8b3u:0xdfedffu,PLAIN,1.08f});
   bool tablet=!jewelry&&k==0&&w>1.17f;
   int count=clamp(int(w/(jewelry?.482f:tablet?.412f:.269f)),1,11);
   for(int j=0;j<count;j++){
    float x=(j+.5f-.5f*count)*w/count;
    auto c=at(x,y+.021f,0);
    if(jewelry){
     m.tube(c,c+Y*.204f,.113f,.076f,0xebe4ce,8);
     m.tube(c+Y*.204f,c+Y*.273f,.076f,.046f,0xe5ddcb,8);
     for(float s:{-.057f,.057f})m.rod(c+r*s+Y*.233f+n*.029f,c+Y*.099f+n*.11f,.006f,trim,5);
     m.circle(c+Y*.093f+n*.118f,r*.021f,Y*.027f,trim,8);
    }else{
     constexpr u32 gradient[]={0x0293b7,0xb3416b,0x6641ab,0x154381,0x216c5a,0xac5b31,0x436fc3};
     float width=tablet?.247f:.089f,height=tablet?.171f:.182f;
     auto right=unit(r+n*rng.range(-.17f,.17f)),up=unit(Y-out(right)*.161f);
     auto normal=cross(right,up),center=c+Y*.152f;
     m.box(c+Y*.033f,r,tablet?.266f:.153f,.059f,.143f,0x817d76);
     m.box3(center,right*width,up*height,normal*.017f,0x0b1216);
     auto screen=center+normal*.011f;
     m.rect(screen,right*(width-.012f),up*(height-.021f),{rng.pick(gradient),PLAIN,.549f});
     if(lod){
      int time=8+rng.i(10);
      string clock=to_string(time)+":"+(j%2?"32":"08");
      m.text(screen+normal*.004f+up*.031f,right,up,.028f,clock,{0xf7fbff,LABEL,.641f},width-.021f);
      for(int a=-1;a<=1;a++)m.rect(screen+normal*.003f+right*(.022f*a)-up*.058f,
         right*.015f,up*.016f,{a==1?0xf9a935u:0xdbfbffu,PLAIN,.733f});
      int price=tablet?4599:2599+300*rng.i(7);
      face(x,y+.046f,front-.087f,.139f,.066f,0xe5e5e2);
      label(x,y+.046f,front-.083f,.127f,.043f,"$"+to_string(price),0x173554);
     }
    }
   }
  }
  if(glass)m.pane(at(0,1.332f,front-.041f),r*(w-.032f),Y*1.398f,{0x87a5a9,47});
 }
};
} // namespace retail
