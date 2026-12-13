#pragma once
#include "render.hpp"
u32 mosaic(const Station&s){
 // Approximate primary hues after Liang & Xiang, JAIC 39 (2025), fig. 6.
 static const map<string,u32> scheme={
 {"CHW",0x6a6b45},{"HFC",0xc73829},{"SKW",0x353972},{"SWH",0xdeaa13},{"TAK",0xbc1721},{"QUB",0x058582},{"NOP",0xea8507},{"FOH",0x288043},{"TIH",0xf24f19},{"CAB",0xad8195},{"WAC",0xd3db69},{"ADM",0x0085b5},{"CEN",0xd31927},{"SHW",0xdfb07e},{"SYP",0x968da9},{"HKU",0xcbdb92},{"KET",0x70b5b2},
 {"TST",0xf6d806},{"JOR",0x257254},{"YMT",0xbcb8a4},{"MOK",0xd52f23},{"PRE",0x936b7e},{"SSP",0x038772},{"CSW",0xb09250},{"LCK",0xf0531b},{"MEF",0x219ec1},{"LAK",0xcf253c},{"KWF",0x365427},{"KWH",0x64502a},{"TWH",0xb6bf55},{"TSW",0xb71e49},
 {"WHA",0x70a2d9},{"HOM",0xa2ada5},{"SKM",0x747c26},{"KOT",0x00a4c6},{"LOF",0x817e3c},{"WTS",0xf6c710},{"DIH",0x28252c},{"CHH",0x346694},{"KOB",0xb50c30},{"NTK",0x818e71},{"KWT",0xcbd6d6},{"LAT",0x1397bf},{"YAT",0xe2c725},{"TIK",0xe5dc25},{"TKO",0xc8271a},{"HAH",0x44b4d7},{"POA",0xe58319},{"LHP",0x857586},{"OCP",0x3fabe2},{"WCH",0xece3cd},{"LET",0xf88c1b},{"SOH",0x939627},{"KOW",0xbc2132}};
 auto i=scheme.find(s.code);return i==scheme.end()?lineColor(s.lines.substr(0,3)):i->second;
}
bool contains(const Feature&f,vec3 p){
 bool in=false;int start=0;
 for(int end:f.ends){
  for(int i=start,j=end-1;i<end;j=i++){
   auto&a=f.p[i];auto&b=f.p[j];
   if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)in=!in;
  }
  start=end;
 }return in;
}
struct Cluster{
 Mesh m;GPU gpu;vec3 lo=vec3(1e7),hi=vec3(-1e7);
 vector<Light> lights;
 void include(vec3 p){lo=min(lo,p);hi=max(hi,p);}
 void bake(){
  lo=vec3(1e7);hi=vec3(-1e7);
  for(auto&v:m.v)include(v.pos);
  for(auto&b:m.boxes){vec3 d=(abs(b.r)+abs(b.u)+abs(b.n))*.5f;include(b.center-d);include(b.center+d);}
  lights.swap(m.lights);gpu.upload(m);m=Mesh();
 }
 bool visible(const Camera&c,float range,float vert=1e5)const{
  vec3 p=clamp(c.eye,lo,hi);if(abs(p.y-c.eye.y)>vert||len2(p-c.eye)>range*range)return false;
  return c.intersects(lo,hi);
 }
};
struct Groups{
 map<array<int,3>,Cluster> parts;
 Mesh& get(vec3 p,float span=32){
  return parts[{int(floor(p.x/span)),int(floor(p.z/span)),int(floor(p.y/3))}].m;
 }
 void bake(){for(auto&item:parts)item.second.bake();}
 void select(const Camera&c,float range,vector<GPU*>&draw,vector<Light>&lights,float vert=9){
  for(auto&[k,g]:parts)if(g.visible(c,range,vert)){
   draw.push_back(&g.gpu);
   for(auto&l:g.lights)if(len2(l.p-c.eye)<1600)lights.push_back(l);
  }
 }
};
const Paint chrome(0xb9c4c9,METAL),dark(0x1b242c,METAL),rubber(0x13181c),fluoro(0xe5faff,PLAIN,1.3);
void mtrDisc(Mesh&m,vec3 p,vec3 r,float radius){
 vec3 n=out(r);
 m.circle(p,r*radius,Y*radius,{0xc22038,PLAIN,.48f},28);
 p+=n*.009f;
 m.rect(p,r*(radius*.16f),Y*(radius*1.58f),{0xffffff,PLAIN,.85f});
 for(float side:{-1.f,1.f})for(float dir:{-1.f,1.f}){
  vec3 a=p+r*side*radius*.68f+Y*dir*radius*.56f;
  vec3 b=p+Y*dir*radius*.025f;
  vec3 last=a;
  for(int i=1;i<=5;i++){
   float t=i*.2f;
   vec3 q=mix(mix(a,at(a,b.y),t),mix(at(a,b.y),b,t),t);
   m.bar(last,q,.153f*radius,.153f*radius,{0xffffff,PLAIN,.8f});last=q;
  }
 }
}
void handrail(Mesh&m,vec3 a,vec3 b,float h=.92f){
 m.bar(a+Y*h,b+Y*h,.056f,.056f,chrome);
 int count=max(1,int(length(b-a)/1.8f));
 for(int i=0;i<=count;i++){vec3 p=mix(a,b,float(i)/count);m.bar(p,p+Y*h,.045f,.045f,chrome);}
}
void stair(Mesh&m,vec3 a,vec3 b,float w,bool escalator,bool tunnel=false){
 vec3 d=unit(horiz(b-a));vec3 r=out(d);float h=b.y-a.y,l=dist(a,b);
 if(l<.05f)return;
 int steps=clamp(int(ceil(abs(h)/.16f)),1,160);
 float t=l/steps;
 if(t>.85f){m.quad(a-r*w*.5f,a+r*w*.5f,b+r*w*.5f,b-r*w*.5f,{0xadb6b8,SLAB},{0,0},{w*.4f,l*.4f});}
 else for(int i=0;i<steps;i++){
  vec3 c=mix(a,b,(i+.5f)/steps)+Y*(h/steps*.5f);
  m.box(c-Y*.12f,r,w,.235f,t+.012f,escalator?Paint(0x545e64,METAL):Paint(0xbbbdbb,STONE));
  m.box(c-Y*.01f-d*(t*.5f-.018f),r,w,.028f,.037f,escalator||i==0||i==steps-1?Paint(0xe8c339):Paint(0x454a4e));
 }
 for(int s:{-1,1}){
  vec3 off=r*(w*.5f-.06f)*float(s);
  vec3 p=a+off,q=b+off;
  m.quad(p-Y*.22f,q-Y*.22f,q+Y*.88f,p+Y*.88f,escalator?Paint(0x597781,RAILGLASS):Paint(0xadb8ba,PLATE),{0,0},{l*.4f,.5f});
  m.bar(p+Y*.91f,q+Y*.91f,.115f,.1f,escalator?rubber:chrome);
  m.bar(p+Y*.12f,q+Y*.12f,.165f,.18f,chrome);
  if(escalator)m.bar(p+Y*.22f,q+Y*.22f,.17f,.015f,{0xffe6a8,PLAIN,.55f});
  if(tunnel){
   p+=off*.16f;q+=off*.16f;
   m.quad(p-Y*.2f,q-Y*.2f,q+Y*3.3f,p+Y*3.3f,{0xc4caca,MOSAIC},{0,0},{l*.7f,2.1});
  }
 }
 if(tunnel){
  auto u=Y*3.24f,v=r*w*.61f;
  m.quad(a+u-v,a+u+v,b+u+v,b+u-v,0x646c75);
  for(float i=1;i<l;i+=3.5f)m.box(mix(a,b,i/l)+Y*3.04f,r,1.23f,.06f,.19f,fluoro);
 }
}
void exitArch(Mesh&m,vec3 p,vec3 r,const Station&s,string name,float w=3.45f){
 vec3 n=out(r);
 for(float i:{-1.f,1.f}){
  auto a=p+r*(w*.5f-.14f)*i;
  m.box(a+Y*1.42f,r,.27f,2.85f,.48f,{mosaic(s),MOSAIC});
  m.box(a+Y*.22f,r,.3f,.44f,.53f,chrome);
 }
 m.box(p+Y*2.88f,r,w+.16f,.86f,.64f,0x192331);
 m.box(p+Y*3.34f,r,w+.36f,.1f,.88f,chrome);
 m.box(p+Y*2.44f,r,w-.45f,.04f,.35f,fluoro);
 for(float side:{-1.f,1.f}){
  vec3 v=r*side,c=p+Y*2.89f+n*.331f*side;
  mtrDisc(m,c-v*(w*.5f-.4f),v,.3f);
  m.sign(c-v*.02f,v,w-1.6f,.68f,s.zh+"站|"+s.en,0xffffff,.72f);
  string id=name.substr(name.rfind(' ')+1);
  m.rect(c+v*(w*.5f-.36f),v*.57f,Y*.58f,{0xe3aa35,PLAIN,.38f});
  m.text(c+v*(w*.5f-.36f)+n*side*.012f,v,Y,.39f,id,{0x171b23,LABEL,.12f},.47f);
 }
 m.light(p+Y*2.34f,vec3(.7,.82,.92),6.f);
}
struct Metro{
 int id=-1;Station s;
 vector<Feature> data;
 vector<const Feature*> floors,walls,ramps,entries,links,lifts;
 vector<RectHole> holes;
 Groups rooms,street;
 vector<vec3> columns;
 vector<pair<vec3,vec3>> obstacles;
 u32 tileColor;vec3 platformAxis=X;
 void load(int station,bool graphics=true){
  id=station;s=db.stations.at(id);tileColor=mosaic(s);
  data=db.metro.load({id,0});
  float longest=0;
  for(auto&f:data){
   if(f.k==7&&!f.sub)floors.push_back(&f);
   if(f.k==8){
    walls.push_back(&f);float w=dist(f.p[0],f.p[1]);
    if(f.flags&&w>longest){longest=w;platformAxis=unit(f.p[1]-f.p[0]);}
   }
   if(f.k==9)ramps.push_back(&f);
   if(f.k==10&&f.sub==1)entries.push_back(&f);
   if(f.k==11)lifts.push_back(&f);
   if(f.k==12)links.push_back(&f);
  }
  if(graphics)build();
 }
 void wall(Mesh&m,const Feature&f,vec3 a,vec3 b,int serial){
  float w=dist(a,b),h=f.a;if(w<.025f)return;
  vec3 r=unit(a-b),n=out(r),p=(a+b)*.5f;
  RNG rng(f.id*6143+serial);
  if(f.sub==1&&w>.8f){
   // Track side, behind the platform screen doors.
   m.rect(p+Y*1.75f-n*4.56f,r*(w+.15f),Y*4.4f,0x080f16);
   m.rect(p+Y*(h+.01f)-n*2.27f,r*(w+.1f),n*4.65f,0x242d36);
   m.rect(p-Y*1.13f-n*2.26f,r*(w+.1f),n*4.62f,0x242d36);
   int bays=max(1,int(round(w/2.f)));float pitch=w/bays;
   for(int i=0;i<bays;i++){
    vec3 c=p+r*((i+.5f)*pitch-w*.5f);
    m.pane(c+Y*1.29f,r*pitch,Y*2.58f,{0x1e333e,32});
    m.box(c+Y*1.28f-r*pitch*.5f,r,.096f,2.6f,.108f,{0xb6bebe,33});
    m.box(c+Y*1.23f,r,.035f,2.5f,.088f,{0x1c2832,33});
    m.box(c+Y*.13f,r,pitch,.26f,.13f,{0xb9c4c9,33});
    m.box(c+Y*1.23f+n*.049f,r,pitch,.068f,.012f,{0xcbd9d9,33,.19f});
    m.box(c+Y*1.16f+n*.047f,r,pitch,.036f,.012f,{tileColor,33,.32f});
    if(i%2==0){
     for(float j:{-.24f,.24f}){
      vec3 q=c+Y*1.63f+n*.054f+r*(pitch*j);
      m.circle(q,r*.062f,Y*.062f,{0xd72c28,33,.45f},10);
      m.rect(q+n*.004f,r*.094f,Y*.018f,{0xffffff,33});
     }
     m.box(c+Y*2.44f+n*.065f,r,.21f,.052f,.036f,{0x4effbb,PLAIN,1.5f});
    }else{
     // Printed transfers stay on the fixed transom when the panes part.
     m.text(c+Y*2.337f+n*.058f,r,Y,.151f,s.zh,{0xc7d7de,LABEL,.22f},pitch*.71f);
    }
   }
   m.box(p+Y*2.63f,r,w,.39f,.21f,0x151d27);
   m.box(p+Y*2.85f,r,w,.066f,.23f,{tileColor,PLAIN,.6f});
   m.box(p+Y*((h+2.88f)*.5f),r,w,h-2.88f,.18f,{0x98a3aa,METAL});
   if(w>3.f){
    int labels=max(1,int(round(w/11.f)));
    for(int j=0;j<labels;j++){
     auto q=p+r*(w*((j+.5f)/labels-.5f));
     m.sign(q+Y*2.63f+n*.112f,r,min(6.6f,w*.83f/labels),.346f,f.name.empty()?s.zh+"|"+s.en:f.name,0xffffff,.75f);
    }
    m.box(p+Y*(h-.17f)+n*1.19f,r,w,.17f,.32f,dark);
    m.box(p+Y*(h-.27f)+n*1.19f,r,w-.09f,.035f,.19f,fluoro);
    m.light(p+Y*(h-.42f)+n*1.25f,vec3(.46,.51,.55),7);
   }
   m.rect(p+n*.55f+Y*.016f,r*w,n*.36f,{0xf6bc21,TACTILE},{0,0},{w,.42f});
   m.rect(p+n*.31f+Y*.018f,r*w,n*.074f,{0xffdf40,PLAIN,.16f});
   m.rect(p+n*.795f+Y*.017f,r*w,n*.025f,dark);
   if(w>4){
    m.text(p+n*.98f+Y*.019f,r,-n,.19f,"小心月台空隙   MIND THE GAP",{0x272c2e,LABEL,0},w*.6f);
   }
   return;
  }
  m.rect(p+Y*h*.5f,r*w,Y*h,{tileColor,MOSAIC},{0,0},{w*.62f,h*.62f});
  m.box(p+Y*.137f,r,w,.274f,.043f,chrome);
  m.box(p+Y*(h-.11f),r,w,.22f,.087f,0x323d46);
  if(w<1.6f)return;
  if(f.sub==2){
   m.box(p+Y*1.37f,r,w,2.74f,.19f,dark);
   m.image(p+Y*1.19f+n*.106f,r*(w-.2f),Y*2.22f,SHOP,rng.i(9));
   m.sign(p+Y*2.55f+n*.11f,r,w*.87f,.39f,f.name);
  }else if(w>3.1f&&rng.yes(.62f)){
   float aw=min(w-.65f,3.54f);
   m.box(p+Y*1.62f+n*.052f,r,aw,1.91f,.115f,chrome);
   m.box(p+Y*1.62f+n*.12f,r,aw-.055f,1.85f,.043f,dark);
   m.image(p+Y*1.62f+n*.149f,r*(aw-.15f),Y*1.75f,POSTER,rng.i(9),3,.35f);
   m.light(p+Y*1.62f+n*.5f,vec3(.48,.35,.29),4);
  }else{
   m.sign(p+Y*1.68f+n*.026f,r,w*.74f,1.03f,s.zh+"|"+s.en,0xffffff,.32f);
  }
 }
 void column(Mesh&m,vec3 c,vec3 r,float h){
  columns.push_back(c);
  m.box(c+Y*h*.5f,r,1.05f,h,1.05f,{tileColor,MOSAIC});
  m.box(c+Y*.135f,r,1.1f,.27f,1.1f,chrome);
  m.box(c+Y*(h-.105f),r,1.19f,.21f,1.19f,dark);
  for(vec3 d:{r,-r,out(r),-out(r)}){
   vec3 u=out(d),v=c+u*.536f;
   m.sign(v+Y*1.72f,d,.91f,.58f,s.zh+"|"+s.en,0xffffff,.3f);
   m.rect(v+Y*1.27f,d*.86f,Y*.025f,{0xffeddb,PLAIN,.23f});
   m.text(v+Y*1.12f,d,Y,.117f,"←  "+s.code+"  →",{0xffffff,LABEL,.2f},.86f);
  }
 }
 void build(){
  int serial=0;
  for(auto&f:data){
   vec3 p=f.p.front();
   if(f.k==7){
    auto&m=rooms.get(p);
    m.polygon(f.p,f.ends,f.sub?Paint(0xc0c7ca,PLATE):Paint(0xbac0bf,TERRAZZO),f.sub?f.a:0,.32f);
   }
   if(f.k==8){
    int count=max(1,int(round(dist(p,f.p[1])/8.2f)));
    for(int i=0;i<count;i++){
     vec3 a=mix(p,f.p[1],float(i)/count),b=mix(p,f.p[1],float(i+1)/count);
     wall(rooms.get((a+b)*.5f),f,a,b,serial++);
    }
   }
   if(f.k==9){
    auto q=f.p[1];stair(rooms.get((p+q)*.5f),p,q,f.a,f.sub==8,f.flags||abs(p.y-q.y)>3);
    if(f.flags){
     auto r=out(unit(horiz(q-p)));float l=dist(p,q);
     holes.push_back({(p+q)*.5f,r,f.a*.65f,l*.5f+.19f,p.y+.13f,q.y+3.1f});
    }
   }
   if(f.k==10&&f.sub==1){
    vec3 dir=X;float best=1e5f;
    for(auto g:ramps){
     auto a=g->p[0],b=g->p[1];float d=dist(b,p)+abs(b.y-p.y)*4;
     if(d<best){best=d;dir=unit(horiz(b-a));}
    }
    auto r=rightOf(dir);
    if(abs(p.y-db.ground(p))<3.6f){
     exitArch(street.get(p),p,r,s,f.name);
     holes.push_back({p-dir*.9f,r,1.56f,1.62f,p.y+.11f,p.y+3.26f});
    }
   }
   if(f.k==10&&f.sub>=2&&f.sub<8){
    vec3 r=platformAxis;float best=1e7;
    for(auto wall:walls){auto a=wall->p[0],b=wall->p[1];float d=distance(foot(p,a,b),p);if(d<best){best=d;r=unit(a-b);}}
    vec3 n=out(r);auto&m=rooms.get(p);
    if(f.sub==3){
     m.box(p+Y*.9f,r,.87f,1.8f,.55f,0x536171);
     m.box(p+Y*1.28f+n*.29f,r,.55f,.39f,.055f,{0x59d7e6,PLAIN,.48f});
     m.box(p+Y*.78f+n*.31f,r,.67f,.18f,.18f,rubber);
     m.sign(p+Y*1.69f+n*.29f,r,.75f,.2f,"售票機|Tickets");
    }else if(f.sub==4){
     m.box(p+Y*.48f,r,.27f,.96f,1.51f,chrome);
     m.box(p+Y*.995f,r,.28f,.075f,1.53f,dark);
     m.box(p+Y*1.047f+n*.51f,r,.21f,.038f,.28f,0xffcb43);
     m.rect(p+Y*.7f+n*.761f,r*.19f,Y*.19f,{0x53ffb9,PLAIN,1.f});
    }else if(f.sub==2){
     m.tube(p,p+Y*1.04f,1.12f,1.16f,chrome,16);
     m.tube(p+Y*1.05f,p+Y*2.1f,1.03f,1.03f,{0x325264,GLASS},16);
     m.tube(p+Y*2.1f,p+Y*2.58f,1.22f,1.22f,dark,16);
     m.sign(p+Y*2.34f+n*1.24f,r,1.3f,.4f,"客務中心|Customer Service");
    }
   }
  }
  furnish();
  rooms.bake();street.bake();
 }
 bool clearAisle(vec3 p)const{
  for(auto g:ramps)if(distance(foot(p,g->p[0],g->p[1]),p)<g->a*.5f+.92f)return false;
  for(auto g:links){
   for(size_t j=1;j<g->p.size();j++){
    auto a=g->p[j-1],b=g->p[j];
    if(p.y<min(a.y,b.y)-1.9f||p.y>max(a.y,b.y)+1.9f)continue;
    if(abs(p.x-a.x)>abs(b.x-a.x)+1.5f||abs(p.z-a.z)>abs(b.z-a.z)+1.5f)continue;
    auto q=foot(p,a,b);
    if(abs(p.y-q.y)<1.9f&&dist(q,p)<1.42f)return false;
   }
  }
  for(auto g:walls)if(abs(g->p[0].y-p.y)<.22f&&dist(foot(p,g->p[0],g->p[1]),p)<(g->sub==1?3.5f:1.04f))return false;
  for(auto&f:data)if(f.k==10&&distance(p,f.p[0])<2.1f)return false;
  return true;
 }
 void furnish(){
  for(auto f:floors){
   vec3 r=platformAxis;float longest=0;
   for(int i=1;i<f->ends[0];i++){
    vec3 d=f->p[i]-f->p[i-1];if(length(d)>longest){longest=length(d);r=unit(d);}
   }
   if(longest<2)continue;
   if(f->flags)r=platformAxis;
   vec3 n=out(r);vec3 origin=f->p[0];vec2 lo(1e6),hi(-1e6);
   for(auto q:f->p){vec2 a(dot(q-origin,r),dot(q-origin,n));lo=min(lo,a);hi=max(hi,a);}
   float h=f->a;
   bool platform=f->flags;
   float step=platform?4.f:4.7f;
   float offset=(hi.y+lo.y)*.5f;
   int count=int(ceil((hi.y-lo.y)/(2*step)));
   for(int j=-count;j<=count;j++)for(int i=0;i*3.f<hi.x-lo.x;i++){
    vec3 p=origin+r*(lo.x+1.5f+i*3.f)+n*(offset+j*step);
    if(!contains(*f,p))continue;
    auto&m=rooms.get(p);
    auto ceil=p+Y*(h-.13f);
    m.box(ceil,r,3.02f,.16f,.43f,0x414951);
    m.box(ceil-Y*.096f,r,2.89f,.05f,.24f,fluoro);
    for(float side:{-1.f,1.f}){
     vec3 q=ceil+n*side*.38f;
     m.box(q,r,3.01f,.105f,.125f,dark);
     m.box(q-Y*.06f,r,2.94f,.027f,.042f,chrome);
    }
    if(i%2==0)m.light(ceil-Y*.32f,vec3(.46,.49,.5),6.2f);
    if(!contains(*f,p+r*.76f)||!contains(*f,p-r*.76f)||!contains(*f,p+n*.77f)||!contains(*f,p-n*.77f))continue;
    if((i%3)==1&&(j==0||(!platform&&j%2==0))&&dist(p,s.platform)>2.f){
     for(float off:{0.f,1.56f,-1.56f}){
      vec3 q=p+n*off;
      if(!contains(*f,q)||!contains(*f,q+n*.79f)||!contains(*f,q-n*.79f)||!clearAisle(q))continue;
      column(m,q,r,h);break;
     }
    }else if((i%5)==0&&(j==0||!platform)){
     vec3 c=p+Y*(h-.88f);float w=2.86f;
     for(float side:{-.9f,.9f})m.box(c+r*side+Y*.53f,r,.045f,.74f,.045f,chrome);
     m.box(c,r,w,.62f,.155f,0x121c25);
     for(float side:{-1.f,1.f}){
      vec3 a=c+n*side*.087f,u=r*side;
      m.rect(a-u*1.09f,u*.51f,Y*.5f,{0xfed142,PLAIN,.29f});
      m.text(a-u*1.09f+n*side*.01f,u,Y,.46f,"↑",{0x131c21,LABEL,.05f},.45f);
      m.sign(a-u*.35f,u,.78f,.51f,"出口|Way out",0xffd24b,.62f);
      m.sign(a+u*.69f,u,1.18f,.48f,s.zh+"|"+s.en,0xffffff,.7f);
     }
    }
   }
  }
 }
};
