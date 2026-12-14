#pragma once
#include "mesh.hpp"
#include "facade_districts.hpp"
#include "roof_tanks.hpp"
#include "foliage.hpp"

// Roof details are local to the parcel. The plan shape and the maximum
// surveyed elevation are retained even on pitched and curved surfaces.
namespace roofs {
constexpr int finish=63;
inline vector<Feature> annotations(Key key){
 static Pack archive;
 if(archive.file.empty())archive.open("roofs");
 return archive.load(key);
}
// Use the longest surveyed edge as a low eave on unknown flat roofs. U
// follows that edge, V increases towards the inside of either ring winding.
// The shader and the small physical scuppers share metre coordinates.
struct Eave {
 vec3 p{},r=X,d=Z;
 float span=0;
 explicit Eave(const vector<vec3>& points){
  if(points.size()<2)return;
  auto a=points.back();
  float area=0,longest=0;
  for(auto b:points){
   auto delta=horiz(b-a);
   vec2 u=flat(a-points[0]),v=flat(b-points[0]);
   area+=u.x*v.y-u.y*v.x;
   float l=len2(delta);
   if(l>longest){longest=l;p=at(a,0);r=delta;}
   a=b;
  }
  span=sqrt(longest);
  r=unit(r);d=out(r)*(area<0?-1.f:1.f);
 }
 vec2 local(vec3 pos)const{return {dot(pos-p,r),dot(pos-p,d)};}
 int inlets()const{return span<4.2f?0:clamp(int(floor(span/9.f+.5f)),1,10);}
 void scuppers(Mesh&m,float level)const{
  int count=inlets();
  for(int j=0;j<count;j++){
   auto foot=at(p,level)+r*(span*(j+.5f)/count)+d*.102f;
   m.rect(foot+Y*.091f,r*.377f,Y*.176f,{0x283134,METAL});
   m.rect(foot+d*.012f+Y*.182f,r*.421f,Y*.036f,{0x727c7e,METAL});
  }
 }
};
struct Profile {
 const Feature *tag=nullptr;
 vector<const Feature*> fixtures;
 vec3 along=X,across=Z,center{};
 float halfWidth=0,halfLength=0,rise=0;
 int shape=0,surface=0;
 bool house=false;
 string number;
 u32 color=0;
 Profile(const Feature&f,const vector<Feature>&items){
  for(const auto&v:items){
   if(v.id!=f.id||v.p.size()<3||dist(v.p[0],f.p[0])>.05f)continue;
   if(v.k!=80){fixtures.push_back(&v);continue;}
   tag=&v;
   shape=v.sub;surface=v.flags&127;house=(v.flags&128)!=0;
   auto sep=v.name.find('|');
   if(sep==6)color=u32(std::strtoul(v.name.c_str(),nullptr,16));
   if(house&&sep!=string::npos)number=v.name.substr(sep+1);
   if(shape<2||v.a<.12f)continue;
   rise=min(v.a,max(0.f,f.b-f.a-2.6f));
   center=at(v.p[1],f.b-rise);
   along=unit(horiz(v.p[2]));
   across=out(along);
   halfWidth=max(.2f,v.p[1].y*.5f);
   halfLength=max(.2f,v.p[2].y*.5f);
  }
 }
 Paint material(const Feature&f)const{
  RNG dice(f.id^0x2ccc3de1U);
  constexpr u32 hues[]={0x96948a,0x939c9d,0x9b9b93,0x567883,0x90503d,0x576842,0x909a96,0x755b49,0x696d6d,0x59636b};
  u32 tint=color?color:hues[clamp(surface,0,9)];
  if(!color&&!surface&&shape>=2){
   constexpr u32 pitches[]={0x8e604e,0x76635c,0x587175,0x949795,0x815345,0x8b6558,0x747f8a};
   tint=pitches[dice.i(7)];
  }
  float mat=float(surface?surface:shape>=2?1:0);
  // A small negative tag identifies the finish without creating a glow.
  return {rgb(tint)*dice.range(.83f,1.08f),finish,-mat};
 }
 // h(t) is a lower envelope of linear functions. Clip a concave outline
 // once per face, then raise its vertices. Narrow annexes
 // retain their outline.
 struct Plane{vec3 slope;float bias;};
 vector<Plane> planes()const{
  vec3 a=across/halfWidth,b=along/halfLength;
  if(shape==3)return {{a*.5f,.5f}};
  vector<Plane> p;
  if(shape==4||shape==7){
   constexpr int pieces=8;
   for(int i=1;i<=pieces;i++){
    float s=(i-1)*PI/pieces,t=i*PI/pieces;
    float m=(sin(t)-sin(s))/(cos(t)-cos(s));
    p.push_back({a*m,sin(s)-m*cos(s)});
   }
   if(shape==7)for(int j=0;j<8;j++){
    float u=2*j*PI/8;
    p.push_back({(cos(u)*a+sin(u)*b)*.67f,1.157f});
   }
   return p;
  }
  p.push_back({a,1});p.push_back({-a,1});
  if(shape==5||shape==6){
   float k=shape==5?max(1.f,halfLength/halfWidth):1.f;
   p.push_back({b*k,k});p.push_back({-b*k,k});
  }
  return p;
 }
 void cover(Mesh&m,const Feature&f)const{
  vector<vec3> outline=f.p;
  for(auto&v:outline)v.y=f.b;
  Paint paint=material(f);
  if(rise<.1f){
   Eave edge(outline);
   // Reserve -1..-9 for surveyed roof finishes. An inferred deck also
   // carries the low edge's length, independent of atlas mip level.
   if(!surface)paint.e=-16.f-edge.span;
   size_t start=m.v.size();
   m.polygon(outline,{},paint);
   for(size_t j=start;j<m.v.size();j++)m.v[j].uv=edge.local(m.v[j].pos);
   return;
  }
  auto faces=planes();
  vector<vector<array<float,2>>> ring(1);
  for(auto p:outline)ring[0].push_back({p.x,p.z});
  auto indices=mapbox::earcut<u32>(ring);
  for(auto&face:faces){
   auto lifted=[&](vec3 p){
    return at(p,center.y+rise*clamp(face.bias+dot(face.slope,p-center),0.f,1.f));
   };
   // Clip in the parcel's local plane. Retain the same boundary for both
   // halves of a ridge, including where it passes right through a corner.
   auto side=[&](vec3 p,const Plane&o){return dot(p-center,face.slope-o.slope)+face.bias-o.bias;};
   vector<vec3> input,output;
   input.reserve(10);output.reserve(10);
   for(size_t i=0;i<indices.size();i+=3){
    input={outline[indices[i]],outline[indices[i+1]],outline[indices[i+2]]};
    for(auto&o:faces){
     if(&face==&o)continue;
     output.clear();
     auto a=input.back();float da=side(a,o);
     for(auto b:input){
      float db=side(b,o);
      if((da<0&&db>0)||(da>0&&db<0))output.push_back(mix(a,b,clamp(da/(da-db),0.f,1.f)));
      if(db<=0)output.push_back(b);
      a=b;da=db;
     }
     input.swap(output);
     if(input.size()<3)break;
    }
    for(size_t k=2;k<input.size();k++){
     vec3 a=lifted(input[0]),b=lifted(input[k-1]),c=lifted(input[k]);
     if(abs(cross(b-a,c-a).y)<.00001f)continue;
     if(cross(b-a,c-a).y<0)std::swap(b,c);
     vec3 n=unit(cross(b-a,c-a),Y);
     for(auto p:{a,b,c}){
      vec2 uv(dot(p-center,along),dot(p-center,across));
      m.idx.push_back(m.v.size());m.vertex(p,n,uv,paint);
     }
    }
   }
   vec3 a=outline.back();
   for(auto b:outline){
    float lo=0,hi=1;
    for(auto&o:faces){
     float s=side(a,o),t=side(b,o);
     if(s>0&&t>0){hi=-1;break;}
     if((s>0)!=(t>0)){
      float u=s/(s-t);if(s>0)lo=max(lo,u);else hi=min(hi,u);
     }
    }
    if(hi>lo+.00001f){
     vec3 u=lifted(mix(a,b,lo)),v=lifted(mix(a,b,hi));
     if(max(u.y,v.y)>center.y+.004f){
      // A gable end is masonry. Vertical cladding finishes below a thin
      // fascia which closes the edge of the roof sheet.
      m.quad(at(u,center.y-.032f),at(v,center.y-.032f),v,u,
             {0xa39d90,PLASTER},{0,0},{dist(u,v)*.41f,rise*.52f});
      if(dist(u,v)>.09f)m.bar(u,v,.085f,.096f,{0x666360,METAL});
     }
    }
    a=b;
   }
  }
 }
 void equipment(Mesh&m)const{
  for(const auto*ptr:fixtures){
   const auto&f=*ptr;
   vec3 d=unit(horiz(f.p[2])),r=out(d),p=f.p[1]+Y*.121f;
   if(f.k==81){
    // Individual tilted photovoltaic rows with support rails. The rows
    // are constrained by the observed array rather than the roof extent.
    int rows=clamp(int(round(f.a/1.76f)),1,29);
    int panels=clamp(int(round(f.b/1.14f)),1,89);
    float step=f.a/rows;
    for(int k=0;k<rows;k++){
     vec3 c=p+r*((k+.5f)*step-f.a*.5f)+Y*.29f;
     vec3 slope=r*step*.94f+Y*.29f;
     m.box3(c,d*f.b,slope,unit(cross(d,slope))*.069f,{0x1f3848,METAL});
     for(int j=0;j<=panels;j++){
      auto base=c+d*(f.b*(float(j)/panels-.5f))+Y*.044f;
      m.bar(base-slope*.5f,base+slope*.5f,.03f,.031f,{0x99a9b0,METAL});
     }
     for(float side:{-.39f,.39f})
      m.box(c+slope*side-Y*.192f,d,f.b,.38f,.067f,0x565c5f);
    }
   }else if(f.k==82){
    float radius=.47f*min(f.a,f.b);
    m.circle(p,d*radius,r*radius,0x496a59,36);
    p.y+=.052f;
    for(int j=0;j<28;j++){
     auto pt=[&](float i){float a=i*PI/14;return p+(d*cos(a)+r*sin(a))*radius*.89f;};
     m.bar(pt(j),pt(j+1),.29f,.055f,0xf5edbd);
    }
    m.box(p,d,radius*.63f,.067f,radius*.115f,0xfaf5e2);
    for(float side:{-.28f,.28f})m.box(p+d*radius*side,r,radius,.066f,radius*.115f,0xfaf5e2);
   }
  }
 }
};

// Inscribe the machinery in the roof boundary. A mean vertex or bounding
// box centre may be over the street for L- and U-shaped blocks.
struct Pad{vec3 p{};float space=0;};
inline float clearance(const vector<vec3>&polygon,vec3 p){
 bool inside=false;float d=1e8f;
 auto a=polygon.back();
 for(const auto&b:polygon){
  if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)inside=!inside;
  d=min(d,len2(horiz(p-foot(p,a,b))));
  a=b;
 }
 return inside?sqrt(d):0.f;
}
struct Plant{
 Eave eave;
 vec3 r,d;
 vector<Pad> pads;
 static float headroom(const Feature&f,size_t index){
  // The main core may carry an aerial above the service room. Other
  // pads only need space for cooling, water, planting or collectors.
  return !index&&f.b-f.a>10.f?9.1f:3.1f;
 }
 using Allowance=float(*)(vec3,float,float);
 explicit Plant(const Feature&f,Allowance allowance=nullptr):eave(f.p),r(eave.r),d(out(r)){
  if(f.p.size()<3)return;
  vec3 low=f.p[0],high=f.p[0];
  for(vec3 b:f.p){low=min(low,b);high=max(high,b);}
  if(min(high.x-low.x,high.z-low.z)<4.4f)return;
  vector<Pad> possible;
  int cells=f.p.size()<7?3:5;
  for(int j=0;j<cells;j++)for(int k=0;k<cells;k++){
   auto point=at(mix(low,high,vec3((j+.5f)/cells,0,(k+.5f)/cells)),f.b);
   float radius=clearance(f.p,point)-.24f;
   if(radius>=2.15f)possible.push_back({point,min(7.7f,radius)});
  }
  std::stable_sort(possible.begin(),possible.end(),[](auto&a,auto&b){return a.space>b.space;});
  for(auto&candidate:possible){
   bool free=true;
   for(auto&a:pads)if(dist(a.p,candidate.p)<a.space+candidate.space+.23f)free=false;
   if(!free)continue;
   if(allowance)candidate.space=allowance(candidate.p,candidate.space,headroom(f,pads.size()));
   if(candidate.space>=2.15f)pads.push_back(candidate);
   if(pads.size()>=4)break;
  }
 }
 Deck liftRoom(Mesh&m,Pad pad,vec3 tint,bool close)const{
  auto p=pad.p;
  float w=min(5.52f,pad.space*1.38f),z=min(4.44f,pad.space*1.14f),h=2.74f;
  m.box(p+Y*h*.5f,r,w,h,z,{tint,CONCRETE});
  m.box(p+Y*(h+.092f),r,w+.154f,.184f,z+.144f,{0x888d8a,SLAB});
  vec3 door=p+d*(z*.5f+.051f)-r*(w*.175f);
  m.box(door+Y*1.055f,r,1.08f,2.11f,.137f,{0x424e50,METAL});
  m.box(door+Y*2.166f+d*.187f,r,1.51f,.094f,min(.58f,pad.space*.215f),{0xa5aaa0,CONCRETE});
  vec3 vent=p-d*(z*.5f+.062f)+Y*1.72f;
  m.box(vent,r,w*.65f,.91f,.156f,{0x494e4e,METAL});
  Deck roof{p+Y*(h+.184f),vec2(w,z)*.5f};
  if(!close)return roof;
  // Folded metal door, louvred kick panel, shallow light and a separate
  // weatherproof distribution box. Surface details share the outer plane.
  auto face=door+d*.079f;
  m.rect(face+Y*1.043f,r*.947f,Y*1.988f,{mix(tint,vec3(.31f,.389f,.423f),.71f),METAL});
  m.rect(face+d*.012f+Y*.427f,r*.716f,Y*.37f,{0x394244,SHUTTER},{0,0},{.53f,.36f});
  m.rect(face+d*.013f+Y*.109f,r*.945f,Y*.126f,{0x788385,METAL});
  m.box(face+r*.335f+d*.052f+Y*1.016f,r,.158f,.043f,.078f,{0xb7b5a4,METAL});
  m.rect(door+d*.188f+Y*2.114f,r*.413f,d*.163f,{0xffe6bc,PLAIN,.43f});
  auto box=p+r*(w*.219f)+d*(z*.5f+.061f)+Y*1.313f;
  m.rect(box-d*.034f,r*.056f,Y*2.615f,{0x635f55,METAL});
  m.box(box,r,.429f,.56f,.141f,{0x636965,METAL});
  m.rect(box+d*.083f,r*.388f,Y*.493f,{0x8e958e,METAL});
  m.rect(box+d*.092f+Y*.112f,r*.207f,Y*.076f,{0xcbb387,PLAIN});
  m.rect(roof.p+Y*.008f,r*(w+.15f),-d*(z+.141f),{0x838981,finish,-16.f},{0,0},{w+.15f,z+.141f});
  for(int i=0;i<7;i++)m.rect(vent-Y*(.334f-i*.108f)-d*.116f,r*(w*.67f),Y*.055f,{0x929d9d,METAL});
  vec3 foot=p+r*(w*.5f+.139f);
  for(float sign:{-1.f,1.f})m.bar(foot+d*sign*.23f,foot+d*sign*.23f+Y*3.13f,.043f,.043f,{0x495554,METAL});
  for(int i=0;i<10;i++)m.box(foot+Y*(.196f+i*.29f),d,.51f,.033f,.052f,{0x7d8c91,METAL});
  return roof;
 }
 void condenser(Mesh&m,Pad pad,bool close,u32 id=0)const{
  vec3 c=pad.p;
  int units=clamp(int(pad.space*.78f),1,4);
  constexpr u32 finishes[]={0x949e9e,0x9b9f8c,0x757f81,0xaab1ac};
  Paint casing(finishes[id%4],METAL),iron(0x333e40,METAL);
  m.box(c+Y*.135f,r,units*1.92f,.27f,2.58f,0x706f69);
  for(int i=0;i<units;i++){
   vec3 p=c+r*((i-(units-1)*.5f)*1.92f);
   m.box(p+Y*.985f,r,1.65f,1.51f,2.23f,casing);
   for(float sign:{-1.f,1.f}){
    m.box(p+Y*.977f+d*sign*1.126f,r,1.48f,1.17f,.062f,iron);
    if(close)for(int j=0;j<5;j++)m.rect(p+Y*(.5f+.221f*j)+d*(1.17f*sign),r*1.53f,Y*.065f,casing);
   }
   for(float side:{-.51f,.51f}){
    vec3 hub=p+d*side+Y*1.756f;
    m.circle(hub,r*.426f,-d*.426f,0x272d2c,12);
    if(!close)continue;
    for(int k=0;k<6;k++){
     vec3 axis=forward(k*PI/3+.31f*i+.05f*(id&15));
     m.rect(hub+axis*.218f+Y*.026f,axis*.34f,-out(axis)*.103f+Y*.028f,{0x4b5657,METAL});
    }
    m.circle(hub+Y*.061f,r*.117f,-d*.117f,0x738387,8);
   }
  }
  auto q=c-d*1.18f+Y*.77f;
  m.box(q-d*.166f,r,units*1.87f,.52f,.52f,casing);
  m.box(q-d*.624f-Y*.26f,r,.55f,1.02f,.531f,casing);
 }
 // Alternative equipment on the same inscribed pads used by the tanks.
 // Keep the frame corners, overhangs and rails within the available circle.
 void collector(Mesh&m,Pad pad,bool close)const{
  float w=min(8.f,pad.space*1.36f),z=min(4.42f,pad.space*1.04f);
  vec3 slope=d*z+Y*.647f,p=pad.p+Y*.743f,up=unit(cross(slope,r));
  Paint rack(0x606d71,METAL),edge(0x9ca8a7,METAL);
  for(float a:{-.39f,.39f})for(float b:{-.39f,.39f}){
   auto q=p+r*(w*a)+slope*b;
   m.bar(at(q,pad.p.y),q,.067f,.069f,rack);
  }
  m.box3(p,r*w,slope,up*.102f,rack);
  auto face=p+up*.061f;
  m.rect(face,r*(w-.094f),-slope*.969f,{0x25445f,GLASS});
  int cols=clamp(int(w/1.03f),2,8);
  for(int j=1;j<cols;j++)
   m.rect(face+up*.018f+r*(w*(float(j)/cols-.5f)),r*.034f,-slope,edge);
  m.rect(face+up*.018f,r*w,-unit(slope)*.052f,edge);
  if(close)for(int j=1;j<10;j++)if(j!=5)
   m.rect(face+up*.015f+slope*(.1f*j-.5f),r*(w-.09f),-unit(slope)*.013f,{0x69808f,METAL});
 }
 void roofScreen(Mesh&m,Pad pad,vec3 tint,bool close)const{
  float w=min(5.41f,pad.space*1.28f),z=min(4.33f,pad.space*.99f),h=min(2.84f,pad.space*.68f);
  vec3 c=pad.p+Y*(h*.5f);
  m.box(c,r,w,h,z,{0x3e494d,SHUTTER});
  m.box(c+Y*h*.5f,r,w+.141f,.162f,z+.146f,{tint,METAL});
  for(float side:{-.5f,.5f}){
   for(float end:{-.5f,.5f})m.box(c+r*(w*end)+d*(z*side),r,.131f,h,.127f,{tint,METAL});
   for(int j=1;j<=(close?7:3);j++){
    float y=(float(j)/(close?8:4)-.5f)*h;
    m.rect(c+d*((z+.064f)*side)+Y*y,r*w,Y*.093f,{tint,METAL});
    m.rect(c+r*((w+.064f)*side)+Y*y,d*z,Y*.093f,{tint,METAL});
   }
  }
 }
 void terrace(Mesh&m,Pad pad,vec3 pigment,bool close)const{
  float w=min(6.7f,pad.space*1.27f),z=min(4.5f,pad.space);
  vec3 p=pad.p,top=p+Y*2.42f;
  Paint frame(0x6e6354,METAL);
  for(float side:{-.445f,.445f}){
   for(float end:{-.445f,.445f})
    m.box(p+r*(w*end)+d*(z*side)+Y*1.21f,r,.11f,2.42f,.11f,frame);
   m.box(top+d*(z*side),r,w,.151f,.127f,frame);
   auto trough=p+d*(z*side)+Y*.282f;
   m.box(trough,r,w*.79f,.56f,.478f,{0xb69b77,PLASTER});
   m.box(trough+Y*.352f,r,w*.74f,.334f,.434f,{0x46673f,PLAIN});
   if(close)for(int j=0;j<11;j++){
    auto stem=trough+r*(w*(j-5)*.064f)+Y*.496f;
    auto tip=stem+Y*(.27f+.095f*(j%3))+d*(j%2?.24f:-.23f);
    vec3 tint=j%3?vec3(.86f,.91f,.64f):vec3(.62f,.724f,.66f);
    nature::shoot(m,stem,r*.578f,tip-stem,4+j%3,tint);
   }
  }
  // Open slats shade the planters and cast a patterned shadow from above.
  int bars=clamp(int(w/.36f),9,19);
  for(int j=0;j<bars;j++){
   auto c=top+r*(w*((j+.5f)/bars-.5f))+Y*.112f;
   m.rect(c,r*(w*.67f/bars),-d*z,{pigment,PLASTER},{0,0},{.074f,z*.32f});
  }
 }
 void detail(Mesh&m,const Feature&f,vec3 tint,bool office,bool close)const{
  if(pads.empty())return;
  RNG rng(f.id^0x7a693074U);
  auto exterior=townscape::Finish(f);
  RNG fittings(f.id^0xcf45871u);
  if(close)eave.scuppers(m,f.b);
  auto a=at(f.p.back(),f.b);
  for(auto q:f.p){
   auto b=at(q,f.b);
   if(dist(a,b)>.38f){
    m.bar(a+Y*.349f,b+Y*.349f,.175f,.706f,{tint,CONCRETE});
    if(close)m.bar(a+Y*.73f,b+Y*.73f,.23f,.077f,{0x828684,STONE});
   }
   a=b;
  }
  for(size_t i=0;i<pads.size();i++){
   auto pad=pads[i];
   if(i==0&&f.b-f.a>10){
    auto bay=liftRoom(m,pad,tint,close);
    if(office&&(exterior.screen==townscape::Lantern||exterior.screen==townscape::Frame)){
     roofScreen(m,{bay.p,pad.space},mix(tint,vec3(.86f),.36f),close);
     continue;
    }
    bool tank=!office&&rng.yes(.62f);
    u32 id=hash32(f.id^0x9c5e061bu);
    if(office||rng.yes(.39f)){
     auto root=bay.reserveAerial(r);
     aerial(m,root,r,rng.range(3.2f,6.1f),id>>7,close);
    }
    if(tank)Storage(bay,id).draw(m,r,close);
   }else if(!office&&pad.space>=3.14f&&exterior.skin==townscape::Loggia&&fittings.yes(.68f))
    terrace(m,pad,mix(tint,exterior.accent,.49f),close);
   else if(pad.space>=2.61f&&fittings.yes(office?.25f:.31f))collector(m,pad,close);
   else if(!office&&rng.yes(.51f))
    Storage(Deck::inscribed(pad.p,pad.space),hash32(f.id^u32(i+17))).draw(m,r,close);
   else condenser(m,pad,close,hash32(f.id^u32(i+43)));
  }
 }
};
}
