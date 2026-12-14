#pragma once
#include "navigation.hpp"

// All plan coordinates stay in the city's east/up/south frame. A unit's n
// points into the public hall, r to the right as seen from that hall.
namespace indoor {
enum Use {Unknown,Home,Office,Mall,Hotel,School,Medical,Industry,Store};
enum Observation {Building=50,Room,Tenant,Pathway,Hall,Opening,Lift,Wall,Level};
enum Space {Pharmacy,Market,Takeaway,Jeweller,Electronics,Cafe,Produce,Fashion,Bakery,
 Work,Class,Meeting,Living,Bed,Washroom,Elevator,Stairs,Library,Reception,Storage,Unspecified,Kitchen,Clinic,Lounge};
enum Object {Shelf,Counter,Table,Desk,Conference,Sofa,Television,Bedstead,Cabinet,
 Kitchenette,Plant,Display,Rack,Vanity,Books,SchoolDesk,Screen,ReceptionDesk,Crates,Seat,Island,Machine,
 Fridge,Wardrobe,Shower,WC,Copier,Pantry,Dresser,Sideboard,Booth,PastryCase,GuestChair,Luggage,ExamCouch,
 CashMachine,WasherDryer,SalonChair,BellCart};
enum Service {General,Coffee,Tea,Noodles,Roast,Pastry,Guest,FastFood,Branch,Laundry,Salon,Bookshop};
inline bool meals(int kind){return kind==Takeaway||kind==Cafe||kind==Bakery;}
inline bool specialist(int service){return service>=Branch;}
// Interpret the shop's existing label without changing its surveyed name,
// polygon, door or broad trade code. The resulting fit-out is a game detail.
inline int business(const string&name,int trade){
 if(name.empty()||trade>Bakery)return General;
 string label=name;
 for(char&c:label)if(c>='a'&&c<='z')c-='a'-'A';
 auto has=[&](const char*s){return label.find(s)!=string::npos;};
 if(has("BANK OF ")||has("銀行")||has("HSBC")||has(" ATM")||has("找換")||has("MONEY EXCHANGE"))return Branch;
 if(has("洗衣")||has("洗熨")||has("LAUNDR")||has("DRY CLEAN"))return Laundry;
 if(has("髮型")||has("理髮")||has("HAIR SALON")||has("HAIRCUT")||has("BARBER"))return Salon;
 if(has("書店")||has("書局")||has("書城")||has("BOOKSHOP")||has("BOOKSTORE")||has("ESLITE"))return Bookshop;
 if((trade==Cafe||trade==Takeaway)&&(has("BURGER")||has("MCDONALD")||has("麥當勞")||has("KFC")||has("肯德基")))return FastFood;
#if __has_include("shop_signs.hpp")
 int known=retail::kindFor(name,retail::General);
 if(known==retail::Bank||known==retail::Exchange)return Branch;
#endif
 return General;
}
inline u32 pick(u32 id,u32 slot){return hash32(id^hash32(slot)^hash32(seed));}
inline float fraction(u32 id,u32 slot){return float(pick(id,slot)>>8)/16777216.f;}
inline string floorName(int l){return l<0?"B"+to_string(-l):l?to_string(l)+"/F":"G/F";}
inline string english(const string&s){auto pos=s.find('|');return pos==string::npos?s:s.substr(pos+1);}
inline string useName(int u){
 static const char* names[]={"Building","Residence","Office","Shopping centre","Hotel","School","Medical centre","Workshop","Shop"};
 return names[clamp(u,0,8)];
}
inline string spaceName(int s){
 static const char* names[]={"Pharmacy","Market","Takeaway","Jewellery","Electronics","Cafe","Fruit","Fashion","Bakery",
  "Office","Classroom","Meeting room","Living room","Bedroom","Washroom","Lift","Stairs","Library",
  "Reception","Stock room","Unit","Kitchen","Clinic","Lounge"};
 return names[clamp(s,0,23)];
}
struct SignPair{u32 bg,ink;};
inline constexpr SignPair palettes[]={
 {0x154638,0xf5ebca},{0x933731,0xfff0ce},{0x202732,0xf5c686},{0x314d6c,0xfaf8ef},
 {0x803e53,0xffedd9},{0x222020,0xf5f2ea},{0xf3ddad,0x542523},{0x3e555a,0xffede1},
 {0xa14a2a,0xffedc4},{0x97322d,0xffce56},{0x343b66,0xe3e9f2},{0x5b382d,0xffecd3},
 {0x225d5c,0xfff3cd},{0xd8c6a9,0x392722},{0x673b4d,0xf9dfaa},{0x212e2e,0xffe6a2}
};
inline string shopTitle(u32 id,int kind){
#if __has_include("shop_signs.hpp")
 const auto&f=retail::families[pick(id,121)%std::size(retail::families)];
 const auto&t=retail::suffixes[clamp(kind,0,8)][pick(id,122)%4];
#else
 const auto&f=families[pick(id,121)%std::size(families)];const auto&t=trades[clamp(kind,0,8)];
#endif
 return string(f.zh)+t.zh+"|"+f.en+" "+t.en;
}
inline float area(const vector<vec3>&p){
 if(p.size()<3)return 0;
 float a=0;
 for(size_t j=2;j<p.size();j++)a+=cross(p[j]-p[0],p[j-1]-p[0]).y;
 return abs(a)*.5f;
}
inline vec3 mean(const vector<vec3>&p){
 vec3 d(0);for(auto a:p)d+=a-p[0];return p[0]+d/float(p.size());
}
struct Survey {
 int use=Unknown,low=0,high=0;
 // Optional position in an assembled podium/tower. Records stay indexed
 // in the source part's own level numbers throughout.
 int first=0;
 float storey=0;
 string name;
 map<int,vector<Feature>> observations;
 int infer(const Feature&f)const{
  string s=english(f.name);
  for(char&c:s)if(c>='A'&&c<='Z')c+='a'-'A';
  if(f.sub>=10)return Office;
  if(s.find("hotel")!=string::npos)return Hotel;
  if(s.find("mall")!=string::npos||s.find("shopping")!=string::npos)return Mall;
  if(s.find("school")!=string::npos||s.find("college")!=string::npos)return School;
  if(s.find("hospital")!=string::npos||s.find("clinic")!=string::npos)return Medical;
  if(s.find("industrial")!=string::npos||s.find("factory")!=string::npos)return Industry;
  if(f.sub==2||f.shops.size()>=4)return Mall;
  if(f.sub==1)return Office;
  if(!f.shops.empty()&&f.b-f.a<7)return Store;
  if(f.sub==3&&f.shops.empty()&&area(f.p)>105)return Industry;
  return Home;
 }
 void read(const Pack&pack,Key k,const Feature&f){
  *this=Survey();
  bool match=false;
  for(auto&v:pack.load(k)){
   if(v.k==Building){
    match=v.id==f.id&&!v.p.empty()&&dist(v.p[0],f.p[0])<.01f;
    if(match){use=v.sub;low=-int(v.a);high=int(v.flags)-1;name=v.name;}
   }else if(match){
    int l=int(v.flags)-512;
    observations[l].push_back(std::move(v));low=min(low,l);high=max(high,l);
   }
  }
  if(!use)use=infer(f);
  if(name.empty())name=f.name;
  int estimated=int(round((f.b-f.a)/(use==Mall||use==Office?3.9f:3.12f)));
  int count=f.flags?int(f.flags):high>0?high+1:estimated;
  high=clamp(max(high,count-1),0,140);
  if(name.empty()&&f.shops.size()==1&&use==Store)name=f.shops.front().name;
  if(name.empty())name=useName(use);
 }
 float pitch(const Feature&f)const{return storey>0?storey:clamp((f.b-f.a)/(high+1),2.85f,5.25f);}
};
struct Unit{
 vector<vec3> p;
 int front=0,kind=Unspecified,number=0,service=General;
 vec3 door{},r{},n{};
 float w=0,d=0,gap=0;
 u32 id=0;
 int suite=0;
 float bathSide=0;
 bool mapped=false,open=false,privateRoom=false,ensuite=false,studio=false;
 string name;
 string address(int level)const{
  int ref=suite?suite:number;
  return (level<0?"B"+to_string(-level)+"-":level?to_string(level):"G")+(ref<10?"0":ref>=100?"-":"")+to_string(ref);
 }
 vec3 local(float x,float depth)const{return door+r*x-n*depth;}
};
struct Solid{
 vec3 p,r;float w,d; // half extents
 vec3 closest(vec3 q)const{
  vec3 n=out(r),v=q-p;
  return p+r*clamp(dot(v,r),-w,w)+n*clamp(dot(v,n),-d,d);
 }
 bool hits(vec3 q,float radius)const{return len2(horiz(q-closest(q)))<radius*radius;}
};
struct Partition{vec3 a,b;int unit;bool front,principal=false;};
struct Fixture{
 vec3 p,r;
 float w,d;
 int type,kind;
 u32 id;
 u32 owner=0;
 int service=General;
};
struct Gate{
 vec3 p{},n{};
 bool valid=false,wall=true,stairs=false;
 float setback=1.05f;
 int tower=-1;
 vec3 spawn()const{return p+n*setback;}
 vec3 button()const{return wall?p+n*.38f:p+n*min(.18f,setback);}
};
struct Plan{
 int level=0,use=Home,mapped=0,tenants=0;
 bool multi=false;
 u32 id=0;
 float y=0,h=0;
 vec3 origin{},r{},n{};
 float w=0,d=0;
 vector<vec3> shell;
 vector<Unit> units;
 vector<Partition> partitions;
 vector<Fixture> props;
 vector<Solid> solids,walks;
 vector<vector<vec3>> halls;
 vector<vec3> lifts;
 vector<Gate> connectors,landings; // mapped anchors, then tested approaches
 vector<string> towerNames;
 vector<vec3> openings;
 map<Key,vector<int>> grid;
 Gate exit,lift;
 static constexpr float radius=.235f;
 static Key cell(vec3 p){return {int(glm::floor(p.x/5)),int(glm::floor(p.z/5))};}
 void add(vec3 p,vec3 axis,float width,float depth){
  if(width<.001f||depth<.001f)return;
  vec3 ext=(abs(axis)*width+abs(out(axis))*depth)*.5f+vec3(.6f);
  auto a=cell(p-ext),b=cell(p+ext);
  for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++)grid[{x,z}].push_back(int(solids.size()));
  solids.push_back({p,axis,width*.5f,depth*.5f});
 }
 const Solid* collision(vec3 p,float rad=radius)const{
  auto it=grid.find(cell(p));if(it==grid.end())return nullptr;
  for(int j:it->second)if(solids[j].hits(p,rad))return &solids[j];
  return nullptr;
 }
 bool free(vec3 p,float rad=radius)const{return !collision(p,rad)&&insidePoly(shell,p);}
 bool advance(vec3&p,vec3 delta)const{
  // Test along the path even when a caller submits a large displacement.
  if(len2(delta)>.011f){
   int steps=int(ceil(length(delta)/.093f));bool moved=false;
   for(int i=0;i<steps;i++)moved=advance(p,delta/float(steps))||moved;
   return moved;
  }
  // Resolve each surface in its own frame, including diagonal shop fronts.
  vec3 q=p+delta;
  for(int pass=0;pass<3;pass++){
   const Solid*s=collision(q);
   if(!s){if(!insidePoly(shell,q))return false;p=at(q,y);return true;}
   vec3 norm=unit(horiz(p-s->closest(p)));
   float inward=dot(delta,norm);
   if(inward>=0)return false;
   delta-=norm*inward;q=p+delta;
  }
  return false;
 }
 void bounds(){
  float best=0;r=X;
  for(size_t i=0;i<shell.size();i++){
   vec3 v=shell[(i+1)%shell.size()]-shell[i];
   if(len2(v)>best){best=len2(v);r=unit(v);}
  }
  n=out(r);vec3 c=shell[0];
  vec2 lo(1e6),hi(-1e6);
  for(vec3 p:shell){vec2 b(dot(p-c,r),dot(p-c,n));lo=min(lo,b);hi=max(hi,b);}
  origin=c+r*((lo.x+hi.x)*.5f)+n*((lo.y+hi.y)*.5f);w=hi.x-lo.x;d=hi.y-lo.y;
  if(d>w){std::swap(w,d);r=n;n=out(r);}
 }
 void wall(vec3 a,vec3 b,int index=-1,bool front=false){
  if(dist(a,b)<.012f)return;
  partitions.push_back({a,b,index,front});add((a+b)*.5f,unit(b-a),dist(a,b),.115f);
 }
 void readMap(const vector<Feature>&items){
  for(const auto&f:items)if(f.k==Level&&area(f.p)>area(shell)*.55f){
   // Some airports have several separate level outlines at the same
   // elevation. A single wing must not clip rooms mapped on the others.
   bool complete=true;
   for(auto&v:items)if(v.k==Room&&!v.p.empty()&&!insidePoly(f.p,mean(v.p))){complete=false;break;}
   if(!complete)continue;
   shell=f.p;for(auto&p:shell)p.y=y;break;
  }
  for(const auto&f:items){
   if(f.p.empty())continue;
   auto p=f.p;for(auto&v:p)v.y=y;
   if(f.k==Opening)openings.push_back(p[0]);
   if(f.k==Lift){
    lifts.push_back(p[0]);connectors.push_back({p[0],{},true,false,f.sub==Stairs});
   }
   if(f.k==Hall)halls.push_back(p);
   if(f.k==Wall||f.k==Pathway)for(size_t i=1;i<p.size();i++){
    vec3 a=p[i-1],b=p[i];
    if(f.k==Wall)wall(a,b);
    else walks.push_back({(a+b)*.5f,unit(b-a),dist(a,b)*.5f,.94f});
   }
   if(f.k!=Room||p.size()<3||f.a>=p.size())continue;
   Unit u;u.p=p;u.front=int(f.a);u.kind=f.sub;u.id=f.id;u.mapped=true;u.name=f.name;
   vec3 a=p[u.front],b=p[(u.front+1)%p.size()];
   u.door=mix(a,b,f.b);u.r=unit(a-b);u.n=out(u.r);
   u.w=2*min(dist(a,u.door),dist(b,u.door));
   // Find a furnishing bay contained within an irregular surveyed outline.
   for(float depth=.25f;depth<14;depth+=.25f){
    if(!insidePoly(p,u.local(0,depth)))break;
    u.d=depth;
   }
   if(u.name=="elevator room")u.kind=Elevator;
   if(u.name.find("KITCHEN")==0)u.kind=Kitchen;
   if(u.kind==Elevator||u.kind==Stairs){
    lifts.push_back(u.door);connectors.push_back({u.door,u.n,true,true,u.kind==Stairs});
   }
   units.push_back(std::move(u));mapped++;
  }
 }
 bool reserved(vec3 p,float margin=.1f)const{
  for(const auto&line:walks)if(line.hits(p,margin))return true;
  for(auto&poly:halls)if(insidePoly(poly,p))return true;
  for(int j=0;j<mapped;j++)if(insidePoly(units[j].p,p))return true;
  for(vec3 q:lifts)if(dist(p,q)<margin+1)return true;
  return false;
 }
 bool fits(const Unit&u)const{
  // Test boundary crossings as well as corners, so concave wings and mapped
  // passages stay open even when they cut through the middle of a cell.
  Solid box{u.local(0,u.d*.5f),u.r,u.w*.5f,u.d*.5f};
  auto crosses=[&](const vector<vec3>&poly){
   for(size_t j=0;j<poly.size();j++){
    vec3 a=poly[j],b=poly[(j+1)%poly.size()];
    float x=dot(a-box.p,u.r),z=dot(a-box.p,u.n);
    float dx=dot(b-a,u.r),dz=dot(b-a,u.n);
    if((abs(x)>box.w+abs(dx)+.04f)||(abs(z)>box.d+abs(dz)+.04f))continue;
    if(abs(x)<box.w+.025f&&abs(z)<box.d+.025f)return true;
    if(abs(dx)>.001f)for(float s:{-1.f,1.f}){
     float t=(s*box.w-x)/dx;if(t>=0&&t<=1&&abs(z+dz*t)<=box.d)return true;
    }
    if(abs(dz)>.001f)for(float s:{-1.f,1.f}){
     float t=(s*box.d-z)/dz;if(t>=0&&t<=1&&abs(x+dx*t)<=box.w)return true;
    }
   }
   return false;
  };
  if(!insidePoly(shell,box.p)||crosses(shell)||reserved(box.p))return false;
  for(auto&poly:halls)if(crosses(poly))return false;
  for(int j=0;j<mapped;j++){
   auto&v=units[j];
   if(crosses(v.p)||box.hits(v.door+v.n*.48f,1.27f))return false;
   for(auto q:v.p)if(box.hits(q,.94f))return false;
  }
  for(auto&s:walks){
   vec3 v=s.p-box.p;
   if(abs(dot(v,u.r))<box.w+abs(dot(s.r,u.r))*s.w+s.d&&
      abs(dot(v,u.n))<box.d+abs(dot(s.r,u.n))*s.w+s.d&&
      abs(dot(v,out(s.r)))<s.d+abs(dot(u.r,out(s.r)))*box.w+abs(dot(u.n,out(s.r)))*box.d)return false;
  }
  for(vec3 p:lifts)if(box.hits(p,1))return false;
  for(auto&s:partitions)if(box.hits(foot(box.p,s.a,s.b),.15f))return false;
  for(float x:{-.45f,0.f,.45f})if(!insidePoly(shell,u.local(x*u.w,-.85f)))return false;
  return true;
 }
 void divide(){
  float bay=use==Mall?7.4f:use==Industry?9.f:use==Home?4.7f:6.25f;
  float passage=use==Mall?4.35f:use==Home?1.72f:2.55f;
  // Bound the plan itself for airport-sized sites. Geometry is further
  // streamed by distance, independently of these logical cells.
  bay=max(bay,sqrt(w*d/1600.f));
  bool single=d<passage+5.25f;
  passage=min(passage,d*.39f);
  int bands=single?1:max(1,int(round(d/(bay*1.9f+passage))));
  float depth=(d/bands-passage)/(single?1:2);
  // A kiosk or micro-flat may fit a counter, desk or sofa along one
  // wall even though a separate service aisle would use the entire room.
  if(w<2.25f||d<1.6f)return;
  int cols=max(1,int(round(w/bay)));
  float aisle=cols>3?min(passage,3.35f):0;
  int every=use==Mall?4:3;
  float width=(w-aisle*((cols-1)/every))/cols;
  for(int band=0;band<bands&&depth>=2.1f&&w>=3.15f;band++)for(int side=0;side<(single?1:2);side++){
   float facing=side?1.f:-1.f;
   float z=-d*.5f+band*(d/bands)+(single?passage:side?depth:depth+passage);
   for(int i=0;i<cols;i++){
    float x=-w*.5f+(i+.5f)*width+aisle*(i/every);
    Unit u;u.r=r*facing;u.n=n*facing;u.door=origin+r*x+n*z;
    u.id=pick(id,100+(band*2+side)*65536+i);
    bool ok=false;
    for(float inset:{.10f,.38f,.9f,1.5f}){
     u.w=width-inset*2;u.d=depth-inset;
     if(u.w<2.42f||u.d<2.05f)break;
     if(fits(u)){ok=true;break;}
    }
    if(!ok)continue;
    u.p={u.local(u.w*.5f,0),u.local(-u.w*.5f,0),u.local(-u.w*.5f,u.d),u.local(u.w*.5f,u.d)};
    units.push_back(std::move(u));
   }
  }
  if(units.empty()){
   // Small and irregular homes use a single open studio instead of trying
   // to force a public corridor and partitions into an unwalkable sliver.
   Unit u;u.open=true;u.id=pick(id,32);u.r=-r;u.n=-n;u.p=shell;
   u.w=w;u.d=d;u.door=origin+u.n*d*.5f;units.push_back(std::move(u));
  }
 }
 // Adjacent generated bays in the same row can share a single front door.
 // Keep surveyed and tenant-assigned units separate. Wide gaps remain public
 // cross-aisles, and a compact orphan bay keeps its independent entrance.
 struct InternalDoor {vec3 p,r;float depth;};
 vector<InternalDoor> internal;
 void flats(){
  if(use!=Home||mapped||units.size()<2)return;
  auto eligible=[](const Unit&u){
   return !u.open&&u.w>3.32f&&u.d>3.98f&&u.kind==Unspecified&&u.name.empty();
  };
  auto adjacent=[&](const Unit&a,const Unit&b){
   if(!eligible(a)||!eligible(b)||dot(a.r,b.r)<.998f||abs(dot(a.door-b.door,a.n))>.029f)return false;
   float gap=dist(a.door,b.door)-(a.w+b.w)*.5f;
   if(gap<.13f||gap>.59f)return false;
   vec3 q=mix(a.door,b.door,a.w/(a.w+b.w));
   return free(q-a.n*.462f,.13f)&&free(q-a.n*1.738f,.13f);
  };
  for(int j=0;j+1<int(units.size());){
   if(!adjacent(units[j],units[j+1])){j++;continue;}
   int count=j+2<int(units.size())&&adjacent(units[j+1],units[j+2])?3:2;
   int entry=count==3?j+1:j;
   for(int k=j;k<j+count;k++){
    Unit&u=units[k];
    u.suite=entry+1;
    u.privateRoom=k!=entry;
    u.kind=k==entry?Living:k==j+2?(pick(u.id,443)%2?Washroom:Kitchen):Bed;
    if(k==j)continue;
    auto&prev=units[k-1];
    vec3 along=unit(u.door-prev.door);
    vec3 a=prev.local(0,1.044f)+along*(prev.w*.5f),b=u.local(0,1.044f)-along*(u.w*.5f);
    vec3 q=(a+b)*.5f;
    cuts.push_back({q,u.n,1.092f});
    internal.push_back({q,u.n,dist(a,b)+.172f});
   }
   j+=count;
  }
 }
 // A compact en-suite off the vestibule of a generated hotel bedroom.
 // Its door faces the private entry aisle. The original guest room retains
 // its single public entrance. Never subdivide a surveyed accommodation.
 void bathrooms(){
  if(use!=Hotel||mapped||level<=0)return;
  int original=int(units.size());
  for(int j=0;j<original;j++){
   auto&bed=units[j];
   if(bed.kind!=Bed||bed.open||bed.w<5.12f||bed.d<4.783f)continue;
   float side=pick(bed.id,7)%2?1.f:-1.f;
   Unit bath;
   bath.privateRoom=true;bath.ensuite=true;bath.kind=Washroom;bath.service=Guest;
   bath.id=pick(bed.id,903);bath.name=spaceName(Washroom);bath.suite=bed.number;
   bath.w=min(2.81f,bed.d-2.664f);bath.d=min(2.23f,bed.w*.5f-.824f);
   float a=bath.w*.5f;
   // Connection doors belong to the floor, so fit the private bathroom
   // after them. Try the other side before giving up a room's shower.
   for(float sign:{side,-side}){
    bath.r=rightOf(bed.r*sign);bath.n=bed.r*sign;
    bath.door=bed.local(-sign*(bed.w*.5f-bath.d-.136f),a+.136f);
    Solid bounds{bath.local(0,bath.d*.5f),bath.r,a,bath.d*.5f};
    bool blocks=false;
    for(auto&gap:cuts)if(bounds.hits(gap.p,gap.width*.5f+.385f)){blocks=true;break;}
    if(!blocks){bed.bathSide=sign;break;}
   }
   if(!bed.bathSide)continue;
   bath.p={bath.local(a,0),bath.local(-a,0),bath.local(-a,bath.d),bath.local(a,bath.d)};
   bath.gap=.959f;
   int index=int(units.size());
   for(int k=1;k<4;k++)wall(bath.p[k],bath.p[(k+1)%4],index);
   wall(bath.p[0],bath.door+bath.r*(bath.gap*.5f),index,true);
   wall(bath.door-bath.r*(bath.gap*.5f),bath.p[1],index,true);
   internal.push_back({bath.door,bath.r,.156f});
   units.push_back(std::move(bath));
  }
 }
 // Select one public reception close to the hotel frontage. This is a
 // property of the building, independent of the side used to enter it.
 void hotelLobby(){
  if(use!=Hotel||level)return;
  for(auto&u:units)if(u.kind==Reception)return;
  vec3 front=origin;
  for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];
   if(dist(a,b)>2.43f){front=(a+b)*.5f;break;}
  }
  float score=1e9f;Unit* reception=nullptr;
  for(auto&u:units){
   if(u.mapped||u.kind!=Unspecified||!u.name.empty())continue;
   float value=dist(u.door,front);
   for(vec3 entry:openings)if(dist(entry,u.door)<value)value=dist(entry,u.door);
   if(u.w<4.27f||u.d<3.86f)value+=35;
   if(value<score){reception=&u;score=value;}
  }
  if(!reception)return;
  reception->kind=Reception;
  for(auto&u:units){
   if(u.mapped||u.kind!=Unspecified||!u.name.empty())continue;
   float distance=dist(u.door,reception->door);
   if(distance<8.93f){u.kind=Lounge;u.name="Guest lounge";continue;}
   constexpr int spaces[]={Lounge,Meeting,Meeting,Work,Washroom,Lounge,Kitchen,Meeting,Work,Storage,Lounge,Cafe};
   u.kind=spaces[pick(u.id,778)%std::size(spaces)];
   if(u.kind==Lounge)u.name="Guest lounge";
   if(u.kind==Work)u.name="Business centre";
   if(u.kind==Cafe)u.name="Dining room";
  }
 }
 void assign(const Feature&f,const vector<Feature>&obs){
  auto tenant=[&](vec3 p,int kind,const string&name,bool source){
   float best=1e7;int target=-1;
   for(int j=0;j<int(units.size());j++){
    Unit&u=units[j];if(!name.empty()&&u.name==name)return;
    if(!u.name.empty()||u.kind!=Unspecified)continue;
    float score=dist(p,u.door);
    if(insidePoly(u.p,p))score=0;
    if(score<best){best=score;target=j;}
   }
   if(target>=0&&(source||best<13)){
    Unit&u=units[target];u.name=name;u.kind=kind;tenants++;
   }
  };
  for(auto&item:obs)if(item.k==Tenant&&!item.p.empty())tenant(item.p[0],item.sub,item.name,true);
  if(level==0)for(auto&s:f.shops)if(s.edge<f.p.size())
   tenant(mix(f.p[s.edge],f.p[(s.edge+1)%f.p.size()],s.t),s.type,s.name,false);
  flats();hotelLobby();
  int slot=0;
  for(auto&u:units){
   int i=slot++;u.number=slot;u32 random=pick(u.id,18);
   if(u.kind==Unspecified){
    if(use==Mall||use==Store)u.kind=int(random%9);
    else if(use==Home){
     // Unpaired bays need a whole household behind one front door. Never
     // assign a standalone kitchen or washroom to a generated apartment.
     u.studio=!u.mapped&&u.name.empty();u.kind=Living;
    }
    else if(use==Office){constexpr int rooms[]={Work,Meeting,Work,Lounge,Reception,Work};u.kind=rooms[i%6];}
    else if(use==School)u.kind=i%5==1?Library:i%5==3?Work:Class;
    else if(use==Hotel)u.kind=level?Bed:Lounge;
    else if(use==Medical)u.kind=i%4==0?Reception:i%4==2?Pharmacy:Clinic;
    else u.kind=i%5==2?Work:Storage;
   }
   if(u.name.empty()){
    if(u.kind<=Bakery)u.name=shopTitle(u.id,u.kind);
    else if(u.studio)u.name="Studio flat";
    else if(use==Hotel&&u.kind==Bed)u.name="Room "+u.address(level);
    else if(use==Hotel&&u.kind==Meeting)u.name="Meeting room "+u.address(level);
    else u.name=spaceName(u.kind);
   }
   if(use==Hotel&&u.kind>Bakery)u.service=Guest;
   else u.service=business(u.name,u.kind);
   if(meals(u.kind)&&u.service==General){
    auto has=[&](const char*word){return u.name.find(word)!=string::npos;};
    if(u.kind==Bakery)u.service=Pastry;
    else if(has("臻茶")||has("Tea")||has("奶茶")||has("茶飲"))u.service=Tea;
    else if(has("麵")||has("Noodle")||has("粥"))u.service=Noodles;
    else if(has("燒")||has("BBQ")||has("Roast"))u.service=Roast;
    else if(u.kind==Takeaway)u.service=random%2?Roast:Noodles;
    else u.service=Coffee;
   }
   bool shop=u.kind<=Bakery;
   u.gap=min(u.w-.12f,shop?clamp(u.w*.49f,1.45f,3.4f):1.23f);
   if(use==Hotel&&!level&&!u.mapped&&(u.kind==Reception||u.kind==Lounge))
    u.gap=min(u.w-.24f,clamp(u.w*.718f,1.23f,4.59f));
   u.gap=max(.55f,u.gap);
   if(u.open)continue;
   if(u.kind==Elevator||u.kind==Stairs||u.privateRoom)u.gap=0;
   for(int j=0;j<int(u.p.size());j++){
    vec3 a=u.p[j],b=u.p[(j+1)%u.p.size()];
    if(j==u.front&&u.gap>0){
     if(dist(a,u.door)>u.gap*.5f)wall(a,u.door+u.r*u.gap*.5f,i,true);
     if(dist(b,u.door)>u.gap*.5f)wall(u.door-u.r*u.gap*.5f,b,i,true);
    }else wall(a,b,i,u.privateRoom&&j==u.front);
   }
  }
 }
 bool install(const Unit&u,int type,vec3 pos,vec3 axis,float width,float depth,u32 slot){
  if(width<.28f||depth<.22f)return false;
  Solid box{pos,axis,width*.5f,depth*.5f};
  vec3 dir=out(axis);
  if(u.service==Guest&&u.kind==Bed)
   for(auto&v:units)if(v.ensuite&&v.suite==u.number&&insidePoly(v.p,pos))return false;
  if(u.ensuite){
   if(box.hits(u.local(0,.52f),.294f)||box.hits(u.door,.388f))return false;
  }else if(!u.open&&box.hits(u.local(0,.41f),.597f))return false;
  for(float x:{-box.w,box.w})for(float z:{-box.d,box.d}){
   vec3 q=pos+axis*x+dir*z;
   if(!insidePoly(u.p,q)||(u.open&&reserved(q,.34f)))return false;
  }
  // Separating axes catch long shelves crossing angled party walls, even
  // when both ends of a narrow partition fall between the sample points.
  vec3 ext=abs(axis)*box.w+abs(dir)*box.d;
  auto a=cell(pos-ext),b=cell(pos+ext);
  for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++){
   auto it=grid.find({x,z});if(it==grid.end())continue;
   for(int index:it->second){
    auto&s=solids[index];
    vec3 other=out(s.r),v=s.p-pos;
    float c=abs(dot(axis,s.r)),sn=abs(dot(axis,other));
    if(abs(dot(axis,v))<box.w+s.w*c+s.d*sn+.08f&&abs(dot(dir,v))<box.d+s.w*sn+s.d*c+.08f&&
       abs(dot(s.r,v))<s.w+box.w*c+box.d*sn+.08f&&abs(dot(other,v))<s.d+box.w*sn+box.d*c+.08f)return false;
   }
  }
  for(auto&c:cuts)if(box.hits(c.p,.88f))return false;
  props.push_back({pos,axis,width,depth,type,u.kind,pick(u.id,slot),u.id,u.service});
  add(pos,axis,width,depth);return true;
 }
 // A surveyed door can be far off centre, with only a sliver of usable
 // width in its symmetric bay. Continue the fit-out along the actual walls.
 void returns(const Unit&u){
  if(!u.mapped||u.kind>Bakery||specialist(u.service)||u.p.size()<3||area(u.p)<8)return;
  int placed=0;
  bool cafe=u.kind==Cafe||u.kind==Takeaway;
  for(int j=0;j<int(u.p.size())&&placed<16;j++){
   if(j==u.front)continue;
   vec3 a=u.p[j],b=u.p[(j+1)%u.p.size()];
   float w=dist(a,b);if(w<1.46f)continue;
   vec3 axis=unit(b-a),dir=out(axis);
   int bays=clamp(int(round(w/2.39f)),1,16);
   float step=w/bays;
   for(int i=0;i<bays&&placed<16;i++){
    vec3 pt=a+axis*(step*(i+.5f));
    u32 slot=600+j*20+i;
    int type=cafe?Booth:u.kind==Bakery?PastryCase:u.kind==Fashion?Rack:Shelf;
    float depth=cafe?1.091f:.537f;
    float width=cafe?1.754f:min(step-.322f,2.38f);
    if(cafe&&step<1.92f)continue;
    vec3 pos=pt+dir*(.194f+depth*.5f);
    if(!free(pos+dir*(depth*.5f+.54f),.38f)||!insidePoly(u.p,pos+dir*(depth*.5f+.54f)))continue;
    if(install(u,type,pos,axis,width,depth,slot))placed++;
   }
  }
 }
 void furnish(const Unit&u){
  const float a=u.w*.5f,b=u.d;
  if(a<.61f||b<1.16f||u.kind==Elevator||u.kind==Stairs)return;
  // Positions and clearances are measured from the front door. Test the
  // footprint, not just its centre, before putting furniture in a mapped unit.
  auto put=[&](int type,float x,float depth,float width,float dep,int turn,u32 slot){
   vec3 axis=turn==0?u.r:turn==1?u.n:turn==2?-u.r:-u.n;
   float xw=(turn%2?dep:width)*.5f,zd=(turn%2?width:dep)*.5f;
   if(!u.ensuite&&depth-zd<.92f&&abs(x)-xw<.65f)return false;
   return install(u,type,u.local(x,depth),axis,width,dep,slot);
  };
  float side=u.bathSide?u.bathSide:pick(u.id,7)%2?1.f:-1.f;
  int turn=side>0?1:3;
  float back=min(3.2f,u.w-.53f);
  if(specialist(u.service)){
   bool bank=u.service==Branch,books=u.service==Bookshop,laundry=u.service==Laundry;
   if(bank){
    if(b>3.74f&&a>1.49f){
     put(ReceptionDesk,0,b-1.566f,min(2.518f,back),.711f,0,221);
     put(Screen,0,b-.318f,min(1.68f,back),.248f,0,222);
     put(CashMachine,side*(a-.551f),1.236f,1.128f,.748f,turn,223);
     put(GuestChair,-side*(a-.619f),1.233f,.634f,.681f,4-turn,224);
    }else put(CashMachine,0,b-.557f,min(1.207f,back),.729f,0,225);
   }else{
    int wallFit=books?Books:laundry?WasherDryer:SalonChair;
    float depth=books?.413f:laundry?.768f:1.518f;
    float offset=.184f+depth*.5f;
    if(books||laundry)put(wallFit,0,b-offset,back,depth,0,231);
    else if(b>2.65f)put(Counter,0,b-.812f,min(back,1.732f),.561f,0,232);
    float width=books?2.034f:laundry?1.574f:1.241f;
    int rows=clamp(int((b-1.022f)/(width+.203f)),0,5);
    for(int s:{-1,1})for(int row=0;row<rows;row++){
     float z=.384f+width*.5f+row*(width+.203f);
     if(laundry&&s==side&&row==0)put(Rack,s*(a-.527f),z,width,.526f,s>0?1:3,233);
     else put(wallFit,s*(a-offset),z,width,depth,s>0?1:3,241+row*4+s);
    }
    if(books&&b>4.18f)put(Counter,0,b-2.021f,min(back,1.867f),.561f,0,269);
    if(books&&b>6.682f&&u.w>4.7f)put(Display,0,1.976f,1.486f,.925f,1,270);
   }
  }else if(u.kind<=Bakery){
   bool dining=meals(u.kind);
   if(b>2.65f){
    if(!put(Shelf,0,b-.41f,back,.45f,0,1)&&back>1.59f)
     put(Shelf,0,b-.65f,back*.705f,.46f,0,5);
    float counter=b-min(2.05f,b*.49f);
    if(!put(Counter,0,counter,min(2.45f,back),.65f,0,2))
     put(Counter,0,counter,min(1.34f,back*.73f),.52f,0,3);
   }else if(!put(Counter,0,b-.55f,back,.6f,0,3)&&b>1.407f)
    put(Counter,0,b-.366f,min(back,1.52f),.374f,0,4);
   if(a>1.8f&&b>2.9f)for(int s:{-1,1}){
    float size=min(2.48f,b-.82f);
    if(dining&&a>2.25f&&b>4){
     for(int j=0;j<min(4,int((b-1.416f)/2.18f));j++){
      bool casework=u.kind==Bakery&&(s==side||j==0);
      bool booth=!casework&&(u.service==Noodles||pick(u.id,128+s)%3!=0);
      int type=casework?PastryCase:booth?Booth:Table;
      float offset=casework?.598f:booth?.829f:1.04f;
      put(type,(a-offset)*s,1.48f+j*2.18f,1.832f,casework?.746f:1.18f,s>0?1:3,81+s+4*j);
     }
    }else{
     put(u.kind==Fashion?Rack:Shelf,(a-.53f)*s,size*.5f+.45f,size,.58f,s>0?1:3,20+s);
     if(b>6.2f)put(Shelf,(a-.5f)*s,4.35f,2.1f,.56f,s>0?1:3,55+s);
    }
    if(a>3.1f&&!dining)put(Display,1.59f*s,1.27f,1.05f,.75f,0,46+s);
   }
   if(u.kind==Takeaway&&b<4.2f&&a>.85f)
    put(Screen,0,b-.28f,back,.231f,0,112);
   if(a>2.2f&&b>3.4f)put(Plant,side*(a-.5f),b-.61f,.5f,.5f,0,45);
   if(u.mapped&&a>3.8f&&b>6.48f){
    for(int row=0;row<min(3,int((b-3.68f)/2.42f));row++)
     for(int s:{-1,1})put(dining?Table:Display,s*1.781f,2.261f+row*2.42f,1.817f,1.045f,s>0?1:3,181+4*row+s);
   }
  }else if(u.kind==Work||u.kind==Class||u.kind==Clinic){
   put(u.kind==Class?Screen:Books,0,b-.39f,back,.42f,0,8);
   bool privateOffice=u.kind==Work&&u.w>4.41f&&b>4.94f&&u.number>1&&pick(u.id,913)%4==0;
   if(privateOffice){
    // A quieter interview or manager's office with two visitor chairs.
    put(Desk,0,b-1.833f,min(2.137f,back),1.494f,2,91);
    for(int s:{-1,1})put(GuestChair,s*.608f,b-3.308f,.611f,.653f,2,94+s);
    put(Cabinet,side*(a-.497f),b*.47f,min(1.86f,b*.483f),.563f,turn,96);
    put(Plant,-side*(a-.598f),b-.661f,.643f,.643f,0,97);
    put(Copier,-side*(a-.749f),1.115f,.767f,.732f,4-turn,98);
    return;
   }
   if(u.kind==Clinic&&u.w>3.78f&&b>3.81f){
    put(Desk,side*(a-1.251f),b-1.788f,1.576f,1.445f,2,91);
    put(GuestChair,side*(a-1.156f),b-3.046f,.586f,.652f,2,94);
    put(ExamCouch,-side*(a-.748f),b*.469f,1.957f,.896f,4-turn,95);
    put(Cabinet,side*(a-.487f),1.15f,1.357f,.549f,turn,96);
    return;
   }
   int rows=max(1,int((b-.68f)/1.95f));
   int count=max(1,int((u.w-.4f)/2.f));
   float width=min(1.7f,(u.w-.5f)/count-.16f);
   for(int j=0;j<min(4,rows);j++)for(int i=0;i<min(5,count);i++){
    float x=((i+.5f)/count-.5f)*(u.w-.4f);
    float z=b-.78f-1.94f*(j+.5f);
    if(z<1.2f)continue;
    put(u.kind==Class?SchoolDesk:Desk,x,z,width,1.47f,u.kind==Class?0:(j%2?2:0),100+10*j+i);
   }
   if(b>3)put(Plant,side*(a-.5f),.65f,.52f,.52f,0,9);
   if(u.kind==Work&&b>4){
    put(Copier,-side*(a-.646f),.78f,.774f,.724f,4-turn,11);
    if(u.w>4.72f)put(Cabinet,side*(a-.643f),b-.482f,.864f,.494f,0,15);
   }
  }else if(u.kind==Meeting){
   put(Screen,0,b-.28f,back,.23f,0,12);
   put(Conference,0,b*.53f,min(4.f,b-1.48f),min(2.36f,u.w-.73f),1,13);
   put(Plant,side*(a-.48f),b-.64f,.52f,.52f,0,14);
   if(a>2.219f)put(Cabinet,-side*(a-.519f),b*.61f,min(2.07f,b-.985f),.59f,4-turn,16);
  }else if(u.studio){
   // Sleep across the short end of a shallow bay. Deeper flats can fit
   // a window bed and a separate galley along the opposite party wall.
   float size=clamp(u.w*.314f,.952f,1.486f);
   bool longBed=b>3.34f&&put(Bedstead,-side*(a-.214f-size*.5f),b-1.223f,size,2.07f,0,131);
   if(!longBed&&u.w>2.42f&&b>2.38f)
    put(Bedstead,side*(a-1.222f),b-.734f,1.021f,2.07f,turn,132);
   float run=min(2.435f,b-(longBed?.714f:1.824f));
   bool galley=run>1.514f&&put(Kitchenette,side*(a-.521f),.267f+run*.5f,run,.674f,turn,134);
   if(!galley&&u.w>3.38f)
    put(Pantry,side*(a-.493f),1.04f,1.437f,.582f,turn,135);
   if(longBed){
    if(b>4.55f)put(Wardrobe,-side*(a-.494f),1.128f,1.588f,.602f,4-turn,136);
    else put(Sideboard,-side*(a-.409f),.801f,.846f,.432f,4-turn,137);
    if(b>4.424f)put(Fridge,side*(a-.56f),b-.611f,.762f,.722f,0,138);
    if(b>5.625f)put(Dresser,side*(a-.443f),b-1.985f,1.432f,.519f,turn,139);
    if(u.w>4.283f)put(Television,side*.267f,b-.421f,1.18f,.45f,0,140);
   }
  }else if(u.kind==Living||u.kind==Lounge){
   bool kitchenette=u.suite&&u.w>3.52f&&b>4.023f;
   if(kitchenette)for(auto&v:units)if(v.suite==u.suite&&v.kind==Kitchen){kitchenette=false;break;}
   float width=min(2.54f,b-(u.suite?3.103f:.64f));
   float centre=u.suite?b*.5f+.416f:b*.5f;
   put(Sofa,side*(a-.64f),centre,width,.91f,turn,20);
   put(Television,-side*(a-.42f),centre,min(2.22f,width),.49f,4-turn,21);
   if(a>1.6f)put(Island,side*.18f,centre,min(1.23f,width),.54f,turn,22);
   if(kitchenette)put(Kitchenette,0,b-.54f,min(2.37f,u.w-1.42f),.68f,0,23);
   else put(Cabinet,0,b-.43f,min(1.78f,u.w-1.62f),.52f,0,24);
   put(Plant,side*(a-.51f),b-.51f,.48f,.48f,0,25);
   if(!u.suite&&u.kind==Living&&a>1.59f&&b>3.8f)put(Sideboard,-side*(a-.384f),.75f,.898f,.412f,4-turn,27);
   if(u.kind==Lounge&&use==Office){
    put(Fridge,-side*(a-.598f),b-.604f,.768f,.738f,0,28);
    put(Pantry,side*(a-.483f),1.061f,1.519f,.567f,turn,29);
   }
   if(u.open&&b>6.15f)put(Table,0,1.52f,1.82f,1.15f,0,26);
  }else if(u.kind==Bed){
   float width=min(1.87f,u.w-1.15f);
   bool twin=use==Hotel&&u.w>5.09f&&pick(u.id,941)%3==1;
   bool placed=false;
   if(twin){
    for(int s:{-1,1})if(put(Bedstead,s*.986f,b-1.22f,1.263f,2.07f,0,31+s))placed=true;
    if(placed)put(Cabinet,0,b-.51f,.539f,.56f,0,35);
   }else if(width>.91f&&put(Bedstead,0,b-1.22f,width,2.07f,0,30)){
    placed=true;
    for(int s:{-1,1})put(Cabinet,s*(width*.5f+.38f),b-.51f,.54f,.56f,0,33+s);
   }
   if(!placed){
    // Crosswise singles in a shallow guest room. If the centre of the
    // back wall is a connecting door, keep its approach open on one side.
    for(float s:{side,-side}){
     float size=clamp(b-1.273f,.846f,1.31f);
     int orientation=s>0?1:3;
     float x=s*(a-1.211f),depth=b-.171f-size*.5f;
     if(put(Bedstead,x,depth,size,2.062f,orientation,145)){
      put(Cabinet,-s*(a-.463f),b-.479f,.528f,.532f,0,146);
      placed=true;break;
     }
     if(put(Bedstead,s*(a-.716f),b-1.204f,1.066f,2.06f,0,147)){
      put(Cabinet,s*(a-1.694f),b-.472f,.536f,.526f,0,148);
      placed=true;break;
     }
    }
    if(!placed&&u.open)for(size_t j=0;j<u.p.size();j++){
     vec3 a=u.p[j],b=u.p[(j+1)%u.p.size()];
     if(dist(a,b)<2.57f)continue;
     vec3 axis=unit(b-a),dir=out(axis);
     if(install(u,Bedstead,(a+b)*.5f+dir*.729f,dir,1.082f,2.063f,149)){placed=true;break;}
    }
   }
   if(!placed)return;
   if(b>3.62f&&a>1.47f){
    bool wardrobe=put(Wardrobe,-side*(a-.468f),1.257f,1.826f,.591f,4-turn,31);
    if(!wardrobe&&use!=Hotel)put(Wardrobe,side*(a-.468f),1.257f,1.826f,.591f,turn,32);
    if(use==Hotel){
     put(Dresser,side*(a-.437f),1.627f,1.569f,.537f,turn,37);
     if(!twin)put(Luggage,side*.091f,b-2.728f,min(1.45f,width),.552f,0,41);
     else put(Luggage,side*(a-.454f),b-1.369f,1.253f,.511f,turn,41);
    }
    else if(!put(Desk,side*(a-.913f),1.821f,1.536f,1.43f,turn,37))
     put(Dresser,side*(a-.437f),1.482f,1.411f,.537f,turn,39);
   }
   put(Plant,-side*(a-.53f),.61f,.48f,.48f,0,38);
  }else if(u.kind==Kitchen){
   put(Kitchenette,0,b-.55f,back,.72f,0,40);
   if(b>2.91f&&a>1.21f){
    put(Fridge,-side*(a-.543f),b-1.498f,.765f,.723f,4-turn,41);
    put(Pantry,-side*(a-.465f),b-2.793f,1.518f,.582f,4-turn,42);
    if(!put(Table,side*(a-.902f),b*.537f,1.824f,1.285f,turn,43))
     put(Sideboard,side*(a-.407f),b*.554f,1.218f,.421f,turn,44);
   }
  }else if(u.ensuite){
   // Let smaller rooms trade a few centimetres of shower tray for knee
   // room. The centre of the sliding doorway must remain walkable.
   float sw=min(.876f,a-.354f),sd=min(.871f,b-1.035f);
   float wc=min(.725f,a-.409f);
   put(Shower,a-.151f-sw*.5f,b-.151f-sd*.5f,sw,sd,0,40);
   put(WC,-a+.151f+wc*.5f,b-.532f,wc,.762f,0,41);
   float width=min(.718f,u.w-sw-wc-.498f);
   if(width<.456f||!put(Vanity,(wc-sw)*.5f,b-.373f,width,.431f,0,42))
    install(u,Vanity,u.local(-a+.311f,.374f),-u.n,.443f,.316f,42);
  }else if(u.kind==Washroom){
   float run=min(1.82f,back);
   put(Vanity,a>1.62f?-side*(a-.211f-run*.5f):0,b-.55f,run,.72f,0,40);
   if(!put(Shower,side*(a-.772f),b-.818f,1.168f,1.286f,0,41))
    put(Shower,side*(a-.751f),b-1.768f,1.068f,1.147f,turn,44);
   if(b>2.59f){
    put(WC,-side*(a-.572f),b-1.627f,.826f,.797f,4-turn,43);
    put(Machine,side*(a-.59f),1.186f,.86f,.76f,turn,42);
   }
  }else if(u.kind==Reception){
   put(ReceptionDesk,0,b*.59f,back,.78f,0,50);
   put(Screen,0,b-.31f,min(1.84f,back),.28f,0,51);
   for(int s:{1,-1})put(Plant,s*(a-.6f),b-.73f,.6f,.6f,0,54+s);
   if(b>4.49f&&a>2.43f){
    put(Sofa,side*(a-.67f),1.524f,2.129f,.892f,turn,56);
    if(use==Hotel)put(BellCart,-side*(a-.584f),1.331f,1.158f,.701f,4-turn,57);
    else put(Cabinet,-side*(a-.459f),1.543f,1.889f,.526f,4-turn,57);
   }
  }else{
   put(u.kind==Library?Books:Crates,0,b-.69f,back,.91f,0,61);
   for(int s:{-1,1})if(b>3.2f)put(u.kind==Library?Books:Crates,s*(a-.67f),b*.4f,b*.64f,.79f,s>0?1:3,65+s);
  }
 }
 void windowSeats(){
  if(use!=Office&&use!=Hotel&&use!=Medical&&use!=School)return;
  for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];
   float width=dist(a,b);if(width<7.6f)continue;
   vec3 axis=unit(b-a),dir=out(axis);
   int bays=clamp(int(width/8.4f),1,19);
   for(int k=0;k<bays;k++){
    u32 key=pick(id,32940+j*32+k);
    vec3 q=mix(a,b,(k+.5f)/bays)+dir*.548f;
    if(inRoom(q)||reserved(q,1.08f))continue;
    bool ok=true;
    for(float side:{-1.f,0.f,1.f}){
     vec3 c=q+axis*(side*1.014f);
     if(!free(c,.426f)||!free(c+dir*1.01f,.723f))ok=false;
    }
    for(vec3 pt:openings)if(dist(pt,q)<2.78f)ok=false;
    for(auto&u:units)if(dist(u.door,q)<2.86f)ok=false;
    if(!ok)continue;
    int type=key%3?Seat:Plant;
    float span=type==Seat?1.982f:.732f;
    props.push_back({q,axis,span,.693f,type,Lounge,key});
    add(q,axis,span,.693f);
   }
  }
 }
 // Keep benches, planted islands and food-court seating off mapped public
 // paths. Leave an extra clear aisle on all sides of freestanding objects.
 void commons(){
  if((use!=Mall&&use!=Office&&use!=Hotel)||w*d<165)return;
  int food=0;for(auto&u:units)if(u.kind==Takeaway)food++;
  bool court=food>=9;
  float step=court?3.42f:6.4f;
  step=max(step,sqrt(w*d/1200.f));
  int nx=int(w/step),nz=int(d/step);
  for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){
   vec3 c=origin+r*(step*(i-(nx-1)*.5f))+n*(step*(j-(nz-1)*.5f));
   u32 key=pick(id,30000+u32(j*nx+i));
   if((!court&&key%3==0)||!free(c,.51f)||inRoom(c))continue;
   if(!court&&reserved(c,1.3f))continue;
   // Large mapped dining halls may contain tables. Keep the centre lines,
   // entrances and approaches to all vertical circulation free.
   if(court){
    bool path=false;
    for(auto&line:walks)if(line.hits(c,1.323f))path=true;
    for(auto q:lifts)if(dist(c,q)<2.57f)path=true;
    for(auto q:openings)if(dist(c,q)<2.35f)path=true;
    if(path)continue;
   }
   bool clear=true;
   for(int k=0;k<16;k++){
    vec3 dir=forward(k*PI/8);
    if(collision(c+dir*1.65f,.52f)||collision(c+dir*.82f,.52f)){clear=false;break;}
   }
   if(!clear)continue;
   int type=court?(key%9?Table:Seat):key%5==1?Plant:Seat;
   float width=type==Plant?.71f:1.88f,depth=type==Table?1.19f:type==Plant?.71f:.79f;
   props.push_back({c,r,width,depth,type,Cafe,key});add(c,r,width,depth);
  }
 }
 void salvage(const Unit&u){
  // Irregular kiosks often have a narrow frontage wider at the back. A
  // compact wall counter beats a full-size fitting intersecting the jamb.
  if(u.kind==Stairs||u.kind==Elevator)return;
  vec3 c=mean(u.p);
  for(int j=0;j<int(u.p.size());j++){
   vec3 a=u.p[j],b=u.p[(j+1)%u.p.size()];
   if(j==u.front||dist(a,b)<1.17f)continue;
   vec3 axis=unit(b-a),pos=(a+b)*.5f+out(axis)*.411f;
   if(!insidePoly(u.p,pos)||dist(pos,u.door)<1.18f||collision(pos,.271f)||(u.open&&reserved(pos,.55f)))continue;
   float width=min(1.48f,dist(a,b)-.399f);
   bool clear=true;
   for(float s:{1.f,-1.f})if(collision(pos+axis*(width*.5f*s),.253f))clear=false;
   for(auto&gap:cuts)if(dist(gap.p,pos)<1.34f)clear=false;
   if(!clear)continue;
   props.push_back({pos,axis,width,.424f,u.kind<=Bakery?Counter:Cabinet,u.kind,pick(u.id,184),u.id,u.service});
   add(pos,axis,width,.424f);return;
  }
  if(u.open&&insidePoly(shell,c)&&!collision(c,.51f)&&!reserved(c,.55f)&&w>2.5f&&d>2.45f){
   props.push_back({c,r,.426f,.426f,Plant,u.kind,pick(u.id,186)});
   add(c,r,.426f,.426f);
  }
 }
 bool inRoom(vec3 p)const{
  for(const auto&u:units)if(!u.open&&insidePoly(u.p,p))return true;
  return false;
 }
 float sight(vec3 p,vec3 dir,float limit)const{
  float l=.25f;for(;l<limit;l+=.45f)if(!free(p+dir*l,.2f))break;
  return l;
 }
 vec3 look(Gate g)const{
  vec3 best=g.n;float score=-1;
  for(float a:{0.f,.37f,-.37f,.8f,-.8f,1.25f,-1.25f,1.57f,-1.57f}){
   vec3 dir=forward(yawOf(g.n)+a);
   float value=sight(g.spawn(),dir,14)-abs(a)*1.12f;
   if(value>score){best=dir;score=value;}
  }
  return best;
 }
 // Rasterize the obstructions in the dominant floor frame. A floor only
 // holds this compact scratch grid while checking entry connectivity or
 // finding a requested route. The walker always collides with exact OBBs.
 struct Grid{
  int nx,nz;
  float step;
  vec3 start,r,n;
  vector<int> cells,sizes;
  // Bits mark the positive horizontal and vertical edges of each cell.
  // On large sites a whole partition can fit between adjacent samples.
  vector<u8> barriers;
  bool linked(int a,int b)const{
   return barriers.empty()||!(barriers[min(a,b)]&(abs(a-b)==1?1:2));
  }
  int largest=0;
  explicit Grid(const Plan&p){
   r=p.r;n=p.n;
   // Compact hotel vestibules need two or more samples across the short
   // return from the doorway. Keep the same memory cap for big footprints.
   // Allow finer sampling at large surveyed malls. Narrow shop doors can
   // otherwise disappear between rows of a 700 m podium's route grid.
   float cap=p.mapped?1450000.f:440000.f;
   step=max(p.use==Hotel&&p.level>0?.171f:.298f,max(max(p.w,p.d)/3150.f,sqrt(p.w*p.d/cap)));
   nx=int(ceil(p.w/step))+7;nz=int(ceil(p.d/step))+7;
   start=p.origin-r*(step*(nx-1)*.5f)-n*(step*(nz-1)*.5f);
   cells.resize(size_t(nx)*nz);
   if(step>.34f)barriers.resize(cells.size());
   // Scanline crossings retain voids and concavities at very low cost.
   vector<float> xs;
   for(int j=0;j<nz;j++){
    xs.clear();float z=j*step;
    for(size_t k=0;k<p.shell.size();k++){
     vec3 a=p.shell[k]-start,b=p.shell[(k+1)%p.shell.size()]-start;
     float za=dot(a,n),zb=dot(b,n);
     if((za>z)!=(zb>z))xs.push_back(dot(mix(a,b,(z-za)/(zb-za)),r));
    }
    std::sort(xs.begin(),xs.end());
    for(size_t i=1;i<xs.size();i+=2)
     for(int x=max(1,int(ceil(xs[i-1]/step)));x<=min(nx-2,int(glm::floor(xs[i]/step)));x++)cells[j*nx+x]=-1;
   }
   for(auto&s:p.solids){
    float x=dot(s.p-start,r),z=dot(s.p-start,n),c=dot(s.r,r),sn=dot(s.r,n);
    float hw=s.w*abs(c)+s.d*abs(sn)+.28f,hd=s.d*abs(c)+s.w*abs(sn)+.28f;
    float ew=s.w+.242f,ed=s.d+.242f,half=step*.5f;
    float mx=ew*abs(c)+ed*abs(sn),mz=ed*abs(c)+ew*abs(sn);
    if(!barriers.empty()){hw=max(hw,mx);hd=max(hd,mz);}
    int x0=max(1,int((x-hw)/step)),x1=min(nx-2,int((x+hw)/step));
    int z0=max(1,int((z-hd)/step)),z1=min(nz-2,int((z+hd)/step));
    for(int j=z0;j<=z1;j++)for(int i=x0;i<=x1;i++){
     float a=i*step-x,b=j*step-z;
     if(abs(a*c+b*sn)<s.w+.264f&&abs(b*c-a*sn)<s.d+.264f)cells[j*nx+i]=0;
     if(barriers.empty())continue;
     // Segment against the expanded solid on all three separating axes.
     // Reuse the mask for component labelling, routes and live directions.
     if(abs(b)<mz&&abs((a+half)*c+b*sn)<ew+half*abs(c)&&
        abs(b*c-(a+half)*sn)<ed+half*abs(sn))barriers[j*nx+i]|=1;
     if(abs(a)<mx&&abs(a*c+(b+half)*sn)<ew+half*abs(sn)&&
        abs((b+half)*c-a*sn)<ed+half*abs(c))barriers[j*nx+i]|=2;
    }
   }
   vector<int>todo;sizes.push_back(0);
   for(int i=0;i<int(cells.size());i++)if(cells[i]<0){
    int label=sizes.size();todo.clear();todo.push_back(i);cells[i]=label;
    for(size_t k=0;k<todo.size();k++){
     int a=todo[k];
     for(int b:{a-1,a+1,a-nx,a+nx})if(cells[b]<0&&linked(a,b)){cells[b]=label;todo.push_back(b);}
    }
    sizes.push_back(int(todo.size()));if(sizes[label]>sizes[largest])largest=label;
   }
  }
  vec3 pos(int i)const{return start+r*(step*(i%nx))+n*(step*(i/nx));}
  int nearest(vec3 p)const{
   int x=int(round(dot(p-start,r)/step)),z=int(round(dot(p-start,n)/step));
   if(x<1||z<1||x>=nx-1||z>=nz-1)return 0;
   int k=z*nx+x;if(cells[k])return k;
   float best=1e5;int found=0;
   for(int j=z-1;j<=z+1;j++)for(int i=x-1;i<=x+1;i++){
    int t=j*nx+i;if(!cells[t])continue;
    float cost=len2(pos(t)-p);if(cost<best){best=cost;found=t;}
   }
   return found;
  }
  int component(vec3 p)const{return cells[nearest(p)];}
 };
 struct Passage{vec3 p,r;float width;};
 vector<Passage>cuts;
 void rebuild(){
  vector<Partition> kept;
  kept.swap(partitions);solids.clear();grid.clear();
  for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];
   add((a+b)*.5f,unit(b-a),dist(a,b),.16f);
  }
  for(const auto&s:kept){
   vec3 axis=unit(s.b-s.a);float len=dist(s.a,s.b),start=0;
   vector<pair<float,float>> spans;
   for(auto&c:cuts){
    if(abs(dot(axis,c.r))<.945f||abs(dot(out(axis),c.p-s.a))>.36f)continue;
    float t=dot(axis,c.p-s.a);
    if(t>=-c.width*.5f&&t<=len+c.width*.5f)spans.push_back({t-c.width*.5f,t+c.width*.5f});
   }
   std::sort(spans.begin(),spans.end());
   for(auto [lo,hi]:spans){
    if(lo>start+.032f)wall(s.a+axis*start,s.a+axis*lo,s.unit,s.front);
    start=max(start,hi);
   }
   if(start<len-.032f)wall(s.a+axis*start,s.b,s.unit,s.front);
  }
  for(auto&f:props)add(f.p,f.r,f.w,f.d);
 }
 void connect(const Grid&g){
  // If two viable areas are sealed from one another, infer the fewest
  // cross-doors. Prefer generated dividers over surveyed party walls.
  if(g.sizes.size()<3||units.size()<2)return;
  struct Link{float cost;int a,b;Passage gap;};
  vector<Link> options;
  for(auto&s:partitions){
   if(s.unit<0||s.front)continue;
   auto&u=units[s.unit];
   if(u.kind==Elevator||u.kind==Stairs)continue;
   float width=dist(s.a,s.b);if(width<1.38f)continue;
   int count=max(1,int((width-1.3f)/.56f));
   vec3 axis=unit(s.b-s.a),dir=out(axis);
   for(int j=0;j<count;j++){
    float t=(j+.5f)/count;
    vec3 c=s.a+axis*(.68f+t*(width-1.36f));
    int a=g.component(c+dir*.84f),b=g.component(c-dir*.84f);
    if(!a||!b||a==b||min(g.sizes[a],g.sizes[b])<10)continue;
    bool ok=true;
    for(float side:{1.f,-1.f})for(float offset:{-.21f,.21f})
     if(collision(c+dir*(side*.74f)+axis*offset,.26f))ok=false;
    if(ok)options.push_back({(u.mapped?10.f:0.f)+abs(t-.5f)+1.f/width,a,b,{c,axis,1.29f}});
   }
  }
  std::stable_sort(options.begin(),options.end(),[](auto&a,auto&b){return a.cost<b.cost;});
  vector<int>group(g.sizes.size());std::iota(group.begin(),group.end(),0);
  auto root=[&](int a){while(group[a]!=a)a=group[a];return a;};
  for(auto&link:options){
   int a=root(link.a),b=root(link.b);if(a==b)continue;
   group[b]=a;cuts.push_back(link.gap);
  }
  if(!cuts.empty())rebuild();
 }
 // Breadth-first walk through the clear cells. The same search can test
 // a furnished floor against its unfurnished footprint before committing it.
 vector<vec3> trace(const Grid&g,vec3 source,vec3 dest)const{
  int start=g.nearest(source),goal=g.nearest(dest);
  if(!start||!goal||g.cells[start]!=g.cells[goal])return {};
  vector<int> prev(g.cells.size(),-1),todo{start};prev[start]=start;
  for(size_t j=0;j<todo.size()&&prev[goal]<0;j++){
   int a=todo[j];
   for(int b:{a-1,a+1,a-g.nx,a+g.nx})if(g.cells[b]&&prev[b]<0&&g.linked(a,b)){
    prev[b]=a;todo.push_back(b);
   }
  }
  if(prev[goal]<0)return {};
  vector<vec3> route;
  for(int at=goal;;at=prev[at]){
   route.push_back(g.pos(at));if(at==start)break;
  }
  std::reverse(route.begin(),route.end());return route;
 }
 bool segment(vec3 a,vec3 b,float clearance=radius)const{
  int steps=max(1,int(ceil(dist(a,b)/.115f)));
  for(int j=0;j<=steps;j++)if(!free(mix(a,b,float(j)/steps),clearance))return false;
  return true;
 }
 Path routePoint(vec3 from,vec3 target,const string&title,const Grid&nav)const{
  Path path;
  auto raw=trace(nav,from,target);if(raw.empty())return path;
  raw.push_back(target);path.points.push_back(from);
  for(size_t j=0;j<raw.size();){
   vec3 a=path.points.back();
   size_t last=j;
   while(last+1<raw.size()&&last<j+26&&segment(a,raw[last+1]))last++;
   if(!segment(a,raw[last]))return {};
   path.length+=dist(a,raw[last]);
   path.points.push_back(raw[last]);j=last+1;
  }
  path.goal=title;
  return path;
 }
 Path route(vec3 from,bool toLift=false)const{
  const auto&gate=toLift?lift:exit;
  if(!gate.valid)return {};
  return routePoint(from,gate.spawn(),toLift?"Lift":"Street exit",Grid(*this));
 }
 void clearAisles(Grid&nav){
  // If a wall of stock bridges a narrow gap, find a short connection to
  // the public hall on the bare plan. Remove only objects along that route.
  vector<vec3> targets;
  for(auto&u:units)if(u.kind!=Stairs&&u.kind!=Elevator&&!u.open&&
    nav.component(u.local(0,.52f))!=nav.largest)targets.push_back(u.local(0,.52f));
  if(targets.empty()||!nav.largest)return;
  auto fitted=std::move(props);props.clear();rebuild();Grid bare(*this);
  vector<int> previous(nav.cells.size(),-1),todo;
  for(int i=0;i<int(nav.cells.size());i++)if(nav.cells[i]==nav.largest){previous[i]=i;todo.push_back(i);}
  for(size_t j=0;j<todo.size();j++){
   int a=todo[j];
   for(int b:{a-1,a+1,a-nav.nx,a+nav.nx})if(bare.cells[b]&&previous[b]<0&&bare.linked(a,b)){previous[b]=a;todo.push_back(b);}
  }
  vector<vec3> keep;
  for(vec3 q:targets){
   int i=bare.nearest(q);
   while(previous[i]>=0&&previous[i]!=i){keep.push_back(bare.pos(i));i=previous[i];}
  }
  for(auto&f:fitted){
   Solid box{f.p,f.r,f.w*.5f,f.d*.5f};bool intersects=false;
   for(vec3 q:keep)if(box.hits(q,.421f)){intersects=true;break;}
   if(!intersects){props.push_back(f);add(f.p,f.r,f.w,f.d);}
  }
  if(fitted.size()!=props.size())nav=Grid(*this);
 }
 // Some pinched tower wings have two back-to-back rows separated by less
 // than one person's width. A cross-door on a single wall cannot join them.
 // Follow the open footprint through these bottlenecks, then cut only the
 // intersected generated partitions. Never remove surveyed boundaries here.
 void throughRoute(){
  if(mapped||units.size()<2||w*d>25000)return;
  Grid g(*this);if(!g.largest)return;
  vector<vec3> targets;
  for(auto&u:units)if(!u.open&&g.component(u.local(0,.52f))!=g.largest)targets.push_back(u.local(0,.52f));
  if(targets.empty())return;
  auto fitted=std::move(solids);
  solids.clear();
  for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];
   solids.push_back({(a+b)*.5f,unit(b-a),dist(a,b)*.5f,.08f});
  }
  Grid empty(*this);solids=std::move(fitted);
  vector<int>previous(g.cells.size(),-1),todo;
  for(int j=0;j<int(g.cells.size());j++)if(g.cells[j]==g.largest){previous[j]=j;todo.push_back(j);}
  for(size_t j=0;j<todo.size();j++){
   int a=todo[j];
   for(int b:{a-1,a+1,a-g.nx,a+g.nx})if(empty.cells[b]&&previous[b]<0&&empty.linked(a,b)){previous[b]=a;todo.push_back(b);}
  }
  for(auto q:targets){
   int i=empty.nearest(q);
   while(previous[i]>=0&&previous[i]!=i){
    vec3 loc=g.pos(i);i=previous[i];
    for(auto&s:partitions)if(s.unit>=0){
     vec3 near=foot(loc,s.a,s.b);if(dist(near,loc)>.594f)continue;
     vec3 axis=unit(s.b-s.a);
     bool exists=false;
     for(auto&gap:cuts)if(dist(near,gap.p)<.48f&&abs(dot(axis,gap.r))>.97f){exists=true;break;}
     if(!exists)cuts.push_back({near,axis,1.56f});
    }
   }
  }
  rebuild();
 }
 void gates(vec3 hint,const Grid&nav){
  // The actual arrival side influences the lobby only. Furniture and units
  // are always keyed to the building and floor, never the player's direction.
  float best=1e9;
  for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];
   if(dist(a,b)<1.32f)continue;
   vec3 axis=unit(b-a),in=out(axis);
   int count=max(1,int(dist(a,b)/1.48f));
   for(int i=0;i<count;i++){
    Gate g{mix(a,b,(i+.5f)/count),in,true};
    vec3 q=g.spawn();
    float score=dist(hint,q);
    if(score>best+16||!free(q,.46f)||collision(g.p+in*.48f,.32f))continue;
    if(inRoom(q))score+=14;
    if(nav.component(q)!=nav.largest)score+=5000;
    for(vec3 p:openings)if(dist(p,g.p)<1.35f){score-=7;break;}
    score-=min(7.f,sight(q,in,7))*.79f;
    if(score<best){best=score;exit=g;}
   }
  }
  if(best>=5000)exit={};
  if(!exit.valid){
   // Concave structures with short perimeter edges, or a wholly mapped
   // floor, can still land in the aisle in front of an actual unit.
   for(auto&u:units){
    Gate g{u.door,u.n,true,false};
    if(nav.component(g.spawn())==nav.largest&&free(g.spawn(),.35f)&&dist(g.p,hint)<best){best=dist(g.p,hint);exit=g;}
   }
  }
  if(!exit.valid&&nav.largest){
   for(int j=0;j<int(nav.cells.size());j++)if(nav.cells[j]==nav.largest){
    vec3 q=nav.pos(j);if(free(q)){exit={q,n,true,false,false,0};break;}
   }
  }
  if(!exit.valid){
   for(float step:{1.f,.25f})for(float x=-w*.5f+step*.5f;x<w*.5f&&!exit.valid;x+=step)
    for(float z=-d*.5f+step*.5f;z<d*.5f;z+=step){
     vec3 q=origin+r*x+n*z;
     if(free(q)){exit={q,n,true,false,false,0};break;}
    }
  }
  if(!multi||!exit.valid)return;
  best=1e9;
  int component=nav.component(exit.spawn());
  auto reachable=[&](Gate g){
   vec3 q=g.spawn();
   return nav.component(q)==component&&dist(q,exit.spawn())>2.8f&&free(q,.35f)&&
          !inRoom(q)&&segment(q,g.button(),.105f);
  };
  auto consider=[&](Gate g,float cost){
   if(!reachable(g))return;
   float score=cost+dist(g.p,exit.p)-min(6.f,sight(g.spawn(),g.n,6))*.3f;
   if(score<best){best=score;lift=g;}
  };
  // An IMDF lift or stair point is a location, not a closed shaft wall.
  // Choose a clear, connected landing on the public side, keep that anchor
  // intact and give it a suspended sign rather than an impassable fake door.
  for(Gate g:connectors){
   if(!g.wall){
    float score=-1;
    for(vec3 dir:{n,-n,r,-r,unit(r+n),unit(r-n),unit(n-r),unit(-n-r)}){
     Gate candidate=g;candidate.n=dir;
     if(!reachable(candidate))continue;
     float value=sight(candidate.spawn(),dir,7);
     if(value>score){g=candidate;score=value;}
    }
    if(score<0)continue;
   }else if(!reachable(g))continue;
   if(!g.stairs)consider(g,g.wall?-80.f:-54.f);
   landings.push_back(g);
  }
  // Where a real, reachable lift is recorded, keep it as the primary
  // transfer even if the nearest external wall is several shops closer.
  if(!lift.valid)for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];int count=int(dist(a,b)/1.84f);
   if(!count)continue;
   vec3 in=out(unit(b-a));
   for(int i=0;i<count;i++){
    vec3 p=mix(a,b,(i+.5f)/count);
    if(!collision(p+in*.49f,.31f))consider({p,in,true},0);
   }
  }
  // The wide, coarse wall samples can miss a narrow corridor at an
  // uneven number of bays. Retry along the perimeter before using a
  // partition, then a point landing in a clear aisle as a last resort.
  if(!lift.valid)for(size_t j=0;j<shell.size();j++){
   vec3 a=shell[j],b=shell[(j+1)%shell.size()];
   float width=dist(a,b);if(width<1.53f)continue;
   vec3 axis=unit(b-a),dir=out(axis);
   for(float t=.756f;t<width-.731f;t+=.27f){
    vec3 pt=a+axis*t;
    if(!collision(pt+dir*.49f,.31f))consider({pt,dir,true},0);
   }
  }
  if(!lift.valid)for(auto&s:partitions)if(!s.front&&s.unit>=0&&dist(s.a,s.b)>2.1f){
   vec3 in=out(unit(s.a-s.b));
   consider({(s.a+s.b)*.5f,in,true},0);
  }
  if(!lift.valid&&component&&nav.cells.size()<45000){
   vec3 threshold=exit.spawn();
   float best=-1;
   for(size_t j=0;j<nav.cells.size();j++)if(nav.cells[j]==component){
    vec3 pt=nav.pos(int(j));
    float l=dist(pt,threshold);
    if(l<1.975f||l<best||!free(pt,.291f))continue;
    for(vec3 dir:{n,-n,r,-r}){
     Gate g{pt,dir,true,false};
     vec3 q=g.spawn();
     if(dist(q,exit.p)<1.932f||dist(q,threshold)<1.357f||
        !free(q,.285f)||nav.component(q)!=component||!segment(pt,q))continue;
     float score=l-((inRoom(q)||inRoom(pt))?1.82f:0);
     if(score>best){best=score;lift=g;}
    }
   }
   // A narrow walk-up may have no full metre in front of a second
   // doorway. Place a flush landing at a usable point in the same aisle,
   // outside the interaction range of the exit. Never put a sign through
   // a wall or out beyond the footprint to manufacture a second stop.
   if(!lift.valid){
    float reach=1.83f;
    for(size_t j=0;j<nav.cells.size();j++)if(nav.cells[j]==component){
     vec3 q=nav.pos(int(j));
     float d=dist(q,exit.p);
     if(d<reach||dist(q,threshold)<1.07f||!free(q,.27f))continue;
     reach=d;lift={q,unit(threshold-q),true,false,false,0};
    }
   }
  }
  if(lift.valid){
   bool known=false;
   for(auto&g:landings)if(dist(g.p,lift.p)<.025f&&!g.stairs)known=true;
   if(!known)landings.push_back(lift);
  }
 }
 // Several short facets can form a single shop back. The widest suitable
 // span facing the door gets the nameplate, even as detail cells stream in.
 void nameplates(){
  if(use!=Mall&&use!=Store&&use!=Hotel&&use!=Medical)return;
  vector<int> selected(units.size(),-1);
  vector<float> scores(units.size(),0);
  for(int i=0;i<int(partitions.size());i++){
   auto&s=partitions[i];
   if(s.front||s.unit<0)continue;
   auto&u=units[s.unit];
   float width=dist(s.a,s.b);
   if(u.kind>Bakery||width<1.94f)continue;
   float alignment=dot(out(unit(s.b-s.a)),u.n);
   if(alignment<=.73f)continue;
   float d=dist(u.local(0,u.d),foot(u.local(0,u.d),s.a,s.b));
   float score=min(6.f,width)*alignment/(1+.276f*d);
   if(score>scores[s.unit]){scores[s.unit]=score;selected[s.unit]=i;}
  }
  for(int j:selected)if(j>=0)partitions[j].principal=true;
 }
 void build(const Feature&f,const Survey&s,int l,vec3 hint){
  *this=Plan();
  level=l;id=hash32(f.id^hash32(u32(l)));use=s.use;
  multi=s.high>s.low;
  if(!l&&(use==Home||use==Office)&&!f.shops.empty())use=f.shops.size()>1?Mall:Store;
  if(l>0&&use==Store)use=Home;
  float pitch=s.pitch(f);
  y=f.a+pitch*(l-s.first);h=clamp(pitch-.23f,2.61f,use==Home?3.15f:4.22f);
  shell=f.p;for(auto&p:shell)p.y=y;
  const vector<Feature> empty;
  auto it=s.observations.find(l-s.first);const auto&obs=it==s.observations.end()?empty:it->second;
  readMap(obs);bounds();
  for(size_t i=0;i<shell.size();i++){
   vec3 a=shell[i],b=shell[(i+1)%shell.size()];
   add((a+b)*.5f,unit(b-a),dist(a,b),.16f);
  }
  divide();assign(f,obs);
  // A mapped door can coincide with a second polygon's shared boundary.
  for(int j=0;j<mapped;j++){
   auto&u=units[j];
   if(u.gap>.65f&&collision(u.door,.22f))cuts.push_back({u.door,u.r,min(1.48f,u.gap)});
  }
  if(!cuts.empty())rebuild();
  if(units.size()>1)connect(Grid(*this));
  throughRoute();bathrooms();
  for(auto&u:units){
   auto count=props.size();furnish(u);
   if(props.size()==count&&use==Hotel&&u.kind==Bed&&!u.mapped&&!u.bathSide){
    // A pinched connecting bay may have no safe position for a bed.
    // A small guest lounge keeps the passage into the next wing clear.
    u.kind=Lounge;u.name=spaceName(Lounge);furnish(u);
   }
   if(props.size()==count)salvage(u);
   returns(u);
  }
  windowSeats();commons();
  Grid nav(*this);
  clearAisles(nav);
  gates(hint,nav);
  if(!exit.valid&&units.size()==1&&units.front().open&&!props.empty()){
   props.clear();rebuild();gates(hint,Grid(*this));
  }
  nameplates();
 }
};
} // namespace indoor
