#pragma once
#include "metro.hpp"
#include "terrain.hpp"
#include "ultra_street_food.hpp"

// Jordan Road looking into Temple Street. The entrance and the pedestrian
// street have slightly different centre lines. See docs/temple_street.md.
namespace temple_street {
using ultra_street::Bench;
inline constexpr vec3 gateway(532.618f,0,1492.95f);
inline constexpr vec3 origin(533.09f,0,1487.31f);
inline constexpr vec3 north(.25455f,0,-.96706f);
inline constexpr vec3 across(.96706f,0,.25455f);

struct Paifang:Bench {
 using Bench::Bench;
 const Paint red{0xa92319,PLAIN,.151f},scarlet{0xe04327,PLAIN,.25f};
 const Paint ivory{0xffeed3,PLAIN,.221f},gold{0xe8b04a,METAL,.46f};
 const Paint ink{0x2a1812,PLAIN,.06f},jade{0x13483e,METAL,.17f};
 const Paint lamp{0xffedba,PLAIN,2.1f};

 // The columns have text facing both ways. 攘 is absent from letters.hk.
 // Draw that one character as brush strokes in a 24-unit em square.
 void character(vec3 base,vec3 right,const string& glyph)const{
  if(glyph!="攘"){
   m.text(base,right,Y,.32f,glyph,{0x2a1812,LABEL,.06f});return;
  }
  constexpr int stroke[][4]={
   {1,7,7,7},{4,3,4,21},{4,21,2,20},{1,15,7,12},
   {13,2,15,4},{7,4,22,4},{8,6,8,9},{8,6,13,6},{13,6,13,9},{8,9,13,9},
   {16,6,16,9},{16,6,21,6},{21,6,21,9},{16,9,21,9},
   {12,10,12,15},{18,10,18,15},{8,11,21,11},{8,13,21,13},{7,15,22,15},
   {14,15,6,19},{11,17,11,22},{11,22,15,20},{15,15,18,19},{18,19,22,22},{18,19,22,16}
  };
  auto pt=[&](int x,int y){return base+right*((x-12)*.0117f)+Y*((12-y)*.0117f);};
  for(auto&line:stroke){
   vec3 a=pt(line[0],line[1]),b=pt(line[2],line[3]);
   m.rect((a+b)*.5f,b-a,unit(cross(out(right),b-a))*.016f,ink);
  }
 }
 void column(float s)const{
  auto c=at(3.334f*s,0,0);
  turn(c,Y,16,{{-.32f,.512f,ivory},{.22f,.512f,ivory},{.47f,.477f,ivory},
   {.5f,.495f,ivory},{.54f,.495f,ivory},{.57f,.44f,ivory},{.609f,.442f,gold},
   {.615f,.432f,red},{6.388f,.432f,red},{6.566f,.514f,scarlet},{6.858f,.523f,red}});
  auto couplet=[&](float side,const string& line){
   int count=int(line.size()/3);
   for(int j=0;j<count;j++){
    float y=4.32f-j*3.431f/(count-1);
    character(c+Y*y+n*(side*.437f),side*r,line.substr(j*3,3));
   }
  };
  couplet(1,s>0?"廟宇輝煌四海昇平千業盛":"街衢熙攘九州物阜萬邦通");
  couplet(-1,s<0?"廟顯中華傳統文化":"街現香港創新精神");
  box(2.07f*s,6.826f,0,.35f,3.994f,.963f,red);
  box(2.07f*s,4.846f,0,.35f,.036f,.962f,scarlet);
  for(int j=0;j<4;j++)box(s*(2.794f+j*.059f),5.41f-j*.06f,0,.611f-j*.098f,.067f,.521f,gold);
  m.light(c+n*1.35f+Y*1.21f,{2.82f,.922f,.313f},4.52f);
 }

 // Convex glazed cover tiles run down both pitches. Fold the last part
 // of the ridge up into a return and curl each tip back inwards.
 void roof(float x,float half,float y,int tiles,bool detail)const{
  box(x,y-.176f,0,half*2-.263f,.148f,1.311f,ivory);
  box(x,y-.077f,0,half*2-.108f,.096f,1.456f,ivory);
  box(x,y-.015f,0,half*2-.02f,.068f,1.548f,ivory);
  auto edge=[&](float t,float u,float side){
   float curl=max(0.f,abs(t)-.812f)/.188f;
   return at(x+t*(half-u*.332f),y+.547f*u*u+.119f*u+.102f*curl*curl,side*(1-u)*.794f);
  };
  float pitch=2.f*half/tiles;
  for(float f:{-1.f,1.f}){
   for(int i=0;i<tiles;i++){
    auto left=i*2.f/tiles-1.f,right=(i+1)*2.f/tiles-1.f;
    float t=.5f*(left+right);
    for(int k=0;k<3;k++){
     float u=k/3.f,v=(k+1)/3.f;
     m.quad(edge(left,u,f),edge(right,u,f),edge(right,v,f),edge(left,v,f),jade);
     auto a=edge(t,u,f),b=edge(t,v,f);
     Paint glaze(i%3==0?0x276450:0x15564b,METAL,.23f);
     if(detail)m.rod(a,b,pitch*.373f,glaze,6);
     else m.bar(a,b,.078f,.082f,glaze);
    }
    auto e=edge(t,0,f);
    m.circle(e+n*(f*.013f),r*(pitch*.383f),Y*(pitch*.383f),jade,9);
    if(detail)m.circle(e+n*(f*.018f),r*(pitch*.233f),Y*(pitch*.233f),{0x417963,METAL,.26f},7);
   }
   for(float w:{-1.f,1.f}){
    auto a=edge(w,0,f),b=edge(w,1,f);
    m.tri(a,b,at(x+w*(half-.332f),y,0),jade);
    m.bar(a,a+r*w*.077f+Y*.114f,.056f,.059f,jade);
   }
  }
  box(x,y+.657f,0,2*half-.63f,.19f,.228f,jade);
  box(x,y+.781f,0,2*half-.62f,.063f,.264f,{0x326b4f,METAL,.212f});
  for(float s:{-1.f,1.f}){
   vec3 b=at(x+s*(half-.635f),y+.741f,0);
   auto pnt=[&](float h,float v){return b+r*(s*h)+Y*v;};
   for(int j=0;j<6;j++){
    float q=j/6.f,u=(j+1)/6.f;
    m.bar(pnt(q*.506f,q*q*.455f),pnt(u*.506f,u*u*.455f),.148f,.142f-.079f*q,jade);
   }
   if(!detail)continue;
   auto last=pnt(.505f,.457f);
   for(int j=0;j<13;j++){
    float t=j*.46f;
    vec3 next=pnt(.369f+.14f*cos(t)*(1-.05f*j),.461f+.14f*sin(t)*(1-.05f*j));
    m.bar(last,next,.092f,.044f,jade);last=next;
   }
   for(int j=0;j<4;j++){
    float q=j*.124f;
    m.tri(pnt(q,.03f+q*q),pnt(q+.115f,.048f+q*q),pnt(q-.077f,.215f+q*q*1.65f),jade);
   }
  }
 }

