#pragma once
#include "interior_furniture.hpp"

namespace indoor {
// Pieces mounted to real partition spans. Keep ledges within the walker's
// clearance and project signs and soffits only above head height.
struct Joinery {
 const Plan&p;
 bool mall,home,hotel;
 Paint brass{0xc7a065,METAL},oak{0x976646,PLASTER},walnut{0x56372c,PLASTER};
 Paint glow{0xffe6bd,PLAIN,1.21f},steel{0x405155,METAL};
 explicit Joinery(const Plan&plan):p(plan),mall(p.use==Mall||p.use==Store),home(p.use==Home),hotel(p.use==Hotel){}
 // Soft shadows under wall caps and a pool of bounced light in the field.
 // The gradients are part of the panel so they survive every quality preset.
 void panel(Mesh&m,vec3 foot,vec3 r,float w,float h,Paint mat,float lift=1)const{
  vec3 n=out(r);
  u32 at=m.v.size();
  for(vec2 line:{vec2(0,.61f),vec2(.109f,.88f),vec2(.64f,1),vec2(.927f,1.065f),vec2(1,.79f)}){
   vec3 c=foot+Y*(line.x*h);
   Paint tint(mat.c*(line.y*lift),mat.m,mat.e);
   m.vertex(c-r*w*.5f,n,{0,h*(1-line.x)*.42f},tint);
   m.vertex(c+r*w*.5f,n,{w*.46f,h*(1-line.x)*.42f},tint);
   u32 j=m.v.size()-2;
   if(j>at)m.idx.insert(m.idx.end(),{j-2,j-1,j+1,j-2,j+1,j});
  }
 }
 // Illustrated drinks cards use the room's letter atlas and enamel inks.
 // A second wall may carry a photographic product poster in the same frame.
 void drinks(Mesh&m,vec3 c,vec3 r,float w,float h,bool tea)const{
  vec3 n=out(r);
  Paint field(tea?0x673646:0x124b44,PLAIN,.29f);
  Paint cream(0xffedc9,PLAIN,.72f),amber(0xdc9853,PLAIN,.53f);
  m.rect(c,r*w,Y*h,field);
  vec3 a=c+n*.006f-Y*(h*.076f);
  m.circle(a,r*w*.334f,Y*w*.334f,tea?Paint(0xbf7957):Paint(0x89724c),22);
  m.sign(c+n*.009f+Y*(h*.322f),r,w*.841f,h*.238f,tea?"招牌奶茶|MILK TEA":"現磨咖啡|COFFEE",0xffebbd,.8f);
  vec3 q=a+n*.009f-Y*(h*.034f);
  vec3 b=q-Y*(w*.229f),t=q+Y*(w*.209f);
  m.quad(b-r*w*.124f,b+r*w*.124f,t+r*w*.187f,t-r*w*.187f,cream);
  m.rect(t+Y*(w*.024f),r*w*.402f,Y*w*.059f,cream);
  m.rect(q+n*.004f,r*w*.311f,Y*w*.213f,field);
  m.sign(q+n*.007f,r,w*.207f,h*.116f,tea?"茶":"HK",0xffe6bb,.86f);
  if(tea)m.rect(t+r*w*.073f+Y*w*.119f,r*w*.033f,(Y+r*.14f)*w*.19f,cream);
  for(int k=-3;k<=3;k++)m.circle(c+n*.009f+r*w*(k*.071f)-Y*(h*.417f),r*w*.015f,Y*w*.015f,amber,6);
 }
 void lightbox(Mesh&m,vec3 c,vec3 r,float width,int cell,bool detail)const{
  vec3 n=out(r);float h=width*1.28f;
  m.box(c,r,width,h,.069f,steel);
  if(cell<0)drinks(m,c+n*.041f,r,width-.065f,h-.074f,cell==-1);
  else m.image(c+n*.041f,r*(width-.065f),Y*(h-.074f),POSTER,cell);
  if(!detail)return;
  for(float s:{-1.f,1.f}){
   m.box(c+n*.042f+r*(width*.5f-.023f)*s,r,.018f,h-.027f,.023f,brass);
   m.box(c+n*.052f+Y*(h*.5f-.018f)*s,r,width-.035f,.023f,.047f,chrome);
  }
  m.box(c+n*.066f+Y*(h*.5f-.034f),r,width-.093f,.012f,.026f,glow);
 }
 // Continuous public side of a shop, apartment or office. Draw the larger
 // piers and lightboxes at distance, even if the fine joinery is unloaded.
 void corridor(Mesh&m,vec3 q,vec3 r,float w,u32 id,bool close,bool front)const{
  vec3 n=out(r);
  bool domestic=home||hotel;
  Paint edge=domestic?walnut:mall?Paint(0x463529):steel;
  Paint trim=domestic||mall?brass:chrome;
  Paint stone=mall?Paint(0xc8bcaa,PLASTER):hotel?Paint(0x987963,PLASTER):
              home?Paint(0xd0ccb8,PLASTER):Paint(0xb6c2c2,PLASTER);
  float h=p.h-.13f;
  float cap=domestic?1.013f:mall?.612f:.858f;
  float top=p.h-(domestic?.155f:mall?.32f:.263f);
  vec3 base=q+n*.067f;
  panel(m,base+Y*.099f,r,w,h,stone);
  m.box(base+Y*cap*.5f,r,w,cap,.036f,home?Paint(0x788e86,MOSAIC):hotel?walnut:mall?Paint(0x776451,STONE):Paint(0x516467));
  m.box(base+Y*cap+n*.027f,r,w,.043f,.072f,trim);
  m.box(base+Y*.068f+n*.015f,r,w,.136f,.04f,edge);
  m.box(base+Y*((p.h+top)*.5f)+n*.06f,r,w,p.h-top,.179f,edge);
  m.box(base+Y*(top-.012f)+n*.084f,r,w,.024f,.063f,glow);
  if(w<.59f)return;
  int panels=clamp(int(round(w/(mall?1.26f:1.04f))),1,52);
  if(close)for(int j=0;j<=panels;j++){
   vec3 c=base+r*((float(j)/panels-.5f)*(w-.039f));
   m.rect(c+n*.006f+Y*((cap+top)*.5f),r*.012f,Y*(top-cap),edge);
   m.rect(c+n*.009f+r*.012f+Y*((cap+top)*.5f),r*.009f,Y*(top-cap),0xe5dacb);
  }
  if(front){
   if(home&&w>2.38f&&pick(id,301)%3==0&&dist(q,p.exit.p)>2.f&&(!p.lift.valid||dist(q,p.lift.p)>2.24f))
    lobbyPanel(m,q,r,w,id);
   return;
  }
  if(w>1.91f){
   int piers=clamp(int(w/5.6f)+1,1,16);
   for(int j=0;j<=piers;j++){
    float width=min(w*.137f,mall?.534f:.326f);
    vec3 c=base+r*((w-width-.034f)*(float(j)/piers-.5f));
    m.box(c+n*.031f+Y*(top*.5f),r,width,top,.078f,hotel||mall?walnut:steel);
    if(close){
     int slats=mall?7:4;
     for(int k=0;k<slats;k++){
      vec3 pos=c+r*(width*((k+.5f)/slats-.5f))+Y*(.5f*top+.093f);
      m.box(pos+n*.081f,r,width*.64f/slats,top-.224f,.046f,domestic||mall?oak:Paint(0x929e9d,METAL));
     }
     m.box(c+n*.081f+Y*.105f,r,width,.21f,.048f,edge);
    }
   }
   for(int j=0;j<piers;j++){
    float span=w/piers;
    vec3 c=base+r*(w*((j+.5f)/piers-.5f));
    if((p.exit.valid&&dist(c,p.exit.p)<1.95f)||(p.lift.valid&&dist(c,p.lift.p)<2.06f))continue;
    if(mall&&span>2.42f){
     int count=span>4.72f?2:1;
     float size=min(1.235f,(top-cap-.134f)/1.28f);
     for(int i=0;i<count;i++){
      vec3 pt=c+r*((i-.5f*(count-1))*(size+.206f))+n*.059f+Y*min(1.615f,(top+cap)*.5f);
      lightbox(m,pt,r,size,(pick(id,550+j+int(w*41))%9+3*i)%9,close);
     }
    }else if(!home&&span>2.42f){
     vec3 q=c+n*.047f+Y*1.573f;
     m.box(q,r,1.456f,.687f,.071f,edge);
     m.sign(q+n*.04f-r*.456f,r,.391f,.344f,floorName(p.level),0xebc997,.52f);
     m.rect(q+n*.044f-r*.201f,r*.012f,Y*.478f,trim);
     m.sign(q+n*.043f+r*.231f,r,.757f,.329f,hotel?"客房|ROOMS":p.use==Office?"辦公室|OFFICES":"大堂|LOBBY",0xf4ebda,.57f);
    }
   }
  }
 }
 int poster(int kind,u32 key)const{
  // Restrict posters to the goods sold in this bay.
  switch(kind){
   case Pharmacy:return 4;
   case Electronics:return 5;
   case Fashion:return key%2?8:4;
   case Market:case Produce:return key%2?0:7;
   case Jeweller:return 1;
   case Takeaway:return 3;
   case Bakery:return 7;
   default:return key%2?0:3;
  }
 }
 int advert(const Unit&u,u32 key)const{
  if(u.service==Tea)return key%2?-1:0;
  if(u.service==Coffee)return key%3?-2:0;
  if(u.service==Roast||u.service==Noodles)return 3;
  return poster(u.kind,key);
 }
 Paint theme(const Unit&u)const{
  constexpr u32 colours[]={0x266b63,0x17475b,0x8c3324,0x602927,0x273c51,0x29544b,0x386341,0x584336,0x7d492d};
  if(u.service==Branch)return Paint(0x143e62,PLASTER);
  if(u.service==Laundry)return Paint(0x166877,PLASTER);
  if(u.service==Salon)return Paint(0x453531,PLASTER);
  if(u.service==Bookshop)return Paint(0x27483e,PLASTER);
  if(u.service==Tea)return Paint(0x653f4f,PLASTER);
  if(u.service==Noodles)return Paint(0x32594e,PLASTER);
  if(u.service==Roast)return Paint(0x8f2f25,PLASTER);
  return Paint(colours[clamp(u.kind,0,8)],PLASTER);
 }
 void shopWall(Mesh&m,const Unit&u,vec3 c,vec3 r,float w,bool close,bool principal=true)const{
  vec3 n=out(r);
  bool rear=dot(n,u.n)>.73f;
  bool food=meals(u.kind)&&!specialist(u.service);
  bool luxury=specialist(u.service)?u.service==Salon||u.service==Bookshop:u.kind==Jeweller||u.kind==Fashion;
  auto accent=theme(u);
  Paint veneer=u.kind==Electronics||u.kind==Market||u.kind==Pharmacy?steel:luxury?walnut:oak;
  float top=min(p.h-.153f,3.271f),rail=food?1.063f:.827f;
  vec3 foot=c+n*.068f;
  Paint field=rear?accent:Paint(food?0xd9ccb1:luxury?0xc0ad96:0xd9deda,PLASTER);
  panel(m,foot+Y*.093f,r,w-.021f,p.h-.162f,field);
  m.box(foot+Y*(rail*.5f+.062f),r,w-.04f,rail-.125f,.036f,veneer);
  m.box(foot+n*.013f+Y*rail,r,w-.038f,.045f,.059f,luxury?brass:steel);
  m.box(foot+n*.042f+Y*top,r,w-.061f,.147f,.157f,veneer);
  m.box(foot+n*.081f+Y*(top-.082f),r,w-.08f,.021f,.076f,glow);
  if(!close)return;
  if(food&&!rear&&top>2.42f){
   // Ceramic wall dado, hint of old-style local cha chaan teng fit-out.
   m.rect(foot+n*.009f+Y*1.287f,r*(w-.036f),Y*.389f,
          {mix(accent.c,vec3(1),.096f),MOSAIC,.138f},{0,0},{w*.443f,.152f});
   m.box(foot+n*.022f+Y*1.49f,r,w-.038f,.029f,.048f,brass);
  }
  if(w<13)for(float t=.091f;t<w-.067f;t+=.166f)
   m.rect(foot+n*.024f+r*(t-w*.5f)+Y*(rail*.5f+.064f),r*.009f,Y*(rail-.14f),walnut);
  if(rear&&principal&&w>=1.94f&&top>2.78f){
   float width=min(w-.318f,4.031f),y=top-.439f;
   string text=retail::readableLabel(u.name);
   if(u.name.size()<=6&&u.name.find_first_of("0123456789")!=string::npos)text=spaceName(u.kind);
   if(text.empty())text=spaceName(u.kind);
   vec3 mid=foot+n*.067f+Y*y;
   m.box(mid,r,width,.512f,.107f,veneer);
   m.rect(mid+n*.059f,r*(width-.051f),Y*.458f,{accent.c*.86f,PLAIN,.18f});
   m.sign(mid+n*.065f,r,width-.135f,.369f,text,0xffe6bc,.85f);
   for(float s:{-1.f,1.f})m.rect(mid+n*.066f+Y*(s*.218f),r*(width-.061f),Y*.011f,brass);
  }
  if(!rear&&w>2.18f&&!specialist(u.service)){
   int columns=clamp(int(round(w/2.63f)),1,9);
   for(int i=0;i<columns;i++){
    vec3 a=foot+r*(w*((i+.5f)/columns-.5f));
    if(!p.free(a+n*.273f,.109f))continue;
    u32 key=pick(u.id,20)+(dot(r,u.n)>0?1:0)+i;
    int cell=advert(u,key);
    if(u.service==Coffee)cell=key%2?-2:0;
    if(i%2&&u.kind!=Fashion&&u.kind!=Market&&u.service!=Tea&&u.service!=Coffee)continue;
    float height=min(top-.131f,2.573f)-(food?1.539f:1.074f);
    if(height<.572f)continue;
    float size=min(.96f,height/1.28f);
    vec3 q=a+n*.057f+Y*(food?1.539f+height*.5f:1.074f+height*.5f);
    lightbox(m,q,r,size,cell,true);
   }
  }
 }
 void pendant(Mesh&m,vec3 c,float y,Paint finish)const{
  vec3 base=c+Y*y;
  m.bar(base+Y*.173f,c+Y*p.h,.016f,.016f,dark);
  m.tube(base,base+Y*.158f,.169f,.064f,finish,12,false);
  m.tube(base+Y*.157f,base+Y*.216f,.042f,.041f,brass,9);
  m.circle(base-Y*.004f,p.r*.157f,p.n*.157f,glow,12);
  m.tube(base-Y*.039f,base,.049f,.073f,{0xffe9b9,PLAIN,1.42f},8);
 }
 void linear(Mesh&m,vec3 pt,vec3 r,float span,float height,bool warm)const{
  vec3 c=pt+Y*height;
  for(float s:{-1.f,1.f}){
   vec3 q=c+r*(s*span*.393f);
   m.bar(q,at(q,p.y+p.h),.013f,.013f,steel);
  }
  m.box(c,r,span,.089f,.16f,steel);
  m.box(c-Y*.053f,r,span-.043f,.022f,.137f,warm?glow:Paint(0xe4f6ff,PLAIN,1.14f));
  m.light(c-Y*.159f,warm?vec3(.787f,.692f,.536f):vec3(.472f,.534f,.561f),warm?3.84f:3.26f);
 }
 void taskLights(Mesh&m,const Fixture&f)const{
  if(f.type==Counter&&meals(f.kind)&&!specialist(f.service)){
   float drop=p.h-2.418f;
   for(float s:{-1.f,1.f}){
    vec3 a=f.p-out(f.r)*(f.d*.483f)+f.r*(s*min(f.w+.104f,2.38f)*.389f);
    m.bar(a+Y*2.418f,a+Y*(2.418f+drop),.019f,.019f,dark);
   }
   m.light(f.p+Y*1.762f+out(f.r)*.412f,vec3(.69f,.466f,.241f),2.936f);
  }
  if((f.type==Booth||f.type==Table)&&p.h>=2.906f){
   pendant(m,f.p,2.146f+fraction(f.id,21)*.133f,f.service==Noodles?Paint(0x9b3b22):Paint(0x36554a,METAL));
   m.light(f.p+Y*2.054f,vec3(.769f,.483f,.231f),2.441f);
  }
  if(f.type==ReceptionDesk&&hotel&&p.h>=2.83f){
   // A shallow cluster of brass and opal pendants over the check-in desk.
   float span=f.w*.817f;
   vec3 base=f.p+Y*(p.h-.067f);
   m.box(base,f.r,span,.097f,.251f,walnut);
   for(int i=-3;i<=3;i++){
    vec3 top=base+f.r*(i*span*.133f);
    float drop=min(p.h-2.37f,.634f)*(.93f-.133f*abs(i));
    vec3 a=top-Y*drop;
    m.rod(top,a,.012f,brass,6);
    m.tube(a-Y*.033f,a+Y*.093f,.076f,.056f,brass,9);
    m.tube(a-Y*.139f,a-Y*.036f,.077f,.073f,glow,10);
    m.tube(a-Y*.176f,a-Y*.139f,.032f,.077f,glow,10);
   }
   m.light(f.p+Y*2.073f,vec3(.843f,.623f,.354f),3.7f);
  }else if(f.type==ReceptionDesk||f.type==Conference)
   linear(m,f.p,f.r,f.w*.773f,min(p.h-.226f,2.41f),true);
  if(f.type==Desk&&f.kind==Work&&p.h>3.01f)
   linear(m,f.p-out(f.r)*.239f,f.r,f.w*.867f,min(p.h-.289f,2.603f),false);
  if(f.type==Island&&f.kind==Living&&p.h>2.669f&&pick(f.id,451)%3){
   pendant(m,f.p,2.253f,brass);
   m.light(f.p+Y*2.114f,vec3(.531f,.356f,.186f),2.72f);
  }
 }
 void band(Mesh&m,vec3 q,vec3 r,float w,float offset)const{
  vec3 n=out(r);
  vec3 c=q+n*offset+Y*.01f;
  m.rect(c,r*w,n*.224f,{mall?0x74675bU:0x5e6868U,STONE},{0,0},{w*.204f,.06f});
  for(float s:{-1.f,1.f})m.rect(c+Y*.003f+n*s*.097f,r*w,n*.016f,brass);
 }
 void soffit(Mesh&m,vec3 c,vec3 r,float width,float depth,Paint fascia,bool close)const{
  vec3 n=out(r);
  float h=min(.237f,p.h-2.43f);
  c+=Y*(p.h-h*.5f)+n*(depth*.5f);
  m.box(c,r,width,h,depth,fascia);
  m.box(c+n*(depth*.5f)+Y*(h*.21f),r,width,.032f,.037f,glow);
  m.box(c+n*(depth*.5f)-Y*(h*.317f),r,width,.042f,.048f,brass);
  if(!close)return;
  int count=clamp(int(round(width/1.53f)),1,9);
  for(int j=0;j<count;j++){
   vec3 pos=c+r*(width*((j+.5f)/count-.5f))-Y*(h*.5f);
   m.circle(pos-Y*.004f,r*.096f,n*.096f,dark,10);
   m.circle(pos-Y*.008f,r*.073f,n*.073f,glow,10);
  }
 }
 // Projecting double-faced roundel. Keep the centre line of the passage
 // unobstructed. A shop with only Latin text uses the first visible letter.
 void blade(Mesh&m,vec3 c,vec3 r,const string&text,SignPair pal)const{
  auto codes=utf8(text);
  if(codes.empty())return;
  auto it=db.glyphs.find(codes.front());if(it==db.glyphs.end())return;
  vec3 n=out(r);float radius=min(.33f,(p.h-2.47f)*.38f);
  if(radius<.205f)return;
  vec3 q=c+n*(radius+.397f);
  m.bar(c,q,.057f,.058f,steel);
  m.bar(c+Y*.186f,c+n*.361f,.032f,.032f,brass);
  m.tube(q-r*.069f,q+r*.069f,radius,radius,brass,16,false);
  for(float s:{-1.f,1.f}){
   vec3 a=q+r*s*.072f,dir=-n*s;
   m.circle(a,dir*radius,Y*radius,{pal.ink,PLAIN,.43f},16);
   m.circle(a+r*s*.005f,dir*(radius-.026f),Y*(radius-.026f),{pal.bg,PLAIN,.24f},16);
   m.rect(a+r*s*.012f,dir*radius*1.44f,Y*radius*1.44f,{pal.ink,LABEL,.84f},it->second.uv,it->second.uv+db.glyphSize);
  }
 }
 void officeGlass(Mesh&m,const Unit&u,vec3 center,vec3 r,float width,float lintel,bool close)const{
  vec3 n=out(r);
  float h=p.h-lintel;
  Paint ink=p.use==Medical?Paint(0x356560):Paint(0x31464b);
  panel(m,center+n*.064f+Y*.093f,r,width-.012f,.574f,ink);
  for(float y:{.181f,.575f,lintel-.051f})
   m.box(center+n*.064f+Y*y,r,width,.037f,.041f,chrome);
  m.box(center+n*.065f+Y*(lintel+h*.5f),r,width-.012f,h,.026f,ink);
  if(width<.76f)return;
  // Frosted safety stripes and a narrow patterned ceramic frit. Use
  // geometric strokes so the clear glass can still be omitted on Q0.
  for(int z=0;z<3;z++){
   int dots=clamp(int(width/.128f),4,44);
   for(int j=0;j<dots;j++){
    float t=(j+.5f)/dots-.5f;
    float height=(j+z)%4==0?.042f:.022f;
    if(close)m.rect(center+r*(width*t)+n*.023f+Y*(1.189f+z*.064f),r*.048f,Y*height,0xb7c9c6);
   }
  }
  if(width<1.17f||dot(center-u.door,u.r)>0)return;
  float span=min(1.37f,width-.181f);
  vec3 a=center+n*.063f+Y*1.596f;
  m.box(a,r,span,.293f,.045f,ink);
  m.rect(a+n*.027f-r*(span*.318f),r*.007f,Y*.209f,brass);
  m.sign(a+n*.03f-r*(span*.409f),r,span*.16f,.101f,u.address(p.level),0xe8c084,.53f);
  string label=u.kind==Meeting?"會議室|MEETING":u.kind==Reception?"接待處|RECEPTION":"辦公室|OFFICE";
  m.sign(a+n*.03f+r*(span*.066f),r,span*.624f,.224f,label,0xffffff,.53f);
 }
 void lobbyPanel(Mesh&m,vec3 q,vec3 r,float w,u32 id)const{
  if(w<1.93f)return;
  vec3 n=out(r);
  vec3 center=q+n*.124f+Y*1.535f;
  if(home&&p.level==0){
   // Individual letter slots, locks and name-card recesses.
   m.box(center,r,1.488f,.904f,.096f,steel);
   for(int j=0;j<4;j++)for(int i=0;i<4;i++){
    vec3 c=center+r*((i-1.5f)*.361f)+n*.061f+Y*((j-1.5f)*.214f);
    m.box(c,r,.348f,.201f,.029f,chrome);
    m.rect(c+n*.018f+Y*.042f,r*.262f,Y*.029f,dark);
    m.rect(c+n*.019f-Y*.037f-r*.063f,r*.104f,Y*.044f,0xeee7d7);
    m.circle(c+n*.019f-Y*.043f+r*.119f,r*.019f,Y*.019f,steel,7);
   }
   return;
  }
  m.box(center,r,1.341f,.854f,.078f,walnut);
  m.rect(center+n*.041f,r*1.295f,Y*.804f,{0x31564f,PLASTER});
  m.sign(center+n*.047f+Y*.295f,r,1.042f,.127f,"住戶|RESIDENTS",0xfee8c5,.431f);
  for(int i=0;i<4;i++){
   vec3 c=center+r*((i-1.5f)*.298f)+n*.048f-Y*.089f;
   m.rect(c,r*.259f,Y*.462f,pick(id,i)%3?0xfff1d8:0xe9d694);
   m.rect(c+n*.004f+Y*.162f,r*.213f,Y*.043f,i%2?0xa73a25:0x326579);
   for(int k=0;k<8;k++)m.rect(c+n*.004f+Y*(.089f-k*.033f),r*(.141f+fraction(id,k+i)*.075f),Y*.008f,steel);
   m.circle(c+n*.007f+Y*.205f,r*.012f,Y*.012f,brass,7);
  }
 }
 // Frame a lift only on its actual support wall. On a narrow surveyed
 // shaft or close to a shop entrance, stop at the edge instead of extending
 // a decorative screen across the aisle.
 void liftLobby(Mesh&m,Gate g)const{
  vec3 n=g.n,r=rightOf(n);
  float left=0,right=0;
  auto span=[&](vec3 a,vec3 b){
   if(dist(a,b)<2.33f||dist(g.p,foot(g.p,a,b))>.034f||abs(dot(unit(b-a),r))<.998f)return;
   float u=dot(a-g.p,r),v=dot(b-g.p,r);
   left=max(left,-min(u,v));right=max(right,max(u,v));
  };
  for(size_t j=0;j<p.shell.size();j++)span(p.shell[j],p.shell[(j+1)%p.shell.size()]);
  for(auto&s:p.partitions)span(s.a,s.b);
  Paint inlay=home||hotel?brass:chrome;
  Paint frame=home||hotel?walnut:steel;
  Paint stone=home?Paint(0xbbb195,PLASTER):hotel?Paint(0x8e6e52,STONE):Paint(0x9ca3a1,STONE);
  for(float side:{-1.f,1.f}){
   float width=min(1.984f,(side<0?left:right)-1.046f);
   while(width>.253f){
    vec3 check=g.p+r*((.979f+width)*side)+n*.527f;
    if(p.free(check,.232f)&&!p.inRoom(check)&&dist(check,p.exit.p)>1.24f)break;
    width-=.243f;
   }
   if(width<.259f)continue;
   vec3 q=g.p+r*(side*(.98f+width*.5f));
   m.box(q+n*.089f+Y*(p.h*.5f),r,width,p.h,.098f,frame);
   panel(m,q+n*.144f+Y*.114f,r,width-.022f,p.h-.248f,stone);
   for(float h:{.151f,.998f,p.h-.164f})
    m.box(q+n*.148f+Y*h,r,width,.026f,.019f,inlay);
   for(int j=0;j<4;j++){
    vec3 c=q+r*((width*.5f-.031f-j*.046f)*side)+n*.17f;
    m.box(c+Y*(p.h*.5f),r,.028f,p.h-.036f,.045f,j==3?inlay:frame);
   }
   m.box(q+Y*(p.h-.113f)+n*.181f,r,width,.226f,.241f,frame);
   m.box(q+Y*(p.h-.236f)+n*.211f,r,width-.049f,.024f,.113f,glow);
   if(width<.813f)continue;
   if(side<0&&width>1.77f&&home){
    lobbyPanel(m,q+n*.088f,r,2.01f,p.id);continue;
   }
   vec3 c=q-r*(side*.081f)+n*.181f+Y*1.637f;
   if(side>0){
    float width2=min(width-.237f,1.121f);
    m.box(c,r,width2,1.019f,.048f,frame);
    m.sign(c+n*.03f+Y*.112f,r,width2-.076f,.437f,floorName(p.level),0xffe6bc,.71f);
    m.rect(c+n*.03f-Y*.157f,r*(width2-.103f),Y*.014f,inlay);
    m.sign(c+n*.032f-Y*.319f,r,width2-.099f,.192f,"升降機|LIFT",0xe1e7dd,.52f);
   }else{
    float w=min(.823f,width-.266f);
    m.box(c,r,w,1.131f,.051f,frame);
    m.rect(c+n*.029f,r*(w-.036f),Y*1.092f,{0x133b3d,PLAIN,.18f});
    m.sign(c+Y*.395f+n*.033f,r,w-.109f,.154f,"大堂|LOBBY",0xffde9d,.71f);
    vector<pair<float,int>> near;
    for(int i=0;i<int(p.units.size());i++){
     auto&u=p.units[i];
     if(!u.privateRoom&&!u.open&&u.gap>.65f)near.emplace_back(dist(q,u.door),i);
    }
    std::sort(near.begin(),near.end());
    for(int j=0;j<min(5,int(near.size()));j++){
     auto&unit=p.units[near[j].second];
     vec3 line=c+n*.036f+Y*(.216f-.131f*j);
     m.rect(line+Y*.069f,r*(w-.085f),Y*.007f,brass);
     m.sign(line-r*(w*.267f),r,w*.286f,.077f,unit.address(p.level),0xffdfaa,.67f);
     string label=home?"FLAT":hotel&&unit.kind==Bed?"ROOM":spaceName(unit.kind);
     m.sign(line+r*(w*.146f),r,w*.436f,.069f,label,0xe6e1d3,.54f);
    }
   }
  }
  // Two fields of raised brass studs flank the clear threshold.
  for(float s:{-1.f,1.f})for(int j=0;j<3;j++)for(int i=0;i<5;i++){
   vec3 c=g.p+r*(s*(.267f+i*.108f))+n*(.818f+j*.094f)+Y*.021f;
   m.circle(c,r*.029f,n*.029f,brass,7);
  }
 }
 // A wall intercom inside the flat, a switch bank and a pair of house
 // slippers against the jamb. Leave the door and the corridor clear.
 void flatEntry(Mesh&m,const Unit&u,float span)const{
  vec3 r=u.r,n=u.n;
  float x=u.gap*.5f+min(.421f,span*.5f);
  vec3 a=u.local(-x,.113f)+Y*1.438f;
  Paint ivory(0xede9db),plastic(0xb7b5a9);
  m.box(a,r,.229f,.348f,.085f,plastic);
  m.box(a-n*.047f,r,.217f,.334f,.023f,ivory);
  vec3 phone=a-r*.056f-n*.092f;
  m.box(phone,r,.052f,.221f,.056f,ivory);
  for(float s:{-1.f,1.f})m.box(phone+Y*(s*.121f),r,.073f,.072f,.091f,plastic);
  for(int j=0;j<7;j++)m.rect(a+r*.042f+Y*(.063f+.009f*j)-n*.061f,r*.084f,Y*.004f,dark);
  m.rect(a+r*.042f+Y*.013f-n*.061f,r*.096f,Y*.057f,steel);
  for(int k=-1;k<=1;k++)m.box(a+r*(.042f+.033f*k)-n*.063f-Y*.063f,r,.025f,.032f,.018f,k==0?Paint(0x639a81):plastic);
  vec3 last=phone-Y*.151f;
  for(int j=1;j<=12;j++){
   float t=j/12.f;
   vec3 q=phone+r*(t*.129f)-Y*(.151f+.156f*sin(PI*t))+n*(t*.032f);
   m.bar(last,q,.009f,.009f,plastic);last=q;
  }
  vec3 b=u.local(x,.091f)+Y*1.2f;
  m.box(b,r,.151f,.091f,.035f,ivory);
  for(int j=-1;j<=1;j++)m.box(b+r*(.04f*j)-n*.021f,r,.029f,.061f,.016f,plastic);
  if(pick(u.id,402)%3==1){
   vec3 c=b+Y*.489f-n*.013f;
   m.rect(c,(r+Y)*.164f,(Y-r)*.164f,0x972b20);
   m.rect(c-n*.003f,(r+Y)*.146f,(Y-r)*.146f,brass);
   m.rect(c-n*.005f,(r+Y)*.138f,(Y-r)*.138f,0xb0281a);
   m.sign(c-n*.009f,-r,.137f,.141f,"福",0xffd271,.37f);
   m.bar(c-Y*.153f,c-Y*.251f,.011f,.013f,brass);
   m.tube(c-Y*.346f,c-Y*.242f,.023f,.011f,0xa52d22,7);
  }
  if(pick(u.id,303)%4==0||!p.free(u.local(x,.297f),.191f))return;
  for(float s:{-1.f,1.f}){
   vec3 c=u.local(x+s*.071f,s>0?.317f:.283f)+Y*.032f,dir=unit(-n+r*(.086f*s+.173f));
   vec3 side=rightOf(dir);
   Paint slipper=pick(u.id,394)%2?Paint(0x2c5e65):Paint(0xa66f4c);
   m.circle(c,side*.056f,dir*.137f,slipper,12);
   m.circle(c+Y*.004f,side*.048f,dir*.128f,0xd7cfba,12);
   for(int j=0;j<6;j++){
    auto edge=[&](int i){float t=PI*i/6;return c+dir*.053f+side*(.053f*cos(t))+Y*(.008f+.054f*sin(t));};
    auto v=edge(j),w=edge(j+1);
    m.quad(v-dir*.052f,v+dir*.052f,w+dir*.052f,w-dir*.052f,slipper);
   }
  }
 }
 void entrance(Mesh&m,const Unit&u,float lintel,bool close)const{
  vec3 r=u.r,n=u.n,q=u.door;
  float width=min(10.f,u.w-.072f);
  if(width<1.6f)return;
  if(mall&&u.kind<=Bakery){
   band(m,q,r,width,.34f);
   if(p.h>2.92f)soffit(m,q,r,width,.83f,Paint(0x745746,PLASTER),close);
   for(float s:{-1.f,1.f}){
    vec3 a=q+r*((width*.5f-.085f)*s);
    m.box(a+n*.055f+Y*(lintel*.5f),r,.155f,lintel,.231f,walnut);
    m.box(a+n*.18f+Y*(lintel*.5f),r,.078f,lintel,.025f,brass);
    m.box(a+n*.09f+Y*.139f,r,.188f,.278f,.249f,steel);
   }
   return;
  }
  if(u.kind<=Bakery)return;
  bool domestic=home||(hotel&&p.level!=0);
  float span=(width-u.gap)*.5f;
  if(span<.3f)return;
  if(!domestic){
   band(m,q,r,width,.275f);
   if(p.h>3.1f)soffit(m,q,r,width,.47f,steel,close);
  }
  vec3 edge=q+r*(u.gap*.5f+.25f);
  if(domestic){
   // A stacked, folded gate at the side of a clear opening. Nothing
   // protrudes into the door sweep or across the navigation gap.
   if(home&&close){
    if(!u.mapped&&span>.571f)flatEntry(m,u,span);
    for(int i=0;i<6;i++)m.box(edge-r*(.169f-i*.031f)+n*.119f+Y*1.051f,r,.018f,2.088f,.101f,chrome);
    for(int i=0;i<6;i++){
     vec3 a=edge-r*.176f+n*.173f+Y*(.048f+i*.331f);
     m.bar(a,a+r*.176f+Y*.309f,.019f,.019f,steel);
     m.bar(a+r*.176f,a+Y*.309f,.019f,.019f,steel);
    }
   }
   if(close){
    vec3 a=q-r*(u.gap*.5f+.219f)+n*.121f+Y*1.255f;
    m.box(a,r,.153f,.284f,.05f,steel);
    m.rect(a+n*.029f+Y*.065f,r*.125f,Y*.074f,{0x234042,PLAIN,.19f});
    for(int j=0;j<3;j++)for(int i=0;i<3;i++)
     m.rect(a+n*.031f+r*((i-1)*.031f)-Y*(.018f+j*.031f),r*.023f,Y*.02f,chrome);
    m.rect(a+n*.035f+Y*.072f,r*.047f,Y*.011f,{0x9deea7,PLAIN,1.2f});
   }
   vec3 mat=q+n*.362f+Y*.017f;
   m.rect(mat,r*.919f,n*.504f,{home?0x785338U:0x50342eU,PLASTER});
   if(close)for(int j=-7;j<=7;j++)m.rect(mat+n*(j*.028f)+Y*.004f,r*.851f,n*.011f,0x523d2d);
  }
  if(span>.61f&&domestic&&!u.mapped){
   vec3 a=q+r*(u.gap*.5f+.399f)+n*.126f+Y*1.58f;
   m.box(a,r,.388f,.25f,.057f,domestic?walnut:steel);
   string ref=u.address(p.level);
   m.sign(a+n*.032f,r,.318f,.139f,ref,0xf5d9a3,.57f);
  }
 }
};
} // namespace indoor
