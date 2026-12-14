#pragma once
#include "ferry_terminal.hpp"

// On several public 3DS sheets the sea-facing end has only a flat grey
// patch in the atlas. Use the actual limits of those walls and keep the
// survey roof, painted sides and split deck footprints.
namespace landmark_detail {
struct Piers {
 static bool central(int layer){return (layer>=56&&layer<=61)||layer==63;}
 static void apron(Mesh&m,const Feature&f,int layer,bool close){
  // The DTM contains partial land samples directly beneath the deck.
  // Cover their coarse sloping margins with a dark battered base and
  // a narrow timber coping, following the original ring around the pier.
  size_t count=f.p.size();
  auto outward=[&](size_t i){
   auto p=f.p[i];
   auto a=out(unit(f.p[(i+count-1)%count]-p)),b=out(unit(p-f.p[(i+1)%count]));
   return (a+b)/max(.83f,1.f+dot(a,b));
  };
  auto a=f.p.back(),u=outward(count-1);
  float lip=layer==63?2.46f:1.52f;
  for(size_t i=0;i<count;i++){
   auto b=f.p[i],v=outward(i);
   auto l=a+u*lip+Y*.133f,h=b+v*lip+Y*.133f;
   auto lowL=at(a+u*(lip+.25f),2.01f),lowH=at(b+v*(lip+.25f),2.01f);
   auto floorL=at(a+u*6.53f,-.89f),floorH=at(b+v*6.53f,-.89f);
   float len=dist(a,b);auto r=unit(b-a),n=-out(r);
   m.quad(a,b,h,l,{0x807d73,SLAB},{0,0},{len*.34f,.45f});
   m.quad(floorH,floorL,lowL,lowH,{0x273b3e,PLAIN});
   m.quad(lowH,lowL,l,h,{0x10191b,PLAIN});
   m.quad(h-Y*.375f+n*.201f,l-Y*.375f+n*.201f,l+n*.1f,h+n*.1f,0x423e37);
   int piles=max(1,int(round(len/(close?1.13f:5.25f))));
   for(int j=0;j<piles;j++){
    float t=(j+.5f)/piles;
    auto p=mix(l,h,t),q=mix(lowL,lowH,t);
    auto side=r*(close?.238f:.37f);
    m.quad(q+side+n*.16f,q-side+n*.16f,p-side+n*.15f,p+side+n*.15f,0x263336);
    if(close){
     m.quad(p+side+n*.16f,p-side+n*.16f,p-side+n*.16f+Y*.15f,p+side+n*.16f+Y*.15f,0x5c5144);
     if(j%6==0)m.box(p-n*.34f+Y*.12f,r,.38f,.31f,.29f,{0x312f2d,METAL});
    }
   }
   a=b;u=v;
  }
 }

 static void arch(Mesh&m,vec3 p,vec3 r,float radius,bool close){
  auto n=out(r);
  int segments=close?24:10;
  auto edge=[&](int i){float t=i*PI/segments;return r*cos(t)+Y*sin(t);};
  for(int j=0;j<segments;j++){
   auto a=edge(j),b=edge(j+1);
   m.tri(p,p+a*radius,p+b*radius,{0x29413f,PLAIN,.18f});
   m.quad(p+a*radius,p+b*radius,p+b*(radius+.198f),p+a*(radius+.198f),{0xc6b994,PLAIN,.27f});
  }
  if(!close)return;
  for(int i=1;i<=5;i++){
   float y=radius*i/6,span=sqrt(max(0.f,radius*radius-y*y));
   m.rect(p+Y*y+n*.055f,r*(2*span),Y*.062f,{0x617b70,METAL,.21f});
   for(float s:{-1.f,1.f})m.rect(p+r*(s*y)+Y*(span*.5f)+n*.06f,r*.064f,Y*span,{0x86998e,METAL,.18f});
  }
  m.rect(p+Y*(radius*.5f)+n*.068f,r*.119f,Y*radius,{0xcbc4ae,PLAIN,.26f});
 }

 static void inscription(Mesh&m,vec3 p,vec3 r,float radius,float height){
  if(db.glyphs.empty())return;
  auto n=out(r);
  string title="CENTRAL PIER";
  for(int i=0;i<int(title.size());i++)if(title[i]!=' '){
   float t=(i-5.5f)*.159f;
   auto up=Y*cos(t)+r*sin(t);
   m.text(p+up*radius+n*.18f,r*cos(t)-Y*sin(t),up,height,title.substr(i,1),{0x9f2522,LABEL,.24f});
  }
 }

