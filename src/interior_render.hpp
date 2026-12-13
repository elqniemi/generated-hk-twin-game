#pragma once
#include "interior_furniture.hpp"

namespace indoor {
inline string legible(const string&name){
 // OSM can contain glyphs absent from the shared offline atlas.
 string result;
 for(auto&line:split(name,'|')){
  bool complete=true;
  for(auto c:utf8(line))if(!db.glyphs.count(c))complete=false;
  if(complete&&!line.empty()){if(!result.empty())result+='|';result+=line;}
 }
 return result;
}
// Shared renderers with a transparent layer get actual recessed panes.
// The opaque frames and open sight lines stand alone on earlier renderers.
template<class M> auto pane(M&m,vec3 q,vec3 w,vec3 h,int)
 ->decltype(m.pane(q,w,h,Paint()),void()){m.pane(q,w,h,{0x8eabb6,47});}
template<class M> void pane(M&,vec3,vec3,vec3,long){}
struct Finish{
 const Plan&p;
 Paint tile,wall,ceiling,base,wood;
 float scale,lintel;
 bool retail,residential,glass;
 explicit Finish(const Plan&plan,bool glazing=true):p(plan),glass(glazing){
  retail=p.use==Mall||p.use==Store;residential=p.use==Home||p.use==Hotel;
  tile=retail?Paint(0xd4c9b9,STONE):residential?Paint(0xbca785,TERRAZZO):Paint(0xb9bdbb,TERRAZZO);
  wall=Paint(residential?0xe5e1da:0xd9dcda);
  ceiling=Paint(0xdedfdc);base=Paint(0x514b44,METAL);wood=Paint(0xaa7957,PLASTER);
  scale=retail?.183f:.294f;
  lintel=clamp(p.h-.75f,2.1f,2.95f);
 }
 void shade(Mesh&m,vec3 a,vec3 b,vec3 dir,float opacity=.41f,float y=.006f)const{
  // Match slab UVs across the penumbra; no alpha texture or new render pass.
  u32 j=m.v.size();a+=Y*y;b+=Y*y;
  for(auto q:{a,b,b+dir,a+dir}){
   Paint mat=tile;if(m.v.size()<j+2)mat.c*=1.f-opacity;
   m.vertex(q,Y,flat(q)*scale,mat);
  }
  m.idx.insert(m.idx.end(),{j,j+1,j+2,j,j+2,j+3});
 }
 void shadow(Mesh&m,const Fixture&f)const{
  vec3 a=f.r*f.w*.5f,b=out(f.r)*f.d*.5f;
  for(float s:{-1.f,1.f}){
   shade(m,f.p+a+b*s,f.p-a+b*s,out(f.r)*(.159f*s),.42f,.012f);
   shade(m,f.p+a*s+b,f.p+a*s-b,f.r*(.153f*s),.42f,.012f);
  }
 }
 void outer(Mesh&m,vec3 a,vec3 b)const{
  float width=dist(a,b);if(width<.012f)return;
  vec3 axis=unit(b-a),in=out(axis),q=(a+b)*.5f;
  float sill=residential?.82f:retail?.48f:.54f;
  if(width<1.85f||p.level<0||p.use==Industry)sill=p.h;
  m.box(q+Y*(sill*.5f),axis,width+.012f,sill,.16f,wall);
  m.box(q+Y*.066f,axis,width,.132f,.193f,base);
  shade(m,a+in*.09f,b+in*.09f,in*.24f);
  if(sill>=p.h)return;
  float top=p.h-.41f,dh=top-sill;
  m.box(q+Y*(p.h-.205f),axis,width,.41f,.16f,wall);
  int count=max(1,int(round(width/(residential?1.54f:2.08f))));
  float step=width/count;
  if(glass)pane(m,q+Y*(sill+dh*.5f),axis*width,Y*dh,0);
  for(int j=0;j<=count;j++){
   vec3 c=a+axis*(j*step)+Y*(sill+dh*.5f);
   bool edge=j==0||j==count;
   m.box(c,axis,edge?.186f:.073f,dh,.157f,edge?wall:dark);
   m.box(c+in*.081f,axis,.043f,dh,.012f,chrome);
  }
  for(float l:{sill,top,top-.355f})m.box(q+Y*l,axis,width,.061f,.12f,dark);
  m.box(q+Y*sill,axis,width,.063f,.269f,residential?wood:chrome);
  if(residential){
   m.box(q+Y*(top+.092f),axis,width,.193f,.28f,wood);
   int slats=5+pick(p.id,int(width*23))%5;
   for(int i=0;i<slats;i++)
    m.box3(q+Y*(top-.034f-i*.068f)+in*.073f,axis*width,Y*.024f+in*.068f,in*.012f,0xb7b5a4);
  }
 }
 bool window(const Partition&s)const{
  if(p.level<0||s.unit<0||s.front||dist(s.a,s.b)<2.06f)return false;
  auto&u=p.units[s.unit];
  if(u.kind<=Bakery||u.kind==Washroom||u.kind==Storage)return false;
  vec3 axis=unit(s.a-s.b),q=(s.a+s.b)*.5f;
  for(size_t j=0;j<p.shell.size();j++){
   vec3 a=p.shell[j],b=p.shell[(j+1)%p.shell.size()];
   if(dist(a,b)<2.05f||dot(axis,unit(a-b))<.945f)continue;
   if(dist(q,foot(q,a,b))<1.46f)return true;
  }
  return false;
 }
 void roomWindow(Mesh&m,const Partition&s)const{
  // Window reveals align with the external openings, leaving a metre-high
  // solid parapet, timber sill and a recessed, unobstructed view outside.
  vec3 q=(s.a+s.b)*.5f,r=unit(s.a-s.b),n=out(r);
  float w=dist(s.a,s.b),low=.892f,top=p.h-.461f,h=top-low;
  m.box(q+Y*(low*.5f),r,w,low,.114f,wall);
  m.box(q+Y*(top+.231f),r,w,.462f,.114f,wall);
  m.box(q+Y*.055f,r,w,.11f,.144f,base);
  m.box(q+Y*low,r,w,.067f,.249f,wood);
  for(float side:{-1.f,1.f}){
   vec3 end=q+r*(w*.5f-.143f)*side;
   m.box(end+Y*(top+low)*.5f,r,.289f,h,.13f,wall);
   if(residential){
    for(int j=0;j<7;j++){
     vec3 c=end-r*side*(.061f*j)-n*(.111f+.045f*(j%2))+Y*(p.h*.5f-.081f);
     m.box(c,r,.081f,p.h-.29f,.08f,j%2?Paint(0x938776,PLASTER):Paint(0xc5b6a4,PLASTER));
    }
   }
  }
  m.box(q+Y*(top+.029f)-n*.091f,r,w,.084f,.105f,base);
 }
 void art(Mesh&m,vec3 c,vec3 axis,float w,float h,u32 id)const{
  // Layered harbour print, framed and matted with a narrow shadow gap.
  vec3 dir=out(axis);
  m.box(c,axis,w,h,.051f,base);
  m.rect(c+dir*.028f,axis*(w-.045f),Y*(h-.045f),0xe9e5d7);
  float x=w*.83f,y=h*.765f;
  vec3 q=c+dir*.032f;
  m.rect(q,axis*x,Y*y,0xacc4bc);
  m.circle(q+dir*.004f+axis*(x*.21f)+Y*(y*.182f),axis*(y*.141f),Y*(y*.141f),0xf3b670,18);
  for(int j=0;j<3;j++){
   u32 ink[]={0x769291,0x486769,0x243b43};
   vec3 base=q+dir*(.009f+j*.004f)-Y*(y*.5f)-axis*(x*.5f);
   auto height=[&](int i){return y*(.461f+.133f*sin(i*.434f+j*2.9f)+.098f*fraction(id+u32(j),i)-j*.139f);};
   for(int i=0;i<19;i++){
    vec3 a=base+axis*(x*i/19.f),b=base+axis*(x*(i+1)/19.f);
    m.quad(a,b,b+Y*height(i+1),a+Y*height(i),ink[j]);
   }
  }
 }
 void rug(Mesh&m,const Unit&u)const{
  if(u.w<2.66f||u.d<2.53f||u.mapped||u.open)return;
  bool bed=u.kind==Bed;
  if(u.kind!=Living&&u.kind!=Lounge&&!bed&&u.kind!=Meeting&&u.kind!=Work)return;
  bool office=u.kind==Meeting||u.kind==Work;
  float width=min(u.w-.48f,office?u.w:bed?2.54f:2.08f),depth=min(u.d-.7f,office?u.d:bed?2.54f:2.88f);
  vec3 c=u.local(0,u.d*(bed?.594f:.51f))+Y*.017f;
  u32 fabric=office?0x586972:bed?0x9f7960:0xaeb4a3;
  m.rect(c,u.r*width,u.n*depth,{fabric,PLASTER},{0,0},{width*.43f,depth*.43f});
  for(float s:{-1.f,1.f}){
   m.rect(c+Y*.004f+u.r*s*(width*.5f-.068f),u.r*.027f,u.n*(depth-.136f),office?0x63767b:0xe1d6b6);
   m.rect(c+Y*.004f+u.n*s*(depth*.5f-.068f),u.r*(width-.136f),u.n*.027f,office?0x63767b:0xe1d6b6);
  }
  if(!office)for(int j=0;j<8;j++){
   vec3 q=c+u.n*((j-3.5f)*depth*.094f)+Y*.004f;
   m.rect(q,u.r*(width-.37f),u.n*(j%3?.016f:.037f),bed?0xab8975:0xb8c3b5);
  }
 }
 void trim(Mesh&m,const Partition&s,const Unit&u,bool close)const{
  vec3 r=unit(s.a-s.b),n=out(r),q=(s.a+s.b)*.5f;
  float length=dist(s.a,s.b);
  m.box(q+Y*(p.h-.054f)-n*.068f,r,length,.098f,.088f,0xa69b88);
  bool rear=dot(n,u.n)<-.93f;
  if(u.kind==Meeting||u.kind==Work){
   if(!rear&&length>3.1f){
    m.box(q+Y*.675f-n*.068f,r,length-.08f,1.219f,.021f,{0x657977});
    m.box(q+Y*1.286f-n*.086f,r,length-.08f,.041f,.062f,wood);
    if(dot(n,u.r)>0){
     vec3 a=q-n*.095f+Y*1.817f;
     m.box(a,r,1.96f,.944f,.053f,chrome);
     m.rect(a-n*.032f,r*1.897f,Y*.891f,0xd5e1df);
     if(close)for(int i=0;i<9;i++){
      vec3 pos=a-n*.039f+r*(.694f-(i%5)*.251f)+Y*(i<5?.199f:-.038f);
      m.rect(pos,r*.167f,Y*.156f,i%3?0xffdc86:0xe9997b);
      m.rect(pos-n*.004f,r*.116f,Y*.012f,0x544e40);
     }
    }else art(m,q-n*.098f+Y*1.832f,-r,1.64f,.91f,u.id);
   }
  }else if(u.kind==Bed||u.kind==Living||u.kind==Lounge){
   if(rear&&length>2.65f){
    m.box(q-n*.074f+Y*(p.h*.5f),r,length-.038f,p.h-.164f,.027f,u.kind==Bed?Paint(0x798c86):Paint(0xc6b89f));
    if(close)for(float t=.086f;t<length-.092f;t+=.113f){
     if(t>length*.217f&&t<length*.783f)continue;
     m.box(s.a-r*t-n*.113f+Y*(p.h*.5f),r,.074f,p.h-.149f,.074f,wood);
    }
    art(m,q-n*.125f+Y*min(1.783f,p.h-.81f),-r,min(1.535f,length*.48f),.871f,u.id);
   }else if(dot(n,u.r)>.93f&&length>3.2f&&u.kind==Bed){
    vec3 c=q-n*.081f+Y*1.638f;
    m.circle(c,r*.267f,Y*.267f,base,24);
    m.circle(c-n*.009f,r*.243f,Y*.243f,0xeee7d9,24);
    for(int j=0;j<12;j++){
     vec3 line=r*cos(j*PI/6)+Y*sin(j*PI/6);
     m.bar(c+line*.202f-n*.013f,c+line*.228f-n*.013f,.013f,.015f,dark);
    }
    m.bar(c-n*.016f,c-n*.016f+r*.119f+Y*.071f,.017f,.016f,dark);
    m.bar(c-n*.02f,c-n*.02f-r*.145f+Y*.117f,.014f,.014f,dark);
   }
  }
 }
 void basic(Mesh&m,Groups&walls)const{
  m.polygon(p.shell,{},tile,0,scale);
  m.polygon(p.shell,{},ceiling,p.h,.26f);
  for(size_t j=0;j<p.shell.size();j++)outer(m,p.shell[j],p.shell[(j+1)%p.shell.size()]);
  for(auto&hall:p.halls)m.polygon(hall,{},Paint(tile.c*.87f,STONE),.004f,scale);
  for(auto&s:p.partitions){
   float width=dist(s.a,s.b);vec3 axis=unit(s.b-s.a),q=(s.a+s.b)*.5f;
   auto&m=walls.get(q,10.f);
   const Unit*u=s.unit<0?nullptr:&p.units[s.unit];
   if(window(s)){roomWindow(m,s);continue;}
   bool glazing=s.front&&(u->kind<=Bakery||u->kind==Work||u->kind==Meeting||u->kind==Reception);
   if(glazing){
    float sill=u->kind<=Bakery?.183f:.695f;
    m.box(q+Y*sill*.5f,axis,width,sill,.123f,base);
    m.box(q+Y*(lintel+(p.h-lintel)*.5f),axis,width,p.h-lintel,.112f,wall);
    m.box(q+Y*(sill+.026f),axis,width,.054f,.137f,chrome);
    for(float h:{1.012f,1.092f})m.box(q+Y*h,axis,width,.033f,.027f,0xb7c9c6);
    int panes=max(1,int(round(width/1.82f)));
    for(int j=0;j<=panes;j++)
     m.box(mix(s.a,s.b,float(j)/panes)+Y*(lintel*.5f),axis,.038f,lintel,.091f,dark);
   }else{
    m.box(q+Y*(p.h*.5f),axis,width+.019f,p.h,.114f,wall);
    m.box(q+Y*.059f,axis,width+.02f,.118f,.137f,base);
   }
  }
  for(auto&u:p.units)if(!u.open&&u.gap>0){
   walls.get(u.door,10.f).box(u.door+Y*((p.h+lintel)*.5f),u.r,u.gap+.015f,p.h-lintel,.117f,wall);
  }
 }
 void reveal(Mesh&m,const Partition&s,bool close)const{
  float length=dist(s.a,s.b);
  vec3 r=unit(s.a-s.b),n=out(r),q=(s.a+s.b)*.5f;
  for(float sign:{-1.f,1.f})shade(m,s.a+n*sign*.07f,s.b+n*sign*.07f,n*sign*.207f);
  if(close&&s.front&&s.unit>=0){
   auto kind=p.units[s.unit].kind;
   if(kind<=Bakery||kind==Work||kind==Meeting||kind==Reception){
    float sill=kind<=Bakery?.183f:.695f;
    if(glass)pane(m,q+Y*((lintel+sill)*.5f),r*length,Y*(lintel-sill),0);
   }
  }
  if(!close||s.front||length<1.5f||s.unit<0||window(s))return;
  auto&u=p.units[s.unit];
  trim(m,s,u,close);
  if(retail&&length>3.64f&&p.free(q+n*1.17f)&&!p.inRoom(q+n*1.17f)){
   if(pick(u.id,662)%3==0)directory(m,q+n*.1f+Y*1.451f,r);
   else{
    vec3 c=q+n*.096f+Y*1.482f;
    m.box(c,r,1.328f,1.623f,.075f,dark);
    m.image(c+n*.043f,r*1.249f,Y*1.548f,POSTER,pick(u.id,31)%9);
    m.box(c+Y*.813f+n*.074f,r,1.322f,.022f,.068f,{0xfff2d8,PLAIN,.94f});
   }
  }
  if(u.kind<=Bakery||u.kind==Reception){
   // Fluted timber and a low kickplate above the common terrazzo.
   m.box(q+Y*.492f-n*.065f,r,length-.08f,.717f,.027f,wood);
   m.box(q+Y*.861f-n*.076f,r,length-.05f,.042f,.048f,base);
   if(close&&length<10)for(float t=.135f;t<length-.1f;t+=.174f)
    m.box(s.a-r*t-n*.082f+Y*.49f,r,.014f,.711f,.009f,0x805137);
  }
  bool poster=u.kind<=Bakery&&length>2.65f;
  if(poster){
   vec3 c=q-n*.079f+Y*1.697f;
   m.box(c,r,1.035f,1.266f,.037f,dark);
   m.image(c-n*.024f,-r*.971f,Y*1.197f,POSTER,pick(u.id,int(length*7))%9);
  }
  if(close&&dot(n,u.r)<-.93f&&length>3.64f&&p.h>=2.67f&&(u.kind==Living||u.kind==Bed||u.kind==Work)){
   vec3 c=q-n*.194f+Y*(p.h-.334f);
   m.box(c,r,1.024f,.324f,.238f,{0xe3e6e1});
   m.box(c-n*.121f-Y*.099f,r,.917f,.086f,.018f,dark);
   for(int j=0;j<3;j++)m.box(c-n*.141f-Y*(.069f+j*.029f),r,.91f,.013f,.047f,chrome);
   m.box(c-n*.123f+r*.382f,r,.046f,.024f,.018f,{0x82e9a1,PLAIN,.84f});
  }
 }
 void front(Mesh&m,const Unit&u,bool close)const{
  rug(m,u);
  if(u.open||u.kind==Elevator||u.kind==Stairs)return;
  bool shop=u.kind<=Bakery;
  float gap=u.gap;
  vec3 q=u.door,axis=u.r,n=u.n;
  auto pal=palettes[pick(u.id,8)%std::size(palettes)];
  for(float s:{-1.f,1.f}){
   vec3 jamb=q+axis*(gap*.5f+.014f)*s;
   m.box(jamb+Y*(lintel*.5f),axis,.095f,lintel,.176f,residential?wood:dark);
   m.box(jamb+n*.088f+Y*(lintel*.5f),axis,.041f,lintel,.017f,shop?chrome:base);
   if(shop&&close){
    for(float h:{.79f,1.337f})m.box(jamb+n*.139f+Y*h,axis,.038f,.032f,.13f,chrome);
    m.box(jamb+n*.193f+Y*1.061f,axis,.037f,.595f,.04f,chrome);
   }
  }
  m.box(q+Y*(lintel-.015f),axis,gap+.112f,.07f,.174f,base);
  m.box(q+Y*.013f,axis,gap,.026f,.177f,chrome);
  string text=legible(u.name);if(text.empty())text=spaceName(u.kind);
  if(shop){
   float signW=clamp(u.w-.08f,1.06f,8.15f),signH=min(.795f,p.h-lintel-.054f);
   vec3 c=q+n*.124f+Y*(lintel+signH*.5f);
   m.box(c,axis,signW,signH,.246f,dark);
   m.box(c+n*.126f,axis,signW-.067f,signH-.069f,.025f,{pal.bg,PLAIN,.101f});
   m.sign(c+n*.149f,axis,signW-.28f,signH*.737f,text,pal.ink,.72f);
   m.box(c-Y*(signH*.5f+.009f),axis,signW-.119f,.024f,.112f,{0xffe7b6,PLAIN,1.12f});
   m.light(q+Y*(lintel-.512f)+n*.463f,vec3(.591f,.454f,.337f)+rgb(pal.bg)*.325f,4.7f);
   if(close&&u.w>3.58f){
    int cell=u.kind==Cafe?0:u.kind==Electronics?5:u.kind==Pharmacy?4:u.kind==Jeweller?1:pick(u.id,139)%9;
    vec3 c2=q+axis*(gap*.5f+.462f)+n*.073f+Y*1.511f;
    m.box(c2,axis,.605f,.839f,.062f,dark);
    m.image(c2+n*.036f,axis*.552f,Y*.788f,POSTER,cell);
   }
  }else{
   vec3 c=q+n*.093f+Y*(lintel+.165f);
   float width=min(1.37f,max(.83f,u.w-.074f));
   m.box(c,axis,width,.245f,.085f,residential?wood:base);
   m.sign(c+n*.049f,axis,width-.099f,.168f,text,0xfff1de,.462f);
   if(close&&u.w>2.09f){
    vec3 c2=q+axis*(gap*.5f+.186f)+n*.088f+Y*1.18f;
    m.box(c2,axis,.124f,.152f,.046f,0xeadfcd);
    m.box(c2+n*.028f,axis,.081f,.094f,.018f,chrome);
   }
  }
 }
 void light(Mesh&m,vec3 q,bool close)const{
  q+=Y*p.h;
  if(residential){
   m.tube(q-Y*.115f,q-Y*.015f,.251f,.263f,base,12);
   m.tube(q-Y*.148f,q-Y*.114f,.218f,.226f,{0xffe7bd,PLAIN,1.39f},12);
  }else{
   m.box(q-Y*.042f,p.r,2.514f,.087f,.397f,base);
   for(float a:{-1.f,1.f})
    m.box(q-Y*.088f+p.n*a*.093f,p.r,2.39f,.016f,.139f,{retail?0xffead0U:0xd9f4ffU,PLAIN,1.09f});
   if(close){
    for(float a:{-1.f,1.f})m.box(q-Y*.094f+p.r*a*.935f,p.r,.018f,.021f,.374f,chrome);
    m.box(q-Y*.021f-p.n*.643f,p.r,.736f,.045f,.371f,base);
    for(int j=0;j<8;j++)m.box(q-Y*.049f-p.n*(.501f+.04f*j),p.r,.661f,.017f,.019f,0xcac9bf);
   }
  }
  m.light(q-Y*.37f,residential?vec3(.876f,.689f,.481f):retail?vec3(.899f,.793f,.681f):vec3(.699f,.764f,.81f),p.h+2.56f);
 }
 void directory(Mesh&m,vec3 c,vec3 axis)const{
  vec3 n=out(axis);
  m.box(c,axis,1.39f,1.89f,.075f,dark);
  c+=n*.047f;
  m.rect(c,axis*1.318f,Y*1.819f,{0x133535,PLAIN,.18f});
  m.sign(c+Y*.659f+n*.006f,axis,1.08f,.276f,"商店|DIRECTORY",0xf4deab,.63f);
  vector<pair<float,int>> closest;
  for(int i=0;i<int(p.units.size());i++)if(p.units[i].kind<=Bakery)
   closest.push_back({dist(p.units[i].door,c),i});
  std::sort(closest.begin(),closest.end());
  int index=0;
  for(auto [distance,i]:closest){
   auto&u=p.units[i];auto name=legible(english(u.name));if(name.empty())continue;
   vec3 q=c+Y*(.381f-index*.183f)+n*.006f;
   m.text(q-axis*.529f,axis,Y,.102f,name,{0xf0f0d7,LABEL,.48f},.891f,-1);
   m.sign(q+axis*.467f,axis,.17f,.103f,floorName(p.level),0xd6c499,.45f);
   m.rect(q-Y*.086f,axis*1.098f,Y*.006f,0x829184);
   if(++index==7)break;
  }
 }
 void overhead(Mesh&m,vec3 pt,vec3 axis)const{
  float drop=min(p.h-2.332f,.834f);
  vec3 c=pt+Y*(p.h-drop+.198f),n=out(axis);
  for(float s:{-1.f,1.f}){
   vec3 a=c+axis*(s*.741f);
   m.bar(a,a+Y*(drop-.188f),.022f,.023f,dark);
  }
  m.box(c,axis,2.185f,.431f,.115f,0x1c2a2b);
  for(float s:{-1.f,1.f}){
   vec3 dir=axis*s,q=c+n*.066f*s;
   m.rect(q-dir*.859f,dir*.382f,Y*.391f,{0xa97943,PLAIN,.28f});
   m.sign(q-dir*.857f+n*.009f*s,dir,.318f,.21f,floorName(p.level),0xfff8dd,.78f);
   m.sign(q-dir*.255f,dir,.71f,.344f,"商店|SHOPS",0xe7d9bb,.69f);
   m.sign(q+dir*.521f,dir,.748f,.344f,"美食|DINING",0xe7d9bb,.69f);
  }
  m.box(c-Y*.224f,axis,2.092f,.021f,.076f,{0xffe6b7,PLAIN,.88f});
 }
 void utility(Mesh&m)const{
  // Very small sheds have too little circulation space for floor furniture.
  // Mount a shallow service board flush to a clear face of the outer wall.
  if(!p.props.empty())return;
  float best=0;vec3 q{},r{};
  for(size_t j=0;j<p.shell.size();j++){
   vec3 a=p.shell[j],b=p.shell[(j+1)%p.shell.size()],mid=(a+b)*.5f;
   if(dist(a,b)>best&&dist(mid,p.exit.p)>.95f&&(!p.lift.valid||dist(mid,p.lift.p)>1.16f)){
    best=dist(a,b);r=unit(b-a);q=mid;
   }
  }
  if(best<.52f)return;
  vec3 n=out(r),c=q+n*.092f+Y*1.39f;
  float width=min(1.195f,best*.849f);
  m.box(c,r,width,1.219f,.069f,base);
  m.box(c+n*.041f,r,width-.055f,1.164f,.018f,{0xc7cbc6,METAL});
  m.box(c+n*.063f+Y*.242f,r,width*.764f,.235f,.046f,dark);
  m.sign(c+n*.091f+Y*.247f,r,width*.697f,.141f,"HK  "+to_string(p.id%10000),0xb2dac9,.6f);
  for(int i=0;i<6;i++)m.box(c+n*.065f-Y*(.251f+.036f*i),r,width*.738f,.017f,.023f,base);
  for(float s:{-1.f,1.f})m.bar(c+r*width*.254f*s+Y*.61f,at(c+r*width*.254f*s,p.y+p.h),.037f,.041f,chrome);
 }
 void portal(Mesh&m,Gate g,bool lift)const{
  if(!g.valid)return;
  vec3 axis=rightOf(g.n),q=g.p+g.n*.108f,n=g.n;
  float width=lift?1.766f:1.415f;
  // Give landings a full-height surround, including on glazed facades.
  Paint casing=lift?(residential?wood:Paint(0x706961,STONE)):Paint(0x42565b,METAL);
  m.box(q-n*.074f+Y*(p.h*.5f),axis,width+.204f,p.h,.134f,casing);
  for(float side:{-1.f,1.f}){
   vec3 edge=q+axis*((width+.058f)*.5f*side);
   m.box(edge+Y*(p.h*.5f),axis,.107f,p.h,.19f,casing);
   m.box(edge+n*.099f+Y*1.14f,axis,.021f,2.28f,.012f,chrome);
  }
  m.box(q+n*.137f+Y*.018f,axis,width,.036f,.257f,chrome);
  m.box(q+Y*1.177f,axis,width,2.357f,.156f,base);
  for(float s:{-1.f,1.f}){
   vec3 c=q+axis*((width-.197f)*.251f*s)+n*.085f+Y*1.096f;
   m.box(c,axis,(width-.207f)*.5f,2.169f,.063f,lift?chrome:Paint(0x345258));
   if(!lift){
    m.box(c+n*.04f+Y*.373f,axis,.379f,.694f,.034f,{0x53737a,GLASS});
    m.box(c+n*.091f-Y*.114f,axis,.508f,.068f,.087f,chrome);
   }
  }
  m.box(q+n*.131f+Y*2.311f,axis,1.322f,.327f,.088f,{lift?0x142027U:0x006246U,PLAIN,.42f});
  m.sign(q+n*.181f+Y*2.315f,axis,1.17f,.275f,lift?"升降機|LIFT   "+floorName(p.level):"出口|EXIT",0xf4fff5,.953f);
  if(lift){
   m.box(q+n*.098f+axis*.792f+Y*1.176f,axis,.149f,.288f,.086f,dark);
   for(float s:{-1.f,1.f})m.circle(q+n*.147f+axis*.792f+Y*(1.176f+s*.064f),axis*.039f,Y*.039f,{0xffdf8e,PLAIN,1},10);
  }
 }
};
struct Scene{
 struct Cell{
  vector<int> walls,fronts,props;
  vector<vec3> lamps;
  std::unique_ptr<Cluster> geo;
  int lod=-1;
 };
 static constexpr float span=9.f;
 map<Key,Cell> cells;
 std::unique_ptr<Cluster> shell,context;
 Groups walls,neighbours;
 int resident=0,rebuilt=0;
 Cell&cell(vec3 p){return cells[{int(glm::floor(p.x/span)),int(glm::floor(p.z/span))}];}
 void backdrop(const City&city,const Feature&building){
  context=std::make_unique<Cluster>();auto&m=context->m;
  vec3 c=mean(building.p);
  float h=min(building.a,db.ground(c))-.51f;
  m.rect(at(c,h),X*1600.f,Z*1600.f,{0x838484,SLAB},{0,0},{360,360});
  for(auto&[k,t]:city.tiles)if(dist(center(k),c)<390)for(auto&f:t->buildings){
   if(f.id==building.id||f.p.empty()||f.b<building.a-10||dist(f.p[0],c)>329)continue;
   if(insidePoly(building.p,f.p[0])||insidePoly(f.p,c)||insidePoly(f.p,building.p[0]))continue;
   // Do not let neighbouring overlapping podiums show up inside this floor.
   bool overlap=false;
   for(vec3 q:f.p)if(insidePoly(building.p,q)){overlap=true;break;}
   if(overlap)continue;
   auto&m=neighbours.get(f.p[0],95.f);
   auto roof=f.p;for(auto&q:roof)q.y=f.b;
   m.polygon(roof,{},{0x8c9393,SLAB});
   bool tower=f.sub==1||f.sub>=10;
   float step=tower?1.75f:9.f;
   for(size_t j=0;j<f.p.size();j++){
    vec3 a=f.p[j],b=f.p[(j+1)%f.p.size()];
    float l=dist(a,b);if(l<.38f)continue;
    float low=min(f.a-.4f,h);
    m.quad(at(b,low),at(a,low),at(a,f.b),at(b,f.b),tower?Paint(0x779099,TOWER):Paint(0xb6b8ad,WINDOWS),
           {0,0},{max(.25f,l/step),max(.25f,(f.b-low)/(tower?3.8f:12.6f))});
   }
  }
 }
 // Full-height partitions cast angular intervals in plan view. A sector is
 // hidden only if the wall covers the whole sector, using its farther end
 // as a depth bound. Ignore glazing, room windows and door apertures.
 struct Sight{
  static constexpr int bins=256;
  static constexpr float rate=bins/(2*PI);
  vec3 eye;
  array<float,bins> depths;
  float yaw,half;
  Sight(const Renderer&r,const vector<pair<vec3,vec3>>&opaque){
   eye=r.cam.eye;depths.fill(1e6f);
   yaw=yawOf(r.cam.dir);
   half=min(PI,radians(r.cam.fov)*.5f+atan(float(r.sw)/r.sh)*.71f+abs(r.cam.dir.y)*1.6f+.13f);
   for(auto&line:opaque){
    vec3 a=line.first-eye,b=line.second-eye;
    if(min(len2(a),len2(b))>sq(76.f))continue;
    float start=yawOf(a)*rate,end=yawOf(b)*rate;
    if(end-start>bins*.5f)start+=bins;
    if(start-end>bins*.5f)end+=bins;
    if(start>end)std::swap(start,end);
    int l=int(ceil(start)),h=int(glm::floor(end));
    float far=sqrt(max(len2(horiz(a)),len2(horiz(b))))+.16f;
    for(int j=l;j<h;j++){float&z=depths[j&(bins-1)];z=min(z,far);}
   }
  }
  bool visible(vec3 center,float radius)const{
   vec3 d=center-eye;float len=length(horiz(d));if(len<radius+.25f)return true;
   float angle=yawOf(d),ext=asin(min(1.f,radius/len));
   float delta=abs(angle-yaw);if(min(delta,2*PI-delta)>half+ext)return false;
   int l=int(glm::floor((angle-ext)*rate)),h=int(ceil((angle+ext)*rate));
   for(int j=l;j<=h;j++)if(depths[j&(bins-1)]>=len-radius)return true;
   return false;
  }
  bool visible(const Cluster&g)const{return visible((g.lo+g.hi)*.5f,dist(g.lo,g.hi)*.5f);}
 };
 vector<pair<vec3,vec3>>opaqueLines;
 vector<pair<vec3,float>>apertures;
 void portals(const Plan&p){
  opaqueLines.clear();apertures.clear();
  Finish finish(p);
  for(auto&s:p.partitions){
   if(s.front||finish.window(s))continue;
   vec3 dir=unit(s.b-s.a);
   opaqueLines.push_back({s.a-dir*.009f,s.b+dir*.009f});
  }
  if(p.level<0||p.use==Industry)return;
  for(size_t j=0;j<p.shell.size();j++){
   vec3 a=p.shell[j],b=p.shell[(j+1)%p.shell.size()];float width=dist(a,b);
   if(width<1.85f)continue;
   int divisions=max(1,int(ceil(width/4.5f)));
   for(int k=0;k<divisions;k++)apertures.push_back({mix(a,b,(k+.5f)/divisions),width*.5f/divisions});
  }
 }
 struct Visitor{vec3 a,b;u32 id;bool worker;};
 vector<Visitor>visitors;
 Crowd* crowd=nullptr;
 std::unique_ptr<GPU>people;
 Mesh figures;
 void population(const Plan&p){
  visitors.clear();
  if(p.use!=Mall&&p.use!=Store&&p.use!=Hotel&&p.use!=Medical)return;
  for(auto&f:p.props)if(f.type==Counter||f.type==ReceptionDesk){
   if(pick(f.id,713)%6==0)continue;
   vec3 q=f.p-out(f.r)*(f.d*.5f+.387f);
   if(p.free(q,.31f))visitors.push_back({q,q+out(f.r),f.id,true});
  }
  auto aisle=[&](vec3 q,vec3 dir,float extent,u32 id){
   if(!p.free(q,.41f)||p.inRoom(q))return;
   float l=p.sight(q,-dir,extent)-.75f,r=p.sight(q,dir,extent)-.75f;
   if(l+r<5.4f||min(l,r)<0)return;
   vec3 a=q-dir*l,b=q+dir*r;
   if(!p.segment(a,b,.38f))return;
   for(auto&v:visitors)if(!v.worker&&dist(foot(q,v.a,v.b),q)<3.15f)return;
   visitors.push_back({a,b,id,false});
  };
  int index=0;
  for(auto&line:p.walks)if(line.w>2.95f)aisle(line.p,line.r,line.w,pick(p.id,index++));
  for(auto&u:p.units)if((pick(u.id,35)%3)==1&&visitors.size()<155)aisle(u.door+u.n*1.52f,u.r,9.3f,u.id);
 }
 void drawPeople(Renderer&r,const Sight&sight){
  if(!crowd||visitors.empty()||!crowd->people[0].frames)return;
  figures.clear();
  struct Person{float d;vec3 p,f;float phase;u32 id;bool worker;};
  vector<Person> visible;
  for(auto&v:visitors){
   vec3 dir=unit(v.b-v.a),q=v.a;
   float t=r.time+fraction(v.id,8)*24.f;
   float phase=.12f+.021f*sin(t*1.91f);
   if(!v.worker){
    float len=dist(v.a,v.b),travel=fmod(t*1.126f,2*len);
    q+=dir*(travel>len?2*len-travel:travel);
    if(travel>len)dir=-dir;
    phase=t*(1.126f/2.6f);
   }else dir=unit(dir+out(dir)*(.142f*sin(t*.73f)));
   float d=dist(q,r.cam.eye);
   if(d<.89f||d>(r.quality==0?11:21)||dot(q-r.cam.eye,r.cam.dir)<d*.225f)continue;
   if(sight.visible(q,.5f))visible.push_back({d,q,dir,phase,v.id,v.worker});
  }
  std::sort(visible.begin(),visible.end(),[](auto&a,auto&b){return a.d<b.d;});
  vector<vec3> seen;
  for(auto&v:visible){
   if(seen.size()>=size_t(r.quality==0?2:r.quality==1?4:7))break;
   bool overlap=false;for(vec3 q:seen)if(dist(q,v.p)<.81f)overlap=true;
   if(overlap)continue;
   seen.push_back(v.p);
   float lod=r.quality>0?v.d:max(14.f,v.d);
   if(v.worker)crowd->idle(figures,v.p,v.f,lod,r.time,v.id,false);
   else crowd->walker(figures,v.p,v.f,lod,v.phase,v.id,false);
  }
  if(seen.empty())return;
  if(!people)people=std::make_unique<GPU>();
  people->upload(figures,GL_STREAM_DRAW);r.draw(*people);
 }
 bool glass=true;
 void index(const Plan&p){
  portals(p);population(p);
  shell=std::make_unique<Cluster>();
  walls.parts.clear();Finish(p,glass).basic(shell->m,walls);cells.clear();
  for(int j=0;j<int(p.partitions.size());j++){
   auto&s=p.partitions[j];cell((s.a+s.b)*.5f).walls.push_back(j);
  }
  for(int j=0;j<int(p.units.size());j++)cell(p.units[j].door).fronts.push_back(j);
  for(int j=0;j<int(p.props.size());j++)cell(p.props[j].p).props.push_back(j);
  float step=max(p.use==Home?3.35f:3.74f,sqrt(p.w*p.d/4700.f));
  int nx=max(1,int(round(p.w/step))),nz=max(1,int(round(p.d/step)));
  for(int i=0;i<nx;i++)for(int j=0;j<nz;j++){
   vec3 c=p.origin+p.r*(p.w*((i+.5f)/nx-.5f))+p.n*(p.d*((j+.5f)/nz-.5f));
   if(!insidePoly(p.shell,c))continue;
   if(p.use!=Home&&(!insidePoly(p.shell,c+p.r*1.285f)||!insidePoly(p.shell,c-p.r*1.285f)))continue;
   cell(c).lamps.push_back(c);
  }
  Finish finish(p,glass);finish.portal(shell->m,p.exit,false);finish.portal(shell->m,p.lift,true);
  finish.utility(shell->m);
  if(p.use==Mall&&p.h>2.91f){
   vector<vec3> signs;
   for(auto&u:p.units){
    vec3 c=u.door+u.n*1.84f;
    if(!p.free(c,.48f)||p.inRoom(c)||!p.segment(c-u.n*1.19f,c+u.n*1.19f))continue;
    bool overlap=false;for(auto q:signs)if(dist(q,c)<15)overlap=true;
    if(!overlap){finish.overhead(shell->m,c,u.n);signs.push_back(c);}
    if(signs.size()>=24)break;
   }
  }
 }
 void compile(const Plan&p,Cell&c,int lod){
  bool close=lod>0;
  auto g=std::make_unique<Cluster>();auto&m=g->m;
  Finish finish(p,glass);
  for(int i:c.walls)finish.reveal(m,p.partitions[i],close);
  for(int i:c.fronts)finish.front(m,p.units[i],close);
  for(auto q:c.lamps)finish.light(m,q,close);
  for(int i:c.props){
   const auto&f=p.props[i];
   if(close)finish.shadow(m,f);
   Furniture(m,f,close).draw();
  }
  c.lod=lod;c.geo=std::move(g);
 }
 void draw(const Plan&p,Renderer&r){
  if(!shell||glass!=(r.quality>0)){glass=r.quality>0;index(p);}
  if(!shell->gpu.vao){shell->bake();walls.bake();}
  if(context&&!context->gpu.vao){context->bake();neighbours.bake();}
  vector<GPU*> draws;vector<Light> lights;
  Sight sight(r,opaqueLines);
  float range=r.quality==0?13:r.quality==1?26:36;
  float detail=r.quality==0?6:r.quality==1?12:16;
  resident=rebuilt=0;
  for(auto&[k,c]:cells){
   vec3 mid((k.first+.5f)*span,p.y+p.h*.5f,(k.second+.5f)*span);
   float dis=dist(mid,r.cam.eye);
   if(dis>range+span+4){c.geo.reset();c.lod=-1;continue;}
   if(dis>range+span||dot(mid-r.cam.eye,r.cam.dir)<-10)continue;
   int lod=dis<detail+(c.lod==1?1.5f:0)?1:0;
   if(c.lod!=lod){compile(p,c,lod);c.geo->bake();rebuilt++;}
   auto&g=*c.geo;resident++;
   if(dis<24)lights.insert(lights.end(),g.lights.begin(),g.lights.end());
   if(g.visible(r.cam,range)&&sight.visible(g))draws.push_back(&g.gpu);
  }
  // Submit solid partitions first so the floor, fittings and distant city
  // benefit from early depth rejection. Only these closed, positive-scale
  // boxes use backface culling, retaining two-sided text and foliage.
  r.world.set("doorCount",0);r.world.set("shaded",0);
  auto cost=[&](const Light&l){return len2(l.p-r.cam.eye-r.cam.dir*3.1f);};
  size_t cap=r.quality==0?3:r.quality==1?7:13;
  if(lights.size()>cap){
   std::nth_element(lights.begin(),lights.begin()+cap,lights.end(),[&](auto&a,auto&b){return cost(a)<cost(b);});
   lights.resize(cap);
  }
  r.environment(true,lights);
  vector<pair<float,GPU*>> opaque;
  for(auto&[k,g]:walls.parts)if(g.visible(r.cam,r.quality?85.f:36.f)&&sight.visible(g))
   opaque.emplace_back(len2(clamp(r.cam.eye,g.lo,g.hi)-r.cam.eye),&g.gpu);
  std::sort(opaque.begin(),opaque.end(),[](auto&a,auto&b){return a.first<b.first;});
  glEnable(GL_CULL_FACE);glCullFace(GL_BACK);
  for(auto&item:opaque)r.draw(*item.second);
  glDisable(GL_CULL_FACE);
  r.draw(shell->gpu);
  for(auto*g:draws)r.draw(*g);
  drawPeople(r,sight);
  bool outside=false;
  for(auto&v:apertures)if(sight.visible(v.first,v.second)){outside=true;break;}
  if(context&&outside){
   lights.clear();r.environment(false,lights);
   r.world.set("sun",unit(vec3(.48f,.63f,-.85f)));
   for(auto&[key,g]:neighbours.parts)if(g.visible(r.cam,r.quality?360.f:148.f,1200)&&sight.visible(g))r.draw(g.gpu);
   r.draw(context->gpu);
   // full.vert is at far depth. LEQUAL fills only sky seen through real
   // apertures while keeping the camera fully sheltered from the rain pass.
   r.uniforms(r.sky);r.fullscreen();r.uniforms(r.world);
  }
 }
};
} // namespace indoor
