#pragma once
#include "skyline_civic.hpp"

// Small, untextured architectural lighting passes. The strip endpoints are
// the ribs, floor breaks and crown vertices of the local survey meshes.
// Keep them out of the depth-only sunlight pass.
namespace landmark_detail {
constexpr vec3 plazaMast{935.45f,378.5f,4323.07f};

struct Lighting {
 GPU gpu;
 int state=-1;
 void release(){gpu.release();state=-1;}

 static void strip(Mesh&m,vec3 p,vec3 q,vec3 n,float w,Paint paint){
  vec3 r=unit(cross(q-p,n))*w*.5f;
  auto bias=n*.13f;
  m.quad(p+bias-r,q+bias-r,q+bias+r,p+bias+r,paint);
 }
 static void beacon(Mesh&m,vec3 p,Paint c){
  m.rect(p,X*1.12f,Y*1.12f,c);m.rect(p,Z*1.12f,Y*1.12f,c);
 }
 template<size_t N>static void band(Mesh&m,const vec3(&corners)[N],vec3 origin,float h,float w,Paint paint){
  auto last=corners[N-1];
  for(auto p:corners){
   strip(m,at(last,h),at(p,h),unit(horiz(last+p-2.f*origin)),w,paint);
   last=p;
  }
 }

 static void bank(Mesh&m){
  constexpr vec3 v[]={{-327.44f,87,4367.62f},{-277.5f,189.6f,4382.06f},
                      {-291.94f,295,4432},{-341.88f,137.6f,4417.56f}};
  constexpr vec3 c{-309.69f,0,4399.81f};
  Paint white(0xe4f2ff,PLAIN,3.8f),blue(0xb7dcff,PLAIN,2.52f);
  for(int j=0;j<4;j++){
   auto a=v[j],b=v[(j+1)%4],n=unit(horiz((a+b)*.5f-c));
   strip(m,at(a,16.5f),a,n,.95f,white);
   strip(m,at(b,16.5f),at(b,a.y),n,.92f,white);
   for(float h=a.y;h>67;h-=51.8f){
    strip(m,at(a,h),at(b,h-51.8f),n,1.08f,white);
    strip(m,at(a,h-51.8f),at(b,h),n,1.08f,white);
   }
   strip(m,a,at(c,a.y+25.8f),n,.9f,white);
   strip(m,at(b,a.y),at(c,a.y+25.8f),n,.9f,white);
   // As each triangular prism stops it exposes the radial truss behind.
   auto next=v[(j+3)%4];
   auto lo=min(a.y,next.y),hi=max(a.y,next.y);
   n=unit(horiz((a.y>next.y?next:b)-c));
   strip(m,at(c,lo+25.8f),at(c,hi+25.8f),n,.94f,blue);
   strip(m,at(a,lo),at(a,hi),n,.75f,white);
   for(float h=lo;h<hi-10;h+=51.8f){
    strip(m,at(a,min(h+51.8f,hi)),at(c,h+25.8f),n,1.1f,white);
    strip(m,at(c,h+25.8f),at(a,h),n,1.1f,white);
   }
  }
  for(vec3 p:{vec3(-319.8f,374.1f,4407.4f),vec3(-304.8f,373.3f,4411.6f)}){
   strip(m,at(p,313),at(p,347),X,1.39f,blue);
   strip(m,at(p,313),at(p,347),Z,1.39f,blue);
   beacon(m,p,{0xff3635,PLAIN,4});
  }
 }

