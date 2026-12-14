#pragma once
#include "mesh.hpp"

namespace ferry::terminal {
// Long passenger galleries face the ship and the boarding walk. The
// underlying landmark photographs are only a few texels high here.
// Keep the original plans, doors, roof silhouettes and waterline.
enum class Hall { Central5, Central6, Kowloon, Cheung, Peng };

inline void gallery(Mesh&m,vec3 a,vec3 b,float base,float roof,int bays,Hall hall,bool close){
 auto r=unit(b-a),n=out(r);
 float span=dist(a,b),bay=span/bays;
 bool star=hall==Hall::Kowloon,island=hall==Hall::Cheung||hall==Hall::Peng;
 bool sun=hall==Hall::Central5||hall==Hall::Cheung;
 int floors=island||star?1:2;
 float pitch=(roof-base)/floors;
 Paint frame(star?0x44655bu:sun?0x41586bu:0x36616au,METAL);
 Paint accent(star?0xe8dfbfu:sun?0xd4a164u:0x9eb574u,PLAIN,.063f);
 Paint ceramic(star?0xd8d6c6u:island?0xbbcbc5u:0xd9dcd4u,MOSAIC);
 Paint coping(0x929e9d,METAL),joint(0x343a3b),steel(0xb7bbb4,METAL);
 Paint column(star?0xe2dfccu:island?0xc0c7c1u:0xd4d8d6u,CONCRETE);
 // A zero-depth probe reflects the open harbour. The inferred street
 // fallback would mirror a row of flats across the water. Retain the
 // 5/64 spandrel fraction in the existing curtain wall encoding.
 Paint glazing(star?0x497268u:island?0x4c6a69u:0x59707du,TOWER,-5.f);
 auto point=[&](float x,float y,float depth){return at(a+r*x+n*depth,y);};
 auto beam=[&](float y,float h,float depth,float w,Paint paint){
  m.box(point(span*.5f,y,depth),r,span,h,w,paint);
 };
 // Low continuous sill and recessed fascia. Stone thresholds project
 // just over the dark timber of the existing quay, never over the walk.
 m.rect(point(span*.5f,(roof+base)*.5f,.046f),r*span,Y*(roof-base),ceramic,{0,0},{span*.69f,(roof-base)*.69f});
 beam(base+.129f,.242f,.109f,.147f,frame);
 if(star){
  m.rect(point(span*.5f,base-.68f,.067f),r*span,Y*1.39f,frame);
  beam(base-.062f,.108f,.136f,.139f,coping);
 }
 beam(roof-.24f,.37f,.094f,.173f,column);
 beam(roof-.097f,.116f,.156f,.218f,coping);
 if(island){
  m.rect(point(span*.5f,base*.5f-.25f,.052f),r*span,Y*(base+.5f),
         {0x65665d,CONCRETE},{0,0},{span*.34f,1.35f});
  beam(base-.337f,.311f,.103f,.162f,{0x3e4543,METAL});
  beam(.63f,.78f,.094f,.14f,0x354543);
  if(close)for(int k=0;k<bays;k++){
   float x=(k+.5f)*bay;
   if(db.ground(point(x,0,.25f))>2.66f)continue;
   m.box(point(x,base*.5f+.149f,.167f),r,.278f,base-.17f,.232f,0x282e2e);
  }
 }
 for(int j=0;j<floors;j++){
  float floor=base+j*pitch;
  float sill=floor+(star?.86f:island?1.18f:.79f);
  float head=floor+pitch-(star?.89f:island?.82f:.951f);
  float h=head-sill,mid=.5f*(head+sill);
  int panes=star?2:island?4:3;
  float inset=star?.194f:island?.268f:.178f;
  float opening=bay-2*inset;
  beam(sill-.118f,.145f,.11f,.175f,frame);
  beam(head+.119f,.207f,.105f,.174f,column);
  beam(head+.057f,.074f,.199f,.054f,accent);
  if(close){
   beam(sill-.015f,.074f,.189f,.16f,coping);
   beam(head-.023f,.057f,.146f,.117f,frame);
  }
  for(int k=0;k<bays;k++){
   float x=(k+.5f)*bay;
   bool vent=island&&k%6==1;
   m.rect(point(x,mid,.062f),r*(opening+.091f),Y*(h+.116f),joint);
   if(!vent){
    // Use the renderer's bay reflections and lighting with a continuous
    // phase across the wall, then add a real reveal around each bay.
    auto uv=vec2(k*panes+7,j+11);
    m.rect(point(x,mid,.071f),r*opening,Y*h,glazing,uv,uv+vec2(panes,1));
   }
   if(!close)continue;
   for(float sign:{-1.f,1.f}){
    float side=x+sign*(opening*.5f+.026f);
    m.box(point(side,mid,.117f),r,.067f,h+.065f,.119f,frame);
   }
   if(vent){
    int blades=max(2,int(round(h/.152f)));
    for(int i=0;i<blades;i++){
     auto p=point(x,sill+(i+.5f)*h/blades,.143f);
     m.box3(p,r*opening,Y*.07f+n*.094f,n*.027f-Y*.037f,coping);
    }
    continue;
   }
   for(int i=1;i<panes;i++)
    m.box(point(x+opening*(float(i)/panes-.5f),mid,.124f),r,.049f,h,.084f,frame);
   float transom=head-h*(star?.27f:.225f);
   m.box(point(x,transom,.126f),r,opening,.061f,.09f,frame);
   if(!star){
    m.box(point(x,head+.21f,.256f),r,opening,.137f,.221f,coping);
    m.box(point(x,head+.134f,.279f),r,opening*.67f,.025f,.126f,{0xffeac3,PLAIN,1.42f});
   }
   if(island){
    m.box(point(x,sill-.407f,.113f),r,opening,.143f,.09f,frame);
    for(float side:{-.476f,.476f})
     m.box(point(x+side*opening,sill-.403f,.163f),r,.055f,.205f,.046f,steel);
   }
  }
 }
 if(!close)return;
 for(int k=0;k<=bays;k++){
  float x=clamp(k*bay,.128f,span-.128f);
  float mid=(roof+base)*.5f,h=roof-base-.27f;
  m.box(point(x,mid,.108f),r,star?.187f:.236f,h,.182f,column);
  m.box(point(x,base+.43f,.123f),r,.292f,.756f,.227f,ceramic);
  if(k>0&&k<bays&&k%5==2){
   m.rod(point(x,base+.27f,.274f),point(x,roof-.27f,.274f),.059f,coping,7);
   for(float y=base+.43f;y<roof-.09f;y+=1.718f)
    m.box(point(x,y,.254f),r,.159f,.074f,.119f,steel);
  }
 }
}

// The channel walls are measured separately on either side of the
// clipped Kowloon passage. Leave the narrow, oblique entry faces clear.
inline void kowloon(Mesh&m,bool close){
 auto side=[&](vec2 a,vec2 b,int bays){
  gallery(m,xyz(a),xyz(b),3.7f,9.685f,bays,Hall::Kowloon,close);
 };
 side({401.375f,2766.625f},{390.875f,2753.8125f},8);
 side({403.5f,2769.25f},{401.375f,2766.625f},2);
 side({411.f,2772.1875f},{407.6875f,2771.125f},2);
 side({421.5f,2784.875f},{411.f,2772.1875f},8);
 side({358.875f,2822.0625f},{370.5625f,2806.9375f},9);
 side({370.5625f,2806.9375f},{390.8125f,2780.9375f},16);
 side({390.8125f,2780.9375f},{396.8125f,2777.65625f},3);
 side({401.25f,2779.539f},{405.3125f,2784.5f},3);
 side({405.3125f,2784.5f},{424.5625f,2808.0625f},14);
}

// Two octagonal service structures sit beside the landings. Keep their
// registered outlines and roof levels. The tiles, louvres and information
// panels stay on the wall so no sign support takes up walking space.
inline void kiosk(Mesh&m,Key source,u32 id,bool star,bool close){
 for(auto&f:db.blocks.load(source)){
  if(f.id!=id||f.p.size()!=8)continue;
  vec3 centre(0);
  for(auto p:f.p)centre+=horiz(p)/8.f;
  Paint trim(star?0x2d594bu:0x264967u,METAL),sill(0x929794,METAL);
  Paint wall(star?0xd4dacau:0xc2cecbu,MOSAIC),cream(0xe4ddca,PLAIN);
  auto a=horiz(f.p.back());
  for(auto corner:f.p){
   auto b=horiz(corner);
   auto d=unit(b-a),p=(a+b)*.5f;
   if(dot(out(d),p-centre)<0)d=-d;
   auto n=out(d);float w=dist(a,b);
   auto atWall=[&](float h,float forward){return at(p,h)+n*forward;};
   auto beam=[&](float h,float thickness,float depth,Paint c){
    m.box(atWall(h,depth*.5f),d,w+depth*.75f,thickness,depth,c);
   };
   m.rect(atWall((f.a+f.b)*.5f,.033f),d*(w+.04f),Y*(f.b-f.a),wall,{0,0},{w*.68f,(f.b-f.a)*.68f});
   beam(f.a+.32f,.647f,.071f,trim);
   beam(f.b-.159f,.277f,.094f,trim);
   beam(f.b-.025f,.076f,.135f,sill);
   if(close){
    beam(f.a+.664f,.047f,.086f,sill);
    beam(f.b-.577f,.105f,.083f,trim);
    m.rect(atWall(f.b-.406f,.054f),d*w,Y*.219f,0x293535);
    for(int i=0;i<3;i++)beam(f.b-.346f-.063f*i,.026f,.087f,sill);
    if(w>1.39f){
     auto c=atWall(f.b-1.42f,.07f);
     m.box(c,d,w-.161f,1.11f,.064f,trim);
     m.rect(c+n*.037f-Y*.498f,d*(w-.242f),Y*.035f,cream);
     if(!db.glyphs.empty())m.sign(c+n*.044f+Y*.023f,d,w-.291f,.91f,
          star?"七號碼頭|Pier 7":"五號碼頭|Pier 5",0xfffae7,.79f);
    }
   }
   a=b;
  }
 }
}
inline void cheungChau(Mesh&m,bool close){
 gallery(m,{-14019.15f,0,12201.68f},{-14079.06f,0,12210.16f},3.7f,9.18f,13,Hall::Cheung,close);
}
inline void pengChau(Mesh&m,bool close){
 auto corner=vec3(-13107.33f,0,3811.17f);
 gallery(m,corner,{-13113.97f,0,3792.f},3.7f,8.38f,5,Hall::Peng,close);
 gallery(m,{-13152.91f,0,3825.42f},corner,3.7f,8.38f,11,Hall::Peng,close);
}
}