 static void arcade(Mesh&m,vec3 a,vec3 b,float roof,int bays,bool close,bool star){
  auto r=unit(b-a),n=out(r);
  float width=dist(a,b);
  float pitch=(roof-4.1f)/(star?3.f:2.f);
  auto centre=(a+b)*.5f;
  Paint cream(star?0xefe9d4:0xd9dad1,PLAIN,.118f),green(star?0x466654:0x536666,METAL,.13f);
  Paint dark(star?0x29423c:0x263638,PLAIN,.079f);
  auto crosspiece=[&](float h,float depth,float thick,Paint mat){
   m.rect(at(centre,h)+n*depth,r*(width+.04f),Y*thick,mat);
  };
  // Open galleries have a dark interior behind a continuous balustrade.
  m.rect(at(centre,(roof+4.04f)*.5f)+n*.093f,r*(width+.03f),Y*(roof-4.03f),dark);
  int decks=star?3:2;
  for(int j=0;j<decks;j++){
   float y=4.1f+j*pitch;
   crosspiece(y+.18f,.39f,.39f,cream);
   crosspiece(y+.78f,.21f,.82f,{0x49625c,GLASS,.11f});
   crosspiece(y+1.23f,.31f,.13f,green);
   crosspiece(y+pitch-.26f,.18f,.33f,green);
   if(close){
    for(int k=0;k<bays;k++){
     auto p=mix(a,b,(k+.5f)/bays);
     m.rect(at(p,y+pitch-.52f)+n*.28f,r*(width/bays*.49f),Y*.126f,{0xffe6aa,PLAIN,1.87f});
     for(float t:{-.247f,0.f,.247f})m.rect(at(p,y+pitch*.61f)+n*.199f+r*(width/bays*t),r*.053f,Y*(pitch*.459f),0x526653);
     m.rect(at(p,y+pitch*.61f)+n*.149f,r*(width/bays*.64f),Y*(pitch*.46f),{0x203b39,GLASS,.108f});
    }
    for(int i=1;i<bays*5;i++){
     auto p=mix(a,b,float(i)/(bays*5));
     m.rect(at(p,y+.81f)+n*.32f,r*.062f,Y*.78f,{0xa5aaa0,METAL});
    }
   }
  }
  crosspiece(roof-.06f,.34f,.49f,cream);
  crosspiece(roof-.51f,.31f,.38f,green);
  for(int j=0;j<=bays;j++){
   auto p=mix(a,b,float(j)/bays)+n*.47f;
   if(!close){m.rect(at(p,(roof+4)*.5f),r*.52f,Y*(roof-4),cream);continue;}
   if(star)m.rod(at(p,4.14f),at(p,roof-.32f),.244f,cream,7);
   else m.box(at(p,(roof+4.1f)*.5f),r,.55f,roof-4.1f,.49f,cream);
   for(int k=0;k<decks;k++){
    float y=4.1f+k*pitch;
    m.box(at(p,y+.38f),r,.76f,.72f,.7f,cream);
    m.box(at(p,y+pitch-.71f),r,.81f,.19f,.72f,cream);
   }
  }
 }

 static void gable(Mesh&m,vec3 a,vec3 b,float sill,float height,bool close,bool museum=false){
  auto r=unit(b-a),n=out(r);
  auto p=at((a+b)*.5f,sill)+n*.177f,top=p+Y*height;
  Paint light(0xe7ddc0,PLAIN,.3f),trim(0x456457,METAL,.28f);
  m.tri(at(a,sill)+n*.177f,at(b,sill)+n*.177f,top,light);
  for(auto q:{at(a,sill),at(b,sill)}){
   auto side=q+n*.23f;
   m.quad(side,top+n*.053f,top+n*.053f+Y*.26f,side+Y*.26f,trim);
  }
  m.rect(p+n*.12f,r*dist(a,b),Y*.33f,trim);
  if(museum){
   if(close&&!db.glyphs.empty()){
    m.text(p+n*.21f+Y*2.08f,r,Y,1.26f,"香港海事博物館",{0x312c29,LABEL,.16f},11.7f);
    m.text(p+n*.21f+Y*.89f,r,Y,.56f,"HONG KONG MARITIME MUSEUM",{0x312c29,LABEL,.21f},11.7f);
   }
   return;
  }
  arch(m,p+n*.11f+Y*.32f,r,height*.562f,close);
  if(close)inscription(m,p+n*.16f+Y*.278f,r,height*.688f,.611f);
 }

