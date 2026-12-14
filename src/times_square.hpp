#pragma once
#include "citizens.hpp"
#include "terrain.hpp"

// Causeway Bay, looking south across Russell Street. Axes follow the
// surveyed 31.14 m atrium chord. Positive x is toward Lane Crawford and
// positive z toward the kerb. See docs/times_square.md for the references.
namespace times_square {
inline bool front(u32 id,int edge){
 return (id==1103118087u&&edge>=15)||id==1103127916u;
}

const vec3 origin(1829.68f,4.6f,4484.88f);
const vec3 across=unit(vec3(-28.70f,0,12.08f)),street=out(across);
inline vec3 site(float x,float y,float z){return origin+across*x+Y*y+street*z;}

inline constexpr float trees[]={-34.6f,-23.4f,11.3f,21.88f,35.67f};
inline vec2 local(vec3 p){
 vec3 d=p-origin;
 return {dot(d,across),dot(d,street)};
}
inline bool blocked(vec3 p){
 if(abs(p.x-origin.x)>67.f||abs(p.z-origin.z)>53.f)return false;
 auto uv=local(p);
 float x=uv.x,z=uv.y;
 if(z < -3.f||z>22.f||x < -55.f||x>38.f)return false;
 for(float tx:trees)if(abs(x-tx)<1.86f&&abs(z-20.06f)<1.12f)return true;
 auto column=[&](float a,float b,float radius){return sq(x-a)+sq(z-b)<sq(radius+.172f);};
 for(float s:{-1.f,1.f})if(column(s*5.37f,3.18f,1.043f)||column(s*13.85f,1.91f,.769f))return true;
 if(column(-32.36f,5.02f,.79f)||column(-20.45f,5.08f,.79f))return true;
 if(x < -45.64f&&x > -54.33f&&z<11.09f&&z<x+61.85f&&z>-.694f)return true;
 if(abs(x)<13.59f&&z<2.11f&&z>-.02f)return true;
 if(x > -34.86f&&x < -17.8f&&z<3.51f&&z>2.16f)return true;
 if(x>15.05f&&x<26.28f&&z<4.96f+(x-15.24f)*1.072f&&z>0)return true;
 return false;
}

const Paint granite(0xc9a99d,PLAIN,.127f),ivory(0xe3c4ae,PLAIN,.195f),joint(0x997468,PLAIN,.107f);
const Paint bronze(0xbf9456,METAL,.31f),edge(0x382a2a,METAL,.15f),ink(0x10121a);
const Paint lamp(0xffdda1,PLAIN,2.23f),champagne(0xffbf6c,PLAIN,1.22f);
const Paint glass(0x294457,GLASS,.09f),mullion(0x142331,METAL,.22f);

struct Face{
 Mesh& m;vec3 p,r,n;int quality;
 Face(Mesh& g,vec3 base,vec3 axis,int level):m(g),p(base),r(axis),n(out(axis)),quality(level){}
 vec3 at(float x,float y,float z=0)const{return p+x*r+y*Y+z*n;}
 void box(float x,float y,float z,float w,float h,float d,Paint a)const{m.box(at(x,y,z),r,w,h,d,a);}
 void panel(float x,float y,float z,float w,float h,Paint a)const{
  m.rect(at(x,y,z),w*r,h*Y,a,{0,0},{w*.211f,h*.211f});
 }
 void bar(float x,float y,float x2,float y2,float z,float w,Paint a)const{
  vec3 u=(x2-x)*r+(y2-y)*Y;
  m.box3(at((x+x2)*.5f,(y+y2)*.5f,z),u,unit(cross(n,u))*w,n*w,a);
 }
 void sign(float x,float y,float z,float w,float h,const string&s,u32 color=0xffefd0,float power=1.5f)const{
  m.text(at(x,y,z),r,Y,h,s,{color,LABEL,power},w);
 }
 void raised(float x,float y,float z,float w,float h,const string&s,u32 tint)const{
  // Extruded return and the raised face cast a short shadow on the stone.
  sign(x+.03f,y-.085f,z,w,h,s,0x211920,.07f);
  sign(x,y-.034f,z+.059f,w,h,s,0x926749,.35f);
  sign(x,y,z+.101f,w,h,s,tint,1.51f);
 }
 void light(float x,float y,float z,vec3 color,float radius)const{m.light(at(x,y,z),color,radius);}
 // Horizontal channel joints run continuously across the splayed corners.
 void skin(float w,float y0,float y1,float z=.24f)const{
  float h=y1-y0;
  box(0,y0+h*.5f,z-.14f,w+.17f,h,.28f,granite);
  // The polished STONE material reflects as a horizontal floor. Use a
  // matte grain on these vertical slabs, with separate physical joints.
  m.rect(at(0,y0+h*.5f,z+.013f),r*(w+.09f),Y*h,{0xd4c0bf,PLASTER,.183f},{0,0},{w*.073f,h*.081f});
  for(float y=1.22f;y<y1;y+=1.24f){
   if(y<y0)continue;
   int row=int(round(y/1.24f));
   panel(0,y,z+.038f,w+.09f,row%4?.034f:.062f,joint);
   if(row%4==0)panel(0,y+.588f,z+.027f,w+.09f,1.084f,ivory);
  }
  if(quality>0)for(int i=1,nx=int(round(w/2.42f));i<nx;i++)
   panel(w*(float(i)/nx-.5f),y0+h*.5f,z+.044f,.031f,h,joint);
 }
 // Glass vitrines leave the middle bays open for double doors. The mapped
 // photo wraps a small recess behind the glass, where it is seen through
 // scale furniture instead of projected across the whole height of a floor.
 void shop(float x,float w,float h,float z,int cell)const{
  box(x,h*.5f-.09f,z-.165f,w,h+.39f,.316f,edge);
  const int count=w>14?5:3;
  float span=w/count;
  for(int j=0;j<count;j++){
   float dx=x+span*(j+.5f)-w*.5f;
   bool door=j==count/2,apparel=cell==7;
   float opening=door?3.15f:3.58f;
   panel(dx,(opening+h)*.5f,z+.023f,span-.02f,h-opening,{0x302525,PLAIN,.187f});
   for(float y=opening+.124f;y<h-.13f;y+=.35f)
    panel(dx,y,z+.064f,span-.19f,.048f,{0xd19952,METAL,.58f});
   if(door){
    retail::recess(m,at(dx,.04f,z+.592f),r,span-.092f,opening,.544f,
      {cell,28,34,398,405},{.88f,.76f,.63f});
    box(dx,1.52f,z+.623f,.039f,3.04f,.05f,bronze);
    for(float side:{-1.f,1.f})
     box(dx+side*.151f,1.288f,z+.71f,.032f,1.39f,.065f,bronze);
   }else{
    // Alternating tall shadow boxes and brass-framed plinths.
    panel(dx,1.736f,z+.036f,span-.091f,3.43f,j%2?Paint(0x51332d,PLAIN,.35f):Paint(0xbe9677,PLAIN,.38f));
    panel(dx,1.862f,z+.061f,span-.41f,2.965f,bronze);
    panel(dx,1.862f,z+.078f,span-.5f,2.88f,j%2?Paint(0x271827,PLAIN,.39f):Paint(0xc8ad85,PLAIN,.426f));
    box(dx,.275f,z+.34f,span-.07f,.53f,.577f,edge);
    box(dx,.55f,z+.37f,span-.12f,.064f,.54f,bronze);
    if(apparel){
     for(int q=-1;q<=1;q++){
      float tx=dx+q*span*.243f;
      box(tx,.837f,z+.324f,.621f,.511f,.342f,q?ivory:bronze);
      vec3 top=at(tx,2.36f+q*.087f,z+.353f);
      m.rod(top-Y*1.25f,top+Y*.08f,.021f,bronze,6);
      frontage::garment(m,top,top-Y*(.896f+.18f*float(q+1)),r,.763f,
        rgb(q?0x683339:0xe9c9b9),frontage::Cut::Dress,(j+q+2)%4);
     }
    }else{
     for(int i=0;i<3;i++)for(int k=-1;k<=1;k++){
      float dxk=dx+k*span*.25f,y=.663f+i*.818f;
      box(dxk,y,z+.383f,span*.234f,.104f,.389f,ivory);
      if(quality||k==0)
       retail::necklace(m,at(dxk,y+.054f,z+.427f),r,.416f,.497f,(k+j+i)%3!=0);
     }
    }
   }
   for(float side:{-1.f,1.f}){
    box(dx+side*span*.485f,h*.5f,z+.322f,.083f,h+.19f,.672f,edge);
    panel(dx+side*span*.485f,h*.5f,z+.665f,.037f,h,bronze);
   }
   box(dx,opening,z+.334f,span,.17f,.648f,edge);
   box(dx,opening-.096f,z+.517f,span-.1f,.036f,.103f,lamp);
   box(dx,h-.043f,z+.318f,span,.08f,.062f,lamp);
   if(quality>=1)m.pane(at(dx,opening*.5f,z+.643f),r*(span-.15f),Y*opening,{0x748c91,47,0});
  }
 }
 void column(float x,float z,float height,float radius,bool wrap=false)const{
  vec3 a=at(x,-.56f,z);
  int count=quality>=2?28:12;
  m.rod(a,at(x,height,z),radius,ivory,count);
  for(float y:{.16f,.31f,height-.26f,height-.093f})
   m.rod(at(x,y-.054f,z),at(x,y+.05f,z),radius+.043f,bronze,count);
  if(wrap){
   // Printed bands follow the drum. Keep the junction behind each column.
   for(int i=0;i<count;i++){
    auto side=[&](int j){float a=PI*(2.f*j/count-1);return (sin(a)*r+cos(a)*n)*(radius+.025f);};
    vec3 v=side(i),w=side(i+1);
    vec3 b=at(x,.41f,z),t=at(x,4.64f,z);
    int cell=x<0?1:4;
    int half=count/2,k=(i+count/4)%half;
    vec2 uv(cell%3,cell/3);
    m.quad(b+v,b+w,t+w,t+v,{0xffffff,POSTER,.43f},
        (uv+vec2(.007f+.986f*k/half,.007f))/3.f,(uv+vec2(.007f+.986f*(k+1)/half,.993f))/3.f);
   }
   m.rod(at(x,4.64f,z),at(x,4.69f,z),radius+.04f,bronze,count);
  }
 }
 void soffit(float x,float y,float z,float w,float depth)const{
  box(x,y,z,w,.36f,depth,ivory);
  box(x,y-.163f,z+depth*.5f,w,.13f,.106f,bronze);
  box(x,y-.243f,z+depth*.5f-.141f,w-.18f,.05f,.081f,champagne);
  for(float i=-w*.5f+.68f;i<w*.5f-.22f;i+=1.43f){
   for(int j=0;j<(quality&&depth>2?2:1);j++){
    float q=z+depth*(.37f-.56f*j);
    box(x+i,y-.192f,q,.326f,.053f,.326f,edge);
    box(x+i,y-.223f,q,.218f,.026f,.218f,lamp);
   }
  }
 }
 void screen(float x,float y,float z,float w,float h,u32 tint,bool subtle=false)const{
  box(x,y,z-.19f,w+.32f,h+.32f,.38f,edge);
  box(x,y,z+.017f,w+.18f,h+.18f,.055f,ink);
  float offset=subtle?2.f:0.f;
  m.rect(at(x,y,z+.057f),r*w,Y*h,{tint,LED,1.12f},{offset,0},{offset+1,1});
 }
 void ring(float x,float y,float z,float radius,float stroke,Paint c,int count=48,float start=0,float stop=2*PI)const{
  for(int j=0;j<count;j++){
   float a=mix(start,stop,float(j)/count),b=mix(start,stop,float(j+1)/count);
   bar(x+cos(a)*radius,y+sin(a)*radius,x+cos(b)*radius,y+sin(b)*radius,z,stroke,c);
  }
 }
};

inline void sunburst(const Face&f){
 // Radial bronze grille in a round stone medallion over the two columns.
 const float y=12.4f;
 vec3 p=f.at(0,y,2.99f);
 f.m.tube(p,p+f.n*.79f,3.54f,3.42f,ivory,48);
 f.ring(0,y,3.78f,3.22f,.13f,bronze);
 f.ring(0,y,3.81f,3.054f,.063f,champagne);
 f.box(0,y,3.851f,4.38f,4.38f,.152f,edge);
 f.panel(0,y,3.941f,4.12f,4.12f,{0x007fa9,PLAIN,.86f});
 for(int j=0;j<20;j++){
  float a=PI*j/10.f;
  vec2 q(cos(a),sin(a));
  q/=max(abs(q.x),abs(q.y));
  f.bar(q.x*.64f,y+q.y*.64f,q.x*2.03f,y+q.y*2.03f,4.f,.13f,champagne);
 }
 for(float side:{-1.f,1.f}){
  f.box(2.07f*side,y,4.014f,.13f,4.25f,.141f,bronze);
  f.box(0,y+2.07f*side,4.014f,4.25f,.13f,.141f,bronze);
 }
 f.box(0,y,4.05f,1.68f,1.38f,.14f,bronze);
 f.panel(0,y,4.134f,1.45f,1.16f,{0x0d2937,PLAIN,.55f});
 f.sign(0,y,4.16f,1.34f,.65f,"時代",0xffde90,1.26f);
}

// The escalators turn away from the doors to either side. Each brushed
// steel channel has its own pair of handrails, return glass and comb plate.
inline void escalator(const Face&f,float s){
 auto point=[&](float t,float z,float lift){return f.at(s*(4.62f+8.74f*t),.201f+t*5.25f+lift,z);};
 f.panel(s*9.39f,2.84f,.399f,8.94f,5.63f,{0x281e1c,PLAIN,.34f});
 for(int j=0;j<7;j++){
  float x=s*(5.17f+1.228f*j);
  f.box(x,2.743f,.562f,.078f,5.486f,.248f,bronze);
  f.box(x,5.32f,.624f,.119f,.111f,.32f,lamp);
 }
 f.box(s*9.398f,3.17f,.651f,8.88f,.034f,.096f,champagne);
 f.box(s*9.398f,2.04f,.651f,8.88f,.057f,.096f,bronze);
 f.box(s*9.398f,1.01f,.636f,8.88f,.043f,.096f,bronze);
 f.box(s*9.398f,.427f,.677f,8.88f,.812f,.42f,granite);
 for(int j=0;j<29;j++){
  float t=(j+.5f)/29.f;
  f.m.box(point(t,1.37f,0),f.r,.302f,.193f,1.04f,mullion);
  f.m.box(point(t,1.37f,.101f)-s*f.r*.128f,f.r,.044f,.017f,1.04f,bronze);
 }
 for(float z:{.833f,1.907f}){
  f.m.bar(point(0,z,-.17f),point(1,z,-.17f),.168f,.561f,edge);
  f.m.bar(point(0,z,.113f),point(1,z,.113f),.116f,.087f,bronze);
  f.m.bar(point(0,z,.186f),point(1,z,.186f),.066f,.041f,champagne);
  f.m.pane(point(.5f,z,.53f),point(1,0,0)-point(0,0,0),Y*.74f,{0x87a9ac,47,0});
  f.m.bar(point(0,z,.98f),point(1,z,.98f),.114f,.127f,ink);
  f.m.bar(point(0,z,.905f),point(1,z,.905f),.06f,.041f,lamp);
  for(float t:{0.f,1.f}){
   auto p=point(t,z,.516f);
   for(int j=0;j<12;j++){
    auto corner=[&](int i){float a=PI*i/12;
     return p+.46f*(Y*cos(a)+s*(2*t-1)*f.r*sin(a));};
    f.m.bar(corner(j),corner(j+1),.101f,.11f,ink);
   }
  }
 }
}

// Concourse shadow and recessed lobby behind the double doors.
inline void lobby(const Face&f){
 f.box(0,2.21f,.498f,10.05f,4.76f,.297f,edge);
 for(int i=-1;i<=1;i++){
  float x=i*2.694f;
  retail::recess(f.m,f.at(x,.124f,1.266f),f.r,2.642f,2.92f,.567f,
   {i==1?3:7,99,70,315,397},{.72f,.628f,.491f});
  for(float s:{-1.f,1.f}){
   f.box(x+s*1.292f,1.62f,1.135f,.075f,3.16f,.712f,bronze);
   f.box(x+s*.132f,1.25f,1.513f,.042f,.958f,.084f,bronze);
   f.m.pane(f.at(x+s*.654f,1.66f,1.426f),f.r*1.24f,Y*2.94f,{0x6a807d,47,0});
  }
  f.box(x,1.64f,1.417f,.041f,3.02f,.06f,edge);
  f.box(x,3.131f,1.123f,2.64f,.156f,.816f,edge);
  f.box(x,2.994f,1.39f,2.55f,.051f,.029f,lamp);
 }
 f.box(0,4.274f,1.149f,10.31f,2.083f,1.63f,granite);
 f.box(0,4.283f,1.981f,8.47f,1.308f,.122f,bronze);
 f.box(0,4.283f,2.054f,8.39f,1.21f,.059f,edge);
 f.raised(0,4.28f,2.106f,7.77f,1.025f,"TIMES SQUARE",0xffdda8);
 f.box(0,3.189f,1.717f,10.38f,.087f,1.41f,bronze);
 for(int j=-7;j<=7;j++)f.box(j*.66f,3.097f,2.22f,.093f,.029f,.093f,lamp);
}

inline void atrium(const Face&f){
 f.skin(31.14f,-.5f,71.f);
 // A full-height ribbed arch in blue-green structural glazing, with a
 // second family of nested ribs inset behind the outer granite reveal.
 const float spring=25.3f,R=12.47f;
 f.panel(0,(12.f+spring)*.5f,.39f,2*R,spring-12.f,glass);
 f.m.circle(f.at(0,spring,.386f),f.r*R,Y*R,glass,64);
 // Warm balcony strips behind the bluish structural glazing.
 for(int i=0;i<3;i++){
  float y=15.1f+i*4.4f;
  f.panel(0,y,.404f,24.76f,1.16f,{0x4d4640,GLASS,.29f});
  f.panel(0,y-.61f,.41f,24.8f,.09f,{0xb28b64,PLAIN,.31f});
  for(int j=-7;j<=7;j++)f.panel(j*1.58f,y+.329f,.422f,.429f,.081f,{0xffd5a5,PLAIN,.56f});
 }
 for(int j=-10;j<=10;j++){
  float x=j*1.168f,top=spring+sqrt(sq(R)-sq(x));
  f.box(x,(top+12)*.5f,.464f,.059f,top-12,.088f,mullion);
 }
 for(float y=13.f;y<spring+R;y+=1.52f){
  float w=2*sqrt(max(.0f,sq(R)-sq(max(0.f,y-spring))));
  f.box(0,y,.461f,w,.075f,.114f,mullion);
 }
 if(f.quality)for(int j=0;j<6;j++){
  float radius=R-1.42f-j*1.24f;
  f.ring(0,spring,.63f,radius,.062f,{0x7494a4,METAL,.48f},28,0,PI);
 }
 for(int j=0;j<4;j++){
  float radius=R+.09f+j*.52f;
  float thick=j==1?.76f:j==3?.22f:.46f;
  Paint c=j==0?bronze:j==1?ivory:j==2?granite:joint;
  f.ring(0,spring,.96f,radius,thick,c,42,0,PI);
  for(float s:{-1.f,1.f})
   f.box(s*radius,(spring+11.f)*.5f,.68f,thick,spring-11,.59f+thick,c);
 }
 f.box(0,12.44f,1.86f,29.4f,1.7f,3.47f,granite);
 f.box(0,13.43f,1.54f,29.44f,.31f,2.81f,ivory);
 f.soffit(0,11.57f,2.252f,29.f,4.17f);
 // Champagne-lit balcony running the width of the transparent entrance.
 f.panel(0,8.52f,.356f,27.87f,5.94f,{0x5d4834,PLAIN,.55f});
 for(int j=0;j<3;j++){
  f.box(0,7.02f+j*1.46f,.49f,27.65f,.067f,.078f,champagne);
  f.box(0,7.1f+j*1.46f,.485f,27.65f,.11f,.093f,bronze);
 }
 for(int j=-12;j<=12;j++){
  float x=1.12f*j;
  f.box(x,8.41f,.894f,.078f,5.78f,.208f,mullion);
  f.box(x,10.91f,.64f,.114f,.15f,.25f,lamp);
  if(f.quality>=1)f.m.pane(f.at(x+.54f,8.4f,1.005f),f.r*1.089f,Y*5.77f,{0x6d9390,47,0});
 }
 f.box(0,5.68f,1.15f,28.28f,.47f,1.97f,edge);
 f.box(0,5.69f,2.144f,28.28f,.06f,.04f,bronze);
 for(float s:{-1.f,1.f}){
  f.column(s*5.37f,3.18f,11.95f,1.018f,true);
  f.column(s*13.85f,1.91f,11.96f,.747f);
  escalator(f,s);
  f.light(7.08f*s,3.94f,3.41f,{4.35f,2.72f,1.34f},8.8f);
 }
 lobby(f);
 sunburst(Face(f.m,f.at(0,0,.81f),f.r,f.quality));
}

inline void eastTower(const Face&f){
 // East return with the vertical traditional Chinese lettering and louvres.
 f.skin(19.12f,-.98f,71.f);
 f.panel(0,9.77f,.337f,7.68f,3.98f,mullion);
 for(int j=0;j<16;j++)f.box(0,7.97f+j*.243f,.403f,7.64f,.081f,.148f,edge);
 for(int j=0;j<4;j++){
  float y=42.3f+6.85f*j;
  f.panel(0,y,.34f,2.14f,2.86f,mullion);
  for(int q=0;q<8;q++)f.box(0,y-1.23f+.331f*q,.408f,2.12f,.075f,.21f,edge);
 }
 f.raised(0,18.48f,.427f,16.35f,2.14f,"TIMES SQUARE",0x91edff);
 const char* text[]={"時","代","廣","場"};
 for(int i=0;i<4;i++)f.raised(0,34.06f-3.74f*i,.434f,3.51f,3.8f,text[i],0x91edff);
 for(float x:{-6.f,0.f,6.f})
  f.light(x,9.f,2.4f,{2.81f,1.37f,.93f},12.f);
}

inline void boutique(const Face&f){
 // Tower One's mirrored frontage and projecting fashion billboard.
 f.skin(16.95f,-.7f,71.f);
 f.panel(0,46.21f,.339f,16.57f,49.57f,glass);
 for(float i=-7.55f;i<=7.62f;i+=1.51f)f.panel(i,46.21f,.389f,.057f,49.57f,mullion);
 for(float y=22.2f;y<71.f;y+=1.58f)f.panel(0,y,.39f,16.72f,.063f,mullion);
 f.shop(0,16.83f,6.21f,.402f,7);
 f.soffit(0,6.32f,2.02f,17.1f,3.87f);
 for(float x:{-6.02f,5.9f})f.column(x,2.81f,6.34f,.76f);
 f.box(0,7.93f,2.11f,17.03f,3.06f,3.64f,granite);
 f.box(0,7.93f,3.96f,15.92f,2.38f,.08f,edge);
 f.panel(0,7.93f,4.015f,15.67f,2.16f,{0x231c22,PLAIN,.09f});
 f.raised(0,7.9f,4.09f,10.69f,1.61f,"G U C C I",0xe6cfb0);
 f.box(0,15.84f,1.76f,16.93f,12.74f,2.97f,granite);
 f.soffit(0,9.65f,3.44f,16.96f,1.38f);
 f.screen(0,15.99f,3.31f,16.33f,11.85f,0xe0315f);
 // An original, in-world harbour poster. The animated field moves behind
 // the drawn sails. Keep artwork distinct from the photographic reference.
 f.ring(2.66f,16.28f,3.428f,4.04f,.052f,{0xfec082,PLAIN,1.34f},50);
 for(int i=0;i<3;i++){
  float x=1.97f+i*1.46f;
  float h=i==1?5.29f:i==0?3.77f:3.42f;
  vec3 a=f.at(x,14.43f,3.462f);
  f.m.tri(a,a+Y*h,a-1.33f*f.r+Y*.341f,{0xffe6bc,PLAIN,1.f});
 }
 f.m.quad(f.at(.98f,13.82f,3.48f),f.at(4.69f,13.82f,3.48f),f.at(5.83f,14.31f,3.48f),f.at(-.12f,14.31f,3.48f),{0xfbd2ae,PLAIN,1.09f});
 f.sign(-4.72f,16.81f,3.45f,5.78f,1.48f,"HARBOUR",0x37212b,.14f);
 f.sign(-4.77f,16.85f,3.491f,5.78f,1.48f,"HARBOUR",0xffeed9,1.75f);
 f.sign(-4.77f,15.46f,3.491f,3.29f,1.27f,"香  港",0xffeed9,1.67f);
 for(float x:{-4.7f,4.7f})f.light(x,4.08f,3.99f,{4.36f,2.57f,1.19f},9.77f);
}

inline void departmentStore(const Face&f){
 f.box(0,16.62f,-1.47f,15.87f,14.53f,4.2f,granite);
 f.soffit(0,9.41f,.19f,16.03f,1.52f);
 f.screen(0,15.01f,.731f,13.92f,8.14f,0x078eb1);
 f.sign(0,15.47f,.838f,11.25f,1.76f,"HONG KONG",0xfff0d7,1.78f);
 f.sign(0,13.8f,.838f,10.69f,1.38f,"銅 鑼 灣",0xfff0d7,1.45f);
 f.box(0,6.91f,-1.39f,15.9f,4.57f,3.572f,granite);
 f.panel(0,6.92f,.417f,14.59f,3.54f,bronze);
 f.panel(0,6.92f,.429f,14.48f,3.43f,ivory);
 f.raised(0,6.92f,.458f,12.85f,1.887f,"Lane Crawford",0xffcf81);
 f.soffit(0,4.56f,-.161f,15.91f,1.4f);
 f.shop(0,15.92f,4.48f,-.437f,3);
 f.light(0,4.52f,1.f,{2.68f,3.36f,3.78f},10.72f);
}

// The projecting LED clock wraps the small service building at the
// Matheson Street corner. Its three display panels share one UV range.
const vec2 clockOutline[]={
 {-54.16f,-.53f},{-54.16f,7.46f},{-50.71f,10.92f},
 {-46.05f,10.92f},{-45.78f,-2.61f},{-49.34f,-2.61f},{-49.34f,-.53f}
};
inline Face side(Mesh&m,vec2 a,vec2 b,int quality){
 vec3 start=site(a.x,0,a.y),end=site(b.x,0,b.y);
 return {m,(start+end)*.5f,unit(end-start),quality};
}
inline Face clockDial(Mesh&m,int quality){return side(m,clockOutline[1],clockOutline[2],quality);}

inline void clockTower(Mesh&m,int quality){
 constexpr int count=sizeof(clockOutline)/sizeof(clockOutline[0]);
 vector<vec3> roof;
 float u=0;
 for(int i=0;i<count;i++){
  vec2 a=clockOutline[i],b=clockOutline[(i+1)%count];
  Face f=side(m,a,b,quality);
  float span=length(b-a);
  f.box(0,2.973f,-.141f,span-.149f,8.22f,.207f,edge);
  f.box(0,.141f,.017f,span+.063f,2.19f,.069f,{0x6a7282,PLASTER,.26f});
  for(float y:{-.13f,.26f,.65f,1.04f})f.panel(0,y,.057f,span,.049f,ink);
  if(i<3){
   float v=u+span/17.54f;
   m.quad(site(a.x,1.299f,a.y),site(b.x,1.299f,b.y),site(b.x,6.911f,b.y),site(a.x,6.911f,a.y),
          {0x1862f2,LED,1.265f},{u,0},{v,1});
   f.light(0,2.48f,1.37f,{1.f,1.97f,5.f},7.74f);
   u=v;
  }else if(i==3){
   f.panel(0,3.98f,.062f,span-.325f,5.17f,{0x363845,PLASTER,.19f});
   for(int j=0;j<12;j++)f.box(j*.98f-5.46f,3.98f,.103f,.061f,4.97f,.15f,mullion);
   f.box(0,4.09f,.228f,span-.89f,1.45f,.13f,edge);
   f.sign(0,4.09f,.315f,span-1.42f,1.21f,"TIMES SQUARE     時代廣場");
  }
  f.box(0,7.02f,.028f,span+.109f,.207f,.193f,mullion);
  f.box(0,1.236f,.039f,span+.116f,.097f,.214f,edge);
  roof.push_back(site(a.x,7.079f,a.y));
 }
 m.polygon(roof,{},edge);
 Face f=clockDial(m,quality);
 // The Roman figures on the bevel and the interleaved blue orbits above it
 // refer to the current digital tower, installed in 2021.
 const char* labels[]={"XII","I","II","III","IV","V","VI","VII","VIII","IX","X","XI"};
 for(int i=0;i<12;i++){
  float t=i*PI/6.f;
  vec3 radial=f.r*sin(t)+Y*cos(t),axis=f.r*cos(t)-Y*sin(t);
  m.text(f.at(0,4.37f,.063f)+radial*1.844f,axis,radial,.533f,labels[i],{0x100b1f,LABEL,.015f},1.06f);
  m.text(f.at(0,4.37f,.084f)+radial*1.85f,axis,radial,.491f,labels[i],{0xffefe3,LABEL,1.16f},.985f);
 }
 for(int j=0;j<60;j++){
  float t=j*PI/30.f;
  vec3 dir=f.r*sin(t)+Y*cos(t);
  m.rect(f.at(0,4.37f,.079f)+dir*2.114f,(f.r*cos(t)-Y*sin(t))*.023f,dir*(j%5?.046f:.087f),lamp);
 }
 m.rod(site(-50.13f,7.08f,6.32f),site(-50.13f,8.74f,6.32f),.108f,mullion,12);
}

inline void orbits(const Face&f,float time){
 auto& m=f.m;
 vec3 center=site(-50.13f,8.926f,6.32f);
 for(int j=0;j<4;j++){
  float angle=float(j)*.98f+time*(.175f+j*.059f);
  vec3 axis=cos(angle)*f.r+sin(angle)*f.n;
  vec3 up=cos(.23f*j)*Y+sin(.23f*j)*out(axis);
  Paint finish(j%2?0x008bae:0x154680,METAL,.78f);
  int segments=f.quality>=2?48:26;
  for(int k=0;k<segments;k++){
   auto pt=[&](int i){float t=i*2.f*PI/segments;
    return center+(1.848f-.359f*j)*(cos(t)*axis+sin(t)*up);};
   auto a=pt(k),b=pt(k+1);
   m.box3((a+b)*.5f,b-a,.16f*unit(a-center+b-center),.283f*cross(axis,up),finish);
  }
 }
}

inline void forecourt(Mesh&m,int quality){
 // The paving rosettes sit on the same DTM triangles as the pedestrians,
 // including the shallow fall from the portal to the channel drains.
 auto tile=[&](float x,float z,float w,float d){
  Surface::groundPoly(m,{site(x,0,z),site(x+w,0,z),site(x+w,0,z+d),site(x,0,z+d)},
                      {0xc9967d,PAVING,.057f},.048f,.31f);
 };
 tile(-45.74f,.06f,64.64f,21.19f);
 tile(18.9f,8.26f,10.1f,12.99f);
 tile(29.f,14.74f,14.16f,6.51f);
 if(!quality)return;
 for(int i=-12;i<=8;i++)for(int j=0;j<6;j++){
  float x=i*3.6f,z=j*3.43f+1.93f;
  if((x<-16&&z<3.86f)||(x>15&&z<x-13.f))continue;
  vec3 p=site(x,0,z);
  int n=quality==3?24:16;
  for(int segment=0;segment<n;segment+=4){
   vector<vec3> disc{p};
   for(int k=0;k<=4;k++){
    float a=2.f*PI*float(k+segment)/n;
    disc.push_back(p+1.13f*(cos(a)*across+sin(a)*street));
   }
   Surface::groundPoly(m,disc,{0xffe6c6,PAVING,.094f},.054f,.49f);
  }
 }
}

inline void canopy(Groups&g,int quality){
 // Model just the row of small trees along the edge of the private plaza.
 for(float x:trees){
  vec3 p=db.floorPoint(site(x,0,20.06f),.041f);
  Mesh&m=g.get(p,16);
  m.box(p+Y*.133f,across,3.35f,.31f,1.9f,{0x9d8b7b,STONE,.16f});
  m.box(p+Y*.294f,across,3.13f,.054f,1.67f,{0x2d5239,GRASS,.081f});
  tree(m,p+Y*.28f,hash32(int(x*17)+7961),4.13f,quality>=2);
  if(quality)m.light(p+Y*.77f-across*.57f,vec3(.741f,.491f,.273f),3.35f);
 }
}

inline void build(Groups&g,Key k,int quality){
 if(k==Key{11,27}){
  clockTower(g.get(site(-49,3,7),17),quality);
  forecourt(g.get(site(0,0,10),40),quality);
  canopy(g,quality);
 }
 if(k!=Key{11,28})return;
 auto wall=[&](vec2 a,vec2 b){
  auto p=(a+b)*.5f;
  return side(g.get(site(p.x,9,p.y),16),a,b,quality);
 };
 eastTower(wall({-37.80f,-20.09f},{-37.88f,-.98f}));
 atrium(wall({-15.57f,0},{15.57f,0}));
 boutique(wall({-34.76f,2.20f},{-17.92f,2.28f}));
 // The curved return on the west is expressed as short flat facets in
 // the survey. Carry the stone joints around it before fitting the screen.
 const vec2 chord[]={{15.57f,0},{18.14f,2.51f},{19.64f,6.38f},{21.30f,8.69f},
  {23.49f,10.49f},{26.9f,11.99f},{30.17f,15.53f},{30.95f,15.58f},
  {33.65f,17.02f},{43.75f,16.97f},{43.74f,18.68f},{46.29f,21.16f}};
 for(int j=1;j<int(std::size(chord));j++){
  auto a=chord[j-1],b=chord[j];
  Face f=wall(a,b);
  f.skin(length(a-b),-.56f,71.f);
  if(j==9)f.shop(0,10.02f,4.34f,.384f,7);
  if(j>=2&&j<=5){
   f.panel(0,39.7f,.346f,length(a-b)+.057f,13.86f,glass);
   for(int i=0;i<5;i++){
    float h=33.17f+i*3.25f;
    f.panel(0,h,.391f,length(a-b)+.057f,.57f,bronze);
    f.panel(0,h+.37f,.396f,length(a-b)+.057f,.099f,champagne);
   }
  }
 }
 departmentStore(wall({15.24f,4.59f},{26.03f,16.16f}));
 for(auto a: {vec2(-37.88f,-.98f),vec2(-17.92f,2.28f)}){
  vec2 b=a.x<-30?vec2(-34.76f,2.20f):vec2(-15.57f,0.f);
  Face f=wall(a,b);
  float w=length(a-b);
  f.skin(w,-.77f,71.f);
  if(a.x<-30)for(float y=19.f;y<=71.f;y+=1.24f)
   f.panel(0,y,.369f,w-.14f,.104f,{0xfa4264,PLAIN,.91f});
 }
}

inline void plaza(Mesh&m,const Crowd&crowd,const Camera&c,float time,int quality){
 if(distance(c.eye,site(-5,5,11))>108)return;
 vec3 anchor=site(-50,4,8);
 if(distance(c.eye,anchor)<(quality?88.f:44.f)&&c.intersects(anchor-vec3(6),anchor+vec3(6))){
  Face f=clockDial(m,quality);
  orbits(f,time);
  auto hand=[&](float turns,float h,float w,float offset,Paint paint){
   float a=2*PI*turns;
   vec3 radial=sin(a)*f.r+cos(a)*Y,horizontal=cos(a)*f.r-sin(a)*Y;
   vec3 p=f.at(0,4.37f,offset);
   m.quad(p-w*horizontal-radial*.159f,p+w*horizontal-radial*.159f,
          p+.013f*horizontal+radial*h,p-.013f*horizontal+radial*h,paint);
  };
  hand(10.1667f/12.f+time/43200.f,1.046f,.109f,.106f,lamp);
  hand(1.f/6+time/3600.f,1.61f,.069f,.12f,lamp);
  hand(time/60.f,1.79f,.023f,.143f,{0xff4a40,PLAIN,1.88f});
  m.circle(f.at(0,4.37f,.164f),f.r*.131f,Y*.131f,champagne,20);
 }
 if(quality==0)return;
 // Meeting parties stand in pairs under the two shopfronts. The gaps
 // between them follow the public paths through the centre of the square.
 auto guest=[&](float x,float z,float angle,u32 id){
  vec3 p=db.floorPoint(site(x,0,z),.065f);
  float d=distance(c.eye,p);
  if(d>47.f||d<1.17f||!c.intersects(p-vec3(.63f,.08f,.63f),p+vec3(.63f,2.12f,.63f)))return;
  vec3 dir=across*cos(angle)+street*sin(angle);
  crowd.idle(m,p,dir,d,time,id);
  m.pane(p+Y*.018f,out(dir)*.83f,dir*1.19f,{0x0b1216,SHADOW,1});
 };
 const vec2 groups[]={{-9,6.4f},{9.7f,5.1f},{-26.7f,8.97f},{1.6f,11.9f},
  {-33.4f,12.14f},{15.3f,12.38f},{-18.22f,8.52f},{-41.26f,5.43f},{-5.1f,16.42f}};
 int count=quality==1?3:quality==2?6:int(std::size(groups));
 for(int i=0;i<count;i++){
  auto q=groups[i];
  guest(q.x,q.y,.22f,hash32(50007+i));
  guest(q.x+1.13f,q.y+.24f,3.32f,hash32(60007+i));
 }
}
} // namespace times_square
