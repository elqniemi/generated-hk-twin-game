#pragma once
#include "metro.hpp"
#include "ultra_street_shapes.hpp"

namespace ultra_street {
struct Food:Bench {
 using Bench::Bench;
 // The original sloped face runs from the crate lip to the shelf above.
 // Only the lowest tier projects beyond the jamb. Keep it inside the
 // original footprint and below the top of the existing middle tray.
 void fruit(float width,RNG& rng)const{
  int bins=clamp(int(round(width/.58f)),2,5);
  float pitch=(width-.035f)/bins;
  vec3 up=unit(Y*.323f+n*.211f),slope=Y*.211f-n*.323f;
  constexpr u32 skin[]={0xeb7720,0xb51823,0xe3bd5a,0x8db43b,0xf1a42a};
  constexpr const char* names[]={"甜橙","紅蘋果","雪梨","青蘋果","蜜柑"};
  int first=rng.i(5);
  for(int k=0;k<3;k++)for(int j=0;j<bins;j++){
   int kind=(first+j+2*k)%5;
   float x=(j+.5f-.5f*bins)*pitch,y=.55f+k*.263f,z=.38f-k*.29f;
   auto deck=at(x,y+.139f,z-.109f);
   int count=clamp(int(pitch/.122f),3,4);
   float spacing=(pitch-.046f)/count;
   float radius=min(.062f,spacing*.484f);
   Paint liner(kind%2?0x50633c:0x705238,PLASTER);
   m.rect(deck+up*.004f,r*(pitch-.028f),slope,liner,{0,0},{.22f,.13f});
   for(int row=0;row<2;row++)for(int i=0;i<count;i++){
    float u=spacing*(i-.5f*(count-1)+rng.range(-.082f,.082f));
    float off=(row?.183f:-.153f)+rng.range(-.045f,.045f);
    float rad=radius*rng.range(.91f,1.04f);
    float h=rad*(kind==2?1.19f:kind==4?.84f:.98f);
    vec3 foot=deck+r*u+slope*off;
    m.pane(foot+up*.008f,r*(rad*2.39f),slope*(rad*5.7f),{0x1e130a,SHADOW});
    vec3 c=foot+up*(h*.89f);
    vec3 axis=unit(up+r*rng.range(-.27f,.27f));
    vec3 tint=rgb(skin[kind])*rng.range(.81f,1.15f);
    float neck=kind==2?.59f:.831f;
    // Pears narrow at the neck. Apples have a recessed stem socket.
    bool apple=kind==1||kind==3;
    turn(c,axis,(row||k==2)?7:8,{{-h,0,tint*.47f},{-h*.59f,rad*.79f,tint*.68f},
         {h*.051f,rad,tint},{h*.656f,rad*neck,tint*1.11f},{h*(apple?.78f:1.f),0,tint*(apple?.53f:1.04f)}});
    if(apple||(i+j+row)%3==0){
     vec3 bud=c+axis*(h*.87f),tip=bud+r*rad*.98f+up*.026f;
     m.bar(bud-axis*.013f,bud+axis*.017f,.006f,.006f,0x4c3922);
     if((i+row)%2==0){
      vec3 crease=mix(bud,tip,.45f)+Y*.009f;
      m.tri(bud,crease+n*.018f,tip,0x48722b);
      m.tri(bud,tip,crease-n*.013f,0x719239);
     }
    }
   }
   // Plastic crate returns, lifting slots and clipped red price slips.
   for(float s:{-.5f,.5f})m.box3(deck+r*(pitch-.027f)*s,r*.013f,up*.052f,slope,0x51694a);
   face(x,y-.05f,z+.038f,.143f,.026f,0x292a21);
   for(float s:{-.38f,-.27f,.27f,.38f})box(x+s*pitch,y-.049f,z+.04f,.011f,.121f,.016f,0x7d8263);
   if(k&&(j+k)%2==0){
    float px=x+rng.range(-.08f,.08f)*pitch;
    box(px,y+.111f,z+.052f,.012f,.167f,.013f,chrome);
    box(px,y+.188f,z+.064f,.232f,.158f,.012f,0x9d221a);
    face(px,y+.161f,z+.072f,.219f,.091f,0xffdb75);
    label(px,y+.236f,z+.075f,.202f,.055f,names[kind],0xfff0cc);
    label(px,y+.16f,z+.077f,.197f,.087f,"$"+to_string(10+2*rng.i(9)),0x961811);
    box(px,y+.266f,z+.074f,.041f,.023f,.019f,0x282f30);
   }
  }
 }
 // Two offset hands of bananas clipped to a ceiling rail. Bend each tapered
 // fruit away from the crown and rotate its normals along the same curve.
 void bananas(float width,float ceiling,RNG& rng)const{
  if(width<1.38f||width>2.02f)return;
  float x=width*(rng.yes(.5f)?-.301f:.301f);
  float y=min(1.909f,ceiling-.365f);
  vec3 crown=at(x,y,-.398f);
  m.bar(crown+Y*.071f,at(x,ceiling-.059f,-.398f),.009f,.009f,chrome);
  m.rod(crown-Y*.097f,crown+Y*.082f,.018f,0x646121,7);
  m.rod(crown+Y*.046f,crown+Y*.061f,.023f,0x3e381d,7);
  for(int row=0;row<2;row++)for(int j=0;j<5;j++){
   float angle=(j-2)*.79f+row*.36f;
   vec3 side=n*cos(angle)+r*sin(angle);
   float len=rng.range(.19f,.233f);
   float bend=row?.101f:.148f;
   vec3 start=crown-Y*(row*.081f)+side*.012f;
   size_t begin=m.v.size();
   vec3 ripe=rgb(row?0xe7be29:0xf9cd3a)*rng.range(.86f,1.08f);
   turn(start,-Y,6,{{0,0,0x617628},{.021f,.01f,0x809132},{len*.35f,.024f,ripe*.84f},
                    {len*.693f,.026f,ripe},{len*.922f,.016f,ripe*.96f},{len,0,0x502e13}});
   for(size_t k=begin;k<m.v.size();k++){
    auto& v=m.v[k];
    float u=clamp((start.y-v.pos.y)/len,0.f,1.f);
    float slope=bend*(.213f+2.36f*u)/len;
    v.pos+=side*bend*(.213f*u+1.18f*u*u);
    vec3 normal=vec3(unpackSnorm4x8(v.normal));
    v.normal=packSnorm4x8(vec4(unit(normal+Y*(slope*dot(normal,side))),0));
   }
  }
 }
 // Mechanical market scale with a shallow stainless pan, enamel casing,
 // graduated dial and open slatted crates underneath the weighing bench.
 void scale(RNG& rng)const{
  Paint crate(rng.yes(.5f)?0x276453:0x365a75);
  Paint casing(rng.pick(std::array<u32,3>{0x943124,0x325c51,0x587269}),METAL);
  for(int j=0;j<3;j++){
   float y=.051f+.216f*j;
   box(0,y+.105f,0,.49f,.193f,.356f,crate.c*.39f);
   for(float h:{.021f,.103f,.194f})box(0,y+h,0,.529f,.035f,.405f,crate);
   for(float s:{-.237f,-.137f,.137f,.237f})box(s,y+.108f,.193f,.024f,.19f,.021f,crate);
   face(0,y+.157f,.182f,.134f,.032f,0x20241b);
  }
  box(0,.715f,0,.577f,.043f,.441f,0x836142);
  box(0,.751f,0,.319f,.033f,.328f,rubber);
  box(0,.786f,0,.346f,.053f,.346f,casing);
  box(0,.918f,-.021f,.241f,.244f,.233f,casing);
  auto dial=at(0,.965f,.118f);
  turn(dial,n,16,{{-.134f,.149f,casing},{.017f,.166f,casing},{.028f,.164f,chrome},
                  {.036f,.152f,chrome},{.036f,.146f,0xf5ebca},{.036f,0,0xfffcde}});
  auto center=dial+n*.04f;
  for(int j=0;j<40;j++){
   float angle=j*(PI/20);
   auto ray=Y*cos(angle)+r*sin(angle);
   float len=j%4?.009f:.019f;
   m.rect(center+ray*(.14f-len*.5f),cross(ray,n)*.003f,ray*len,0x352a21);
   if(j%4==0)m.text(center+ray*.099f,r,Y,.033f,to_string(j/4),{0x382a23,LABEL});
  }
  m.tri(center-r*.009f-Y*.037f+n*.004f,center+r*.009f-Y*.037f+n*.004f,center+Y*.133f+n*.004f,0xcb281d);
  m.circle(center+n*.009f,r*.012f,Y*.012f,0x282e2a,9);
  box(0,1.122f,-.035f,.073f,.094f,.064f,chrome);
  turn(at(0,1.167f,-.035f),Y,16,{{0,0,casing},{0,.09f,chrome},{.046f,.178f,chrome},
                 {.066f,.197f,chrome},{.073f,.191f,chrome},{.022f,.089f,chrome},{.02f,0,chrome}});
 }
 // Steel hot cabinet set back into the open side of a noodle or tea shop.
 void steamer(RNG& rng)const{
  Paint steel(0xbabeba,METAL),edge(0x424442,METAL);
  u32 enamel=rng.yes(.5f)?0x862b21:0x1c5853;
  box(0,.456f,0,.625f,.78f,.465f,steel);
  box(0,.064f,0,.597f,.026f,.424f,rubber);
  box(0,.158f,0,.607f,.186f,.473f,edge);
  box(0,.849f,0,.65f,.059f,.493f,chrome);
  box(0,.466f,.241f,.581f,.396f,.027f,enamel);
  label(0,.519f,.261f,.496f,.203f,"點心",0xffedb5,.39f);
  label(0,.367f,.262f,.491f,.081f,"DIM SUM",0xffdf9a,.31f);
  for(int i=0;i<4;i++)face(0,.112f+i*.031f,.241f,.426f,.012f,0x161b1f);
  for(float s:{-1.f,1.f}){
   auto center=at(.227f*s,.758f,.24f);
   m.tube(center,center+n*.032f,.037f,.031f,edge,9);
   m.bar(center+n*.037f,center+n*.037f+Y*.018f+r*.012f,.008f,.009f,0xdbd1bd);
   box(.224f*s,.877f,-.208f,.027f,.083f,.028f,steel);
  }
  box(0,.913f,-.207f,.636f,.046f,.024f,steel);
  for(float x:{-.264f,.264f})for(float y:{.293f,.638f})
   m.circle(at(x,y,.259f),r*.008f,Y*.008f,chrome,6);
  box(0,.821f,.236f,.622f,.011f,.013f,edge);
  face(0,.757f,.24f,.179f,.048f,0x182122);
  label(0,.758f,.246f,.122f,.048f,"98 C",0xff7d32,1.14f);
  // Nested bamboo hoops. Leave one open with yellow siu mai and roe.
  int stack=3+rng.i(3);
  float side=rng.yes(.5f)?-1.f:1.f;
  for(int i=0;i<2;i++){
   vec3 base=at((i?-.149f:.149f)*side,.881f,i?.064f:-.021f);
   int layers=i?2:stack;
   for(int j=0;j<layers;j++){
    auto q=base+Y*(.091f*j);
    vec3 cane=rgb(0xd19a5e)*rng.range(.86f,1.13f);
    turn(q,Y,12,{{0,.12f,cane*.51f},{.012f,.128f,cane},{.023f,.128f,cane*.87f},
                 {.027f,.125f,cane},{.077f,.125f,cane*1.09f},{.089f,.129f,cane*.76f},
                 {.093f,.115f,cane*1.2f},{.073f,.112f,cane*.64f},{.069f,0,cane*.61f}});
    float offset=rng.range(-.065f,.065f);
    m.box(q+r*offset+Y*.049f+n*sqrt(.0157f-offset*offset),unit(r-n*(offset*8.f)),.017f,.066f,.007f,0xac7549);
   }
   vec3 top=base+Y*(.091f*layers);
   if(!i){
    turn(top,Y,12,{{0,.128f,0xa36b3b},{.024f,.129f,0xe8b776},{.033f,.118f,0xcb8c49},{.043f,0,0xb5814b}});
    for(int j=-4;j<=4;j++){
     float z=.021f*j;
     m.box(top+Y*.043f+n*z,r,2*sqrt(.0121f-z*z),.005f,.012f,0xd6ac6c);
    }
    for(float a:{-.034f,.034f})m.box(top+Y*.058f+r*a,r,.012f,.034f,.022f,0xb27b43);
    m.box(top+Y*.075f,r,.079f,.01f,.022f,0xe6bd83);
   }else for(int j=0;j<7;j++){
    float t=j*PI/3;
    auto q=top+(j?(.069f*cos(t))*r+(.069f*sin(t))*n:vec3(0));
    turn(q,Y,7,{{-.023f,.026f,0xb56d22},{.016f,.033f,0xffc951},{.024f,.026f,0xffdf80},{.027f,0,0xd3a173}});
    m.box(q+Y*.029f,r,.018f,.008f,.017f,0xe25b20);
   }
  }
 }
 // Dress the metal shelves inside the existing bakery cabinet. The inclined
 // trays lean towards the glass. Leave space for the original price labels.
 void pastry(float width,RNG& rng)const{
  vec3 up=unit(Y*.258f+n*.145f);
  int count=clamp(int(width/.147f),4,9);
  float step=(width-.126f)/count;
  bool flip=rng.yes(.5f);
  for(int j=0;j<2;j++){
   bool tart=bool(j)==flip;
   float y=.465f+j*(1.55f-.42f)/3;
   vec3 base=at(0,y+.075f,-.133f);
   m.box3(base+up*.005f,r*(width-.099f),up*.012f,unit(cross(r,up))*.23f,0x48342b);
   for(int i=0;i<count;i++){
    float x=(i+.5f-count*.5f)*step;
    auto q=base+up*.012f+r*x;
    float rad=min(.062f,step*.45f)*rng.range(.91f,1.04f);
    if(tart){
     turn(q,up,9,{{0,rad*.66f,chrome},{.018f,rad*.88f,chrome},{.022f,rad*.9f,0xb36a24},
          {.036f,rad,0xe29b3e},{.039f,rad*.78f,0xffcf6d},{.034f,rad*.69f,0xf5a815},{.036f,0,0xffde55}});
    }else{
     turn(q,up,8,{{0,rad*.74f,0x9a481d},{.027f,rad,0xf8bd68},{.061f,rad*.72f,0xca6e24},{.078f,0,0x984317}});
     for(int s=-1;s<=1;s++){
      auto a=q+up*(s?.065f:.075f)+r*(rad*.38f*s);
      m.bar(a-n*.024f+Y*.013f,a+n*.024f-Y*.013f,.004f,.004f,0xeeb15a);
     }
    }
   }
  }
 }
 // Project two small patches of the existing siu mei atlas onto the solid
 // cuts. Keep the surface normals and silhouettes of the underlying mesh.
 void lacquer(size_t first,vec3 base,float width,float height,vec2 origin,vec2 size,float gain)const{
  for(size_t j=first;j<m.v.size();j++){
   auto& v=m.v[j];vec3 d=v.pos-base;
   vec2 st(.5f+dot(d,r)/width,1.f-d.y/height);
   v.uv=(origin+clamp(st,0.f,1.f)*size)/1254.f;
   vec3 color=vec3(unpackUnorm4x8(v.color));
   v.color=Paint(mix(vec3(gain),color,.483f),SHOP).pack();
   v.emit=.227f;
  }
 }
 // Two independent rails. Keep the existing horizontal shelf clear,
 // including on short fronts where the upper hook barely fits a cut.
 void roast(float width,float top,RNG& rng)const{
  float shelf=.935f+(top-.89f)*.5f;
  float hook=top-.286f;
  // A brushed steel return masks the duplicate hanging stock in the
  // original printed backing, leaving the bottom carving tray exposed.
  m.rect(at(0,(top+1.106f)*.5f,-.21f),r*(width-.051f),Y*(top-1.11f),
         {0x8c8173,SHOP,.24f},vec2(1096,252)/1254.f,vec2(1224,395)/1254.f);
  int count=clamp(int(width/.303f),3,7);
  float pitch=width*.91f/count;
  m.box(at(0,shelf-.046f,-.118f),r,width-.077f,.018f,.021f,chrome);
  for(float s:{-.43f,.43f})box(s*width,shelf-.028f,-.118f,.019f,.049f,.023f,chrome);
  for(int j=0;j<count;j++){
   float x=(j+.5f-count*.5f)*pitch;
   vec3 q=at(x,shelf-.099f,-.118f);
   m.bar(q,q+Y*.053f,.009f,.009f,chrome);
   float rad=min(.086f,pitch*.321f);
   float len=min(shelf-1.214f,rng.range(.247f,.319f));
   vec3 glaze=rgb(rng.pick(std::array<u32,3>{0xa03812,0xb84d11,0x9e2414}));
   size_t first=m.v.size();
   auto bottom=q-Y*len;
   turn(bottom,Y,11,{{0,0,glaze*.53f},{len*.14f,rad*.75f,glaze*.82f},
         {len*.42f,rad,glaze*1.13f},{len*.68f,rad*.89f,glaze*1.32f},
         {len*.85f,rad*.5f,glaze},{len*.92f,rad*.23f,glaze*.65f},{len,0,glaze*.5f}});
   for(float side:{-1.f,1.f}){
    auto joint=bottom+r*side*rad*.61f+n*rad*.48f+Y*len*.25f;
    auto leg=joint+unit(side*r*.29f-Y)*len*.31f;
    m.rod(joint,leg,rad*.139f,glaze*.67f,6);
    oval(joint,unit(leg-joint),rad*.43f,len*.179f,glaze*1.1f);
    oval(q+r*side*rad*.79f-Y*len*.429f+n*rad*.31f,unit(Y-side*r*.29f),rad*.36f,len*.191f,glaze*.72f);
   }
   vec2 patch=j%2?vec2(1097,97):vec2(1157,158);
   lacquer(first,bottom,rad*2.39f,len,patch,{12,23},.987f);
  }
  for(int j=0;j<5;j++){
   float x=(j-2)*width*.18f;
   float height=(hook-shelf-.024f)*rng.range(.8f,.98f);
   if(height<.047f)continue;
   vec3 c=at(x,hook-height,-.121f);
   float rad=min(.063f,width*.068f);
   vec3 pork=rgb(0xb72d13)*rng.range(.81f,1.13f);
   // Irregular lacquered cuts taper towards each hook.
   float shift=rng.range(-.024f,.024f);
   size_t first=m.v.size();
   vec3 previous[6]{};
   for(int k=0;k<=5;k++){
    float u=.2f*k,a=rad*(.74f+.24f*sin(u*PI))*rng.range(.82f,1.06f);
    vec3 mid=c+Y*(u*height)+r*(shift*(1.f-u));
    vec3 ring[]={mid+r*a,mid+r*(a*.56f)+n*(a*.53f),mid-r*(a*.7f)+n*(a*.55f),
                 mid-r*a,mid-r*a*.65f-n*a*.69f,mid+r*a*.69f-n*a*.61f};
    for(int t=0;t<6;t++){
     int b=(t+1)%6;
     if(k)m.quad(previous[b],previous[t],ring[t],ring[b],pork*rng.range(.72f,1.35f));
     if(k==0||k==5)m.tri(ring[t],ring[b],mid,pork*.61f);
    }
    std::copy(ring,ring+6,previous);
   }
   lacquer(first,c,rad*2.1f,height,j%2?vec2(1157,157):vec2(1190,158),{13,23},.964f);
  }
 }
 // An enamelled service urn, sight glass and a pair of tall takeaway cups.
 void tea(RNG& rng)const{
  Paint tin(0xbcc0bc,METAL),black(0x302a25);
  u32 color=rng.yes(.5f)?0x843825:0x205d56;
  box(0,.466f,0,.581f,.802f,.446f,0x675041);
  box(0,.066f,0,.542f,.03f,.42f,rubber);
  for(float x:{-.277f,.277f})box(x,.468f,.226f,.017f,.764f,.018f,tin);
  for(float y:{.174f,.824f})box(0,y,.226f,.556f,.014f,.019f,tin);
  box(0,.874f,0,.611f,.04f,.47f,tin);
  box(0,.499f,.225f,.536f,.624f,.022f,color);
  label(0,.558f,.243f,.458f,.188f,"奶茶",0xffedb5,.39f);
  label(0,.396f,.244f,.462f,.079f,"MILK TEA",0xffdf9a,.31f);
  auto q=at(-.108f,.898f,-.024f);
  turn(q,Y,14,{{0,.131f,black},{.042f,.142f,black},{.057f,.138f,tin},{.411f,.138f,tin},
                {.428f,.148f,black},{.444f,.15f,tin},{.474f,.073f,tin},{.475f,0,tin}});
  m.box(q+Y*.491f,r,.062f,.033f,.042f,black);
  box(-.108f,1.046f,.162f,.035f,.038f,.106f,chrome);
  box(-.108f,1.034f,.205f,.038f,.079f,.034f,black);
  box(-.108f,1.084f,.189f,.028f,.056f,.032f,0xab2821);
  box(-.192f,1.15f,.093f,.021f,.244f,.026f,black);
  face(-.192f,1.15f,.11f,.011f,.227f,0xedc892);
  for(int i=0;i<2;i++){
   vec3 a=at(.155f,.895f,i?.085f:-.081f);
   int stack=3+rng.i(6);
   turn(a,Y,9,{{0,.037f,0xd4bea5},{.102f,.055f,0xf6e3c2},{.11f+.014f*stack,.055f,0xffeed9},
         {.11f+.014f*stack,.049f,0xfdf6e3},{.065f,0,0x88684b}});
   for(int j=0;j<stack;j++)m.rod(a+Y*(.105f+.014f*j),a+Y*(.111f+.014f*j),.057f,0xc0a67e,9);
   m.rect(a+Y*.057f+n*.05f,r*.051f,Y*.039f,color);
  }
 }
};
} // namespace ultra_street