 static void museumWall(Mesh&m,vec3 a,vec3 b,int bays,bool close){
  auto r=unit(b-a),n=out(r);
  float span=dist(a,b);auto c=(a+b)*.5f;
  auto band=[&](float h,float thick,float offset,Paint paint){
   m.rect(at(c,h)+n*offset,r*span,Y*thick,paint);
  };
  band(9.26f,10.48f,.25f,{0x253537,GLASS,.134f});
  band(10.27f,1.32f,.35f,{0x296395,METAL,.34f});
  for(float y:{4.32f,7.56f,14.18f})band(y,.41f,.42f,{0xd7d1bb,PLAIN,.18f});
  band(13.71f,.49f,.41f,{0x385851,PLAIN,.12f});
  for(int j=0;j<=bays;j++){
   auto p=mix(a,b,float(j)/bays)+n*.53f;
   m.rect(at(p,9.2f),r*.47f,Y*10.08f,{0xe6e1d6,PLAIN,.147f});
   for(float h:{7.98f,13.18f})m.rect(at(p,h),r*.79f,Y*.35f,0xe2d9bf);
   if(j==bays||!close)continue;
   auto q=at(p+r*(span/bays*.5f),12.19f)-n*.168f;
   m.rect(q,r*(span/bays-.52f),Y*2.51f,{j%2?0x344953u:0x36474du,GLASS,.19f});
   for(float t:{-.25f,0.f,.25f})m.rect(q+n*.04f+r*(span/bays*t),r*.064f,Y*2.51f,0x243330);
   m.rect(q-Y*2.78f+n*.04f,r*(span/bays*.52f),Y*.083f,{0xffe6be,PLAIN,1.24f});
  }
 }

 static void terminal(Mesh&m,bool close){
  auto r=unit(vec3(-.924f,0,-.383f)),n=out(r);
  vec3 c(-323.65f,0,3608.1f);
  Paint stone(0xf0e7ce,PLAIN,.241f),cap(0x84775f,PLAIN,.24f);
  auto face=[&](vec3 p,float w,float y,float h,Paint mat,float d){
   m.rect(at(p,y)+n*d,r*w,Y*h,mat);
  };
  // Both side wings and the harbour-facing lunette sit outside the
  // recessed pedestrian opening. Leave the observed passage clear.
  face(c,13.33f,18.05f,4.26f,stone,.28f);
  face(c,13.49f,20.23f,.44f,cap,.37f);
  face(c,13.06f,16.76f,1.11f,cap,.4f);
  if(close&&!db.glyphs.empty())m.text(at(c,18.69f)+n*.45f,r,Y,1.13f,"中環碼頭",{0xa52f27,LABEL,.25f},8.f);
  for(float s:{-1.f,1.f}){
   auto p=c+r*(s*9.88f)+n*1.55f;
   float w=8.86f;
   face(p,w,14.31f,6.53f,stone,.58f);
   face(p,w+.27f,17.73f,.38f,cap,.74f);
   face(p,w,10.66f,.55f,cap,.73f);
   face(p,w,8.35f,3.98f,{0x1d3432,GLASS,.153f},.6f);
   face(p,1.63f,12.97f,2.77f,{0x2d3f37,PLAIN,.2f},.69f);
   arch(m,at(p,14.34f)+n*.7f,r,.815f,close);
   for(int k=-2;k<=2;k++){
    auto q=p+r*(k*2.08f);
    face(q,.247f,8.45f,4.1f,stone,.71f);
    if(k)face(q,.33f,14.32f,6.54f,{0xc7bca2,PLAIN,.24f},.73f);
   }
   if(close)face(p,w*.89f,10.246f,.087f,{0xffdb9e,PLAIN,2.04f},.91f);
  }
  // The small roof clock is recorded in the mesh, but its original
  // photographic dial occupies only a handful of texels.
  vec3 tower(-327.31f,0,3617.25f);
  face(tower,3.34f,24.78f,5.08f,stone,2.71f);
  for(float y:{22.52f,27.34f})face(tower,4.72f,y,.34f,cap,2.81f);
  for(float side:{-1.f,1.f})face(tower+r*(side*1.82f),.31f,24.9f,4.52f,cap,2.83f);
  auto dial=at(tower,24.93f)+n*2.86f;
  m.circle(dial,r*1.51f,Y*1.51f,cap,20);
  m.circle(dial+n*.05f,r*1.27f,Y*1.27f,{0xf9eac5,PLAIN,.83f},16);
 }

