#pragma once
#include "macchina_car_body.hpp"
#include "macchina_car_marks.hpp"

namespace macchina::car_detail {

// Heights are measured up from the black neck gasket. Front reach, rear
// reach and transverse radius change independently to give the chin its
// projecting, slightly squared-off contour without flattening the crown.
struct DisplayHelmet {
 static constexpr float centreOffset=.00349f; // accounts for the projecting visor bead
 const Paint yellow=enamel(0xffbf22,.196f),gold=enamel(0xe4a324,.222f),
             green=enamel(0x00654e),navy=enamel(0x11172b),trim=rubber(0x121215);
 static vec3 shellPoint(float a,float y,float lift=0){
  static constexpr vec4 shell[]={
   {0,.152f,.136f,.12f},{.006f,.157f,.143f,.125f},{.014f,.161f,.148f,.13f},
   {.037f,.166f,.157f,.135f},{.062f,.171f,.166f,.141f},{.086f,.174f,.171f,.145f},
   {.11f,.17f,.174f,.147f},{.145f,.156f,.175f,.148f},{.18f,.146f,.169f,.145f},
   {.2f,.142f,.161f,.139f},{.218f,.134f,.151f,.131f},{.24f,.121f,.139f,.119f},
   {.263f,.099f,.119f,.097f},{.28f,.071f,.092f,.073f},{.291f,.044f,.067f,.051f},
   {.297f,.021f,.043f,.03f},{.299f,.006f,.028f,.017f},{.30f,-.011f,.011f,0}
  };
  vec3 r=station(shell,y);
  float q=.82f+.18f*smoothstep(.082f,.234f,y);
  auto bend=[&](float v){return copysign(pow(abs(v),q),v);};
  float x=.5f*(r.y-r.x)-(.5f*(r.x+r.y)+lift)*bend(cos(a));
  return {x+centreOffset,y,(r.z+lift)*bend(sin(a))};
 }
 static u32 shellNormal(float a,float y){
  vec3 u=shellPoint(a+.002f,y)-shellPoint(a-.002f,y);
  vec3 v=shellPoint(a,y+.00028f)-shellPoint(a,y-.00028f);
  return packSnorm4x8(vec4(normal(cross(u,v)),0));
 }
 void casing(Mesh&m)const{
  auto band=[&](Paint p,const vector<float>&levels){
   size_t start=m.v.size();
   patch(m,56,int(levels.size())-1,p,[&](int i,int j){return shellPoint(turn*i/56,levels[j]);},
         true,false,{.96f,levels.back()-levels.front()});
   // The green, gold and navy paint bands form one continuous shell.
   // Their two copies of each boundary need the same reflection normal.
   for(size_t j=0;j<levels.size();j++)for(int i=0;i<=56;i++)
    m.v[start+57*j+i].normal=shellNormal(turn*i/56,levels[j]);
  };
  band(trim,{0,.005f,.011f,.015f});
  band(gold,{.015f,.019f});
  band(yellow,{.019f,.035f,.055f,.077f,.087f});
  band(gold,{.087f,.09f});
  band(navy,{.09f,.099f,.11f,.116f});
  band(yellow,{.116f,.134f,.154f});
  band(green,{.154f,.163f,.177f,.192f});
  band(white,{.192f,.195f});
  band(yellow,{.195f,.207f,.219f,.231f,.242f,.253f,.263f,.272f,.28f,.286f,.291f,.295f,.297f,.299f});
  // Rolled bead on the face of the lower black seal.
  patch(m,56,4,trim,[&](int i,int j){
   float t=PI*j/4;
   return shellPoint(turn*i/56,.0085f-.004f*cos(t),.0018f*sin(t));
  },true);
  u32 crown=m.v.size();
  m.vertex({.011f+centreOffset,.30f,0},Y,vec2(.5f),yellow);
  for(int j=0;j<56;j++){
   float t=turn*j/56;
   auto p=shellPoint(t,.299f);
   auto n=normal(vec3(-.122f*cos(t),1,.122f*sin(t)));
   m.vertex(p,n,{.5f+.5f*cos(t),.5f+.5f*sin(t)},yellow);
   m.idx.insert(m.idx.end(),{crown,crown+u32(j+1),crown+u32((j+1)%56+1)});
  }
  // The rolled lower lip bears on the plinth. The foam liner turns up
  // inside it to leave a recessed oval opening beneath the chin bar.
  constexpr vec2 edge[]={{0,0},{.006f,0},{.009f,.0015f},{.012f,.004f},
                         {.023f,.005f},{.031f,.009f},{.037f,.021f},{.037f,.046f}};
  auto lining=[&](int i,int j){
   float t=turn*i/56;
   vec3 p=shellPoint(t,0,-edge[j].x);
   p.x+=.016f*smoothstep(.009f,.037f,edge[j].x)*(1.f+cos(t));
   return p+Y*edge[j].y;
  };
  patch(m,56,3,trim,lining,true);
  patch(m,56,4,rubber(0x28272a),[&](int i,int j){return lining(i,j+3);},true);
  for(int j=0;j<56;j++)m.tri(lining(j+1,7),lining(j,7),.046f*Y,0x0d0b0c);
  m.pane({0,.0007f,0},X*.35f,-Z*.298f,shadow);
 }
 // In front the shield rakes back towards the brow. At each temple it
 // narrows to a pivot tab and stands proud of the two painted stripes.
 static vec3 shield(float a,float v,float lift=0){
  float t=abs(a),s=smoothstep(.66f,1.76f,t);
  float y=mix(.098f+.043f*s*s,.201f-.022f*s,v);
  float outward=.0052f+.004f*sin(v*PI)+.0023f*(1.f-s);
  return shellPoint(a,y,lift+outward);
 }
 void visor(Mesh&m)const{
  auto section=[&](float lo,float hi,int steps,Paint p,float lift=0){
   size_t start=m.v.size();
   patch(m,36,steps,p,[&](int i,int j){
    float v=mix(lo,hi,float(j)/steps);
    float a=(i-18)/18.f*(1.696f+.088f*sin(v*PI));
    return shield(a,v,lift);
   },false,false,{.535f,.1f*(hi-lo)});
   for(int j=0;j<=steps;j++)for(int i=0;i<=36;i++){
    float v=mix(lo,hi,float(j)/steps);
    float a=(i-18)/18.f*(1.696f+.088f*sin(v*PI));
    vec3 u=shield(a+.002f,v)-shield(a-.002f,v);
    vec3 w=shield(a,v+.002f)-shield(a,v-.002f);
    m.v[start+37*j+i].normal=packSnorm4x8(vec4(normal(cross(u,w)),0));
   }
  };
  section(-.041f,.029f,2,trim);
  section(.029f,.051f,1,steel);
  section(.051f,.763f,8,enamel(0x111722,.111f));
  section(.763f,.975f,3,navy);
  section(.975f,1.031f,2,trim);
  for(float v:{-.041f,1.031f})patch(m,36,1,trim,[&](int i,int j){
   float a=(i-18)/18.f*(1.696f+.088f*sin(v*PI));
   vec3 p=shield(a,v);
   return j?p:shellPoint(a,p.y,-.002f);
  });
  // A small bullnose on each gasket catches the overhead light above
  // and below the smoked shield. The taper follows the pivot tabs.
  for(float v:{-.004f,1.002f})patch(m,36,4,trim,[&](int i,int j){
   float t=PI*j/4,w=v-.028f*cos(t);
   float a=(i-18)/18.f*(1.696f+.088f*sin(w*PI));
   return shield(a,w,.0019f*sin(t));
  });
  auto brow=[](float x,float v){return shield(x/.153f,v,.0019f);};
  label(m,brow,0,.8f,.235f,.139f,"KENWOOD",0xf4f0e2,0,3,2);
  for(float s:{-1.f,1.f}){
   // Fold the wing of the shield back into the shell around the pivot.
   patch(m,16,2,trim,[&](int i,int j){
    float v=mix(-.041f,1.031f,i/16.f);
    float a=s*(1.696f+.088f*sin(v*PI));
    vec3 point=shield(a,v);
    return mix(point,shellPoint(a,point.y,-.002f),.5f*j);
   });
   vec3 axis=Z*s;
   vec3 hinge=shield(1.603f*s,.48f,.001f);
   auto washer=[&](vec3 p,float r,Paint paint){
    m.rod(p-axis*.004f,p,r,paint,16);stud(m,p,axis,r,paint,16);
   };
   washer(hinge,.018f,trim);washer(hinge+axis*.0013f,.0135f,steel);
   washer(hinge+axis*.0024f,.0103f,alloy);stud(m,hinge+axis*.0032f,axis,.0052f,steel,6);
   m.rect(hinge+axis*.0039f,X*.0062f,Y*.0016f,ink);
   for(int k=0;k<6;k++){
    float t=turn*k/6;
    auto q=hinge+axis*.0027f+.008f*(X*cos(t)+Y*sin(t));
    stud(m,q,axis,.00082f,steel,5);
   }
   vec3 bolt=shield(.986f*s,.768f,.0028f);
   vec3 n=unit(-.64f*X+s*Z);
   m.rod(bolt-n*.004f,bolt,.0095f,steel,12);
   stud(m,bolt,n,.0095f,{0xc88d48,METAL},12);
   stud(m,bolt+n*.001f,n,.0061f,{0xefbd76,METAL},12);
   stud(m,bolt+n*.0015f,n,.0026f,steel,6);
   // Stacked tear-off tabs below the silver pivot.
   for(int j=0;j<3;j++){
    float a=(1.34f-.058f*j)*s;
    vec3 q=shield(a,.281f,.0018f);
    m.rect(q,X*.004f,vec3(-.003f,.009f,0),{0x464a4d,METAL});
   }
  }
 }
 static Map wrap(float a,float sign,float lift,float radius=.151f){
  return [=](float x,float y){return shellPoint(a+sign*x/radius,y,lift);};
 }
 void decals(Mesh&m)const{
  // Sponsor strip with the small three-part rosette above or beside it.
  auto national=[&](float a,float sign,float width,float y,bool above){
   auto base=wrap(a,sign,.0012f);
   auto top=wrap(a,sign,.0022f);
   float h=above?.021f:.026f;
   strip(m,base,ink,-width*.5f,y,width*.5f,y+h,16);
   label(m,top,0,y+.004f,width*.864f,h-.008f,"NACIONAL",0xfffaeb,.109f,2,2);
   Map flower=scaleMap(base,above?0:width*.61f,above?y+h+.012f:y+.5f*h,.017f,.012f);
   for(int i=0;i<3;i++)
    arc(m,flower,ink,{0,0},{1,1},{.316f,.31f},i*turn/3+.072f,(i+1)*turn/3-.13f,7);
  };
  national(0,1,.195f,.043f,false);
  for(float s:{-1.f,1.f}){
   national(s*1.682f,1,.146f,.201f,true);
   auto base=wrap(s*1.133f,1,.0013f),top=wrap(s*1.133f,1,.0024f);
   strip(m,base,white,-.035f,.035f,.035f,.067f,9);
   label(m,top,0,.046f,.059f,.017f,"BOSS",0x18181a,0,2,2);
   label(m,top,0,.038f,.049f,.0046f,"HUGO BOSS");
   if(s<0){
    auto f=scaleMap(wrap(-.792f,1,.0014f),0,.056f,.015f,.012f);
    for(int k=0;k<3;k++)arc(m,f,ink,{0,0},{1,1},{.32f,.31f},k*turn/3+.072f,(k+1)*turn/3-.13f,7);
   }
  }
  // White forehead field and the red chevron curve over the dome.
  for(int s:{-1,1}){
   auto patchColour=[&](bool upper){
    size_t start=m.v.size();
    patch(m,14,7,upper?red:white,[&](int i,int j){
     float t=i/14.f,mid=.262f-.028f*t;
     float y=upper?mix(mid,.278f,j/7.f):mix(.215f,mid,j/7.f);
     return shellPoint(.875f*s*t,y,.0016f);
    });
    for(int j=0;j<=7;j++)for(int i=0;i<=14;i++){
     Vertex&v=m.v[start+j*15+i];
     v.normal=shellNormal(.875f*s*i/14,v.pos.y);
    }
   };
   patchColour(false);patchColour(true);
  }
 }
 void build(Mesh&m)const{casing(m);visor(m);decals(m);}
};
} // namespace macchina::car_detail
