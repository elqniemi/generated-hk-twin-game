#pragma once
#include "ferry_plaza.hpp"

namespace ferry::arcade {
// The 3DS roof and the pedestrian survey disagree at the eaves. Use
// the measured ridge, tower and footprint and carry the eaves above
// the 13.48 m public bridge. Keep the undercroft open from end to end.
struct Hall {
 Mesh&m;bool close;
 const Paint white{0xeee9da,PLAIN,.091f},cream{0xd1c9ad,PLAIN,.095f};
 const Paint sill{0x8a8275,CONCRETE},bronze{0x434d48,METAL};
 const Paint green{0x36554b,METAL},edge{0x758176,METAL};
 const Paint glazing{0x43575c,TOWER,-4.f},light{0xffedcb,PLAIN,1.56f};
 void block(float x,float y,float z,float w,float h,float depth,Paint c){
  m.box(point(x,y,z),axis,w,h,depth,c);
 }
 void pillars(){
  columns([&](Post post){
   float x=post.x,z=post.z;
   bool wing=abs(x)>15;
   float floor=pier::plaza().sample(pier::Plaza::grid(point(x,0,z)))-.139f;
   float top=wing?16.883f:10.45f;
   if(wing&&close)m.rod(point(x,floor,z),point(x,top,z),.307f,white,10);
   else block(x,.5f*(top+floor),z,1.52f*post.halfX,top-floor,1.61f*post.halfZ,white);
   if(!close)return;
   for(float h:{.094f,.261f,.538f}){
    float width=h<.14f?2.f:h<.35f?1.87f:1.75f;
    block(x,floor+h,z,width*post.halfX,h<.35f?.176f:.381f,width*post.halfZ,sill);
   }
   for(float h:{.784f,top-floor-.265f})block(x,floor+h,z,1.78f*post.halfX,.15f,1.78f*post.halfZ,cream);
   if(wing)for(float y:{12.113f,13.63f,16.57f})
    m.tube(point(x,y-.116f,z),point(x,y+.107f,z),.36f,.455f,cream,10);
   else for(float sign:{-1.f,1.f})
    block(x+.498f*sign,(floor+top)*.5f,z,.155f,top-floor,1.405f,cream);
  });
 }
 void window(vec3 centre,vec3 r,float radius,float leg,bool main){
  auto n=out(r);
  int count=close?(main?28:12):8;
  auto p=centre+Y*leg;
  auto curve=[&](int i){float a=PI*i/count;return r*cos(a)+Y*sin(a);};
  float rim=main?.301f:.177f;
  m.rect(centre+Y*(leg*.5f),r*(radius*2),Y*leg,glazing,{0,0},{main?9.f:3.f,2});
  for(int j=0;j<count;j++){
   auto a=curve(j),b=curve(j+1);
   m.tri(p,p+a*radius,p+b*radius,{0x354447,GLASS,.09f});
   m.quad(p+n*.061f+a*radius,p+n*.061f+b*radius,
          p+n*.061f+b*(radius+rim),p+n*.061f+a*(radius+rim),cream);
   if(!close)continue;
   m.quad(p+n*.047f+a*(radius-.081f),p+n*.047f+b*(radius-.081f),
          p+n*.047f+b*radius,p+n*.047f+a*radius,bronze);
   if(main&&j%2==0)m.bar(p+n*.079f,p+n*.079f+a*(radius-.046f),.048f,.047f,bronze);
  }
  for(float sign:{-1.f,1.f}){
   auto base=centre+n*.056f+r*(sign*(radius+rim*.5f));
   m.box(base+Y*(leg*.5f),r,rim,leg,.126f,cream);
  }
  if(!close)return;
  int bars=main?10:4;
  for(int i=1;i<bars;i++){
   float x=radius*(2.f*i/bars-1);
   float h=leg+(main?0.f:sqrt(max(0.f,radius*radius-x*x)));
   m.box(centre+n*.064f+r*x+Y*(h*.5f),r,.065f,h,.057f,bronze);
  }
  for(int j=0;j<=3;j++)m.box(centre+n*.061f+Y*(leg*j/3.f),r,radius*2,.087f,.079f,bronze);
  m.box(centre+n*.075f-Y*.127f,r,radius*2+.66f,.259f,.341f,sill);
 }
 void front(float side){
  vec3 r=axis*side,n=out(r);
  auto p=[&](float x,float y,float z){return point(x,y,z*side);};
  auto course=[&](float x,float y,float z,float w,float h,float d,Paint paint){
   m.box(p(x,y,z),r,w,h,d,paint);
  };
  // Two cream side pavilions and an arched central window above
  // the public entrance. Crossing the street reveals the same clock.
  course(0,14.61f,9.335f,13.22f,11.02f,.934f,white);
  course(0,9.53f,9.29f,13.91f,1.11f,1.533f,white);
  for(float y:{8.96f,10.03f,19.92f,20.23f})
   course(0,y,9.571f,13.68f,.277f,1.201f,cream);
  window(p(0,10.441f,9.874f),r,4.379f,2.911f,true);
  for(float s:{-1.f,1.f}){
   float x=9.94f*s;
   course(x,13.26f,10.123f,9.39f,8.85f,1.47f,white);
   for(float y:{9.05f,10.14f,14.52f,17.35f,17.688f})
    course(x,y,10.779f,9.51f,.201f,.649f,cream);
   for(float dx:{-4.39f,-1.69f,1.69f,4.39f})
    course(x+dx,13.912f,10.957f,.384f,7.605f,.238f,cream);
   window(p(x,10.916f,10.981f),r,1.132f,3.349f,false);
   if(close)for(int j=-7;j<=7;j++)
    course(x+j*.599f,17.054f,11.103f,.137f,.378f,.29f,cream);
   auto upright=[&](float u,float y,float z){
    course(u,y+1.132f,z,.69f,2.276f,.692f,cream);
    course(u,y+2.274f,z,1.135f,.152f,1.145f,white);
   };
   upright(13.836f*s,17.664f,10.674f);
   upright(5.966f*s,20.144f,9.468f);
  }
  if(!close||db.glyphs.empty())return;
  Paint letters(0xa32a25,LABEL,.31f);
  m.text(p(0,19.435f,9.957f),r,Y,.965f,"中 環 碼 頭",letters,7.46f);
  string title="CENTRAL PIER";
  for(int i=0;i<int(title.size());i++)if(title[i]!=' '){
   float a=(i-5.5f)*.158f;
   auto u=Y*cos(a)+r*sin(a);
   m.text(p(0,13.289f,9.99f)+u*5.253f,r*cos(a)-Y*sin(a),u,1.097f,title.substr(i,1),letters);
  }
 }
 void tower(){
  // Retain the survey dome. Independent dials on the four clock
  // faces use the same scene minute in the live clock pass.
  block(0,20.094f,0,13.39f,.294f,20.25f,cream);
  block(0,24.073f,0,4.612f,7.756f,4.614f,white);
  for(float s:{-1.f,1.f})for(float t:{-1.f,1.f}){
   block(s*2.174f,24.017f,t*2.174f,.703f,7.611f,.703f,cream);
   block(s*2.177f,27.399f,t*2.177f,.834f,.348f,.853f,white);
  }
  for(float y:{20.535f,22.406f,27.527f,27.926f})
   block(0,y,0,5.364f,.268f,5.364f,cream);
  for(auto n:{-axis,axis,-street,street}){
   auto r=rightOf(n);
   auto p=point(0,24.93f,0)+n*2.364f;
   m.circle(p,r*1.694f,Y*1.694f,cream,close?28:12);
   m.circle(p+n*.023f,r*1.458f,Y*1.458f,bronze,close?28:12);
   m.circle(p+n*.047f,r*1.305f,Y*1.305f,{0xf9edd7,PLAIN,.743f},close?28:12);
   if(!close)continue;
   for(int j=-3;j<=3;j++)m.box(p+n*.212f+r*(j*.668f)+Y*2.321f,r,.17f,.319f,.34f,cream);
   m.box(p+n*.12f+Y*1.572f,r,.369f,.589f,.229f,white);
  }
 }
 void wing(float side){
  const float inner=14.32f,limit=65.5f;
  float x=.5f*(inner+limit)*side,w=limit-inner;
  block(x,16.849f,0,w,.171f,21.68f,white);
  for(float sense:{-1.f,1.f}){
   auto from=point(x,17.f,sense*11.024f),to=point(x,18.015f,0);
   auto span=axis*(w*.5f);
   auto a=from-span,b=from+span,c=to+span,d=to-span;
   if(sense<0){std::swap(a,b);std::swap(c,d);}
   m.quad(a,b,c,d,green);
   m.quad(a-Y*.187f,b-Y*.187f,b,a,green);
   block(x,16.778f,sense*10.91f,w+.103f,.528f,.434f,green);
   block(x,16.83f,sense*11.132f,w+.176f,.092f,.214f,edge);
   block(x,16.359f,sense*9.706f,w,.813f,.681f,cream);
   if(!close)continue;
   int count=int(ceil(w/1.04f));
   for(int j=0;j<=count;j++){
    float offset=w*(float(j)/count-.5f);
    m.bar(from+axis*offset,to+axis*offset,.036f,.059f,edge);
   }
   for(int j=0;j<7;j++){
    float bay=x+w*((j+.5f)/7.f-.5f);
    block(bay,16.681f,sense*6.11f,2.781f,.19f,.32f,edge);
    block(bay,16.57f,sense*6.11f,2.64f,.038f,.241f,light);
   }
  }
  block(x,18.032f,0,w+.142f,.119f,.41f,edge);
  for(float t:{inner,limit}){
   auto a=point(t*side,16.933f,-11.019f),b=point(t*side,16.933f,11.019f);
   m.tri(a,b,point(t*side,18.015f,0),green);
  }
 }
 void ceiling(){
  // Clear wells above the two staircases. The independent surveyed
  // strips still span the approaches and own all movement at this level.
  block(-1.39f,12.76f,0,100.95f,.794f,16.815f,white);
  for(float side:{-1.f,1.f}){
   block(0,12.793f,side*8.46f,99.9f,.912f,.282f,cream);
   block(0,13.24f,side*8.46f,99.91f,.172f,.37f,white);
   block(0,17.387f,side*6.716f,29.415f,.439f,5.96f,cream);
   block(9.822f*side,17.493f,0,9.79f,.37f,21.96f,cream);
  }
  block(0,17.14f,0,11.68f,.372f,18.48f,white);
  if(!close)return;
  for(int i=-5;i<=5;i++){
   float x=i*8.37f;
   block(x,12.288f,0,.454f,.352f,16.732f,cream);
   for(float sign:{-1.f,1.f}){
    block(x,12.032f,sign*4.97f,.28f,.135f,2.613f,edge);
    block(x,11.942f,sign*4.97f,.201f,.052f,2.488f,light);
   }
  }
  auto sign=[&](float x,float z,float side,const string&what){
   auto n=axis*side,r=rightOf(n);
   auto p=point(x,8.78f,z);
   if(side>0){
    for(float s:{-1.f,1.f})m.bar(p+r*(s*1.591f),at(p,12.36f)+r*(s*1.591f),.054f,.069f,edge);
    m.box(p,r,4.436f,.754f,.144f,green);
   }
   m.rect(p+n*.075f,r*4.34f,Y*.657f,{0x174374,PLAIN,.103f});
   if(!db.glyphs.empty())m.sign(p+n*.083f,r,4.105f,.647f,what,0xfffcf4,.821f);
   m.rect(p+n*.081f-Y*.299f,r*4.28f,Y*.033f,{0xf3cb59,PLAIN,.173f});
  };
  for(int j=-2;j<=2;j++){
   sign(j*18.f,-3.04f,1.f,"七號碼頭  尖沙咀|Pier 7     Tsim Sha Tsui");
   sign(j*18.f,-3.04f,-1.f,"八號碼頭  海事博物館|Pier 8     Maritime Museum");
  }
 }
 void build(){
  pier::plaza().draw(m,close);
  pillars();ceiling();
  for(float side:{-1.f,1.f}){wing(side);front(side);}
  tower();
 }
};
}