 // Stepped corner fretwork around the recessed tablet. The display is
 // read right to left in Chinese with a left-to-right English line.
 void tablet(float f)const{
  vec3 right=r*f;
  auto face=[&](float x,float y,float depth,float w,float h,Paint mat){
   m.rect(at(f*x,y,f*depth),right*w,Y*h,mat);
  };
  Paint bronze(0xd9a141,PLAIN,.66f);
  face(0,7.045f,.243f,3.828f,.927f,{0x434038,STONE,.29f});
  for(float s:{-1.f,1.f}){
   face(0,7.045f+s*.434f,.252f,3.791f,.028f,bronze);
   face(1.859f*s,7.045f,.252f,.036f,.89f,bronze);
   for(float h:{-1.f,1.f}){
    auto trim=[&](float x,float y,float w,float high){
     face((1.857f-x)*s,7.045f+(.436f-y)*h,.26f,w,high,bronze);
    };
    trim(.286f,.073f,.032f,.175f);trim(.206f,.149f,.177f,.031f);
    trim(.133f,.09f,.033f,.105f);trim(.095f,.081f,.073f,.036f);
    trim(.058f,.231f,.139f,.037f);trim(.113f,.282f,.033f,.135f);
    trim(.047f,.347f,.149f,.039f);
   }
  }
  for(int layer=0;layer<=1;layer++){
   vec3 mid=at(0,7.108f+layer*.025f,f*(.268f+layer*.023f));
   Paint text(layer?0xffde81:0x170e08,LABEL,layer?.76f:.01f);
   for(float s:{-1.f,1.f}){
    m.text(mid+right*(s*.506f),right,Y,.528f,s>0?"廟":"街",text);
    m.text(mid+right*(s*.523f)-Y*.339f,right,Y+right*.16f,.185f,s>0?"Street":"Temple",text);
   }
  }
  for(int i=0;i<6;i++)box((i-2.5f)*.589f,7.483f,.41f*f,.561f,.024f,.052f,lamp);
  for(int i=0;i<4;i++)box((i-1.5f)*.891f,5.46f,.395f*f,.844f,.027f,.036f,lamp);
  for(float s:{-1.f,1.f})
   m.light(at(s*.989f,7.548f,.971f*f),{2.14f,1.712f,.994f},2.59f);
 }
 void frieze(float f,bool detail)const{
  vec3 right=r*f;
  auto pt=[&](float x,float h,float z){return at(x*f,5.962f+h,z*f);};
  m.rect(pt(0,0,.342f),right*6.574f,Y*.402f,{0xefdbab,PLAIN,.334f});
  for(float s:{-1.f,1.f}){
   auto line=[&](float y,float h,Paint color){
    m.rect(pt(0,y*s,.345f),right*6.567f,Y*h,color);
   };
   line(.216f,.032f,gold);line(.424f,.027f,gold);
   for(int j=-7;j<=7;++j){
    vec3 center=pt(j*.438f,s*.319f,.353f);
    m.rect(center,(right+Y)*.093f,(Y-right)*.093f,gold);
    m.rect(center+n*(f*.005f),(right+Y)*.064f,(Y-right)*.064f,{0x873815,PLAIN,.19f});
    if(detail)for(float t:{-1.f,1.f})m.rect(center+right*(t*.164f),right*.084f,Y*.027f,gold);
   }
  }
  if(!detail)return;
  // Painted flowering branches along the white porcelain strip.
  for(int j=-6;j<=6;j++){
   float x=j*.482f,s=j%2==0?1.f:-1.f;
   vec3 stem=pt(x-.075f*s,-.165f,.354f);
   for(int k=0;k<3;k++){
    vec3 bloom=pt(x+s*(.164f-.134f*k),.026f+.079f*(k%2),.358f);
    auto d=bloom-stem;
    m.rect((stem+bloom)*.5f,d,unit(cross(n,d))*.021f,ink);
    m.tri(stem,mix(stem,bloom,.68f)+right*.06f,mix(stem,bloom,.418f),{0x316042,PLAIN,.11f});
    m.circle(bloom,right*.051f,Y*.054f,{k==1?0xb5311au:0x99501cu,PLAIN,.173f},6);
    m.circle(bloom+n*(.004f*f),right*.023f,Y*.024f,gold,5);
   }
  }
 }
 void build(int quality)const{
  bool fine=quality>=2;
  for(float s:{-1.f,1.f}){
   column(s);
   roof(3.126f*s,1.272f,7.052f,16,fine);
   box(s*.707f,8.468f,0,.329f,.736f,.918f,red);
   for(float x:{.707f,2.07f})for(float t:{-1.f,1.f}){
    vec3 a=at(s*(x+t*.134f),8.523f,0);
    m.bar(a,a+r*(s*t*.186f)+Y*.064f,.464f,.116f,red);
    box(s*(x+t*.303f),8.675f,0,.115f,.267f,.481f,red);
   }
  }
  box(0,7.84f,0,3.817f,.652f,.726f,red);
  box(0,7.544f,0,3.812f,.084f,.947f,scarlet);
  box(0,7.043f,0,3.82f,.958f,.476f,ink);
  box(0,5.962f,0,6.742f,.89f,.667f,jade);
  box(0,5.456f,0,6.369f,.124f,.695f,red);
  roof(0,2.674f,9.093f,33,fine);
  for(float f:{-1.f,1.f}){
   tablet(f);frieze(f,fine);
   m.light(at(.02f,4.869f,f*.661f),{2.01f,1.474f,.862f},7.96f);
  }
 }
};

// Silk lanterns suspended from slightly sagging wire. The large ones
// alternate violet, then vermilion, with smaller amber lanterns. Shade
// the ribs per vertex so the inner light is visible in the daytime too.
inline void lantern(Mesh& m,vec3 p,float size,u32 colour,int quality){
 const int sides=quality==3?24:quality==2?16:8;
 vec3 tint=rgb(colour);
 u32 start=m.v.size();
 for(int i=0;i<sides;i++){
  float a=2*PI*i/sides;
  vec3 ray=across*cos(a)+north*sin(a);
  float crease=(i%2||quality<2)?1.f:.821f;
  for(int j=0;j<=6;j++){
   float b=(j-3)*.417f;
   float ring=1.f-.043f*(j-3)*(j-3);
   float round=cos(b)*(1.f-.19f*sq(sin(b)));
   vec3 norm=unit(ray*cos(b)+Y*sin(b));
   vec3 q=p+size*(ray*(.312f*round*(.82f+.18f*crease))+Y*(.269f*sin(b)));
   vec3 silk=tint*(crease*ring);
   silk+=vec3(.207f,.176f,.14f)*(j==3?1.f:0.f);
   m.vertex(q,norm,{},Paint(silk,PLAIN,(.54f+.514f*ring)*crease));
   if(j){
    u32 a=start+i*7+j-1,k=start+(i+1)%sides*7+j-1;
    m.idx.insert(m.idx.end(),{a,k,a+1,k,k+1,a+1});
   }
  }
 }
 Paint brass(0xd09945,METAL,.36f);
 for(float s:{-1.f,1.f}){
  vec3 a=p+s*Y*(size*.246f);
  if(quality>0)m.rod(a,a+s*Y*(size*.043f),size*.089f,brass,7);
  m.circle(a+s*Y*(size*.043f),size*.089f*across,size*.089f*north*s,brass,7);
 }
}
inline void garland(Groups& fixtures,float along,int row,int quality){
 auto p=db.floorPoint(origin+north*along,4.994f);
 auto& m=fixtures.get(p,13.f);
 auto point=[&](float x){return p+across*x+Y*(.011f*x*x);};
 Paint steel(0x443c32,METAL,.083f);
 vec3 last=point(-4.84f);
 for(int i=-5;i<=5;i++){
  float x=i*.87f;
  vec3 a=point(x);
  m.bar(last,a,.012f,.012f,steel);last=a;
  bool amber=(i+row)%2==0;
  float size=amber?.79f:1.f;
  u32 tint=amber?0xff870f:row<6?0x9940e7:row<9?0xff327b:0xfe2228;
  // Capped at the top and the bottom, as seen from under the lamps.
  vec3 c=a-Y*(.11f+.27f*size);
  m.bar(c,a,.01f,.009f,steel);
  lantern(m,c,size,tint,quality);
 }
 m.bar(last,point(4.84f),.012f,.012f,steel);
 for(float s:{-1.f,1.f}){
  vec3 tip=point(s*4.84f);
  m.bar(tip,tip+s*2.886f*across,.031f,.033f,steel);
  m.bar(tip,tip+s*2.88f*across-.625f*Y,.023f,.027f,steel);
 }
 if(row%2==0){
  vec3 light=row<6?vec3(1.7f,.657f,1.24f):vec3(2.07f,.53f,.217f);
  m.light(p-Y*.82f,light,7.36f);
 }
}

// Trolley kitchens. Each has a gabled cover, backlit menus on two faces,
// two pendant lamps, stainless displays and a clear bay for the seller.
struct Stand:Bench {
 using Bench::Bench;
 struct Menu{const char* zh;const char* en;u32 panel,ink;};
 inline static constexpr Menu menus[]={
  {"廟街牛雜","BEEF OFFAL",0xb61c12,0xffedcc},
  {"港式奶茶","MILK TEA",0x79e4ef,0x2b343a},
  {"點心燒賣","SIU MAI",0xfec240,0x732119},
  {"雞蛋仔","EGG WAFFLES",0xffedc4,0xb92823},
  {"燒味飯","SIU MEI",0xac271c,0xffcb76},
  {"冰凍檸檬茶","LEMON TEA",0xffcd39,0x732623},
  {"咖喱魚蛋","CURRY FISH BALLS",0xfee8c9,0xbb2015},
  {"蛋撻餅家","EGG TARTS",0x0b686e,0xffedaf},
 };
 const Paint steel{0x9ca9aa,METAL,.151f},bar{0x34424b,METAL,.116f};
 void panel(vec3 p,vec3 right,float width,float height,int item,bool low)const{
  auto& menu=menus[item];
  vec3 normal=out(right),face=p+normal*.037f;
  m.box(p,right,width,height,.066f,steel);
  m.rect(face,right*(width-.058f),Y*(height-.047f),{menu.panel,PLAIN,.727f});
  for(float s:{-1.f,1.f}){
   auto center=face+right*(s*(width*.5f-height*.466f))+normal*.004f;
   float rad=height*.36f;
   m.circle(center,right*rad,Y*rad,{0xfff4db,PLAIN,1.08f},14);
   // Crops from the local shop and poster sheets, in source pixels.
   constexpr vec4 photo[]={
    {1095,76,108,109},{144,15,212,212},{1193,560,45,79},{905,892,76,57},
    {190,605,197,196},{143,106,210,212},{1192,566,42,77},{885,1071,85,79}
   };
   auto uv=photo[item];
   int mat=item==1||item==4||item==5?POSTER:SHOP;
   vec2 start=vec2(uv)/1254.f,extent=vec2(uv.z,uv.w)/1254.f;
   u32 base=m.v.size();
   for(int i=0;i<14;i++){
    float a=i*PI/7;
    vec2 uv=vec2(cos(a),sin(a));
    vec3 pos=center+normal*.004f+(right*uv.x-Y*uv.y)*(.888f*rad);
    m.vertex(pos,normal,start+extent*(.5f+.5f*uv),{0xffffff,mat});
    if(i>1)m.idx.insert(m.idx.end(),{base,base+i,base+i-1});
   }
  }
  float clear=width-1.866f*height;
  auto label=face+normal*.009f;
  if(low){
   m.text(label+Y*height*.094f,right,Y,height*.568f,menu.zh,{menu.ink,LABEL,1.03f},clear);
   m.text(label-Y*height*.274f,right,Y,height*.136f,menu.en,{menu.ink,LABEL,.97f},clear);
  }else{
   m.text(label,right,Y,height*.721f,menu.zh,{menu.ink,LABEL,1.055f},clear);
  }
 }
 void awning(int item,int index,float side,int quality)const{
  Paint sheet(index%3==0?0x812d27:0x273650,PLAIN,.176f);
  for(float f:{-1.f,1.f}){
   auto a=at(-1.459f,2.489f,f*1.04f),b=a+r*2.918f;
   auto c=at(-1.459f,3.012f,0),d=c+r*2.918f;
   m.quad(a,b,d,c,sheet);
   box(0,2.429f,f*1.04f,2.927f,.128f,.042f,sheet);
   box(0,2.374f,f*1.04f,2.932f,.019f,.044f,steel);
   if(quality>0){
    for(int j=0;j<=16;j++){
     float t=j/16.f;
     m.bar(mix(a,b,t),mix(c,d,t),.033f,.027f,Paint(sheet.c*1.48f,METAL,.145f));
    }
   }
   for(float w:{-1.f,1.f}){
    box(1.362f*w,1.173f,f*.934f,.048f,2.543f,.048f,steel);
    box(1.363f*w,.107f,f*.934f,.069f,.219f,.069f,bar);
    m.bar(at(1.364f*w,2.431f,f*.939f),at(1.364f*w,2.992f,0),.052f,.05f,steel);
   }
   box(1.36f*f,2.429f,0,.052f,.056f,1.901f,steel);
   box(1.36f*f,2.69f,0,.041f,.624f,.041f,steel);
  }
  panel(at(0,2.15f,1.041f),r,2.81f,.453f,item,false);
  panel(at(1.374f*side,2.15f,0),-side*n,1.952f,.453f,item,false);
  // Round red metal lamps with a lip and white diffuser.
  for(float s:{-1.f,1.f}){
   auto q=at(s*.692f,1.922f,.762f);
   m.bar(q,q+Y*.64f,.014f,.014f,bar);
   Paint enamel(0xe4401e,PLAIN,.463f);
   turn(q,Y,9,{{-.159f,0,{0xffefcb,PLAIN,2.4f}},{-.145f,.156f,{0xfff5e3,PLAIN,1.87f}},
    {-.13f,.181f,enamel},{-.079f,.173f,enamel},{-.015f,.074f,enamel},{0,.038f,bar}});
   if(quality)m.pane(q-Y*.173f+n*.123f,r*.984f,Y*.977f,{0xffcd85,88,.214f});
  }
  m.light(at(0,1.736f,1.322f),index%2==0?vec3(2.61f,1.914f,1.236f):vec3(1.73f,2.019f,2.389f),4.97f);
 }
 void counter(int item,int index,float side,int quality,u32 id)const{
  box(0,.485f,.678f,2.69f,.732f,.656f,bar);
  box(0,.879f,.678f,2.79f,.068f,.71f,steel);
  box(0,.759f,-.759f,2.69f,.064f,.48f,steel);
  box(0,.483f,-.945f,2.661f,.894f,.041f,bar);
  panel(at(0,.479f,1.042f),r,2.731f,.677f,item,true);
  panel(at(1.372f*side,.479f,.647f),-side*n,.737f,.346f,item,false);
  if(quality==0)return;
  // A low splashback and a supply shelf leave the rear of the stall open.
  box(0,.943f,-.932f,2.669f,.243f,.038f,steel);
  box(0,1.682f,-.858f,2.725f,.028f,.208f,steel);
  for(float x:{-1.312f,1.312f})
   m.bar(at(x,1.549f,-.939f),at(x,1.682f,-.77f),.03f,.031f,bar);
  for(int j=-4;j<=4;j++){
   float h=.115f+.018f*((j+16+index)%6);
   Paint lid((item+j)%2?0xa13d21:0x235159,PLAIN,.209f);
   float y=(j+index)%3?.806f:1.695f;
   box(j*.276f,y+.5f*h,-.838f,.195f,h,.143f,{0xe0cda0,PLAIN,.158f});
   box(j*.276f,y+h,-.838f,.202f,.026f,.149f,lid);
  }
  for(float x:{-1.181f,1.181f})for(float z:{.394f,.922f}){
   auto axis=at(x,.083f,z);
   m.tube(axis-r*.024f,axis+r*.024f,.085f,.085f,0x272623,8);
  }
  for(int j=0;j<3;j++){
   // Small menu cards, brushed clips and handwritten price lozenges.
   float x=(j-1)*.52f-.273f;
   auto c=at(x,.982f,1.01f);
   m.box(c,r,.269f,.168f,.012f,0x9d221a);
   m.rect(c+n*.009f,.259f*r,.13f*Y,{0xffe6c1,PLAIN,.372f});
   m.text(c+n*.013f,r,Y,.116f,"$"+to_string(10+5*((item+j)%6)),{0x9e2516,LABEL,.32f},.23f);
  }
  // Trays, bottles and cups are separate from the equipment on the end.
  for(int j=0;j<4;j++){
   float x=(j-1.5f)*.344f-.33f;
   box(x,.94f,.726f,.325f,.06f,.406f,steel);
   box(x,.971f,.726f,.286f,.02f,.368f,0x5d4637);
   for(int h=0;h<3;h++){
    u32 colour=std::array<u32,4>{0xf6a736,0xdb5920,0xb64318,0xf5c782}[(item+j+h)%4];
    if(quality==3&&index<7){
     if(item==1||item==5){
      auto c=at(x,1.005f,.61f+h*.111f);
      m.rod(c-r*.116f,c+r*.116f,.044f,h==0?Paint(0xfdeacb):Paint(0xe4cba3),7);
      m.circle(c+r*.116f,n*.045f,Y*.044f,0x907658,7);
     }else{
      // Three pieces per skewer on the warmer.
      for(int k=-1;k<=1;k++){
       auto c=at(x+k*.079f,1.01f,.61f+h*.111f);
       turn(c,Y,5,{{-.029f,0,0x894327},{.001f,.042f,colour},{.034f,0,rgb(colour)*1.32f}});
      }
      m.bar(at(x-.114f,1.01f,.61f+h*.111f),at(x+.136f,1.01f,.61f+h*.111f),.008f,.009f,0xd3984b);
     }
    }else box(x,.988f,.61f+h*.111f,.26f,.049f,.096f,{colour,PLAIN,.112f});
   }
  }
  for(int i=0;i<5;i++){
   vec3 base=at(-1.228f+i*.108f,.91f,.574f);
   Paint glass(i%2?0xa02618:0xe6a13a);
   turn(base,Y,6,{{0,.045f,glass},{.184f,.043f,glass},{.202f,.023f,glass},{.24f,.024f,{0xeee7d9,PLAIN,.1f}}});
   m.rod(base+Y*.066f,base+Y*.14f,.046f,{0xffefd7,PLAIN,.223f},6);
  }
  // Only nearby Ultra stalls receive the detailed countertop equipment.
  if(quality==3&&index<7){
   RNG rng(id);
   auto origin=at(.91f,.037f,.751f);
   // Match each unit’s worktop height to the surrounding stainless
   // counter. The fitted cabinets are concealed behind the lower menu.
   ultra_street::Food equipment(m,origin,r);
   if(item==1||item==5)equipment.tea(rng);
   else if(item==4)equipment.roast(.811f,2.f,rng);
   else if(item==3||item==7)ultra_street::Food(m,origin+Y*.391f+n*.126f,r).pastry(.792f,rng);
   else equipment.steamer(rng);
  }else{
   box(.847f,1.126f,.646f,.704f,.417f,.394f,steel);
   box(.847f,1.126f,.851f,.602f,.306f,.018f,{0x2e3332,PLAIN,.113f});
  }
 }
};

// A bat above a coin, with two banks of neon tubing, at 221 Temple Street.
// Both faces are modelled so the sign also reads walking back to Jordan.
struct Blade:Bench {
 using Bench::Bench;
 const Paint arm{0x5d6161,METAL,.11f};
 const Paint green{0x3ffe69,PLAIN,1.43f},halo{0x158b45,PLAIN,.771f};
 const Paint wine{0x851612,PLAIN,.35f},amber{0xffac20,PLAIN,1.48f};
 void pawn()const{
  for(float y:{-1.071f,1.51f,3.265f}){
   box(-1.166f,y,0,4.06f,.045f,.06f,arm);
   m.bar(at(-3.172f,y+.673f,0),at(-1.814f,y,0),.043f,.038f,arm);
  }
  for(float x:{-1.349f,-.644f,.318f,1.312f})box(x,1.09f,0,.033f,4.39f,.033f,arm);
  constexpr vec2 crown[]={{0,2.992f},{.16f,2.905f},{.259f,2.768f},{.46f,2.68f},
   {.611f,2.45f},{.77f,2.352f},{.945f,2.345f},{1.115f,2.421f},{1.244f,2.584f},
   {1.214f,1.978f},{1.141f,1.534f},{1.036f,1.231f},{.809f,.986f},{.546f,.746f},{0,.714f}};
  for(float f:{-1.f,1.f}){
   auto ring=[&](vec3 a,vec3 b,int j){
    vec3 side=unit(cross(n,b-a));
    auto center=.5f*(a+b);
    m.rect(center,side*.126f,b-a,halo);
    m.rect(center+n*(f*.006f),side*.019f,b-a,green);
    m.rect(center+n*(f*.006f)+side*((j%2?.039f:-.039f)*f),side*.014f,b-a,green);
    m.rect(b+n*(f*.008f),side*.097f,unit(b-a)*.015f,green);
   };
   for(float w:{-1.f,1.f}){
    for(int j=1;j<int(std::size(crown));j++){
     vec2 a=crown[j-1],b=crown[j];
     auto u=at(w*a.x,a.y,f*.092f),v=at(w*b.x,b.y,f*.092f);
     m.tri(at(0,1.72f,f*.092f),u,v,wine);
     ring(u+n*(.011f*f),v+n*(.011f*f),j);
     if(f>0)m.quad(u,v,v-n*.184f,u-n*.184f,arm);
    }
   }
   m.circle(at(0,0,.119f*f),r*.938f,Y*.938f,{0xd71f15,PLAIN,.438f},36);
   vec3 last=at(.937f,0,.127f*f);
   for(int j=1;j<=36;j++){
    float a=2*PI*j/36;
    vec3 b=at(.937f*cos(a),.937f*sin(a),.127f*f);
    ring(last,b,j);
    if(f>0)m.quad(last,b,b-n*.254f,last-n*.254f,arm);
    last=b;
   }
   auto text=[&](float x,float y,float size,string s,u32 ink,u32 neon){
    vec3 c=at(x*f,y,.148f*f);
    for(float side:{-1.f,1.f}){
     m.text(c+side*r*.018f,r*f,Y,size,s,{neon,LABEL,2.01f});
     m.text(c+side*Y*.018f,r*f,Y,size,s,{neon,LABEL,2.01f});
    }
    m.text(c+n*(.008f*f),r*f,Y,size,s,{ink,LABEL,.74f});
   };
   text(-.413f,1.808f,.814f,"生",0x146588,0x68f7ff);
   text(.413f,1.808f,.814f,"明",0x146588,0x68f7ff);
   text(0,0,1.197f,"押",0xb61709,0xffc435);
   m.circle(at(0,3.094f,.132f*f),r*.077f,Y*.077f,amber,13);
   m.circle(at(0,3.094f,.148f*f),r*.048f,Y*.048f,wine,12);
   m.light(at(.049f,1.633f,f*.947f),{.112f,1.924f,.577f},4.011f);
  }
 }
 void vertical(const string& label,int count,float size,float height,u32 ground,u32 pen)const{
  float width=size*1.14f;
  box(0,0,0,width+.104f,height+.117f,.27f,arm);
  for(float y:{-.361f,.361f}){
   box(-1.574f,y*height,0,3.21f,.057f,.062f,arm);
   m.bar(at(-2.919f,y*height+.77f,0),at(-.218f,y*height,0),.041f,.039f,arm);
  }
  for(float f:{-1.f,1.f}){
   face(0,0,f*.142f,width,height,{ground,PLAIN,.643f});
   for(float x:{-.481f,.481f})face(x*width,0,f*.148f,.017f,height*.976f,{pen,PLAIN,1.315f});
   for(float y:{-.484f,.484f})face(0,y*height,f*.148f,.961f*width,.02f,{pen,PLAIN,1.315f});
   for(int i=0;i<count;i++){
    auto p=at(0,height*((count-1)*.5f-i)*.868f/count,f*.153f);
    m.text(p,f*r,Y,size,label.substr(i*3,3),{pen,LABEL,1.26f});
   }
  }
  m.light(at(.47f,-.513f,1.12f),rgb(pen)*1.28f,4.871f);
 }
};

// Beyond Nanking Street the narrower stalls use roll-out tarpaulins,
// strings of pennants and bare pendants instead of the food carts.
namespace souvenirs {
inline constexpr vec3 origin(549.3f,0,1425.4f);
inline constexpr vec3 axis(.22995f,0,-.9732f),right(.9732f,0,.22995f);
inline constexpr float booths[]={6.61f,11.44f,16.27f,21.1f,25.93f,31.89f,36.72f,41.55f,46.38f,51.21f};
inline float centerX(float side){return -.63f+side*2.965f;}
inline vec3 lane(float x,float z,float h=.088f){return db.floorPoint(origin+axis*z+right*x,h);}
inline bool blocked(vec3 p){
 float x=dot(p-origin,right),d=dot(p-origin,axis);
 for(float z:booths)if(abs(d-z)<2.57f&&abs(x-centerX(x<0?-1.f:1.f))<1.484f)return true;
 return false;
}
// Shopkeepers face the gap in the hanging stock. Keep the small folded
// goods and printed cards in the same near-only batches as street fittings.
inline void display(const Bench& b,int kind,u32 seed,int quality){
 constexpr u32 colours[]={0x29354a,0xd73121,0xc48341,0x203337,0xece4d2,0x65839d,0x412d4e};
 constexpr auto place=std::array{"香港","廟街","九龍","佐敦"};
 struct Magnet{const char* zh;const char* en;};
 constexpr Magnet magnets[]={{"廟街","Temple St"},{"彌敦道","Nathan Rd"},{"尖沙咀","Tsim Sha Tsui"},
  {"蘭桂坊","Lan Kwai Fong"},{"佐敦","Jordan"},{"中環","Central"},{"銅鑼灣","Causeway Bay"},{"旺角","Mong Kok"}};
 const Paint frame{0x464448,METAL,.151f},tag{0xffbf35,PLAIN,.596f},paper{0xfff3d9,PLAIN,.439f};
 RNG rng(seed);
 auto& m=b.m;
 b.box(0,.881f,.828f,4.418f,.042f,.719f,frame);
 b.box(0,2.211f,.814f,4.603f,.036f,.033f,frame);
 for(int j=-4;j<=4;j++){
  float x=j*.488f;
  for(int h=0;h<4;h++)b.face(x,.918f+h*.036f,1.153f,.438f,.033f,{rng.pick(colours),PLAIN,.29f});
  b.box(x,1.078f,.841f,.441f,.06f,.631f,{rng.pick(colours),PLAIN,.3f});
  int count=1+rng.i(3);
  for(int i=0;i<count;i++)
   b.box(x+rng.range(-.023f,.023f),1.136f+.056f*i,.881f,.412f,.055f,.531f,{rng.pick(colours),PLAIN,.346f});
  if(quality==3){
   // Woven red, white and blue stripes and contrasting bag handles.
   if((j+kind)%3==0){
    for(int k=-1;k<=1;k++)
     b.face(x,1.624f+k*.106f,-.601f,.313f,.106f,k==0?paper:Paint(k>0?0xc5221a:0x26406f,PLAIN,.41f));
    for(float side:{-1.f,1.f})b.face(x+side*.095f,1.636f,-.594f,.027f,.406f,frame);
   }else{
    b.face(x,1.747f,-.599f,.289f,.012f,frame);
    b.face(x-.111f,1.722f,-.592f,.017f,.051f,tag);
    b.label(x,1.603f,-.601f,.194f,.093f,kind%2?"HK":"852",0xf0cd91,.312f);
   }
   m.text(b.at(x,1.112f+count*.056f,.887f),b.r,-b.n,.084f,"HK",{0xf9eac5,LABEL,.414f},.273f);
  }
 }
 for(float sign:{-1.f,1.f}){
  float pos=sign*(kind==1?1.179f:1.518f);
  if(kind==1||kind==3){
   // Printed shirts draped over the rail, with a folded hem and short sleeves.
   for(int i=0;i<(kind==1?2:1);i++){
    float x=kind==1?pos+(i-.5f)*.827f:pos;
    float y=rng.range(1.77f,1.843f);
    u32 colour=rng.pick(colours);
    Paint cloth(colour,PLAIN,.328f);
    auto point=[&](float a,float h,float z=0.f){return b.at(x+a,y+h,.853f+z);};
    for(float side:{-1.f,1.f}){
     float f=side*.15f;
     m.bar(b.at(x,2.211f,.814f),point(f,.241f),.018f,.019f,frame);
     m.quad(point(side*.161f,.061f),point(side*.331f,.008f,.016f),
            point(side*.413f,.162f),point(side*.153f,.265f,-.009f),cloth);
     m.quad(point(0,-.309f,.061f),point(side*.217f,-.294f,-.027f),
            point(side*.191f,.246f),point(0,.294f),cloth);
    }
    m.tri(point(-.087f,.278f,.014f),point(.087f,.278f,.014f),point(0,.19f,.021f),frame);
    u32 ink=colour==0xece4d2?0xa0261b:0xffeaaa;
    b.label(x,y+.059f,.909f,.295f,.133f,rng.pick(place),ink,.51f);
    if(quality==3)b.label(x,y-.05f,.917f,.278f,.049f,"HONG KONG",ink,.51f);
   }
  }else{
   // Harbour postcards, souvenir street signs and boxed electronics.
   // The centre of the counter stays open for the vendor.
   float x=pos+sign*rng.range(-.313f,.039f);
   b.box(x,1.662f,.777f,1.068f,1.039f,.046f,frame);
   if(kind==2){
    b.face(x,1.705f,.804f,1.027f,.839f,paper);
    int first=rng.i(std::size(magnets));
    for(int h=0;h<3;h++)for(int col=0;col<2;col++){
     float cx=x+(col-.5f)*.498f,cy=1.437f+h*.267f;
     int k=h*2+col;
     if((k+(sign>0))%3==0){
      float crop=col?.095f:.011f;
      m.rect(b.at(cx,cy,.814f),b.r*.463f,Y*.229f,{0xffffff,POSTER,.23f},
             vec2(crop,.824f),vec2(crop+.227f,.924f));
     }else{
      const auto& road=magnets[(first+k)%std::size(magnets)];
      b.face(cx,cy,.814f,.467f,.234f,{(h+col)%2?0x0b6252u:0x1e384du,PLAIN,.25f});
      b.label(cx,cy+.045f,.821f,.418f,.099f,road.zh,0xfffcf4,.586f);
      b.label(cx,cy-.067f,.821f,.419f,.066f,road.en,0xfffcf4,.586f);
     }
    }
   }else for(float f:{-1.f,1.f})
    m.rect(b.at(x+.264f*f,1.705f,.804f),b.r*(.522f*f),Y*.946f,{0xffffff,SHOP,.236f},
           vec2(.338f,.392f),vec2(.438f,.641f));
  }
  float offset=sign*rng.range(.551f,1.976f);
  b.face(offset,.847f,1.254f,.544f,.221f,tag);
  constexpr const char* prices[][2]={{"$35","2 / $60"},{"$50","2 / $90"},{"3 / $20","5 / $30"},{"$65","2 / $120"}};
  b.label(offset,.85f,1.26f,.485f,.148f,prices[kind][sign>0],0xa71b0d);
  if(quality==3){
   b.face(pos,1.365f,1.171f,.419f,.161f,paper);
   b.label(pos,1.365f,1.179f,.396f,.119f,"特價",0xba2717);
   b.box(pos,1.239f,1.149f,.019f,.298f,.017f,frame);
  }
 }
}
inline void draw(Groups& fixtures,int quality){
 const Paint pipe{0x787e85,METAL,.173f},warm{0xffecb2,PLAIN,2.1f};
 constexpr u32 sheets[]={0x26657a,0x296354,0x93362c,0x394575};
 constexpr u32 bags[]={0xc62d28,0x354151,0xcea550,0x4c83a5,0xa93742,0x845d45};
 int j=0;
 for(float z:booths){
  auto& m=fixtures.get(lane(0,z),14);
  RNG rng(412090+j++);
  if(j%2){
   vec3 last=lane(-7.581f,z,4.817f);
   for(int i=-10;i<=10;i++){
    auto p=lane(i*.643f,z,4.03f+.00585f*i*i);
    m.bar(last,p,.013f,.013f,pipe);last=p;
    m.tri(p+right*.219f,p-right*.219f,p-Y*.464f+axis*rng.range(.033f,.208f),
          {i%4?0xf35223u:0xffac37u,PLAIN,.31f});
   }
   m.bar(last,lane(7.5f,z,4.817f),.013f,.013f,pipe);
  }
  for(float s:{-1.f,1.f}){
   auto p=lane(centerX(s),z);
   Bench bench(m,p,-s*axis);
   if(quality>=2)display(Bench(fixtures.detail(p),p,-s*axis),(j+(s>0))%4,53604u+j*2+(s>0),quality);
   Paint cloth(rng.pick(sheets),PLAIN,.17f);
   for(float w:{-1.f,1.f}){
    for(float side:{-1.f,1.f})bench.box(2.279f*side,1.323f,w*1.169f,.048f,2.863f,.045f,pipe);
    bench.box(0,2.504f,w*1.169f,4.65f,.039f,.056f,pipe);
    for(int k=0;k<11;k++){
     vec3 a=bench.at((k-5.5f)*.43f,2.417f,w*1.391f),b=a+bench.r*.43f;
     vec3 delta=bench.n*(-w*1.391f)+Y*.532f;
     Paint stripe=k%2?Paint(0xd3c4a4,PLAIN,.159f):cloth;
     m.quad(a,b,b+delta,a+delta,stripe);
     m.quad(a-Y*.176f,b-Y*.176f,b,a,stripe);
    }
    bench.box(1.134f*w,.432f,.786f,2.207f,.783f,.864f,cloth);
    bench.box(1.134f*w,.845f,.786f,2.237f,.046f,.912f,pipe);
    auto bulb=bench.at(1.124f*w,2.136f,1.22f);
    m.bar(bulb,bulb+Y*.341f,.015f,.016f,pipe);
    m.rod(bulb,bulb+Y*.145f,.043f,warm,6);
    if(quality)m.pane(bulb+Y*.052f,bench.r*1.042f,Y*1.042f,{0xffca70,88,.43f});
   }
   m.light(bench.at(0,2.066f,1.276f),{2.1f,1.412f,.83f},4.847f);
   // A clothes rail or luggage display behind the counter. Hanging
   // stock faces inwards, keeping the outer pavement clear.
   bench.box(0,2.16f,-.882f,4.603f,.036f,.033f,pipe);
   bench.box(0,.564f,-1.092f,4.604f,1.093f,.041f,cloth);
   if(j%2==int(s>0)){
    m.rect(bench.at(0,1.41f,-.915f),bench.r*4.534f,Y*1.771f,{0xffffff,SHOP},
           vec2(430,932)/1254.f,vec2(826,1204)/1254.f);
   }
   for(int h=-4;h<=4;h++){
    float x=h*.488f;
    u32 color=rng.pick(bags);
    bench.box(x,.973f,.828f,.434f,rng.range(.146f,.32f),.639f,{color,PLAIN,.273f});
    if(!quality)continue;
    auto c=bench.at(x,1.646f,-.64f);
    bench.box(x,1.673f,-.703f,.41f,.564f,.181f,{color,PLAIN,.34f});
    for(float w:{-.095f,.095f})m.bar(c+bench.r*w+Y*.25f,c+bench.r*w+Y*.53f-bench.n*.245f,.024f,.024f,pipe);
    bench.face(x,1.624f,-.608f,.317f,.326f,{rgb(color)*.714f,PLAIN,.298f});
    bench.face(x,1.872f,-.603f,.079f,.038f,{0xffdda1,PLAIN,.677f});
   }
  }
 }
}
} // namespace souvenirs

inline vec3 lane(float x,float d,float level=.098f){
 return db.floorPoint(origin+across*x+north*d,level);
}
// Pedestrianised paving and yellow lane lines stop before Nanking Street.
inline void paving(Mesh& m){
 auto pos=[](float x,float z){return origin+across*x+north*z;};
 size_t begin=m.v.size();
 Surface::groundPoly(m,{pos(-2.51f,-5.7f),pos(1.11f,-5.7f),pos(1.11f,.06f),pos(-2.51f,.06f)},
   {0xfba187,53,.037f},.090f,.268f);
 Surface::groundPoly(m,{pos(-2.51f,.06f),pos(1.11f,.06f),pos(4.f,3.18f),pos(3.41f,48.57f),pos(-3.64f,48.57f)},
   {0xfba187,53,.037f},.09f,.268f);
 for(size_t j=begin;j<m.v.size();j++){
  auto& v=m.v[j];auto q=v.pos-origin;
  v.uv=vec2(dot(q,across+north),dot(q,across-north))*.204f;
 }
 for(float s:{-1.f,1.f})
  Surface::strip(m,pos(s*1.656f,4.23f),pos(s*1.656f,48.35f),across,.088f,.101f,{0xf6c244,52,.09f});
}
// Street plates, back painted red, and the part-time pedestrian barriers.
// Leave the middle of the approach open to the player.
inline void entrance(Mesh& m){
 Paint rail(0x444c4d,METAL,.188f);
 for(float s:{-1.f,1.f}){
  auto pole=lane(s<0?-3.058f:5.167f,-7.545f,.181f);
  vec3 c=pole+Y*2.821f;
  m.rod(pole-Y*.201f,c,.037f,rail,9);
  m.tube(c-north*.003f,c-north*.062f,.396f,.389f,0xccc8b7,28);
  c-=north*.067f;
  m.circle(c,across*.379f,Y*.379f,{0xd02d1e,PLAIN,.439f},28);
  m.rect(c-north*.009f,across*.585f,Y*.135f,{0xffeddb,PLAIN,.714f});
  auto q=lane(s<0?-1.57f:1.647f,-6.186f,s<0?.103f:.179f);
  auto r=unit(across+north*(s*.067f));
  auto n=out(r);
  for(float f:{-1.f,1.f}){
   auto base=q+r*(f*.411f);
   m.rod(base-Y*.084f,base+Y*.863f,.023f,rail,7);
   m.bar(base-n*.206f,base+n*.206f,.046f,.059f,rail);
   m.rod(q+r*(f*.661f)+Y*.433f,q+r*(f*.661f)+Y*.863f,.022f,rail,7);
  }
  for(float y:{.433f,.863f})m.rod(q+Y*y-r*.661f,q+Y*y+r*.661f,.022f,rail,7);
  q+=Y*.65f;
  m.box(q,r,.78f,.367f,.018f,{0xf6c642,PLAIN,.211f});
  m.text(q+n*.014f+Y*.067f,r,Y,.061f,"Part-time Pedestrian Area",{0x201c17,LABEL,.074f},.733f);
  m.text(q+n*.014f-Y*.063f,r,Y,.078f,"部分時間行人專用區",{0x201c17,LABEL,.074f},.739f);
 }
}

inline constexpr float booths[]={6.61f,9.78f,12.85f,15.92f,19.f,21.99f,26.24f,29.3f,32.34f,35.42f,39.83f,42.92f,46.01f};
inline float centerX(float side,float d){return side*3.395f+.408f-.011f*d;}


// Keep the two shopfront pavements and the lane open. The pillar radius
// includes the plinth and the same 18 cm walking margin used for buildings.
inline bool blocked(vec3 p){
 if(p.x<524||p.x>570||p.z<1363||p.z>1499||p.y<4.5f||p.y>7.5f)return false;
 if(p.z<1439)return souvenirs::blocked(p);
 float x=dot(p-origin,across),d=dot(p-origin,north);
 if(d<-4.f){
  vec3 r=unit(vec3(6.426f,0,1.79f));
  for(float s:{-1.f,1.f})if(dist(p,gateway+r*(s*3.334f))<.681f)return true;
  return false;
 }
 if(d<4.96f||d>47.68f||abs(x)<1.746f||abs(x)>5.185f)return false;
 for(float z:booths)
  if(abs(d-z)<1.59f&&abs(x-centerX(x<0?-1.f:1.f,z))<1.239f)return true;
 return false;
}

// Two continuous, counter-moving lines of walkers. Sheltered vendors and
// their customers share the city's animated character and distance budgets.
template<class People>
inline void shoppers(People& people,const Camera& cam,float time,int quality){
 if(dist(cam.eye,origin+north*59.f)>112.f||abs(cam.eye.y-6.1f)>14.f)return;
 auto add=[&](vec3 p,vec3 facing,float phase,u32 id,bool idle){
  float d=distance(p,cam.eye);
  if(d>(quality?52.f:26.f)||dist(p,cam.eye)<.78f||dot(p-cam.eye,cam.dir)<-.5f||
     !cam.intersects(p-vec3(.69f,.12f,.69f),p+vec3(.69f,2.1f,.69f)))return;
  people.push_back({p,facing,phase,d,id,false,false,idle});
 };
 if(dist(cam.eye,souvenirs::origin+souvenirs::axis*29.f)<76.f){
  for(int i=0;i<22;i++){
   u32 id=hash32(4129712u+i);
   RNG rng(id);
   float speed=rng.range(.871f,1.302f);
   float t=mod(time*speed+(i+rng.range(-.25f,.25f))*(102.f/22.f),102.f);
   float s=t<51.f?1.f:-1.f;
   float z=(s>0?t:102.f-t)+3.225f;
   auto p=souvenirs::lane(-.63f+s*rng.range(.419f,1.038f),z);
   add(p,souvenirs::axis*s,time*speed/2.6f+rng.f(),id,false);
  }
  for(int i=0;i<int(std::size(souvenirs::booths));i++)for(float s:{-1.f,1.f}){
   u32 id=hash32(3141195u+i*2+(s>0));
   RNG rng(id);
   if(rng.yes(.35f))continue;
   float z=souvenirs::booths[i]+rng.range(-.307f,.307f);
   auto p=souvenirs::lane(souvenirs::centerX(s)+s*.117f,z,.143f);
   add(p,-s*souvenirs::right,0,id,true);
  }
 }
 if(dist(cam.eye,origin+north*21.f)>77.f)return;
 for(int i=0;i<33;i++){
  u32 id=hash32(9136521u+i);
  RNG rng(id);
  float speed=rng.range(.894f,1.228f);
  float t=mod(time*speed+(i+rng.range(-.21f,.21f))*(97.f/33.f),97.f);
  float side=t<48.5f?1.f:-1.f;
  float d=(side>0?t:97.f-t)+.661f;
  float x=side*rng.range(.587f,1.16f)+.217f-.008f*d;
  float curve=smoothstep(.667f,1.62f,d)*(1.f-smoothstep(48.19f,49.16f,d));
  float turn=d>24.f?-1.f:1.f;
  add(lane(x*curve,d),unit(north*side*curve+turn*across*(1-curve)),time*speed/2.6f+rng.f(),id,false);
 }
 for(int i=0;i<int(std::size(booths));i++)for(float s:{-1.f,1.f}){
  float z=booths[i],x=centerX(s,z);
  u32 id=hash32(3104121u+i*2+(s>0));
  RNG rng(id);
  vec3 pos=lane(x+s*.133f,z+rng.range(-.47f,.47f),.14f);
  add(pos,unit(across*(-s)+north*rng.range(-.349f,.349f)),0,id,true);
  if(rng.yes(.62f)){
   auto point=lane(x-s*1.57f,z+rng.range(-1.f,.884f));
   add(point,unit(across*s+north*rng.range(-.396f,.41f)),0,id+3,true);
  }
 }
}
inline void build(Groups& fixtures,Key k,int quality){
 if(k==key(souvenirs::origin)){souvenirs::draw(fixtures,quality);return;}
 if(k!=key(gateway))return;
 auto p=db.floorPoint(gateway,.098f);
 auto& gate=fixtures.get(p,16);
 Paifang(gate,p,unit(vec3(6.426f,0,1.79f))).build(quality);
 entrance(gate);
 // Spill from the shop windows at the two corners of Jordan Road.
 gate.light(lane(-5.84f,-3.3f,3.519f),{1.963f,.764f,.219f},6.915f);
 gate.light(lane(5.77f,-3.31f,3.411f),{.536f,1.17f,1.462f},6.869f);
 auto blade=[&](float x,float z,float h){
  auto q=lane(x,z,h);
  return Blade(fixtures.get(q,15),q,across);
 };
 blade(-4.416f,19.561f,5.396f).pawn();
 blade(-5.123f,10.76f,8.084f).vertical("永旺麻雀娛樂",6,.819f,5.574f,0x211c23,0xffc167);
 blade(-5.566f,5.871f,10.537f).vertical("植麗素國際美容",7,.776f,6.347f,0xbe1314,0xeafeff);
 paving(fixtures.get(lane(0,20.f),19));
 for(int i=0;i<16;i++)garland(fixtures,i==0?1.45f:6.14f+(i-1)*2.953f,i,quality);
 for(int i=0;i<int(std::size(booths));i++)for(float s:{-1.f,1.f}){
  float d=booths[i];
  auto c=lane(centerX(s,d),d,.13f);
  int food=(i*3+(s>0?0:1))%8;
  Stand stall(fixtures.get(c,11),c,-s*north);
  stall.awning(food,i,s,quality);
  stall.counter(food,i,s,quality,132176u+i*2+(s>0));
 }
}
} // namespace temple_street