 static void finance(Mesh&m,bool two){
  constexpr vec3 large[]={{-546.94f,0,3709.12f},{-554.06f,0,3710.75f},{-568.5f,0,3733.56f},
   {-566.88f,0,3740.69f},{-544.06f,0,3755.12f},{-536.94f,0,3753.5f},{-522.5f,0,3730.69f},{-524.06f,0,3723.56f}};
  constexpr vec3 small[]={{-787.25f,0,3728.94f},{-807.56f,0,3744.75f},{-808.75f,0,3754.62f},
   {-792.94f,0,3774.88f},{-783.06f,0,3776.06f},{-763.19f,0,3760.75f},{-761.56f,0,3750.38f},{-777.38f,0,3730.12f}};
  auto c=two?vec3(-545.47f,0,3732.1f):vec3(-785.14f,0,3752.5f);
  const auto&ring=two?large:small;
  float y=two?400.f:200.f;
  Paint silver(0xe2ecff,PLAIN,2.83f),ice(0xa6c9ec,PLAIN,1.88f);
  band(m,ring,c,y+.7f,1.55f,ice);
  for(int j=0;j<8;j++){
   auto a=ring[j],b=ring[(j+1)%8];
   auto n=unit((a+b)*.5f-c);
   int fins=dist(a,b)>12?9:3;
   for(int i=0;i<fins;i++){
    auto p=mix(a,b,(i+.5f)/fins);
    auto top=mix(c,p,two?.6f:.78f);
    strip(m,at(p,y+.55f),at(top,y+(two?19.9f:13.9f)),n,1.02f,silver);
   }
   for(float h:{5.2f,9.1f,12.4f}){
    float scale=1.006f-h*(two?.019f:.013f);
    strip(m,at(mix(c,a,scale),y+h),at(mix(c,b,scale),y+h),n,1.56f,silver);
   }
   if(two&&fins==9){
    auto d=mix(c,a,1.22f);
    strip(m,at(d,381.4f),at(a,y),n,1.5f,ice);
   }
  }
 }

 static void commerce(Mesh&m){
  constexpr vec3 p[]={{-443.56f,0,1691.31f},{-456.88f,0,1692.12f},{-486.19f,0,1725},
   {-485.56f,0,1738.19f},{-452.75f,0,1767.69f},{-439.38f,0,1766.81f},{-410.06f,0,1733.94f},{-410.69f,0,1720.62f}};
  constexpr vec3 c{-448.1f,0,1729.5f};
  constexpr vec3 waist[]={{-448.12f,0,1686.81f},{-453,0,1687.38f},{-490.44f,0,1729.38f},
   {-490.75f,0,1734},{-447.94f,0,1772.44f},{-443.31f,0,1771.81f},{-405.56f,0,1729.44f},{-405.69f,0,1724.69f}};
  constexpr vec3 base[]={{-439.81f,0,1689.44f},{-460.88f,0,1690.81f},{-488,0,1721.19f},
   {-486.94f,0,1742.25f},{-456.56f,0,1769.5f},{-435.38f,0,1768.25f},{-408.19f,0,1737.75f},{-409.12f,0,1716.88f}};
  // The straight glass panels change width twice. Keep the light show
  // inside their edges, leaving the chamfered corners dark.
  for(int j=0;j<49;j++){
   float y=61.4f+j*8.6f;
   auto edge=[&](int i){
    auto v=mix(waist[i],p[i],max(0.f,(y-333.3f)/164.f));
    return at(mix(v,base[i],max(0.f,(163.3f-y)/123.f)),y);
   };
   for(int i=1;i<8;i+=2){
    auto a=edge(i),b=edge((i+1)%8);
    auto n=unit(horiz((a+b)*.5f-c));
    float t=.5f+.5f*cos(j*.29f+i*.67f);
    auto colour=mix(rgb(0x3972ac),rgb(0xc2ecff),t);
    strip(m,mix(a,b,.045f),mix(a,b,.955f),n,1.08f+t*.68f,{colour,PLAIN,.27f+t*.94f});
   }
  }
  Paint light(0xacd7ff,PLAIN,2.06f);
  band(m,p,c,497.15f,1.28f,light);
  for(int i=0;i<8;i++){
   vec3 a=p[i],n=unit(a-c);
   vec3 b=mix(c,a,.809f);
   strip(m,at(a,497),at(b,483.9f),n,1.07f,light);
   if(i%2==0)beacon(m,at(a,497.4f),{0xf64837,PLAIN,2.8f});
   vec3 q=p[(i+1)%8];
   // The flared crown has short broken white fins along the four faces.
   if(dist(a,q)>15)for(int j=1;j<16;j++){
    vec3 k=mix(a,q,j/16.f);
    strip(m,at(k,497.1f),at(mix(c,k,.811f),483.9f),unit(k-c),.91f,light);
   }
  }
 }

