#pragma once
#include "ferry_deck.hpp"
#include "mesh.hpp"

namespace ferry::vessel {
constexpr array<float,2> sides{-1.f,1.f};
constexpr int timber=132,upholstery=133,plate=134,saloonGlass=135;
inline const Paint pearl(0xe5e7df,PLAIN,.076f),white(0xfafaf2,PLAIN,.117f);
inline const Paint iron(0x454947,METAL),steel(0xa6b2b5,METAL,.03f),rubber(0x192327);
inline const Paint mahogany(0x8e4828,timber,.064f),pine(0x156145,PLAIN,.13f);
inline const Paint orange(0xf16926,PLAIN,.198f),blue(0x164981,PLAIN,.14f);
inline const Paint charcoal(0x1e333d),smoke(0x102536,GLASS,.024f);
inline const Paint window(0x173749,saloonGlass),warm(0xffe6b2,PLAIN,1.42f),cool(0xe5f5ff,PLAIN,1.32f);
inline const Paint navy(0x101f3b,PLAIN,.1f),lime(0xc3d743,PLAIN,.19f);
inline const Paint aid(0xfc6543,PLAIN,.59f),safe(0x32b58d,PLAIN,.58f);

// All geometry is made only on the first visit to a vessel and LOD. Keep
// long lines in the silhouette mesh and reserve individual fittings for
// the passenger mesh. The bridge and crew foredeck are outside walk bounds.
struct Model {
 Mesh&m;
 const Spec&v;
 int lod;
 bool star,hkk,nearby,full;
 float half,deckY,top;
 Paint hull,trim,lamp;
 Model(Mesh&mesh,const Spec&spec,int level):
  m(mesh),v(spec),lod(level),star(deck::star(v)),hkk(v.kind==Vessel::HKKF),nearby(lod>=2),full(lod>=3),
  half(.5f*v.beam),deckY(v.deck),top(v.upper),hull(star?pine:hkk?navy:blue),
  trim(star?mahogany:hkk?lime:Paint(0x338dc8,PLAIN,.19f)),lamp(star?warm:cool){}
 void box(float x,float y,float z,float w,float h,float d,Paint c){
  m.block({x,y,z},w,h,d,c);
 }
 void beam(vec3 a,vec3 b,float w,Paint c){
  if(full&&w<.072f)m.rod(a,b,w*.55f,c,6);
  else m.bar(a,b,w,w,c);
 }
 void rail(vec3 a,vec3 b,Paint c=pearl,float height=1.02f){
  if(!lod)return;
  auto span=b-a;
  m.bar(a+Y*height,b+Y*height,.07f,.076f,star?mahogany:c);
  if(!nearby)return;
  for(float t:{.33f,.665f})beam(a+Y*(height*t),b+Y*(height*t),.029f,c);
  int n=int(ceil(length(span)/1.21f));
  for(int j=0;j<=n;j++){
   auto p=a+span*(float(j)/n);
   m.bar(p,p+Y*height,.061f,.063f,c);
   if(full)m.block(p+Y*.05f,.117f,.093f,.116f,iron);
  }
 }
 void ring(vec3 p,float radius,bool life=true){
  if(!nearby)return;
  float thick=life?.066f:.11f;
  int n=full?24:12;
  auto prev=p+Y*radius;
  for(int i=1;i<=n;i++){
   float t=i*2*PI/n;
   auto next=p+(Y*cos(t)+Z*sin(t))*radius;
   Paint paint=life?((i-1)%(n/4)<n/12?white:orange):rubber;
   if(full)m.rod(prev,next,thick,paint,6);
   else m.bar(prev,next,thick*1.95f,thick*1.95f,paint);
   prev=next;
  }
 }
 void guardLine(float x,float y,float a,float b,float w,Paint c){
  box(x,y,.5f*(a+b),w,w,b-a,c);
 }
 // Interpolate neighbouring full sections to form a flared, rounded
 // bilge with the waterline in a different coating from the upper belt.
 struct Station {float z,x,y;};
 void demihull(float shift,std::initializer_list<Station> section){
  Paint bottom(star?0x772d29:hkk?0x0d1729:0x9d2519);
  auto point=[&](Station q,float side,int band){
   constexpr float flare[]={.74f,.902f,.987f,1.f};
   float y=band==0?-1.07f:band==1?.216f:band==2?q.y-.19f:q.y;
   float z=q.z*(band==0?.945f:band==1?.981f:1.f);
   return vec3(shift+side*q.x*flare[band],y,z);
  };
  auto panel=[&](Station a,Station b,float s,float t,int low,int high,Paint c){
   m.quad(point(a,s,low),point(b,t,low),point(b,t,high),point(a,s,high),c);
  };
  for(auto it=section.begin()+1;it!=section.end();it++){
   Station a=it[-1],b=*it;
   for(float s:sides){
    if(!lod)panel(a,b,s,s,0,3,hull);
    else{
     panel(a,b,s,s,0,1,bottom);
     panel(a,b,s,s,1,2,hull);
     panel(a,b,s,s,2,3,star?rubber:hull);
     if(nearby)m.bar(point(a,s,2),point(b,s,2),.156f,.138f,rubber);
    }
   }
   m.quad(point(a,-1,3),point(a,1,3),point(b,1,3),point(b,-1,3),iron);
  }
  for(Station q:{*section.begin(),*(section.end()-1)})panel(q,q,-1,1,0,3,hull);
 }
 void navigation(float x,float y,float z){
  for(float s:sides){
   Paint light(s>0?0x21ff85:0xff312c,PLAIN,2.1f);
   float size=nearby?.167f:lod?.27f:.66f;
   if(nearby)box(x*s,y-.11f,z,.314f,.102f,.426f,iron);
   box(x*s,y,z,size,size,size,light);
  }
 }
 void mast(float y,float z,float height){
  float topY=y+height;
  box(0,y+.5f*height,z,.129f,height,.154f,pearl);
  box(0,topY+.09f,z,.186f,.25f,.186f,cool);
  if(!lod)return;
  box(0,topY-.70f,z,2.3f,.095f,.129f,pearl);
  if(!nearby)return;
  box(0,topY-.39f,z,1.637f,.148f,.337f,white);
  box(0,topY-.54f,z,.213f,.249f,.231f,iron);
  for(float s:sides){
   beam({s*.813f,y,z},{0,topY-.712f,z},.047f,steel);
   box(s*.972f,topY-.588f,z,.123f,.153f,.117f,s>0?aid:cool);
   beam({s*.746f,y,z-.662f},{s*.746f,topY+.416f,z-.662f},.027f,pearl);
  }
 }
 // The two Star Ferry bridges repeat at either end. Their silhouette is
 // independent of the direction of travel. Island boats have one raised
 // wheelhouse with a forward-raked windscreen and an overhanging visor.
 void bridge(float dir,float mid,float y,float width,float depth){
  float a=mid-dir*depth*.5f,b=mid+dir*depth*.5f;
  float sill=y+.78f,eaves=y+1.97f,lip=star?.09f:.42f;
  box(0,y+.39f,mid,width,.78f,depth,star?pine:pearl);
  for(float s:sides){
   m.quad({s*width*.5f,sill,a},{s*width*.5f,sill,b},
          {s*width*.5f,eaves,b+dir*lip},{s*width*.5f,eaves,a},smoke);
   float z=s>0?b:a,over=s>0?dir*lip:0;
   m.quad({-width*.5f,sill,z},{width*.5f,sill,z},{width*.5f,eaves,z+over},{-width*.5f,eaves,z+over},smoke);
   if(!lod)continue;
   int n=star?4:8;
   for(int i=0;i<=n;i++){
    float x=width*(float(i)/n-.5f);
    m.bar({x,sill,z},{x,eaves,z+over},.078f,.087f,star?white:iron);
   }
   if(nearby)for(int j=1;j<=2;j++){
    float z1=a+dir*depth*j/3.f;
    m.bar({s*width*.5f,sill,z1},{s*width*.5f,eaves,z1+dir*lip*j/3.f},.078f,.074f,pearl);
   }
   if(nearby&&s>0){
    // Windshield wipers remain readable even at the ends of the pier.
    for(int j=-1;j<=1;j++){
     float x=j*width*.27f;
     beam({x,sill,b+dir*.049f},{x+.349f,eaves-.27f,b+dir*(.05f+lip*.778f)},.031f,iron);
    }
   }
  }
  box(0,eaves+.071f,mid+dir*lip*.5f,width+.57f,.155f,depth+lip+.46f,star?pearl:hkk?orange:trim);
  if(lod){
   box(0,eaves+.158f,mid+dir*lip*.5f,width+.398f,.039f,depth+lip+.297f,white);
   box(0,sill-.022f,b+dir*.047f,width-.211f,.06f,.078f,star?warm:cool);
  }
  if(nearby){
   // The double-ended bridge plate sits on the outside of the rail,
   // clear of its stanchions on both approaches.
   float face=star?dir*14.464f:b+dir*.029f;
   box(0,y+.394f,face,width*.61f,.476f,.058f,star?pine:pearl);
   if(full&&star)for(float t:sides){
    box(0,y+.394f+t*.204f,face+dir*.032f,width*.589f,.014f,.01f,pearl);
    for(float side:sides)
     m.circle({side*width*.282f,y+.394f+t*.142f,face+dir*.031f},X*.018f,Y*.018f,steel,6);
   }
   m.text({0,y+.41f,face+dir*.039f},-dir*X,Y,.315f,star?"STAR FERRY":hkk?"HKKF":"SUN FERRY",
          {star?0xfef5dfu:0x18365fu,LABEL,.215f},width*.58f);
  }
 }
 void starHull(){
  demihull(0,{{-16.88f,.094f,1.901f},{-16.13f,1.386f,1.85f},{-14.54f,2.705f,1.74f},
   {-12.97f,3.719f,1.604f},{-11.35f,4.267f,1.5f},{-8.f,4.3f,1.5f},{8.f,4.3f,1.5f},
   {11.35f,4.267f,1.5f},{12.97f,3.719f,1.604f},{14.54f,2.705f,1.74f},
   {16.13f,1.386f,1.85f},{16.88f,.094f,1.901f}});
  for(float d:sides){
   box(0,top-.125f,12.855f*d,6.12f,.25f,3.124f,pearl);
   bridge(d,12.76f*d,top,4.19f,2.73f);
   if(!lod)continue;
   for(float s:sides){
    rail({s*4.232f,deckY,d*11.31f},{s*2.691f,1.731f,d*14.54f});
    rail({s*2.691f,1.731f,d*14.54f},{s*.118f,1.905f,d*16.81f});
    m.bar({s*2.752f,deckY,d*13.53f},{s*2.752f,top,d*13.53f},.148f,.128f,pearl);
    if(nearby){
     rail({s*3.f,top,11.31f*d},{s*3.f,top,14.41f*d});
     box(1.32f*s,2.041f,d*14.52f,.314f,.68f,.338f,iron);
     box(1.32f*s,2.365f,d*14.52f,.42f,.095f,.425f,rubber);
    }
   }
   if(nearby)rail({-3.f,top,14.41f*d},{3.f,top,14.41f*d});
  }
  if(nearby)for(float s:sides)for(int j=-2;j<=2;j++){
   auto p=vec3(s*(half+.098f),1.275f,j*4.19f);
   beam(p+Y*.24f,p+Y*.591f-Z*.127f,.043f,iron);ring(p,.307f,false);
  }
 }
 void catHull(){
  // Parallel wave-piercing hulls with a clear tunnel between them.
  float shift=half-1.189f;
  for(float s:sides)demihull(s*shift,{{-20.f,.878f,1.976f},{-18.33f,1.164f,1.976f},
    {-11.71f,1.189f,1.976f},{8.5f,1.189f,1.976f},{13.6f,1.128f,2.019f},
    {16.76f,.875f,2.157f},{19.38f,.34f,2.24f},{20,.062f,2.27f}});
  box(0,deckY-.399f,0,2*shift,.442f,38.85f,navy);
  box(0,deckY-.086f,-17.35f,v.beam-.73f,.172f,4.16f,iron);
  box(0,deckY-.084f,16.3f,shift*2+.116f,.168f,6.18f,steel);
  for(float s:sides){
   // Bow plating rises to a circular mooring fairlead and sweeps back
   // along the forward end of the cabin. Leave the boarding doors clear.
   auto a=vec3(s*(half-.081f),deckY,13.21f),b=vec3(s*shift,deckY+.13f,19.41f);
   m.quad(a,b,b+Y*.817f,a+Y*.617f,pearl);
   rail(a+Y*.6f,b+Y*.8f,steel,.445f);
   if(!lod)continue;
   rail({s*(half-.39f),deckY,-19.34f},{s*(half-.39f),deckY,-15.27f},pearl);
   if(nearby){
    auto anchor=mix(a,b,.669f)+Y*.42f+X*(.037f*s);
    m.circle(anchor,unit(b-a)*.263f,Y*.124f,rubber,12);
    auto winch=vec3(s*2.72f,deckY,15.954f);
    m.block(winch+Y*.207f,1.01f,.425f,.881f,iron);
    m.rod(winch+Y*.578f-X*.467f,winch+Y*.578f+X*.467f,.271f,steel,12);
    m.block({s*(half-.92f),deckY+.542f,-16.064f},1.26f,1.079f,1.3f,pearl);
    for(float z:{-14.113f,-13.21f,12.78f,13.819f})
     ring({s*(half+.059f),1.819f,z},.28f,false);
   }
  }
  for(float s:sides)rail({-shift,deckY,19.34f*s},{shift,deckY,19.34f*s},pearl);
 }
 void starRoof(){
  float w=half-.076f,z=11.39f,base=top+2.406f;
  int n=nearby?14:lod?6:2;
  for(int i=0;i<n;i++){
   auto roof=[&](int j){float t=2.f*j/n-1;return vec3(t*w,base+.443f*(1-t*t),0);};
   auto a=roof(i),b=roof(i+1);
   m.quad(a-Z*z,b-Z*z,b+Z*z,a+Z*z,pearl);
   if(full)for(int j=-7;j<=7;j++){
    auto q=Z*(j*1.414f)+Y*.005f;
    m.quad(a+q-Z*.014f,b+q-Z*.014f,b+q+Z*.014f,a+q+Z*.014f,{0xb5bcb4,PLAIN,.076f});
   }
   for(float s:sides)
    m.quad(at(a,base-.077f)+Z*(s*z),at(b,base-.077f)+Z*(s*z),b+Z*(s*z),a+Z*(s*z),white);
  }
  for(float s:sides){
   guardLine(s*(w-.027f),base-.092f,-z,z,.169f,pearl);
   mast(base+.375f,s*8.371f,3.013f);
   if(!lod)continue;
   beam({0,base+3.46f,s*8.371f},{0,base+4.831f,0},.034f,iron);
   beam({0,base+3.46f,s*8.371f},{0,base-.29f,s*13.844f},.033f,iron);
   box(s*2.942f,base+.337f,0,.897f,.211f,13.928f,pearl);
   if(nearby)for(int j=-4;j<=4;j++)
    box(s*2.942f,base+.521f,j*1.519f,.772f,.168f,1.42f,white);
  }
  if(lod){
   m.tube({0,base+.448f,0},{0,base+3.044f,0},1.102f,.996f,charcoal,nearby?24:12);
   m.tube({0,base+2.913f,0},{0,base+3.119f,0},1.068f,1.068f,rubber,nearby?24:12);
   if(!full)for(float s:sides){
    vec3 c={s*1.082f,base+1.661f,0};
    auto tip=[&](int i){return c+(Z*sin(i*PI*.2f)+Y*cos(i*PI*.2f))*(i%2?.283f:.673f);};
    for(int i=0;i<10;i++)m.tri(c,tip(i),tip(i+1),white);
   }
  }else box(0,base+1.716f,0,1.968f,2.827f,1.982f,charcoal);
  mast(base+3.1f,0,1.714f);
  navigation(w,base+.1f,0);
 }
 void catRoof(){
  float w=deck::sideWall(v,true),eaves=top+2.54f;
  float front=12.27f,back=deck::afterCabin(v);
  box(0,eaves-.102f,(front+back)*.5f,2*w+.098f,.204f,front-back,pearl);
  bridge(1,9.636f,eaves,v.beam-.94f,4.758f);
  navigation(w+.12f,eaves+1.915f,11.962f);
  mast(eaves+2.101f,8.514f,3.712f);
  // A rounded bonnet falls away from the wheelhouse. Its base and
  // coloured belt close against the same inclined bow sheer.
  const float tip=hkk?16.018f:15.842f,start=deck::end(v,true);
  auto crown=[&](float z,float s){
   float t=max(0.f,(z-front)/(tip-front));
   float width=w+.026f-.32f*t*t;
   return vec3(s*width,eaves-2.424f*t*(.373f+.627f*t),z);
  };
  auto sill=[&](float z,float s){
   return at(crown(z,s),top-.023f-.234f*max(0.f,z-front));
  };
  auto belt=[&](float z,float s){
   float t=clamp((z-start)/(tip-start),0.f,1.f);
   float y=hkk?top+.581f-1.159f*t*t:eaves-.148f-2.398f*t*(.28f+.72f*t);
   return at(crown(z,s),y)+X*(s*.031f);
  };
  for(float s:sides){
   auto base=sill(tip,s);
   int n=nearby?10:lod?5:1;
   for(int j=0;j<=n;j++){
    float a=j==0?start:mix(front,tip,(j-1.f)/n);
    float b=mix(front,tip,float(j)/n);
    auto ca=crown(a,s),cb=crown(b,s);
    m.quad(sill(a,s),sill(b,s),cb,ca,pearl);
    if(j&&s>0)m.quad(crown(a,-1),ca,cb,crown(b,-1),white);
    if(!lod)continue;
    float thickness=hkk?.306f:.163f;
    m.quad(belt(a,s)-Y*thickness,belt(b,s)-Y*thickness,belt(b,s),belt(a,s),trim);
    if(hkk){
     auto glassTop=[&](float z){
      float t=(z-start)/(tip-start);
      auto c=crown(z,s)+X*(s*.033f);
      return at(c,min(c.y-.046f,top+2.168f-t*(.44f+1.82f*t)));
     };
     m.quad(belt(a,s)+Y*.037f,belt(b,s)+Y*.037f,glassTop(b),glassTop(a),charcoal);
    }
   }
   auto b=vec3(s*(half-1.189f),deckY+1.123f,19.41f);
   auto a=sill(front,s);
   m.quad(a-Y*.224f,base-Y*.224f,base,a,white);
   m.quad(base-Y*.224f,b-Y*.157f,b,base,white);
   if(!lod)continue;
   guardLine(s*w,eaves-.033f,back,front,.101f,hkk?navy:trim);
   if(hkk){
    float size=start-back;
    box(s*(w+.084f),top+.421f,(start+back)*.5f,.054f,.312f,size,trim);
   }
   if(nearby){
    if(!hkk)m.text({s*(w+.077f),top+.713f,10.483f},s*Z,Y,.561f,"新明珠",
                   {0x143968,LABEL,.19f},3.343f);
    m.text({s*(half+.014f),1.324f,10.3f},s*Z,Y,.307f,hkk?"HKKF":"SUN FERRY",
           {0xf6f8ee,LABEL,.266f},2.5f);
    for(int i=0;i<4;i++){
     float z=-13.92f+i*.91f;
     m.rod({s*(w-.782f),top-.311f,z},{s*(w+.073f),top-.311f,z},.318f,pearl,10);
    }
    for(int j=0;j<7;j++){
     float y=.255f+j*.124f;
     box(s*(half-.108f+y*.068f),y,6.42f,.036f,.029f,j%2?.1f:.161f,pearl);
    }
    if(full){
     // Wind several turns of dock line around each mooring winch.
     auto p=vec3(s*2.708f,deckY+.597f,15.954f);
     for(int j=-4;j<=4;j++){
      float x=(.078f*j);
      m.rod(p+X*(x-.027f),p+X*(x+.027f),.28f,{0xb7af93,PLAIN,.119f},8);
     }
     m.rod(p-X*.473f,p-X*.438f,.325f,trim,10);
     m.rod(p+X*.438f,p+X*.473f,.325f,trim,10);
    }
   }
  }
  m.quad(sill(tip,-1),sill(tip,1),crown(tip,1),crown(tip,-1),pearl);
  if(!lod)return;
  // Photovoltaic panels on the Sun Ferry class. HKK's hybrid carries
  // a smaller service array, split around the central roof ventilators.
  for(float s:sides){
   float width=hkk?1.019f:4.004f;
   box(s*2.285f,eaves+.063f,-1.288f,width,.112f,14.774f,navy);
   if(nearby){
    for(int i=0;i<=9;i++)
     box(s*2.285f,eaves+.127f,-8.664f+1.639f*i,width,.026f,.055f,steel);
    int edges=hkk?1:2;
    for(int i=-edges;i<=edges;i++)
     box(s*2.285f+i*width/(2*edges),eaves+.127f,-1.288f,.048f,.028f,14.779f,pearl);
   }
   if(nearby)m.tube({s*2.516f,eaves+2.13f,8.134f},{s*2.516f,eaves+2.69f,8.134f},.366f,.3f,white,12);
  }
 }
};
} // ferry::vessel