 static void build(Mesh&m,int layer,bool close){
  switch(layer){
  case 58:arcade(m,{-610.5f,0,3406.19f},{-631.44f,0,3400.62f},14,6,close,false);break;
  case 59:
   arcade(m,{-513.56f,0,3433.94f},{-533.06f,0,3428.38f},13.7f,6,close,false);
   ferry::terminal::gallery(m,{-537.f,0,3431.1875f},{-558.3125f,0,3501.75f},
                           4.1f,13.735f,16,ferry::terminal::Hall::Central5,close);
   ferry::terminal::gallery(m,{-531.875f,0,3503.4375f},{-511.625f,0,3438.8125f},
                           4.1f,13.735f,15,ferry::terminal::Hall::Central5,close);
   ferry::terminal::gallery(m,{-558.3125f,0,3501.75f},{-539.5f,0,3507.625f},
                           4.1f,13.735f,4,ferry::terminal::Hall::Central5,close);
   ferry::terminal::kiosk(m,{-4,21},1103121501,false,close);
   break;
  case 60:
   arcade(m,{-417.38f,0,3466.12f},{-436.62f,0,3459.56f},14,6,close,false);
   ferry::terminal::gallery(m,{-440.875f,0,3462.5f},{-463.6875f,0,3525.5f},
                           4.11f,13.965f,15,ferry::terminal::Hall::Central6,close);
   ferry::terminal::gallery(m,{-441.25f,0,3541.0625f},{-416.0625f,0,3471.25f},
                           4.11f,13.965f,17,ferry::terminal::Hall::Central6,close);
   ferry::terminal::gallery(m,{-463.6875f,0,3525.5f},{-459.5625f,0,3533.f},
                           4.11f,13.965f,2,ferry::terminal::Hall::Central6,close);
   ferry::terminal::gallery(m,{-460.0625f,0,3534.1875f},{-441.25f,0,3541.0625f},
                           4.11f,13.965f,4,ferry::terminal::Hall::Central6,close);
   break;
  case 61:{
   vec3 a(-318.75f,0,3504.94f),b(-344.62f,0,3494.38f);
   arcade(m,a,b,15.37f,4,close,true);
   arcade(m,b,{-374.69f,0,3566.75f},15.37f,10,close,true);
   arcade(m,{-349.06f,0,3577.44f},a,15.37f,10,close,true);
   arcade(m,{-374.69f,0,3566.75f},{-349.06f,0,3577.44f},15.37f,4,close,true);
   // The west flight and the upper access bridge run through the
   // gallery. Cut the actual sloping volumes out of the beams, shafts
   // and balcony skins while retaining the rest of each survey bay.
   const auto&net=walkway::network();
   vector<fitout::Passage> access;
   for(auto i:net.near({-3,22})){
    const auto&s=net.strips[i];
    if(s.id!=ferry::pier::westStair&&s.id!=250019635&&s.id!=250020840&&s.id!=250019631)continue;
    auto deck=s.footprint();
    auto&cut=access.emplace_back(deck.a,deck.b);
    cut.doorway=true;cut.limit[2]=cut.limit[3]=deck.half+.054f;
    cut.limit[4]=3.21f;cut.limit[5]=.22f;
    cut.lo-=vec3(2);cut.hi+=vec3(2);
   }
   fitout::trim(m,access);
   ferry::terminal::kiosk(m,{-3,22},1109346690,true,close);
   gable(m,a,b,15.37f,5.49f,close);break;
  }
  case 62:terminal(m,close);break;
  case 63:{
   vec3 a(-229.12f,0,3544.31f),b(-254.81f,0,3533.62f);
   museumWall(m,a,b,4,close);
   museumWall(m,b,{-284.88f,0,3605.88f},10,close);
   museumWall(m,{-259.06f,0,3616.62f},a,10,close);
   gable(m,a,b,14.34f,5.41f,close,true);break;
  }
  }
 }
};
} // namespace landmark_detail
