#pragma once
#include "interior_joinery.hpp"
#include "interior_surfaces.hpp"
#include "interior_views.hpp"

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
 Joinery fit;
 Surfaces finish;
 Paint tile,wall,ceiling,base,wood;
 float scale,lintel;
 bool retail,residential,glass;
 explicit Finish(const Plan&plan,bool glazing=true):p(plan),fit(plan),finish(plan),glass(glazing){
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
   m.vertex(q,Y,finish.uv(q,scale),mat);
  }
  m.idx.insert(m.idx.end(),{j,j+1,j+2,j,j+2,j+3});
 }
 void shadow(Mesh&m,const Fixture&f)const{
  vec3 a=f.r*f.w*.5f,b=out(f.r)*f.d*.5f;
  if(glass){
   // Transparent contact falloff stays on top of changing floor materials.
   // Narrow chair and table footprints need a softer, elliptical shadow.
   bool airy=f.type==Desk||f.type==Table||f.type==Conference||f.type==Plant||f.type==SchoolDesk;
   m.pane(f.p+Y*.031f,f.r*(f.w+.586f),out(f.r)*(f.d+.52f),Paint(0x261d17,SHADOW,airy?0:2));
   return;
  }
  for(float s:{-1.f,1.f}){
   shade(m,f.p+a+b*s,f.p-a+b*s,out(f.r)*(.159f*s),.42f,.007f);
   shade(m,f.p+a*s+b,f.p+a*s-b,f.r*(.153f*s),.42f,.007f);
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
    // Taper the drapery slightly at the tieback and keep the hem
    // above the boards. Shared ridges give each fold a soft edge.
    vec3 dye=rgb(p.use==Hotel?0x947963:pick(p.id,131)%2?0xa9a393:0xb99f79);
    for(int k=0;k<4;k++){
     for(int j=0;j<=32;j++){
      float t=j/32.f,fold=sin(t*PI*12.448f+.316f*k);
      float y=k==0?.062f:k==1?.863f:k==2?1.29f:p.h-.151f;
      float width=k==0?.514f:k==1?.368f:k==2?.396f:.479f;
      vec3 pt=end-r*side*width*t-n*(.148f+.038f*fold)+Y*y;
      m.vertex(pt,-n,{t,y*.36f},Paint(dye*(.876f+.178f*fold),PLASTER));
      if(k&&j){
       u32 z=m.v.size()-1;
       m.idx.insert(m.idx.end(),{z-34,z-33,z,z-34,z,z-1});
      }
     }
    }
    m.box(end-r*(side*.178f)-n*.193f+Y*.962f,r,.391f,.064f,.012f,fit.brass);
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
  auto style=pick(id,38)%4;
  if(style==0){
   harbour(m,q,axis,x,y);return;
  }
  if(style==1){
   // A screen print of stepped towers on a warm paper ground.
   m.rect(q,axis*x,Y*y,{0xd8bf91,PLASTER});
   m.circle(q+dir*.004f-axis*(x*.21f)+Y*(y*.217f),axis*(y*.146f),Y*(y*.146f),0xc15032,18);
   for(int i=0;i<19;i++){
    float width=x/19.f,height=y*(.126f+fraction(id,i+214)*.512f);
    vec3 a=q+dir*.009f+axis*((i-9)*width)-Y*(y-height)*.5f;
    m.rect(a,axis*width,Y*height,i%3?0x35565c:0x627873);
    for(int j=1;j<=4;j++)
     m.rect(a+dir*.004f+Y*(height*(.45f-.104f*j)),axis*width*.566f,Y*y*.017f,0xe2c891);
   }
   m.rect(q+dir*.017f-Y*(y*.431f),axis*x,Y*y*.138f,0x233d44);
   return;
  }
  m.rect(q,axis*x,Y*y,style==2?0xacc4bc:0xe9c69e);
  m.circle(q+dir*.004f+axis*(x*.21f)+Y*(y*.182f),axis*(y*.141f),Y*(y*.141f),0xf3b670,18);
  for(int j=0;j<3;j++){
   u32 ink[]={0x769291,0x486769,0x243b43};
   vec3 base=q+dir*(.009f+j*.004f)-Y*(y*.5f)-axis*(x*.5f);
   auto height=[&](int i){return y*(.461f+.133f*sin(i*.434f+j*2.9f)+.098f*fraction(id+u32(j),i)-j*.139f);};
   for(int i=0;i<19;i++){
    vec3 a=base+axis*(x*i/19.f),b=base+axis*(x*(i+1)/19.f);
    constexpr u32 warm[]={0xb66e46,0x73402f,0x422c2a};
    m.quad(a,b,b+Y*height(i+1),a+Y*height(i),style==2?ink[j]:warm[j]);
   }
  }
 }
 void feature(Mesh&m,const Unit&u,vec3 q,vec3 r,float length)const{
  vec3 n=out(r);
  bool guest=p.use==Hotel;
  bool clinic=u.kind==Clinic;
  Paint material=guest?Paint(0x865b41,PLASTER):clinic?Paint(0x508078,PLASTER):
                 pick(u.id,129)%2?Paint(0x385967,PLASTER):Paint(0x486766,PLASTER);
  float span=length-.097f;
  fit.panel(m,q+n*.069f+Y*.084f,r,span,p.h-.188f,material);
  float lamp=min(p.h-.173f,2.369f);
  float shoulder=clamp(span*.152f,.171f,.781f);
  int fins=max(1,int(shoulder/.091f));
  for(float side:{-1.f,1.f}){
   vec3 c=q+r*((span-shoulder)*side*.5f)+Y*(p.h*.5f);
   m.box(c+n*.083f,r,shoulder,p.h-.093f,.028f,fit.walnut);
   for(int i=0;i<fins;i++){
    vec3 a=c+r*((i+.5f-fins*.5f)*shoulder/fins);
    m.box(a+n*.119f,r,shoulder*.613f/fins,p.h-.143f,.057f,guest?wood:Paint(0x937961,PLASTER));
   }
   vec3 a=c-r*(.5f*shoulder*side)+n*.123f;
   m.box(a,r,.013f,p.h-.221f,.032f,fit.brass);
   if(guest){
    vec3 pos=at(c,p.y+1.689f)+n*.169f;
    m.box(pos,r,.107f,.483f,.081f,fit.brass);
    m.box(pos+n*.053f,r,.076f,.389f,.046f,fit.glow);
    m.light(pos+n*.091f,vec3(.811f,.536f,.291f),2.52f);
   }
  }
  m.box(q+n*.145f+Y*lamp,r,span,.097f,.185f,guest?fit.walnut:fit.steel);
  m.box(q+n*.206f+Y*(lamp-.059f),r,span-.132f,.024f,.046f,fit.glow);
  if(p.h>3.04f){
   // Shallow acoustic battens and a contrasting shadow gap above the
   // file storage or reception screen. Keep the pendant line below it.
   int count=clamp(int(round((p.h-lamp)/.144f)),3,14);
   float h=p.h-lamp-.168f;
   for(int j=0;j<count;j++){
    float y=lamp+.091f+h*((j+.5f)/count);
    m.rect(q+n*.082f+Y*y,r*(span-shoulder*2.f),Y*(h/count*.842f),Paint(material.c*(1.09f+.082f*(j%3)),PLASTER));
   }
  }
 }
 void notice(Mesh&m,vec3 a,vec3 r,u32 id)const{
  vec3 n=out(r);
  m.box(a,r,2.246f,1.083f,.053f,chrome);
  m.rect(a+n*.032f,r*2.193f,Y*1.024f,0xd1e0df);
  m.box(a+n*.062f-Y*.487f,r,2.164f,.042f,.08f,fit.steel);
  for(int j=-1;j<=1;j++){
   vec3 c=a+n*.036f+r*(j*.718f);
   if(j!=1)m.rect(c+r*.356f,r*.007f,Y*.851f,0x6a8e8d);
   m.sign(c+n*.006f+Y*.383f,r,.51f,.077f,j<0?"MON - TUE":j?"FRI":"WED - THU",0x385b5e,.04f);
   m.rect(c+Y*.295f,r*.647f,Y*.012f,0x568383);
   int notes=3+int(pick(id,37+j)%3);
   for(int i=0;i<notes;i++){
    vec3 pos=c+n*.006f+r*((i%3-1)*.201f)+Y*(i<3?.149f:-.058f);
    m.rect(pos,r*.167f,Y*.156f,(i+j)%3?0xffdc86:0xe9997b);
    for(int k=0;k<3;k++)m.rect(pos+n*.004f+Y*(.034f-k*.032f),r*(.089f+.041f*fraction(id,i*31+k)),Y*.007f,0x544e40);
   }
   m.box(c+n*.061f-Y*.463f,r,.146f,.023f,.019f,j==1?0xb94139:0x30414d);
  }
 }
 void trim(Mesh&m,const Partition&s,const Unit&u,bool close)const{
  vec3 r=unit(s.a-s.b),n=out(r),q=(s.a+s.b)*.5f;
  float length=dist(s.a,s.b);
  m.box(q+Y*(p.h-.054f)-n*.068f,r,length,.098f,.088f,0xa69b88);
  bool rear=dot(n,u.n)<-.93f;
  if(u.kind==Kitchen||u.kind==Washroom){
   finish.dado(m,u,q,-r,length);
  }else if(u.kind==Meeting||u.kind==Work||u.kind==Clinic||u.kind==Class){
   if(rear&&length>2.32f)feature(m,u,q,-r,length);
   if(!rear&&length>3.1f){
    m.box(q+Y*.675f-n*.068f,r,length-.08f,1.219f,.021f,{0x657977});
    m.box(q+Y*1.286f-n*.086f,r,length-.08f,.041f,.062f,wood);
    if(dot(n,u.r)>0){
     notice(m,q-n*.095f+Y*1.817f,-r,u.id);
    }else art(m,q-n*.098f+Y*1.832f,-r,1.64f,.91f,u.id);
   }
  }else if(u.kind==Bed||u.kind==Living||u.kind==Lounge){
   if(rear&&length>2.65f&&p.use==Hotel){
    feature(m,u,q,-r,length);
    art(m,q-n*.126f+Y*1.789f,-r,min(1.988f,length*.487f),.854f,u.id);
   }else if(rear&&length>2.65f){
    m.box(q-n*.074f+Y*(p.h*.5f),r,length-.038f,p.h-.164f,.027f,u.kind==Bed?Paint(0x798c86):Paint(0xc6b89f));
    if(close)for(float t=.086f;t<length-.092f;t+=.113f){
     if(t>length*.217f&&t<length*.783f)continue;
     m.box(s.a-r*t-n*.113f+Y*(p.h*.5f),r,.074f,p.h-.149f,.074f,wood);
    }
    if(!u.suite||u.kind!=Living)
     art(m,q-n*.125f+Y*min(1.783f,p.h-.81f),-r,min(1.535f,length*.48f),.871f,u.id);
   }else if((u.kind==Living||u.kind==Lounge)&&length>2.46f&&dot(n,u.r)*(pick(u.id,7)%2?1:-1)>.93f){
    art(m,q-n*.105f+Y*1.731f,-r,min(1.696f,length*.571f),.817f,pick(u.id,974));
    m.box(q-n*.158f+Y*1.264f,r,min(1.923f,length-.17f),.052f,.189f,wood);
   }else if(dot(n,u.r)>.93f&&length>3.2f&&u.kind==Bed&&p.use!=Hotel){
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
  finish.slab(m,p.shell,tile,0,scale);
  m.polygon(p.shell,{},ceiling,p.h,.26f);
  for(size_t j=0;j<p.shell.size();j++)outer(m,p.shell[j],p.shell[(j+1)%p.shell.size()]);
  for(auto&hall:p.halls)finish.slab(m,hall,Paint(tile.c*.87f,STONE),.004f,scale);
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
  for(auto&entry:p.internal){
   auto&m=walls.get(entry.p,10.f);
   float clear=2.131f;
   m.box(entry.p+Y*((p.h+clear)*.5f),entry.r,1.142f,p.h-clear,entry.depth-.036f,wall);
   m.box(entry.p+Y*clear,entry.r,1.162f,.083f,entry.depth,wood);
   m.box(entry.p+Y*.013f,entry.r,1.081f,.024f,entry.depth,wood);
   for(float side:{-1.f,1.f})m.box(entry.p+entry.r*(side*.557f)+Y*(clear*.5f),entry.r,.092f,clear,entry.depth,wood);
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
  if(length<.31f)return;
  auto publicSide=[&](vec3 dir){
   vec3 check=q+dir*.54f;
   return p.free(check,.207f)&&!p.inRoom(check);
  };
  if(s.unit<0){
   for(float sign:{-1.f,1.f})if(publicSide(n*sign))fit.corridor(m,q,r*sign,length,p.id,close,false);
   return;
  }
  if(window(s))return;
  auto&u=p.units[s.unit];
  bool glazed=s.front&&(u.kind<=Bakery||u.kind==Work||u.kind==Meeting||u.kind==Reception);
  if(glazed&&u.kind>Bakery)fit.officeGlass(m,u,q,r,length,lintel,close);
  if(!glazed&&publicSide(n)){
   bool directoryBay=retail&&length>3.64f&&length<8&&pick(u.id,662)%3==0;
   fit.corridor(m,q,r,length,u.id,close,s.front||directoryBay);
   if(directoryBay)directory(m,q+n*.129f+Y*1.475f,r);
  }
  if(!s.front&&u.kind<=Bakery&&length>.528f){
   fit.shopWall(m,u,q,-r,length,close,s.principal);
   return;
  }
  if(!close||s.front||length<1.5f)return;
  trim(m,s,u,close);
  if(u.kind==Reception){
   if(dot(n,u.n)<-.93f&&length>2.68f)feature(m,u,q,-r,length);
   else if(length>3.2f)art(m,q-n*.089f+Y*1.683f,-r,1.571f,.794f,u.id);
   // Fluted timber and a low kickplate above the common terrazzo.
   m.box(q+Y*.492f-n*.065f,r,length-.08f,.717f,.027f,wood);
   m.box(q+Y*.861f-n*.076f,r,length-.05f,.042f,.048f,base);
   if(close&&length<10)for(float t=.135f;t<length-.1f;t+=.174f)
    m.box(s.a-r*t-n*.082f+Y*.49f,r,.014f,.711f,.009f,0x805137);
  }
  if(close&&dot(n,u.r)<-.93f&&length>3.64f&&p.h>=2.67f&&u.service!=Guest&&(u.kind==Living||u.kind==Bed||u.kind==Work)){
   vec3 c=q-n*.194f+Y*(p.h-.334f);
   m.box(c,r,1.024f,.324f,.238f,{0xe3e6e1});
   m.box(c-n*.121f-Y*.099f,r,.917f,.086f,.018f,dark);
   for(int j=0;j<3;j++)m.box(c-n*.141f-Y*(.069f+j*.029f),r,.91f,.013f,.047f,chrome);
   m.box(c-n*.123f+r*.382f,r,.046f,.024f,.018f,{0x82e9a1,PLAIN,.84f});
  }
 }
 void front(Mesh&m,const Unit&u,bool close)const{
  finish.floor(m,u,close);finish.mat(m,u);
  if(u.ensuite){
   if(close){
    m.box(u.door+u.n*.118f+Y*2.264f,u.r,.557f,.149f,.056f,fit.walnut);
    m.sign(u.door+u.n*.151f+Y*2.264f,u.r,.513f,.131f,"洗手間|BATH",0xffedc4,.44f);
   }
   return;
  }
  if(u.open||u.privateRoom||u.kind==Elevator||u.kind==Stairs)return;
  bool shop=u.kind<=Bakery;
  float gap=u.gap;
  vec3 q=u.door,axis=u.r,n=u.n;
  fit.entrance(m,u,lintel,close);
  auto pal=palettes[pick(u.id,8)%std::size(palettes)];
#if __has_include("shop_signs.hpp")
  if(shop){
   RNG style(pick(u.id,8));
   auto paint=retail::scheme(u.kind,u.name,style);pal={paint.bg,paint.ink};
  }
#endif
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
  if(u.kind==Work&&!u.mapped&&u.name==spaceName(Work))text="Suite "+u.address(p.level);
  if(p.use==Home&&!u.mapped&&u.kind>=Living&&u.kind!=Reception)
   text="住宅|FLAT "+u.address(p.level);
  bool unitCode=shop&&u.mapped&&u.name.size()<=6&&u.name.find_first_of("0123456789")!=string::npos;
  if(unitCode)text+="  "+spaceName(u.kind);
  if(shop){
   float signW=clamp(u.w-.08f,1.06f,8.15f),signH=min(.795f,p.h-lintel-.054f);
   vec3 c=q+n*.124f+Y*(lintel+signH*.5f);
   m.box(c,axis,signW,signH,.246f,dark);
   m.box(c+n*.126f,axis,signW-.067f,signH-.069f,.025f,{pal.bg,PLAIN,.101f});
   if(close){
    m.sign(c+n*.143f-axis*.012f-Y*.015f,axis,signW-.28f,signH*.737f,text,0x251d16,0);
    for(float side:{-1.f,1.f})m.box(c+n*.139f+Y*(signH*.5f-.031f)*side,axis,signW-.073f,.018f,.021f,fit.brass);
    if(!unitCode&&u.w>3.32f&&p.h>3.22f&&pick(u.id,321)%3!=0)
     fit.blade(m,q-axis*(signW*.5f-.173f)+n*.212f+Y*(lintel-.244f),axis,text,pal);
   }
   m.sign(c+n*.155f,axis,signW-.28f,signH*.737f,text,pal.ink,.72f);
   m.box(c-Y*(signH*.5f+.009f),axis,signW-.119f,.024f,.112f,{0xffe7b6,PLAIN,1.12f});
   m.light(q+Y*(lintel-.512f)+n*.463f,vec3(.591f,.454f,.337f)+rgb(pal.bg)*.325f,4.7f);
   if(close&&u.w>3.58f&&!specialist(u.service)){
    int cell=fit.advert(u,pick(u.id,139));
    vec3 c2=q+axis*(gap*.5f+.462f)+n*.073f+Y*1.511f;
    fit.lightbox(m,c2,axis,.605f,cell,true);
   }
  }else{
   vec3 c=q+n*.093f+Y*(lintel+.165f);
   float width=min(1.37f,max(.83f,u.w-.074f));
   m.box(c,axis,width,.245f,.085f,residential?wood:base);
   m.sign(c+n*.049f,axis,width-.099f,.168f,text,0xfff1de,.462f);
   if(close&&u.w>2.09f&&!residential){
    vec3 c2=q+axis*(gap*.5f+.186f)+n*.088f+Y*1.18f;
    m.box(c2,axis,.124f,.152f,.046f,0xeadfcd);
    m.box(c2+n*.028f,axis,.081f,.094f,.018f,chrome);
   }
  }
 }
 void light(Mesh&m,vec3 q,bool close)const{
  q+=Y*p.h;
  if(retail){
   // Warm recessed downlights and a recessed return grille between them.
   float span=p.h>3.1f?.613f:.422f;
   m.box(q-Y*.036f,p.r,2*span+.393f,.069f,.346f,{0xb7afa2,PLASTER});
   for(float s:{-1.f,1.f}){
    vec3 a=q+p.r*(span*s);
    m.circle(a-Y*.074f,p.r*.142f,p.n*.142f,base,12);
    m.circle(a-Y*.081f,p.r*.11f,p.n*.11f,fit.brass,12);
    m.circle(a-Y*.089f,p.r*.089f,p.n*.089f,{0xffead1,PLAIN,1.56f},12);
   }
   if(close){
    m.box(q-Y*.066f,p.r,span*1.22f,.029f,.211f,dark);
    for(int j=0;j<5;j++)m.box(q-Y*.084f+p.n*((j-2)*.043f),p.r,span*1.19f,.021f,.017f,chrome);
   }
  }else if(residential){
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
   string label=retail?"商店|SHOPS":p.use==Office?"辦公室|OFFICES":p.use==Medical?"接待處|RECEPTION":"客房|ROOMS";
   string extra=retail?"美食|DINING":p.use==Office?"會議室|MEETING":p.use==Medical?"等候區|WAITING":"大堂|LOBBY";
   m.sign(q-dir*.255f,dir,.71f,.344f,label,0xe7d9bb,.69f);
   m.sign(q+dir*.521f,dir,.748f,.344f,extra,0xe7d9bb,.69f);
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
 void marker(Mesh&m,Gate g,bool vertical,bool close)const{
  vec3 r=rightOf(g.n),n=g.n;
  float drop=clamp(p.h-2.252f,.366f,2.09f);
  vec3 q=g.p+Y*(p.h-drop+.16f);
  Paint panel=vertical?(g.stairs?Paint(0x28594e):Paint(0x193449)):Paint(0x08694f);
  for(float s:{-1.f,1.f})m.bar(q+r*.423f*s,q+r*.423f*s+Y*(drop-.16f),.021f,.02f,chrome);
  m.box(q,r,1.32f,.326f,.116f,panel);
  for(float s:{-1.f,1.f}){
   vec3 a=q+n*(s*.064f),dir=r*s;
   if(g.tower>=0){
    m.sign(a+dir*.145f+Y*.066f,dir,.891f,.117f,"LIFT",0xffe6b1,.76f);
    m.sign(a+dir*.145f-Y*.063f,dir,.902f,.119f,legible(english(p.towerNames[g.tower])),0xfff9df,.81f);
   }else m.sign(a+dir*.145f,dir,.884f,.263f,!vertical?"出口|EXIT":g.stairs?"樓梯|STAIRS":"升降機|LIFT",0xfff9df,.81f);
   vec3 icon=a-dir*.463f-Y*.079f;
   if(g.stairs){
    for(int j=0;j<4;j++)m.rect(icon+dir*((j-1.5f)*.048f)+Y*(j*.025f),dir*.049f,Y*(.041f+j*.05f),fit.glow);
   }else m.sign(a-dir*.46f,dir,.265f,.152f,floorName(p.level),0xffcf88,.74f);
  }
  m.box(q-Y*.173f,r,1.24f,.022f,.071f,fit.glow);
  if(!close)return;
  // A floor medallion and a pendant leave an observed point walkable.
  vec3 c=g.p+Y*.018f;
  m.circle(c,r*.572f,n*.572f,fit.brass,20);
  m.circle(c+Y*.003f,r*.532f,n*.532f,panel,20);
  for(float s:{-1.f,1.f}){
   vec3 mid=c+Y*.009f+r*(s*.136f);
   m.rect(mid,r*.04f,n*.233f,fit.glow);
   m.tri(mid-n*(s*.241f),mid-n*(s*.097f)+r*.102f,mid-n*(s*.097f)-r*.102f,fit.glow);
   m.text(c+Y*.009f+n*(s*.349f),r*s,-n*s,.111f,!vertical?"EXIT":g.stairs?"STAIRS":"LIFT",
          {0xfff0cc,LABEL,.63f},.521f);
  }
  m.light(q-Y*.19f,vec3(.62f,.72f,.66f),3.12f);
 }
 void portal(Mesh&m,Gate g,bool vertical)const{
  if(!g.valid)return;
  if(!g.wall){marker(m,g,vertical,true);return;}
  bool lift=vertical&&!g.stairs;
  vec3 axis=rightOf(g.n),n=g.n,q=g.p+n*.085f;
  float width=lift?1.766f:1.415f;
  Paint casing=lift?(residential?fit.walnut:Paint(0x736759,STONE)):Paint(0x42565b,METAL);
  Paint metal=lift&&residential?Paint(0xb49978,METAL):chrome;
  m.box(q-n*.053f+Y*(p.h*.5f),axis,width+.204f,p.h,.134f,casing);
  m.box(q+n*.012f+Y*1.14f,axis,width,2.284f,.105f,dark);
  float clear=width-.359f;
  for(float side:{-1.f,1.f}){
   vec3 edge=q+axis*((width+.058f)*.5f*side);
   m.box(edge+Y*(p.h*.5f),axis,.107f,p.h,.19f,casing);
   m.box(edge+n*.099f+Y*1.14f,axis,.021f,2.28f,.012f,metal);
   vec3 frame=q+axis*(clear*.5f+.074f)*side;
   m.box(frame+n*.063f+Y*1.153f,axis,.128f,2.282f,.152f,metal);
   m.box(frame+n*.143f+Y*1.153f-axis*(.044f*side),axis,.027f,2.28f,.012f,base);
   m.box(frame+n*.138f+Y*1.214f+axis*(.051f*side),axis,.016f,1.917f,.018f,fit.glow);
   vec3 c=q+axis*(clear*.25f*side)+n*.084f+Y*1.096f;
   m.box(c,axis,clear*.5f-.01f,2.159f,.05f,lift?metal:Paint(0x345258));
   if(lift){
    // Brushed leaves, bright bevels, a dark closing seam and a recessed
    // floor track. The reflection changes with view via the metal material.
    float w=clear*.5f-.018f;
    u32 start=m.v.size();
    for(vec2 line:{vec2(-.5f,.54f),vec2(-.41f,.84f),vec2(-.17f,.9f),vec2(.31f,.68f),vec2(.46f,.84f),vec2(.5f,.58f)}){
     vec3 a=c+n*.029f+axis*(line.x*w);
     Paint shade(mix(metal.c,vec3(.97f),.52f)*line.y,METAL);
     m.vertex(a-Y*1.078f,n,{line.x,0},shade);m.vertex(a+Y*1.078f,n,{line.x,1},shade);
     u32 j=m.v.size()-2;
     if(j>start)m.idx.insert(m.idx.end(),{j-2,j,j+1,j-2,j+1,j-1});
    }
    for(float a:{-.46f,.46f})m.rect(c+n*.032f+axis*(w*a),axis*.008f,Y*2.15f,metal);
    m.box(c+n*.037f-Y*.996f,axis,w,.137f,.012f,metal);
   }else{
    m.box(c+n*.036f+Y*.373f,axis,.321f,.737f,.034f,chrome);
    m.box(c+n*.059f+Y*.373f,axis,.261f,.663f,.019f,{0x53737a,GLASS});
    m.box(c+n*.079f-Y*.114f,axis,.478f,.068f,.087f,chrome);
    m.box(c+n*.03f-Y*.969f,axis,clear*.5f-.019f,.197f,.017f,metal);
   }
  }
  m.box(q+n*.131f+Y*.018f,axis,width,.036f,.257f,chrome);
  for(int j=0;j<3;j++)m.box(q+n*(.073f+j*.062f)+Y*.037f,axis,width-.049f,.006f,.014f,dark);
  m.box(q+n*.089f+Y*2.224f,axis,width,.105f,.134f,metal);
  m.box(q+n*.136f+Y*2.331f,axis,1.336f,.262f,.088f,{lift?0x142027U:0x006246U,PLAIN,.29f});
  m.sign(q+n*.187f+Y*2.331f-axis*(lift?.227f:0),axis,lift?.796f:1.161f,.224f,
         lift?"升降機|LIFT":g.stairs?"樓梯|STAIRS":"出口|EXIT",0xf4fff5,.953f);
  if(lift){
   if(dist(g.p,p.lift.p)<.015f)fit.liftLobby(m,g);
   m.sign(q+n*.187f+axis*.412f+Y*2.331f,axis,.297f,.164f,floorName(p.level),0xffb95a,1.07f);
   vec3 a=q+n*.192f+axis*.179f+Y*2.331f;
   m.tri(a-Y*.036f-axis*.043f,a+Y*.049f,a-Y*.036f+axis*.043f,fit.glow);
   vec3 call=q+n*.156f+axis*((width-.197f)*.5f)+Y*1.177f;
   m.box(call,axis,.143f,.413f,.054f,dark);
   m.box(call+n*.028f,axis,.119f,.382f,.011f,metal);
   for(float s:{-1.f,1.f}){
    vec3 button=call+n*.039f+Y*(s*.073f);
    m.circle(button,axis*.043f,Y*.043f,{0xffc36f,PLAIN,1.02f},12);
    m.circle(button+n*.004f,axis*.034f,Y*.034f,base,12);
    vec3 v=button+n*.008f;
    m.tri(v-axis*.021f-Y*(.011f*s),v+axis*.021f-Y*(.011f*s),v+Y*(.022f*s),fit.glow);
   }
   if(p.h>2.91f){
    m.box(q+n*.146f+Y*(p.h-.093f),axis,width+.228f,.186f,.442f,casing);
    m.box(q+n*.241f+Y*(p.h-.198f),axis,width+.103f,.032f,.13f,fit.glow);
   }
   m.light(q+n*.572f+Y*2.217f,vec3(.924f,.727f,.512f),3.62f);
   fit.band(m,g.p,axis,width,.561f);
  }
 }
};
struct Scene{
 struct Cell{
  vector<int> walls,fronts,props,stops;
  vector<vec3> lamps;
  std::unique_ptr<Cluster> geo;
  int lod=-1;
 };
 static constexpr float span=9.f;
 map<Key,Cell> cells;
 std::unique_ptr<Cluster> shell,context,envelope;
 Groups walls,neighbours;
 int resident=0,rebuilt=0;
 Cell&cell(vec3 p){return cells[{int(glm::floor(p.x/span)),int(glm::floor(p.z/span))}];}
 std::unique_ptr<Feature> viewSite;
 void backdrop(const City&,const Feature&building){backdrop(building);}
 void backdrop(const Feature&building){
  viewSite=std::make_unique<Feature>(building);
  context.reset();neighbours.parts.clear();
 }
 bool liteView=false;
 void scenery(bool quick){
  if(!viewSite||(context&&quick==liteView))return;
  neighbours.parts.clear();liteView=quick;
  context=std::make_unique<Cluster>();
  Outlook view(*viewSite,quick);
  view.landscape(context->m);view.cityscape(neighbours);
  context->bake();neighbours.bake();
 }
 // Full-height partitions cast angular intervals in plan view. A sector is
 // hidden only if the wall covers the whole sector, using its farther end
 // as a depth bound. Ignore glazing, room windows and door apertures.
 struct Sight{
  static constexpr int bins=512;
  static constexpr float rate=bins/(2*PI);
  vec3 eye;
  array<float,bins> depths;
  array<bool,bins> openings{};
  float yaw,half;
  static const array<vec3,bins>&rays(){
   static const auto list=[](){
    array<vec3,bins> values;
    for(int i=0;i<bins;i++)values[i]=forward(i/rate);
    return values;
   }();
   return list;
  }
  static vec2 angles(vec3 a,vec3 b){
   float start=yawOf(a)*rate,end=yawOf(b)*rate;
   if(end-start>bins*.5f)start+=bins;
   if(start-end>bins*.5f)end+=bins;
   return vec2(min(start,end),max(start,end));
  }
  Sight(const Renderer&r,const vector<pair<vec3,vec3>>&opaque){
   eye=r.cam.eye;depths.fill(1e6f);
   yaw=yawOf(r.cam.dir);
   float height=tan(radians(r.cam.fov)*.5f),width=height*float(r.sw)/r.sh;
   float roll=abs(sin(r.cam.roll));
   float near=length(horiz(r.cam.dir))-(height+width*roll)*abs(r.cam.dir.y);
   half=near<=.004f?PI:atan((width+height*roll)/near)+.079f;
   const auto&ray=rays();
   for(auto&line:opaque){
    vec3 a=line.first-eye,b=line.second-eye;
    if(min(len2(a),len2(b))>sq(76.f))continue;
    auto span=angles(a,b);
    int l=int(ceil(span.x)),h=int(glm::floor(span.y));
    vec3 normal=out(b-a);
    float k=dot(normal,a);
    for(int j=l;j<h;j++){
     int index=j&(bins-1);
     float left=dot(normal,ray[index]),right=dot(normal,ray[(j+1)&(bins-1)]);
     if(k*left<=0||k*right<=0)continue;
     // Both edges of the angular interval must hit the same full-height
     // wall. The longer of the two intersections is a conservative bound.
     float far=max(k/left,k/right)+.081f;
     depths[index]=min(depths[index],far);
    }
   }
  }
  bool inView(float a,float extent)const{
   float delta=abs(a-yaw);
   return min(delta,2*PI-delta)<=half+extent;
  }
  bool visible(vec3 center,float radius,bool exterior=false)const{
   vec3 d=center-eye;float len=length(horiz(d));if(len<radius+.25f)return true;
   float angle=yawOf(d),ext=asin(min(1.f,radius/len));
   if(!inView(angle,ext))return false;
   int l=int(glm::floor((angle-ext)*rate)),h=int(ceil((angle+ext)*rate));
   for(int j=l;j<=h;j++){
    int index=j&(bins-1);
    if((!exterior||openings[index])&&depths[index]>=len-radius)return true;
   }
   return false;
  }
  bool visible(const Cluster&g,bool exterior=false)const{
   return visible((g.lo+g.hi)*.5f,dist(g.lo,g.hi)*.5f,exterior);
  }
  bool exterior(const vector<pair<vec3,vec3>>&windows){
   bool any=false;
   for(auto&edge:windows){
    auto a=edge.first,b=edge.second;
    auto span=angles(a-eye,b-eye);
    float near=dist(foot(eye,a,b),eye)-.086f;
    for(int j=int(floor(span.x));j<=int(ceil(span.y));j++){
     int index=j&(bins-1);
     if(depths[index]<near||!inView(yawOf(rays()[index]),.016f))continue;
     openings[index]=true;any=true;
    }
   }
   return any;
  }
 };
 vector<pair<vec3,vec3>>opaqueLines,apertures;
 void portals(const Plan&p){
  opaqueLines.clear();apertures.clear();
  Finish finish(p);
  for(auto&s:p.partitions){
   if(finish.window(s))continue;
   if(s.front&&s.unit>=0){
    int kind=p.units[s.unit].kind;
    if(kind<=Bakery||kind==Work||kind==Meeting||kind==Reception)continue;
   }
   vec3 dir=unit(s.b-s.a);
   opaqueLines.push_back({s.a-dir*.009f,s.b+dir*.009f});
  }
  if(p.level<0||p.use==Industry)return;
  for(size_t j=0;j<p.shell.size();j++){
   vec3 a=p.shell[j],b=p.shell[(j+1)%p.shell.size()];float width=dist(a,b);
   if(width<1.85f)continue;
   int divisions=max(1,int(ceil(width/4.5f)));
   for(int k=0;k<divisions;k++)apertures.push_back({mix(a,b,float(k)/divisions),mix(a,b,float(k+1)/divisions)});
  }
 }
 enum Activity{Walking,Serving,Seated,Reading};
 struct Visitor{vec3 a,b;u32 id;Activity task;float rise=0;};
 vector<Visitor>visitors;
 Crowd* crowd=nullptr;
 std::unique_ptr<GPU>people;
 Mesh figures;
 void population(const Plan&p){
  visitors.clear();
  if(p.use!=Mall&&p.use!=Store&&p.use!=Hotel&&p.use!=Medical&&p.use!=Office)return;
  for(auto&f:p.props)if(f.type==Counter||f.type==ReceptionDesk){
   if(f.type!=ReceptionDesk&&pick(f.id,713)%6==0)continue;
   vec3 q=f.p-out(f.r)*(f.d*.5f+.387f);
   if(p.free(q,.31f))visitors.push_back({q,q+out(f.r),f.id,Serving});
  }
  auto aisle=[&](vec3 q,vec3 dir,float extent,u32 id){
   if(!p.free(q,.41f)||p.inRoom(q))return;
   float l=p.sight(q,-dir,extent)-.75f,r=p.sight(q,dir,extent)-.75f;
   if(l+r<5.4f||min(l,r)<0)return;
   vec3 a=q-dir*l,b=q+dir*r;
   if(!p.segment(a,b,.38f))return;
   for(auto&v:visitors)if(v.task==Walking&&dist(foot(q,v.a,v.b),q)<3.15f)return;
   visitors.push_back({a,b,id,Walking});
  };
  int index=0;
  for(auto&line:p.walks)if(line.w>2.95f)aisle(line.p,line.r,line.w,pick(p.id,index++));
  for(auto&u:p.units)if((pick(u.id,35)%3)==1&&visitors.size()<155)aisle(u.door+u.n*1.52f,u.r,9.3f,u.id);
  // An individual desk or table can be empty, occupied by a pair, or
  // have just one diner. Reserve a few quiet rooms as well. Attach the
  // pose to the actual fixture so a cleared aisle never has floating guests.
  std::set<u32> occupied;
  for(auto&f:p.props){
   bool dining=(f.type==Booth||f.type==Table)&&meals(f.kind);
   bool office=(f.type==Desk||f.type==Conference||f.type==GuestChair)&&(f.kind==Work||f.kind==Meeting);
   if(!dining&&!office)continue;
   bool firstDesk=f.type==Desk&&f.kind==Work&&occupied.insert(f.owner).second;
   if(!firstDesk&&pick(f.owner,416)%9==2&&f.owner)continue;
   chairs(f,[&](ChairPlace seat){
    u32 key=pick(f.id,910+seat.slot);
    if(!firstDesk&&key%100>=(dining?42u:f.type==GuestChair?27u:53u))return;
    Activity task=dining&&pick(key,326)%3==1?Reading:Seated;
    vec3 q=seat.p+seat.forward*.023f;
    visitors.push_back({q,q+seat.forward,key,task,seat.rise});
   });
  }
 }
 void drawPeople(Renderer&r,const Sight&sight){
  if(!crowd||visitors.empty()||!crowd->people[0].frames)return;
  figures.clear();
  struct Person{float d;vec3 p,f;float phase;u32 id;Activity task;float rise;};
  vector<Person> visible;
  for(auto&v:visitors){
   vec3 dir=unit(v.b-v.a),q=v.a;
   float t=r.time+fraction(v.id,8)*24.f;
   float phase=.12f+.021f*sin(t*1.91f);
   if(v.task==Walking){
    float len=dist(v.a,v.b),travel=fmod(t*1.126f,2*len);
    q+=dir*(travel>len?2*len-travel:travel);
    if(travel>len)dir=-dir;
    phase=t*(1.126f/2.6f);
   }else if(v.task==Serving)dir=unit(dir+out(dir)*(.142f*sin(t*.73f)));
   else phase=t*(.117f+.043f*fraction(v.id,139));
   float d=dist(q,r.cam.eye);
   if(d<(v.task>=Seated?.53f:.89f)||d>(r.quality==0?11:21)||dot(q+Y*.88f-r.cam.eye,r.cam.dir)<d*.21f)continue;
   if(sight.visible(q,.5f))visible.push_back({d,q,dir,phase,v.id,v.task,v.rise});
  }
  std::sort(visible.begin(),visible.end(),[](auto&a,auto&b){return a.d==b.d?a.id<b.id:a.d<b.d;});
  vector<vec3> seen;
  for(auto&v:visible){
   if(seen.size()>=size_t(r.quality==0?2:r.quality==1?4:7))break;
   bool overlap=false;for(vec3 q:seen)if(dist(q,v.p)<.81f)overlap=true;
   if(overlap)continue;
   seen.push_back(v.p);
   float lod=r.quality>0?v.d:max(14.f,v.d);
   if(v.task==Serving)crowd->idle(figures,v.p,v.f,lod,r.time,v.id,false);
   else if(v.task==Walking)crowd->walker(figures,v.p,v.f,lod,v.phase,v.id,false);
   else{
    bool female=RNG(v.id+719).yes(.5f);
    int mesh=Crowd::level(lod*(r.quality==3?1.f:r.quality==2?1.52f:2.08f));
    crowd->people[female].draw(figures,v.p,{out(v.f),Y,v.f},v.phase,v.id,female,mesh,
                               v.task==Reading?Cycle::Browse:Cycle::Seat,v.rise);
   }
   if(r.quality&&lod<10.f)
    figures.pane(v.p+Y*.025f+v.f*(v.task>=Seated?.403f:0.f),out(v.f)*.69f,v.f*.61f,{0x0d1315,SHADOW,1});
  }
  if(seen.empty())return;
  if(!people)people=std::make_unique<GPU>();
  people->upload(figures,GL_STREAM_DRAW);r.draw(*people);
 }
 bool glass=true;
 void index(const Plan&p){
  portals(p);population(p);
  shell=std::make_unique<Cluster>();
  envelope.reset();
  if(viewSite&&!apertures.empty()){
   envelope=std::make_unique<Cluster>();
   Outlook(*viewSite).envelope(envelope->m,p);
  }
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
  vector<vec3> markers;
  if(p.lift.valid)markers.push_back(p.lift.p);
  for(int j=0;j<int(p.landings.size());j++){
   auto&g=p.landings[j];
   bool duplicate=false;
   for(vec3 q:markers)if(dist(q,g.p)<(g.wall?1.38f:2.86f)){duplicate=true;break;}
   if(duplicate)continue;
   cell(g.p).stops.push_back(j);markers.push_back(g.p);
  }
  if((p.use==Mall||p.use==Office||p.use==Medical||p.use==Hotel)&&p.h>2.91f){
   vector<vec3> signs;
   for(auto&u:p.units){
    if(u.privateRoom||u.open)continue;
    float offset=p.use==Mall?1.84f:clamp(p.sight(u.door,u.n,4)*.5f,1.27f,1.97f);
    vec3 c=u.door+u.n*offset;
    if(!p.free(c,.48f)||p.inRoom(c)||!p.segment(c-u.n*1.11f,c+u.n*1.11f,.084f))continue;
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
  for(int j:c.stops){
   auto&g=p.landings[j];
   if(g.wall)finish.portal(m,g,true);
   else finish.marker(m,g,true,close);
  }
  for(int i:c.props){
   const auto&f=p.props[i];
   if(close){finish.shadow(m,f);finish.fit.taskLights(m,f);}
   Furniture(m,f,close,glass).draw();
  }
  c.lod=lod;c.geo=std::move(g);
 }
 void draw(const Plan&p,Renderer&r){
  if(!shell||glass!=(r.quality>0)){glass=r.quality>0;index(p);}
  if(!shell->gpu.vao){shell->bake();walls.bake();}
  vector<GPU*> draws;vector<Light> lights;
  Sight sight(r,opaqueLines);
  if(PacketList::enabled){
   r.cam.coverage.start(r.cam.eye,r.cam.vp);
   for(auto&line:opaqueLines){
    if(dist(line.first,r.cam.eye)>31.f&&dist(line.second,r.cam.eye)>31.f)continue;
    r.cam.coverage.add(line.first,line.second,p.y+.006f,p.y+p.h-.013f);
   }
  }
  lights.insert(lights.end(),shell->lights.begin(),shell->lights.end());
  float range=r.quality==0?13:r.quality==1?26:r.quality==3?51:36;
  float detail=r.quality==0?7.4f:r.quality==1?12:r.quality==3?23:16;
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
  size_t cap=r.quality==0?3:r.quality==1?7:r.quality==3?19:13;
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
  bool outside=sight.exterior(apertures);
  if(viewSite&&outside){
   scenery(r.quality==0);
   lights.clear();r.environment(false,lights);
   r.world.set("sun",unit(vec3(.48f,.63f,-.85f)));
   r.world.set("inner",0.f);
   if(envelope){
    if(!envelope->gpu.vao)envelope->bake();
    r.draw(envelope->gpu);
   }
   for(auto&[key,g]:neighbours.parts){
    float far=key[2]<0?(r.quality?2930.f:1330.f):(r.quality?575.f:298.f);
    if(g.visible(r.cam,far,1200)&&sight.visible(g,true))r.draw(g.gpu);
   }
   r.draw(context->gpu);
   // full.vert is at far depth. LEQUAL fills only sky seen through real
   // apertures while keeping the camera fully sheltered from the rain pass.
   r.uniforms(r.sky);r.fullscreen();r.uniforms(r.world);
  }
  r.cam.coverage.reset();
 }
};
} // namespace indoor
