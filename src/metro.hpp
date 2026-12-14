#pragma once
#include "render.hpp"
u32 mosaic(const Station&s){
 // Approximate primary hues after Liang & Xiang, JAIC 39 (2025), fig. 6.
 static const map<string,u32> scheme={
 {"CHW",0x6a6b45},{"HFC",0xc73829},{"SKW",0x353972},{"SWH",0xdeaa13},{"TAK",0xbc1721},{"QUB",0x058582},{"NOP",0xea8507},{"FOH",0x288043},{"TIH",0xf24f19},{"CAB",0xad8195},{"WAC",0xd3db69},{"ADM",0x0085b5},{"CEN",0xd31927},{"SHW",0xdfb07e},{"SYP",0x968da9},{"HKU",0xcbdb92},{"KET",0x70b5b2},
 {"TST",0xf6d806},{"JOR",0x257254},{"YMT",0xbcb8a4},{"MOK",0xd52f23},{"PRE",0x936b7e},{"SSP",0x038772},{"CSW",0xb09250},{"LCK",0xf0531b},{"MEF",0x219ec1},{"LAK",0xcf253c},{"KWF",0x365427},{"KWH",0x64502a},{"TWH",0xb6bf55},{"TSW",0xb71e49},
 {"WHA",0x70a2d9},{"HOM",0xa2ada5},{"SKM",0x747c26},{"KOT",0x00a4c6},{"LOF",0x817e3c},{"WTS",0xf6c710},{"DIH",0x28252c},{"CHH",0x346694},{"KOB",0xb50c30},{"NTK",0x818e71},{"KWT",0xcbd6d6},{"LAT",0x1397bf},{"YAT",0xe2c725},{"TIK",0xe5dc25},{"TKO",0xc8271a},{"HAH",0x44b4d7},{"POA",0xe58319},{"LHP",0x857586},{"OCP",0x3fabe2},{"WCH",0xece3cd},{"LET",0xf88c1b},{"SOH",0x939627},{"KOW",0xbc2132},
 // Supplementary finishes are approximate, see docs/fitout.md.
 {"AIR",0x979e9f},{"AWE",0xe6e5e0},{"HOK",0xe6e4db},{"OLY",0x497ba9},{"TSY",0x90b6bc},{"TUC",0x7365b0},{"DIS",0x175e4a},{"SUN",0x8c9395},
 {"AUS",0xb75f34},{"CKT",0xeeb370},{"CIO",0xe6ad24},{"ETS",0xf0cd32},{"HEO",0x82bbdd},{"HIK",0x84b268},{"HUH",0xd96e67},{"KAT",0xe98a24},
 {"KSR",0xb85d2a},{"LOP",0xe897a8},{"MOS",0xb992c4},{"NAC",0xe4dd89},{"STW",0xe6aab0},{"SHM",0xe2ce59},{"SIH",0x6ac9af},{"SUW",0xc48a34},
 {"TSH",0x49b8b2},{"TAW",0x273b85},{"TIS",0xe68c31},{"TKW",0x94cfe3},{"TWW",0xb13a29},{"TUM",0x216794},{"WKS",0x914737},{"YUL",0x55c9ce},
 {"EXC",0xaebabc},{"FAN",0x94b84a},{"FOT",0xeb962b},{"LOW",0x8eba73},{"LMC",0x12938f},{"MKK",0x226648},{"RAC",0x258a60},{"SHT",0xb77694},
 {"SHS",0xe9a528},{"TAP",0x936b9a},{"TWO",0xc79727},{"UNI",0x26aacf}};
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
 bool closeDetail=false,flight=false;
 vector<Light> lights;
 void include(vec3 p){lo=min(lo,p);hi=max(hi,p);}
 // Consume a batch builder's mesh, retaining its staging buffers for reuse.
 void bake(Mesh&source){
  lo=vec3(1e7);hi=vec3(-1e7);
  for(auto&v:source.v)include(v.pos);
  for(auto&b:source.boxes){vec3 d=(abs(b.r)+abs(b.u)+abs(b.n))*.5f;include(b.center-d);include(b.center+d);}
  int bed=lo.y<.34f&&gpu.packets.kind==PacketList::Ground&&!MeshElements::keepBed?
          MeshElements::splitBed(source):0;
  lights.swap(source.lights);gpu.upload(source);gpu.bed=bed;source.clear();
 }
 void bake(){bake(m);m=Mesh();}
 bool visible(const Camera&c,float range,float vert=1e5)const{
  vec3 p=clamp(c.eye,lo,hi);if(abs(p.y-c.eye.y)>vert||len2(p-c.eye)>range*range)return false;
  return c.intersects(lo,hi);
 }
};
struct Groups{
 map<array<int,3>,Cluster> parts;
 vector<pair<vec3,vec3>> flights;
 Mesh& flight(vec3 p){
  auto&c=parts[{2097152+int(floor(p.x/20)),int(floor(p.z/20)),int(floor(p.y/3))}];
  c.flight=true;return c.m;
 }
 Mesh& get(vec3 p,float span=32){
  return parts[{int(floor(p.x/span)),int(floor(p.z/span)),int(floor(p.y/3))}].m;
 }
 // Reserve a disjoint cell range for small station fittings. Keeping one
 // map preserves the lifetime, clearing and upload semantics of Groups.
 Mesh& detail(vec3 p){
  auto&c=parts[{1048576+int(floor(p.x/9)),int(floor(p.z/9)),int(floor(p.y/3))}];
  c.closeDetail=true;return c.m;
 }
 void bake(PacketList::Kind kind=PacketList::General){
  for(auto&item:parts){item.second.gpu.packets.kind=kind;item.second.bake();}
 }
 void select(const Camera&c,float range,vector<GPU*>&draw,vector<Light>&lights,float vert=9){
  // The other end of a flight can be more than a storey away. Admit the
  // landing visible through the well without drawing every floor between.
  vec3 landing{};float nearest=3.1f;
  for(auto&f:flights){
   auto p=foot(c.eye-Y*1.6f,f.first,f.second);
   float d=distance(c.eye,p+Y*1.6f);
   if(d<nearest){
    auto q=dot(c.dir,f.second-f.first)>0?f.second:f.first;
    if(dot(c.dir,q-c.eye)>.0f){nearest=d;landing=q+Y*1.5f;}
   }
  }
  bool near=nearest<3.1f;
  for(auto&[k,g]:parts){
   float far=g.closeDetail?min(range,range<=75.f?8.f:28.f):
             g.flight?min(range,range<=75.f?26.f:79.f):range;
   float height=flights.empty()||near?vert:min(vert,2.77f);
   if(!g.visible(c,far,height)){
    // Shielded lamps can illuminate a footway in front of the lens
    // while their pole, and even the entire cluster, lies behind it.
    if(!near||g.closeDetail){
     for(auto&l:g.lights)if(l.downlight&&len2(l.p-c.eye)<1600)lights.push_back(l);
     continue;
    }
    auto delta=landing-clamp(landing,g.lo,g.hi);
    if(abs(delta.y)>2.94f||len2(delta)>sq(31.f)||!c.intersects(g.lo,g.hi))continue;
   }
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
  m.box(c-Y*.12f,h<0?-r:r,w,.235f,t+.012f,escalator?Paint(0x545e64,METAL):Paint(0xbbbdbb,URBAN_TREAD));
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
#include "threshold.hpp"
#include "fitout.hpp"
#include "fitout_platform.hpp"
#include "fitout_access.hpp"
#include "fitout_walls.hpp"
#include "fitout_clearance.hpp"
#include "interchange_mesh.hpp"
#include "rail_screens.hpp"
#include "bonham.hpp"
#include "neighbourhood.hpp"
#include "sai_ying_pun.hpp"
struct Metro{
 fitout::Survey survey;
 fitout::Finish finish;
 fitout::Neighbourhood neighbourhood;
 int id=-1;Station s;
 vector<Feature> data,seams;
 vector<const Feature*> floors,walls,ramps,entries,links,lifts;
 vector<RectHole> holes;
 vector<Threshold> doorways;
 size_t preferredCount=0;
 Groups rooms,street;
 vector<vec3> columns;
 vector<pair<vec3,vec3>> obstacles;
 u32 tileColor;vec3 platformAxis=X;
 // Some address points name a subdivision of the surveyed edge (P3
 // beside the P opening at East Tsim Sha Tsui). Keep both names for the
 // same physical door instead of stacking two pavilions on top of it.
 bool matchesExit(const Threshold&t,const string&label)const{
  if(t.label==label)return true;
  for(auto f:entries)if(distance(f->p.front(),t.p)<1.02f&&exitCode(f->name)==label)return true;
  return false;
 }
 // Façade reservations need the same side landing as the station mesh.
 // Adjust the plan before collecting pointers to ramps and walkways.
 static void bonhamStair(vector<Feature>& plan){
  // Use the surveyed headwall for the end of the indoor path. The
  // centre of the adjacent landing lies out over the first eight risers.
  for(auto&f:plan)if(f.k==12)for(auto&p:f.p)
   if(distance(p,vec3(-2188.08f,62.75f,3824.97f))<.055f)
    p={-2188.044f,62.75f,3823.741f};
  // One wide staircase, surveyed as separate traversal lines. The
  // hall and side landing share geometry with the public thresholds.
  for(auto&f:plan)if(f.k==9&&abs(max(f.p[0].y,f.p[1].y)-62.75f)<.1f&&
     f.p[0].x>-2210&&f.p[0].x< -2175&&f.p[0].z>3822)f.k=0;
 }
 void load(int station,bool graphics=true){
  id=station;s=db.stations.at(id);tileColor=mosaic(s);
  survey.load(id);finish.choose(s,tileColor);
  data=db.metro.load({id,0});
  for(auto&join:interchange::joins(id))interchange::fitLanding(join,data);
  if(s.code=="TWW"){
   // In plan, the walkway turns through the bottom of the ascending
   // flight. Offset the landing to the aisle on its right.
   vec3 base{-5646.711f,-9.050f,-5459.371f},under{-5646.996f,-9.050f,-5459.650f};
   auto turn=base+vec3(.86f,0,-1.25f)*.60f;
   for(auto&f:data)if(f.k==12&&f.p.size()==2&&distance(f.p[0],under)<.02f)f.p[0]=turn;
   for(auto&f:survey.inlays)for(auto&p:f.p)if(distance(p,under)<.02f)p=turn;
   vec3 west{-5629.982f,-9.050f,-5476.848f};
   for(auto&f:data)if(f.k==12)for(auto&p:f.p)if(distance(p,west)<.02f)
    p=west+vec3(-.84f,0,1.14f);
  }
  if(s.code=="AUS"){
   // The top landing and the continuing lower flight are both in the
   // source, but the connecting run is missing. Join their measured ends.
   auto add=[&](int k,vec3 a,vec3 b){
    Feature f=data.front();f.p={a,b};f.id=id;f.name="Exit F staircase";
    f.sub=12;f.k=k;f.flags=k==12?2:1;f.a=1.94f;f.b=0;
    f.ends.clear();data.emplace_back(std::move(f));
   };
   vec3 a{304.832f,5.6f,1757.382f},b{304.99f,5.6f,1759.90f},c{310.563f,.536f,1759.702f};
   add(12,a,b);add(12,b,c);add(9,c,b);
  }
  if(s.code=="SYP")bonhamStair(data);
  alignRailScreens(s,data);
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
  doorways=arrival::openings(station,data,entries,floors,links,ramps,&preferredCount);
  ramps.erase(std::remove_if(ramps.begin(),ramps.end(),[&](auto f){
   return apronLink(*f,doorways);
  }),ramps.end());
  arrival::join(s,seams,links,doorways,floors);
  if(graphics)build();
 }
 vec3 axis(const Feature&floor)const{
  vec3 r=platformAxis;float longest=0;
  if(floor.flags){
   for(auto f:walls)if(f->sub==1&&abs(f->p[0].y-floor.p[0].y)<.2f){
    vec3 d=f->p[1]-f->p[0];if(len2(d)>longest){longest=len2(d);r=unit(d);}
   }
  }else for(int i=1;i<floor.ends[0];i++){
   auto d=floor.p[i]-floor.p[i-1];if(len2(d)>longest){longest=len2(d);r=unit(d);}
  }
  return r;
 }
 const Feature* support(vec3 p)const{
  for(auto f:floors)if(abs(f->p[0].y-p.y)<.22f&&contains(*f,p))return f;
  return nullptr;
 }
 bool clearHead(vec3 p,float radius)const{
  for(auto g:ramps){
   vec3 q=foot(p,g->p[0],g->p[1]);
   if(q.y>=p.y-.89f&&q.y<p.y+4.1f&&dist(q,p)<g->a*.5f+radius)return false;
  }
  return true;
 }
 bool clearPath(vec3 p,float radius)const{
  for(auto f:links){
   for(size_t j=1;j<f->p.size();j++){
    auto a=f->p[j-1],b=f->p[j];
    if(p.y<min(a.y,b.y)-.54f||p.y>max(a.y,b.y)+.54f)continue;
    if(abs(p.x-a.x)>abs(b.x-a.x)+radius||abs(p.z-a.z)>abs(b.z-a.z)+radius)continue;
    auto q=foot(p,a,b);
    if(abs(q.y-p.y)<.54f&&dist(q,p)<radius)return false;
   }
  }
  return true;
 }
 bool byCounter(vec3 p)const{
  for(auto&f:survey.fixtures)if(f.sub==4&&abs(f.p[0].y-p.y)<.24f){
   auto a=f.p.back();
   for(auto b:f.p){if(dist(p,foot(p,a,b))<.17f)return true;a=b;}
  }
  return false;
 }
 void wall(Mesh&m,const Feature&f,vec3 a,vec3 b,int serial){
  float w=dist(a,b),h=f.a;if(w<.025f)return;
  vec3 r=unit(a-b),n=out(r),p=(a+b)*.5f;
  RNG rng(f.id*6143+serial);
  if(f.sub==1&&w>.8f){
   auto dest=survey.destination(f);
   bool queue=support(p+n*1.88f)&&support(a+n*1.86f-r*.16f)&&support(b+n*1.86f+r*.16f);
   fitout::screen(m,rooms.detail(p),f,a,b,serial,s,dest,queue);return;
  }
  if(byCounter(p)){
   fitout::counter(m,rooms.detail(p),p,r,w,h);return;
  }
  // Recess the backing finish where a narrow platform leaves less
  // than the camera's near-plane allowance at the boarding approach.
  // Four reveal faces keep the wall closed at each end of the bay.
  if(f.flags)for(auto&stop:survey.boards){
   if(abs(p.y-stop.pad.y)>.2f||abs(dot(r,stop.travel))<.84f)continue;
   float gap=dot(n,stop.pad-p);
   if(gap<.15f||gap>1.199f||dist(foot(stop.pad,a,b),stop.pad)>1.24f)continue;
   float depth=1.214f-gap;
   auto mid=p-n*(depth*.5f);
   for(float j:{-.5f,.5f})m.rect(mid+r*(w*j)+Y*(h*.5f),n*depth,Y*h,fitout::edge);
   m.rect(mid,r*w,n*depth,{finish.floor,TERRAZZO,.25f});
   m.rect(mid+Y*h,r*w,n*depth,fitout::edge);
   p-=n*depth;
   break;
  }
  fitout::finishWall(m,p,r,w,h,tileColor,finish);
  if(w<1.6f)return;
  // Never fix a poster or an equipment panel across an outside opening.
  // The wall is trimmed to the final reveal later in compose().
  for(auto&t:doorways){
   if(abs(t.p.y-p.y)>.48f)continue;
   auto q=foot(t.p,a,b);
   if(t.along(q)>-max(1.24f,t.depth)&&t.along(q)<t.run+2&&abs(t.lateral(q))<t.width*.5f+.64f)return;
  }
  for(auto&join:interchange::joins(id)){
   auto q=foot(join.p,a,b);
   if(abs(q.y-join.p.y)<.48f&&abs(join.along(q))<1.78f&&abs(join.lateral(q))<join.half()+.64f)return;
  }
  auto&detail=rooms.detail(p);
  for(auto&unit:survey.fixtures)if(unit.sub==5){
   auto pt=(unit.p[0]+unit.p[1])*.5f;
   if(distance(foot(pt,a,b),pt)<.39f||distance(foot(p,unit.p[0],unit.p[1]),p)<1.86f)return;
  }
  // Leave the surveyed doors and equipment legible, particularly along
  // short stair cores and on the narrow backs of elevator enclosures.
  for(auto&g:survey.fixtures)if((g.sub==1||g.sub==3)&&abs(g.p[0].y-p.y)<.23f){
   auto v=(g.p[0]+g.p[1])*.5f;
   if(dist(v,foot(v,a,b))<.78f)return;
  }
  for(const auto&g:data)if(g.k==10&&g.sub>=2&&g.sub<=7&&distance(g.p.front(),p)<1.725f)return;
  if(!clearHead(p,.16f))return;
  if(!neighbourhood.mounted&&s.code!="SYP"&&!f.flags&&w>=3.13f&&h>=2.55f&&
     support(p+n*1.28f)&&clearPath(p+n*.154f,1.42f)&&clearHead(p+n*.47f,.754f)){
   neighbourhood.install(m,detail,p,r,s,doorways,entries);
  }else if(s.code=="CHH"&&w<3.12f){
   fitout::rainbow(m,p+n*.012f,r,w);
   m.sign(p+n*.02f+Y*2.35f,r,w*.71f,.469f,s.zh+"|"+s.en,fitout::paper,.35f);
  }else if(w>3.1f&&rng.yes(f.flags?.37f:.56f)){
   fitout::poster(m,detail,p,r,w,rng.i(9));
  }else if(!f.flags&&w<3.f&&rng.yes(.32f)){
   fitout::serviceDoor(m,detail,p,r,true);
  }else{
   float height=min(finish.panels?1.294f:1.034f,w*.326f);
   m.sign(p+Y*1.691f+n*.005f,r,min(3.765f,w*.784f),height,s.zh+"|"+s.en,finish.letter,.377f);
   if(w>3.85f&&f.flags&&rng.yes(.48f)&&support(p+n*1.46f)&&clearPath(p+n*.39f,1.035f)){
    bool free=true;
    for(auto g:walls)if(g->sub==1&&distance(p,foot(p,g->p[0],g->p[1]))<3.72f)free=false;
    if(free)fitout::seat(m,detail,p,r);
   }
  }
  if(s.code=="DIH"){
   for(int i=0;i<int(w*11);i++){
    auto t=p+n*.009f+Y*rng.range(.24f,h-.12f)+r*rng.range(.021f-w*.5f,w*.5f-.021f);
    detail.rect(t,r*.039f,Y*.039f,{0xe2e1d6,PLAIN,rng.range(.02f,.39f)});
   }
  }
 }
 void column(Mesh&m,vec3 c,vec3 r,float h){
  columns.push_back(c);fitout::pillar(m,rooms.detail(c),c,r,h,s,tileColor,finish);
 }
 void platformSigns(){
  // Many boarding points lie exactly on a vertex shared by two screen
  // segments. Own the centre door once per physical stop, independently
  // of the way the survey splits its wall. Use the rolling stock's normal.
  vector<vec3> doors;
  for(auto&b:survey.boards){
   auto n=unit(horiz(b.pad-b.track)),r=rightOf(n),q=b.track+n*1.72f;
   bool present=false;
   for(auto p:doors)if(distance(q,p)<.21f)present=true;
   if(present)continue;
   doors.push_back(q);
   fitout::Destination dest;dest.run=&b;
   bool queue=support(q+n*1.87f)&&support(q+n*1.87f+r*.91f)&&support(q+n*1.87f-r*.91f);
   fitout::door(rooms.get(q),rooms.detail(q),q,r,0,0,dest,queue);
  }
  vector<vec3> placed;
  for(auto f:walls){
   if(f->sub!=1||dist(f->p[0],f->p[1])<3.36f)continue;
   auto dest=survey.destination(*f);if(!dest.run)continue;
   auto&v=*dest.run;
   auto a=f->p[0],b=f->p[1],r=unit(a-b),n=out(r),d=dot(r,v.travel)>0?r:-r;
   float x=dot(a-v.pad,d),z=dot(b-v.pad,d);
   for(int j=-7;j<=7;j++){
    float step=j*14.64f+4.862f;
    if(step<min(x,z)||step>=max(x,z))continue;
    vec3 p=a+d*(step-x)+n*1.808f;
    auto floor=support(p);
    if(!floor||!contains(*floor,p+n*1.225f)||!contains(*floor,p-n*1.225f)||!clearHead(p,1.363f))continue;
    bool clear=true;
    for(auto q:columns)if(abs(q.y-p.y)<.25f&&dist(q,p)<2.05f)clear=false;
    for(auto q:placed)if(distance(q,p)<4.03f)clear=false;
    if(!clear)continue;
    placed.push_back(p);
    auto&m=rooms.get(p);
    auto way=survey.bearing(p);
    if(j%2&&way)fitout::wayboard(m,p,n,f->a,1.882f,way,true);
    else if(abs(j)%4==2&&v.departing())fitout::nextStop(m,p,n,f->a,dest);
    else fitout::marquee(m,p,n,f->a,dest);
   }
  }
 }
 void fittings(){
  vector<vec3> installed;
  for(auto&f:survey.inlays){
   auto p=(f.p[0]+f.p[1])*.5f;
   auto floor=support(p);if(!floor||floor->flags||!contains(*floor,f.p[0])||!contains(*floor,f.p[1]))continue;
   float y=floor->p[0].y;
   fitout::inlay(rooms.get(p),rooms.detail(p),at(f.p[0],y),at(f.p[1],y));
  }
  for(const auto&f:survey.fixtures){
   if(f.sub==7){
    auto a=f.p[0],b=f.p[1];
    if(support((a+b)*.5f))fitout::barrier(rooms.get((a+b)*.5f),a,b);
    continue;
   }
   if(f.sub==5){
    fitout::shopfront(rooms.get(f.p[0]),rooms.detail(f.p[0]),f);continue;
   }
   if(f.sub==6){
    auto p=f.p[0];float best=2.91f;vec3 q=p,r=platformAxis;
    for(auto g:walls)if(g->sub!=1&&abs(g->p[0].y-p.y)<.22f){
     auto a=g->p[0],b=g->p[1],t=foot(p,a,b);
     if(dist(t,p)<best&&dist(a,b)>1.18f){q=t;r=unit(a-b);best=dist(t,p);}
    }
    if(best<2.91f&&clearPath(q+out(r)*.211f,.474f)){
     Feature atm=f;atm.p={q+r*.621f,q-r*.621f};atm.flags=9;
     fitout::shopfront(rooms.get(q),rooms.detail(q),atm);
    }
    continue;
   }
   if(f.sub>3)continue;
   auto a=f.p[0],b=f.p[1],p=(a+b)*.5f,r=unit(b-a),n=out(r);
   float w=dist(a,b);
   auto floor=support(p+n*.32f);if(!floor)floor=support(p);
   if(!floor)continue;
   auto&m=rooms.get(p);auto&detail=rooms.detail(p);
   if(f.sub==1){
    bool up=false,down=false;
    for(auto g:lifts)for(int j:{0,1})if(distance(f.p[2],g->p[j])<1.82f){
     if(g->p[1-j].y>p.y)up=true;else down=true;
    }
    bool through=false;
    for(auto&other:survey.fixtures)if(other.sub==1&& &f!=&other&&distance(f.p[2],other.p[2])<.7f)through=true;
    fitout::lift(m,detail,p,r,w,f.name,up,down,floor->a,dist(p,f.p[2]),through);
   }else if(f.sub==2){
    int lanes=clamp(int(round(w/1.125f)),1,10);
    for(int j=0;j<=lanes;j++){
     auto q=mix(a,b,float(j)/lanes);
     bool space=false;
     for(float off:{0.f,.16f,-.16f,.31f,-.31f}){
      auto point=q+r*off;
      if(!support(point)||!clearPath(point,.279f)||!clearPath(point+n*.51f,.255f)||
         !clearPath(point-n*.51f,.255f))continue;
      q=point;space=true;break;
     }
     if(!space)continue;
     bool free=true;for(auto old:installed)if(distance(q,old)<.554f)free=false;
     if(!free)continue;
     installed.push_back(q);
     fitout::gate(m,detail,q,r,f.flags!=0);
    }
    if(w>1.3f&&clearHead(p,1.124f))fitout::gateHeader(m,p,r,w,floor->a,f.flags!=0);
   }else if(f.sub==3)fitout::serviceDoor(m,detail,p,r,false);
  }
  for(auto&f:data)if(f.k==10&&(f.sub==2||f.sub==3||f.sub==5||f.sub==7)){
   vec3 p=f.p[0],r=platformAxis;float best=1e7f;vec3 wallpoint=p;
   for(auto wall:walls){
    if(wall->sub==1||abs(wall->p[0].y-p.y)>.24f)continue;
    auto a=wall->p[0],b=wall->p[1],q=foot(p,a,b);float d=dist(q,p);
    if(d<best){best=d;r=unit(a-b);wallpoint=q;}
   }
   vec3 n=out(r);auto&m=rooms.get(p);auto&detail=rooms.detail(p);
   if(f.sub==3||f.sub==2){
    bool small=f.name.find("八達通")!=string::npos||f.name.find("Enquiry")!=string::npos;
    if(f.sub==2&&!small)continue;
    auto q=best<3.12f?wallpoint+n*.338f:p;
    if(!clearPath(q,.532f)||!support(q+n*.451f))continue;
    fitout::machine(m,detail,q,r,f.name.find("增值")!=string::npos,small);
   }else if(best<1.62f){
    fitout::cabinet(m,detail,wallpoint+n*.126f,r,f.sub==7);
   }
  }
 }
 void compose(){
  neighbourhood={};
  int serial=0;
  for(auto&f:data){
   vec3 p=f.p.front();
   if(f.k==7){
    auto&m=rooms.get(p);
    fitout::surface(m,f,finish,axis(f));
   }
   if(f.k==8){
    int count=max(1,int(round(dist(p,f.p[1])/8.2f)));
    for(int i=0;i<count;i++){
     vec3 a=mix(p,f.p[1],float(i)/count),b=mix(p,f.p[1],float(i+1)/count);
     wall(rooms.get((a+b)*.5f),f,a,b,serial++);
    }
   }
   if(f.k==9){
    auto q=f.p[1];
    // A public staircase can start on the pavement even if the source
    // flags don't identify an exterior flight (e.g. Sai Ying Pun A2).
    bool entry=std::any_of(doorways.begin(),doorways.end(),[&](const auto&t){return t.flight==&f;});
    if((f.flags||entry)&&p.y<db.ground(p)-.42f&&!apronLink(f,doorways)){
     auto r=out(unit(horiz(q-p)));float l=dist(p,q);
     holes.push_back({(p+q)*.5f,r,f.a*.65f,l*.5f+.19f,p.y+.13f,q.y+3.1f});
    }
   }
  }
  fittings();
  for(auto&t:doorways){
   if(t.transfer>=0)continue;
   if(t.walkway){
    auto center=(t.p+t.outer())*.5f;
    // Keep an elevated or underground connection visible from the street
    // and from its covered approach. Its floor has independent hit testing.
    holes.push_back({center-t.n*.742f,t.r,t.width*.5f+.146f,t.run*.5f+.824f,
                     min(t.p.y,t.ground)-.08f,max(t.p.y,t.ground)+3.42f});
    continue;
   }
   if(s.code=="SYP"&&t.label=="C"&&t.width>12){
    bonham::pavilion(street.get(t.p),t);
    continue;
   }
   if(s.code=="SYP"&&t.label=="A1"&&t.width>6.f){
    auto board=t.p-t.r*3.48f-t.n*3.19f;
    neighbourhood.install(rooms.get(board),rooms.detail(board),board,-t.n,s,doorways,entries);
    sai_ying_pun::entrance(rooms.get(t.p),t);
   }
   thresholdMesh(street.get(t.p),t,s);
   // Restrict cutting to the clear opening. The apron itself and the
   // stainless lintel are drawn after the clipped street geometry.
    float run=t.run+.091f,depth=max(3.1f,t.depth);
   float half=max(t.width,t.shaftWidth)*.5f;
   holes.push_back({t.p+t.n*((run-depth)*.5f),t.r,half+(t.depth>0?.258f:.107f),
                    (run+depth)*.5f,t.p.y+.016f,max(t.p.y+3.405f,t.ground+2.42f)});
   if(t.depth>0)holes.push_back({t.p+t.n*.221f,t.r,max(half+.391f,1.34f),
                                   .527f,t.p.y+2.409f,t.p.y+3.473f});
   if(t.ground<t.p.y-.29f){
    // On a raised entrance remove railings from the entire flight.
    // Protect the lower street slab just below the foot of the stairs.
    holes.push_back({t.p+t.n*(run*.5f),t.r,t.width*.5f+.207f,run*.5f,
                     t.ground+.207f,t.p.y+.2f});
   }
  }
  furnish();
  platformSigns();
  vector<fitout::Passage> cuts;
  for(auto f:ramps)if(dist(f->p[0],f->p[1])>.095f)cuts.emplace_back(*f);
  size_t stairCuts=cuts.size();
  for(auto&t:doorways){
   if(t.transfer>=0)continue;
   cuts.emplace_back(t);
   cuts.emplace_back(t,true);
  }
  for(auto f:links)for(size_t i=1;i<f->p.size();i++){
   auto a=f->p[i-1],b=f->p[i];float l=dist(a,b);
   if(l<.095f||abs(a.y-b.y)>max(.26f,l*.124f))continue;
   fitout::Passage path(a,b);
   if(fitout::crossesWall(path,walls))cuts.push_back(path);
  }
  for(auto&join:interchange::joins(id))interchange::opening(cuts,join);
  for(auto&item:rooms.parts)fitout::trim(item.second.m,cuts);
  for(auto&join:interchange::joins(id))if(id<join.other)interchange::lintel(rooms.get(join.p),id,data,join);
  for(auto&t:doorways)if(t.walkway&&t.transfer<0)thresholdMesh(rooms.get((t.p+t.outer())*.5f),t,s);
  // Some recorded stair approaches double back under the flight. Reserve
  // room only for a through route, never for a redundant survey spur.
  cuts.erase(cuts.begin()+stairCuts,cuts.end());
  for(auto&f:survey.inlays)cuts.emplace_back(f.p[0],f.p[1]);
  for(auto f:ramps){
   auto p=f->p[0],q=f->p[1],mid=(p+q)*.5f;
   Mesh flight;
   auto&joins=interchange::joins(id);
   bool through=std::any_of(joins.begin(),joins.end(),[&](auto&j){return j.stairs&&j.p==q;});
   fitout::flight(flight,rooms.detail(mid),p,q,f->a,f->sub==8,!through&&(f->flags||abs(p.y-q.y)>3),tileColor,links);
   if(through)interchange::lining(flight,*f,tileColor);
   fitout::trim(flight,cuts,f);
   if(abs(q.y-p.y)>2.4f)rooms.flights.emplace_back(p,q);
   auto&m=rooms.flight(mid);
   u32 offset=m.v.size();m.v.insert(m.v.end(),flight.v.begin(),flight.v.end());
   for(auto j:flight.idx)m.idx.push_back(j+offset);
   for(auto j:flight.transparent)m.transparent.push_back(j+offset);
   m.boxes.insert(m.boxes.end(),flight.boxes.begin(),flight.boxes.end());
   m.lights.insert(m.lights.end(),flight.lights.begin(),flight.lights.end());
  }
 }
 void build(){
  compose();rooms.bake();street.bake();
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
   vec3 lampAxis=axis(*f);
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
    // Keep the original column grid independent of decorative clearance.
    bool clear=clearHead(p,1.63f);
    if(clear&&contains(*f,p+lampAxis*1.41f)&&contains(*f,p-lampAxis*1.41f))
     fitout::pelmet(m,rooms.detail(p),p,lampAxis,h,finish.panels,i);
    if(!contains(*f,p+r*.76f)||!contains(*f,p-r*.76f)||!contains(*f,p+n*.77f)||!contains(*f,p-n*.77f))continue;
    if((i%3)==1&&(j==0||(!platform&&j%2==0))&&dist(p,s.platform)>2.f){
     for(float off:{0.f,1.56f,-1.56f}){
      vec3 q=p+n*off;
      if(!contains(*f,q)||!contains(*f,q+n*.79f)||!contains(*f,q-n*.79f)||!clearAisle(q))continue;
      column(m,q,r,h);break;
     }
    }else if(!platform&&i%5==0&&clear){
     if(contains(*f,p+n*1.11f)&&contains(*f,p-n*1.11f))
      fitout::wayboard(m,p,n,h,2.025f,survey.bearing(p),false);
    }
   }
  }
 }
};
