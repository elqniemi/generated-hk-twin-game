#pragma once
#include "shop_signs.hpp"

namespace retail {
// Coordinates in the 3x3 shop atlas, relative to a single 418 px square.
// A crop is mounted on the front, side or inclined top of a physical fixture.
struct Crop {int cell; float x,y,u,v;};
void photo(Mesh& m,vec3 p,vec3 across,vec3 up,Crop c,float gain=1.f){
 vec2 cell(c.cell%3,c.cell/3);
 m.rect(p,across,up,{vec3(gain),SHOP,.48f},(cell+vec2(c.x,c.y)/418.f)/3.f,(cell+vec2(c.u,c.v)/418.f)/3.f);
}

// Map a continuous atlas image over the back, floor, ceiling and two
// returns of a tapering stock room. The rear crop shrinks towards a point
// near eye level. Keeping the UVs shared at the four folds prevents seams
// when looking across a row, and allows real parallax around the shop jamb.
void recess(Mesh& m,vec3 p,vec3 r,float w,float h,float depth,Crop image,vec3 tint){
 vec3 n=out(r);
 vec2 origin=vec2(image.cell%3,image.cell/3)/3.f;
 vec2 lower=vec2(image.x,image.v)/1254.f,upper=vec2(image.u,image.y)/1254.f;
 auto uv=[&](vec2 q){return origin+mix(lower,upper,q);};
 vec2 vanishing(.5f,.558f);
 float reach=depth*.367f;
 vec3 corners[8];vec2 coords[8];
 for(int j=0;j<4;j++){
  vec2 q(j==1||j==2,j>=2);
  vec2 inner=mix(q,vanishing,.263f);
  corners[j]=p+r*(w*(q.x-.5f))+Y*(h*q.y)-n*(depth-reach);
  corners[j+4]=p+r*(w*(inner.x-.5f))+Y*(h*inner.y)-n*depth;
  coords[j]=uv(q);
  coords[j+4]=uv(mix(q,vanishing,.263f+.737f*reach/(depth+3.46f)));
 }
 auto surface=[&](int a,int b,int c,int d,float gain){
  vec3 norm=unit(cross(corners[b]-corners[a],corners[d]-corners[a]));
  u32 base=m.v.size();
  for(int j:{a,b,c,d})m.vertex(corners[j],norm,coords[j],{tint*gain,SHOP,.48f});
  m.idx.insert(m.idx.end(),{base,base+1,base+2,base,base+2,base+3});
 };
 for(int j=0;j<4;j++)surface(j,(j+1)%4,(j+1)%4+4,j+4,j==2?1.f:.92f);
 surface(4,5,6,7,1.f);
}
// Necklace busts sit inside the front glass, ahead of the illustrated
// trays. The chain follows the sloping velvet in two shallow arcs.
void necklace(Mesh& m,vec3 p,vec3 r,float w,float h,bool ivory){
 vec3 n=out(r);
 Paint cloth(ivory?0xe9ddc9:0x282525,PLASTER,.176f),gold(0xffc258,METAL,.71f);
 m.box(p+Y*.018f,r,w*.91f,.036f,.105f,cloth);
 auto neck=p+Y*h-n*.051f;
 vec3 shoulder=p+Y*h*.714f-n*.012f;
 m.quad(p-r*w*.32f,p+r*w*.32f,shoulder+r*w*.5f,shoulder-r*w*.5f,cloth);
 m.quad(shoulder-r*w*.5f,shoulder+r*w*.5f,neck+r*w*.211f,neck-r*w*.211f,cloth);
 auto pendant=p+Y*h*.348f+n*.015f;
 for(float s:{-1.f,1.f}){
  auto a=neck+r*s*w*.182f+n*.013f,b=shoulder+r*s*w*.231f+n*.011f;
  auto c=p+Y*h*.459f+r*s*w*.148f+n*.013f;
  m.bar(a,b,.006f,.006f,gold);
  m.bar(b,c,.006f,.006f,gold);
  m.bar(c,pendant,.006f,.006f,gold);
 }
 m.circle(pendant-Y*.012f,r*.013f,Y*.017f,gold,7);
}
// A stack of front-loading drums, with a projecting metal rim and a
// recessed porthole. The cases fit entirely behind the utility counter.
void washerBank(Mesh& m,vec3 p,vec3 r,float w,float h,float depth,bool near,u32 key){
 vec3 n=out(r);
 int cols=clamp(int((w-.43f)/.72f),2,7);
 float pitch=min(.828f,(w-.43f)/cols),rise=min(.931f,(h-.127f)*.5f);
 float radius=min(pitch*.378f,rise*.336f);
 auto base=p-n*(depth-.268f);
 m.rect(p+Y*h*.5f-n*depth,r*(w-.164f),Y*h,{0x98aaa7,FACADE,.21f},{0,0},{w*.39f,h*.39f});
 m.box(base+Y*.093f,r,pitch*cols+.064f,.14f,.497f,dark);
 for(int j=0;j<cols;j++){
  RNG rng(key+113*j);
  Paint alloy(rng.yes(.62f)?0xc7c8c4:0x9ba4a7,METAL,.25f);
  for(int k=0;k<2;k++){
   vec3 center=base+r*((j+.5f-cols*.5f)*pitch)+Y*(.115f+rise*(.5f+k));
   m.box(center,r,pitch-.019f,rise-.016f,.506f,alloy);
   auto face=center+n*.262f,b=face-Y*(rise*.062f);
   m.rect(face+Y*(rise*.372f),r*(pitch-.051f),Y*.129f,{0x29414a,PLAIN,.18f});
   if(near){
    m.tube(b,b+n*.047f,radius,radius*.987f,chrome,14,false);
    m.circle(b+n*.049f,r*radius,Y*radius,{0x333e47,METAL,.17f},14);
    bool running=rng.yes(.58f);
    auto lcd=face+Y*(rise*.372f)+n*.012f-r*pitch*.194f;
    m.rect(lcd,r*.171f,Y*.083f,{0x142427,PLAIN,.13f});
    m.text(lcd+n*.007f,r,Y,.074f,running?to_string(10+rng.i(34)):"00",
           {running?0x83e9d2u:0x658387u,LABEL,running?1.14f:.29f},.155f);
    m.circle(face+Y*(rise*.372f)+n*.012f+r*pitch*.353f,r*.04f,Y*.04f,chrome,9);
    m.box(b+r*radius*.86f+n*.062f,r,.047f,.131f,.027f,chrome);
    // A metal retaining ring around the darker window and a visible
    // tumble of fabric in the occupied drums.
    m.circle(b+n*.052f,r*radius*.864f,Y*radius*.864f,chrome,14);
    if(running){
     vec3 load=b+n*.061f;
     float x=rng.yes(.5f)?346.f:35.f;
     vec2 start=vec2(418.f+x,1021.f)/1254.f;
     auto hem=[&](float t){return load+(r*t-Y*sqrt(.49f-t*t))*radius;};
     auto top=[&](float t){return load+(r*t+Y*rng.range(-.15f,.138f))*radius;};
     vec3 a=hem(-.66f),d=top(-.66f);
     for(int panel=1;panel<=4;panel++){
      float t=panel*.33f-.66f;
      auto low=hem(t),high=top(t);
      m.quad(a,low,high,d,{vec3(.409f),SHOP,.127f},start+vec2(.008f*(panel-1),0),start+vec2(.008f*panel,.081f));
      a=low;d=high;
     }
    }
   }
   m.circle(b+n*.054f,r*radius*.76f,Y*radius*.76f,{0x1e2b34,GLASS,.11f},near?14:9);
  }
 }
}
// A teller or reception counter at the back of a shallow commercial bay.
// The public desk, security screen and drawers have independent silhouettes.
void reception(Mesh& m,vec3 p,vec3 r,float w,float h,float depth,SignColors color,bool bank,bool near,float side){
 vec3 n=out(r);
 float reserve=bank?w*.215f+min(.925f,w*.299f)*.5f:0.f;
 float span=min(3.88f,w-.457f-reserve),head=min(h-.196f,2.13f);
 auto back=p-n*(depth-.018f);
 m.rect(back+Y*h*.5f,r*(w-.187f),Y*h,{0xdcd9ca,STONE,.26f},{0,0},{w*.46f,h*.46f});
 back+=r*side*reserve*.5f;
 auto counter=back+n*.315f;
 m.box(counter+Y*.518f,r,span,.938f,.503f,{0xa59077,PLASTER,.151f});
 m.box(counter+Y*.993f,r,span+.073f,.061f,.597f,{0xdcd7c6,STONE,.214f});
 m.rect(counter+Y*.827f+n*.259f,r*span,Y*.095f,{color.bg,PLAIN,.21f});
 int count=clamp(int(span/1.065f),1,3);
 for(int j=0;j<count;j++){
  float pitch=span/count;
  auto x=r*(pitch*(j+.5f-count*.5f));
  auto desk=counter+x;
  m.rect(back+x+Y*1.418f+n*.027f,r*(pitch-.062f),Y*.814f,{0x61747d,GLASS,.16f});
  m.box(desk+Y*1.199f,r,.107f,.361f,.084f,chrome);
  m.box(desk+Y*1.355f,r,.457f,.276f,.066f,dark);
  if(near){
   m.rect(desk+Y*1.352f+n*.038f,r*.41f,Y*.242f,{0x2d3539,PLAIN,.171f});
   m.rect(desk+Y*1.352f+n*.042f,r*.095f,Y*.023f,chrome);
   m.box(desk+Y*1.041f+n*.179f,r,.364f,.028f,.121f,chrome);
   if(pitch>1.02f){
    m.box(desk+r*.347f+Y*1.06f+n*.094f,r,.165f,.076f,.203f,0xe5e2d6);
    m.box(desk+r*.347f+Y*1.118f+n*.094f,r,.178f,.031f,.207f,dark);
   }
   if(bank){
    m.pane(desk+Y*1.531f+n*.206f,r*(pitch-.057f),Y*.708f,{0x718c94,47});
    m.box(desk+Y*1.48f+r*(pitch*.5f-.031f)+n*.207f,r,.038f,.963f,.053f,chrome);
   }
  }
 }
 auto board=back+n*.566f+Y*head;
 m.box(board,r,span,.318f,.102f,{color.bg,PLAIN,.19f});
 if(near){
  signText(m,board+n*.058f,r,span-.108f,.285f,bank?"客戶服務|CUSTOMER SERVICE":"接待處|RECEPTION",{color.ink,LABEL,.61f});
  for(float s:{-.411f,.411f})m.box(board+r*span*s-n*.281f,r,.051f,.042f,.592f,chrome);
 }
}
} // namespace retail
