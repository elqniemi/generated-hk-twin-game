#pragma once
// Station finishes and signs. Distances are in metres, relative to each
// surveyed level. Local r points to the reader's right, out(r) to the reader.
namespace fitout {
constexpr u32 ink=0x141d25, paper=0xfffdf5, amber=0xffd340;
const Paint stainless(0xd0cec5,METAL,.12f), porcelain(0xebe9de,PLAIN,.18f);
const Paint charcoal(0x32353a), edge(0x979994,METAL,.12f);

bool member(const string&code,const string&list){
 return (" "+list+" ").find(" "+code+" ")!=string::npos;
}
struct Finish {
 bool panels=false;u32 floor=0,ceiling=0,letter=0;
 void choose(const Station&s,u32 hue){
  // The early urban-line soffits have close parallel baffles. More recent
  // stations have larger demountable panels with dark service slots.
  panels=member(s.code,"KAT EXC SUW TKW HIK WHA HOM HKU SYP KET HUH AUS HOK KOW TSY AIR AWE WCH OCP LET SOH TUC OLY NAC ETS");
  floor=panels?0xe1dfd7:0xd9d3c7;
  if(member(s.code,"MOK PRE YMT JOR TST SSP CSW TSW CEN ADM WAC CAB"))floor=0xf4cfaa;
  if(member(s.code,"CHH KOT DIH LAT KOB NTK"))floor=0xabc4c3;
  ceiling=panels?0xe1dfd9:0xe9e0ce;
  letter=dot(rgb(hue),vec3(.28f,.61f,.11f))>.57f?ink:paper;
 }
};
struct ServiceBoard {
 int service=-1,index=0;string number,line;
 vec3 pad,track,travel;
 vector<int> stops;
 bool departing()const{return index+1<int(stops.size());}
 int cars()const{return line=="DRL"||line=="SIL"?3:line=="EAL"?9:8;}
};
struct Destination {
 const ServiceBoard* run=nullptr;
 vector<int> termini,next;
 string caption(bool upcoming=false)const{
  auto&names=upcoming?next:termini;
  if(names.empty())return "終點站|Terminus";
  string zh,en;
  for(int id:names){
   const auto&s=db.stations.at(id);
   if(!zh.empty()){zh+=" / ";en+=" / ";}
   zh+=s.zh;en+=s.en;
  }
  return zh+"|"+en;
 }
};
string numberOn(const string&name){
 size_t i=name.find("Platform");if(i==string::npos)i=name.find("PLATFORM");
 size_t a=name.find_first_of("0123456789",i==string::npos?0:i);
 if(a==string::npos)return {};
 return name.substr(a,name.find_first_not_of("0123456789",a)-a);
}
struct Survey {
 vector<ServiceBoard> boards;
 vector<Feature> fixtures,paths,inlays;
 void load(int id){
  static const Pack pack=[](){Pack p;p.open("fitout");return p;}();
  for(auto&f:pack.load({id,0})){
   if(f.k==13)fixtures.push_back(std::move(f));
   if(f.k==15)paths.push_back(std::move(f));
   if(f.k==16)inlays.push_back(std::move(f));
   if(f.k!=14)continue;
   auto parts=split(f.name,'|');ServiceBoard b;
   b.service=f.flags;b.index=f.sub;b.line=parts.at(0);b.number=parts.at(1);
   b.pad=f.p[0];b.track=f.p[1];b.travel=unit(horiz(f.p[2]-b.track));
   for(const auto&code:split(parts.at(2),' '))b.stops.push_back(db.ids.at(code));
   if(b.stops.at(b.index)!=id)throw std::runtime_error("Station data and fitout disagree");
   boards.emplace_back(std::move(b));
  }
 }
 Destination destination(const Feature&wall)const{
  vec3 a=wall.p[0],b=wall.p[1],r=unit(a-b),n=out(r);
  string number=numberOn(wall.name);
  Destination dest;float best=1e6f;
  for(const auto&v:boards){
   if(abs(v.track.y-a.y)>.35f||dot(v.pad-v.track,n)<1.9f)continue;
   vec3 center=v.track+(v.pad-v.track)*(1.72f/2.97f);
   float gap=dist(center,foot(center,a,b));
   bool mismatch=!number.empty()&&v.number!=number;
   // At the boarding pad, the simulated stop is authoritative. Far from
   // it, keep another numbered track (e.g. a spare centre road) distinct.
   if(mismatch&&gap>.22f)continue;
   float cost=gap+abs(dot(center-a,n))*6+(mismatch?.4f:0)+(v.departing()?0.f:.1f);
   if(cost<best){best=cost;dest.run=&v;}
  }
  if(dest.run)for(const auto&v:boards){
   auto&ref=*dest.run;
   if(!v.departing()||v.number!=ref.number||v.line!=ref.line||distance(v.pad,ref.pad)>.6f)continue;
   int t=v.stops.back();
   if(std::find(dest.termini.begin(),dest.termini.end(),t)==dest.termini.end())dest.termini.push_back(t);
   int next=v.stops[v.index+1];
   if(std::find(dest.next.begin(),dest.next.end(),next)==dest.next.end())dest.next.push_back(next);
   if(!ref.departing())dest.run=&v;
  }
  return dest;
 }
 const Feature* bearing(vec3 p)const{
  float best=81;const Feature* found=nullptr;
  for(auto&f:paths){
   if(abs(f.p[0].y-p.y)>.5f)continue;
   float d=len2(p-f.p[0]);
   if(d<best){best=d;found=&f;}
  }
  return found;
 }
};
void arrow(Mesh&m,vec3 p,vec3 right,vec3 along,float size,Paint color){
 vec3 r=right*size,d=along*size;
 m.rect(p-d*.095f,r*.18f,d*.77f,color);
 for(float side:{-1.f,1.f}){
  vec3 e=r*side;
  m.quad(p+e*.39f+d*.11f,p+e*.263f-d*.025f,p+d*.234f,p+d*.50f,color);
 }
}
void disc(Mesh&m,vec3 p,vec3 r,float diameter,const ServiceBoard&b){
 if(b.number.empty())return;
 m.circle(p,r*diameter*.5f,Y*diameter*.5f,{lineColor(b.line),PLAIN,.51f},16);
 m.text(p+out(r)*.008f,r,Y,diameter*.87f,b.number,{paper,LABEL,.86f},diameter*.75f);
}
void horizontal(Mesh&m,vec3 p,vec3 r,float w,float h,const string&title,u32 color,float emit){
 auto lines=split(title,'|');if(lines.size()!=2){m.sign(p,r,w,h,title,color,emit);return;}
 float part=clamp(width(lines[0])/(width(lines[0])+width(lines[1])*.64f),.27f,.55f);
 m.text(p-r*((1-part)*w*.5f),r,Y,h*.95f,lines[0],{color,LABEL,emit},w*part-.04f);
 m.text(p+r*(part*w*.5f)-Y*(h*.07f),r,Y,h*.61f,lines[1],{color,LABEL,emit},w*(1-part)-.04f);
}
void pointer(Mesh&m,vec3 p,vec3 r,vec3 heading,float size,Paint c){
 // The face is read while looking along -out(r). A down arrow indicates
 // the return direction when a suspended sign is seen from its other side.
 float t=dot(heading,r),f=dot(heading,-out(r));
 vec3 dir=abs(t)>abs(f)?(t>0?r:-r):(f>0?Y:-Y);
 arrow(m,p,cross(dir,out(r)),dir,size,c);
}
void wayboard(Mesh&m,vec3 p,vec3 r,float h,float w,const Feature*route,bool platform){
 if(!route||w<1.46f)return;
 vec3 n=out(r),c=p+Y*(h-.69f);
 for(float j:{-.32f,.32f})m.box(c+r*(w*j)+Y*.45f,r,.042f,.48f,.042f,edge);
 m.box(c,r,w,.514f,.145f,stainless);
 for(float side:{1.f,-1.f}){
  auto v=r*side,off=n*side,q=c+off*.08f;
  m.rect(q,v*(w-.036f),Y*.471f,0x10191e);
  bool trains=!platform&&len2(horiz(route->p[2]-route->p[0]))>1&&
     (dot(route->p[2]-route->p[0],off)<0||dot(route->p[1]-route->p[0],off)>0);
  auto target=route->p[trains?2:1];auto d=target-route->p[0];
  q+=off*.007f;
  if(length(horiz(d))>.32f)pointer(m,q-v*(w*.5f-.25f),v,d,.33f,{paper,PLAIN,.75f});
  q+=v*.187f;
  if(!trains){
   m.sign(q-v*.21f,v,w-.95f,.415f,"出口|Way out",amber,.71f);
   m.rect(q+v*(w*.5f-.45f),v*.337f,Y*.336f,{amber,PLAIN,.55f});
   m.text(q+v*(w*.5f-.45f)+off*.007f,v,Y,.275f,route->name,{ink,LABEL},.31f);
  }else{
   m.sign(q-v*.205f,v,w-.94f,.411f,"列車|Trains",paper,.7f);
   auto t=q+v*(w*.5f-.45f);
   m.rect(t,v*.26f,Y*.25f,porcelain);
   m.rect(t+off*.006f+Y*.025f,v*.196f,Y*.123f,ink);
   for(float j:{-1.f,1.f})m.rect(t+off*.008f+v*j*.075f-Y*.084f,v*.039f,Y*.04f,{0xe6333e,PLAIN,.85f});
  }
 }
}
void barrier(Mesh&m,vec3 a,vec3 b){
 vec3 d=unit(b-a),n=out(d);
 m.pane((a+b)*.5f+Y*.572f,b-a,Y*.866f,{0x799698,47});
 m.bar(a+Y*.163f,b+Y*.163f,.056f,.062f,edge);
 m.bar(a+Y*1.013f,b+Y*1.013f,.074f,.064f,stainless);
 int spans=clamp(int(ceil(dist(a,b)/1.624f)),1,44);
 for(int j=0;j<=spans;j++){
  auto p=mix(a,b,float(j)/spans);
  m.box(p+Y*.514f,d,.051f,1.023f,.066f,stainless);
 }
 m.rect((a+b)*.5f+Y*.785f+n*.008f,b-a,Y*.022f,{0xcbd8d9,PLAIN,.164f});
}
void inlay(Mesh&m,Mesh&detail,vec3 a,vec3 b){
 vec3 d=unit(horiz(b-a)),r=out(d),p=(a+b)*.5f+Y*.018f;
 float w=dist(a,b);
 m.rect(p,d*w,r*.289f,{0x605e5c,TACTILE,.063f},{0,0},{w*.096f,.588f});
 for(float off:{-.104f,-.035f,.035f,.104f})
  detail.rect(p+Y*.006f+r*off,d*w,r*.024f,{0x817e7b,PLAIN,.1f});
 m.rect(a+Y*.025f,d*.324f,r*.324f,{0x6d6967,TACTILE,.081f},{0,0},{.648f,.648f});
}
void surface(Mesh&m,const Feature&f,const Finish&finish,vec3 axis){
 // Rebase before producing UVs so adjacent triangles and the two edges of
 // the same island share a tile grid even at the western end of the network.
 size_t start=m.v.size();vec3 origin=f.p.front();
 bool top=f.sub;
 Paint paint=top?Paint(finish.ceiling,PLATE,finish.panels?.3125f:.1875f):Paint(finish.floor,TERRAZZO,.25f);
 m.polygon(f.p,f.ends,paint,top?f.a:0);
 vec2 scale=top?(finish.panels?vec2(.23f,.077f):vec2(.16f,.55556f)):
                  vec2(finish.panels?.33333f:.5f);
 for(size_t i=start;i<m.v.size();i++){
  auto&v=m.v[i];auto delta=v.pos-origin;
  v.uv=vec2(dot(delta,out(axis)),dot(delta,axis))*scale;
 }
}
void pelmet(Mesh&m,Mesh&detail,vec3 p,vec3 r,float h,bool panel,int i){
 auto n=out(r),c=p+Y*(h-.077f);
 // Slotted return beside a recessed twin diffuser. End caps interrupt
 // the lamp row without leaving open slits in the floor above.
 m.box(c,r,3.f,.116f,.512f,0x22252a);
 m.rect(c-Y*.062f,r*2.914f,n*.329f,{0xf9fcff,PLAIN,1.08f});
 detail.rect(c-Y*.068f,r*2.931f,n*.023f,edge);
 for(float j:{-.29f,.29f}){
  detail.rect(c+n*j-Y*.021f,r*3.0f,n*.069f,{0x585956,METAL,.08f});
  detail.rect(c+n*j-Y*.027f,r*3.0f,n*.026f,rubber);
 }
 if(i%2==0)m.light(c-Y*.36f,vec3(.61,.594,.55),6.2f);
 if(i%4==1){
  auto a=c+n*.76f+Y*.035f;
  detail.circle(a,r*.122f,n*.122f,panel?porcelain:charcoal,12);
  detail.circle(a-Y*.014f,r*.084f,n*.084f,dark,12);
  detail.circle(a-Y*.024f,r*.057f,n*.057f,porcelain,12);
 }
}
}