 static void plaza(Mesh&m,int quarter){
  constexpr vec3 ring[]={{940.19f,0,4290.31f},{925.12f,0,4291.12f},{904,0,4335.25f},
                         {912.56f,0,4347.56f},{961.44f,0,4343.5f},{967.56f,0,4330.12f}};
  Paint gold(0xffbe64,PLAIN,2.8f);
  band(m,ring,plazaMast,270.4f,1.72f,gold);
  for(int i=0;i<6;i++){
   auto a=ring[i],b=ring[(i+1)%6],n=unit(horiz(a-plazaMast));
   strip(m,at(a,36),at(a,270.4f),n,.84f,{0xe9943b,PLAIN,1.06f});
   for(float f:{.0f,.25f,.5f,.75f}){
    auto p=mix(a,b,f);
    strip(m,at(p,270.4f),at(mix(p,plazaMast,.88f),309.6f),unit(horiz(p-plazaMast)),.92f,gold);
   }
  }
  // Lightime changes one of the four neon bands every quarter hour.
  // Use the simulation clock, with a six-hour repeating colour sequence.
  constexpr u32 colours[]={0xfa243c,0xf5f3ea,0xbe68fa,0x55ccfb,0xffcc34,0x5cfc90};
  for(int i=0;i<4;i++){
   int hour=(quarter/4+(i<quarter%4))%6;
   float y=313.6f+4.3f*i;
   m.rod(at(plazaMast,y),at(plazaMast,y+3.26f),4.53f-i*.24f,{colours[hour],PLAIN,3.48f},8);
  }
  m.rod(at(plazaMast,330),at(plazaMast,353.6f),.86f,gold,6);
  beacon(m,plazaMast,{0xff1e32,PLAIN,4.7f});
 }

 static void centre(Mesh&m){
  constexpr vec3 ring[]={{-1020.06f,0,3778.5f},{-1043.44f,0,3813.88f},
                         {-1008.06f,0,3837.25f},{-984.69f,0,3801.88f}};
  constexpr vec3 c{-1014.06f,0,3807.84f};
  constexpr u32 colours[]={0x65e1e9,0x5ba5ff,0x996ffc,0xdb4cbd,0xff3666};
  for(int i=0;i<27;i++){
   vec3 colour=mix(rgb(colours[i/7]),rgb(colours[i/7+1]),float(i%7)/7);
   band(m,ring,c,48.f+i*8.83f,i<14?.85f:1.26f,{colour,PLAIN,i<14?1.52f:2.55f});
  }
  band(m,ring,c,280.85f,1.5f,{0xff5682,PLAIN,2.87f});
  for(auto p:ring){
   auto n=unit(p-c);
   strip(m,at(p,280.85f),at(mix(p,c,.52f),309.4f),n,1.25f,{0xf6669c,PLAIN,2.6f});
  }
  m.rod(at(c,316.5f),at(c,329),2.72f,{0xe6e6f4,PLAIN,1.58f},6);
  beacon(m,at(c,350),{0xff2e1f,PLAIN,3.2f});
 }

 static void cheungKong(Mesh&m){
  constexpr vec3 ring[]={{-448.31f,0,4369.12f},{-417.56f,0,4402.19f},
                         {-382.81f,0,4369.94f},{-413.5f,0,4336.88f}};
  band(m,ring,{-415.6f,0,4369.5f},287.2f,1.6f,{0xf6e0d1,PLAIN,2.23f});
 }

 static bool supported(int layer){return (layer>=0&&layer<=5)||layer==9||layer==10||layer==13||layer==37||layer==Site::firstLayer+Site::PlusTower;}
 static void build(Mesh&m,int layer,int quarter){
  switch(layer){
  case 0:bank(m);break;
  case 1:case 13:finance(m,layer==1);break;
  case 2:commerce(m);break;
  case 3:plaza(m,quarter);break;
  case 4:centre(m);break;
  case 5:cheungKong(m);break;
  case 9:Civic::lantern(m);break;
  case 10:Civic::exhibition(m);break;
  case 37:Civic::museum(m);break;
  case Site::firstLayer+Site::PlusTower:Site::media(m,quarter!=0);break;
  }
 }
 void draw(Renderer&r,int layer){
  int quarter=layer==3&&r.quality?sceneMinute(r.time)/15:0;
  if(layer==Site::firstLayer+Site::PlusTower)
   quarter=r.quality&&distance(r.cam.eye,vec3(-559,65,2015))<410;
  if(quarter!=state){
   Mesh m;build(m,layer,quarter);gpu.upload(m);state=quarter;
  }
  // Beyond a kilometre the depth buffer may round a strip and its
  // supporting wall to the same value. Use one unit of depth bias in
  // this pass only. This avoids moving the geometry off the facade.
  glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(0,-1);
  r.draw(gpu);
  glDisable(GL_POLYGON_OFFSET_FILL);
 }
};
} // namespace landmark_detail
