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
   }else{
    if(lod>=1)box(px,y+h*.5f,dz-.056f,w,h,.107f,rgb(wrapper(cell))*.841f);
    print(m,at(px,y+h*.5f,dz),r*w,Y*h,cell,emit);
    if(lod>=2&&cell>=44&&cell%3==0)box(px,y+h+.011f,dz-.054f,w*.519f,.023f,.067f,chrome);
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
 void shelving(float w,float d,float h,u32 id,int lod,bool cold,int department=-1)const{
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
   m.pane(at(x,(top+foot)*.5f,front-.037f),r*(span-.025f),Y*(top-foot-.031f),{0x74a7b3,47});
   box(x+span*.38f,h*.513f,front-.013f,.024f,.429f,.042f,chrome);
   if(lod)for(float s:{-.192f,.192f})box(x+span*.38f,h*.513f+s,front-.046f,.025f,.034f,.064f,frame);
  }
 }
};
} // namespace retail
