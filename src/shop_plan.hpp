#pragma once
#include "facade.hpp"
#include "walkway.hpp"
#include <tuple>

// Street rooms live in the measured building, in metres. +x is right
// when viewed from the footway and +z is into the building. A slot keeps
// its exact fascia ID even where the corner must have a shallower shop.
namespace retail {
using StoreId=std::tuple<u32,int,u32>;
struct Lot {
 StoreId key{};
 int trade=Grocery;
 string name;
 SignColors colors{};
 vec3 p{},r=X,n=Z;
 float width=0,depth=0,ceiling=0,front=0,door=0,gap=0;
 float leftPier=0,rightPier=0; // local end returns, facing in from the street
 static constexpr float ramp=.65f;
 float left=0,right=0;  // Street y at each corner of the entrance sill.
 float height(float x,float z)const{
  float u=clamp(.5f+(x-door)/(gap+.158f),0.f,1.f);
  float v=clamp((z+ramp)/ramp,0.f,1.f);
  // Match the two triangles of the ramp, including a sloping pavement
  // meeting a level threshold. The diagonal runs from (0,0) to (1,1).
  return p.y+(1.f-max(u,v))*(left-p.y)+max(u-v,0.f)*(right-p.y);
 }
 bool measured=false,supermarket=false,seven=false,arcade=false,footwear=false;
 u32 id()const{return std::get<2>(key);}
 vec3 at(float x,float y,float z)const{return p+r*x+Y*y-n*z;}
 vec3 local(vec3 v)const{return {dot(v-p,r),v.y-p.y,dot(p-v,n)};}
 vec3 entry(float z)const{return at(door,0,z);}
 float span()const{return width+leftPier+rightPier;}
 vec3 frontage()const{return p+r*((rightPier-leftPier)*.5f);}
 void inset(float a,float b){
  leftPier+=a;rightPier+=b;width-=a+b;
  p+=r*((a-b)*.5f);
 }
 float head()const{return min(2.284f,front-.069f);}
 bool tech()const{return trade==Electronics||trade==Mobile;}
 bool boutique()const{return trade==Jewellery||trade==Watches||trade==Fashion;}
 int offer(int slot)const{
  // Coprime strides visit every card once before repeating. The front
  // windows and the first endcaps should never repeat a deal at eye level.
  return 55+int((hash32(id()+223)%11+slot*4)%11);
 }
 // A single panel needs a full pocket on its opening side. If the
 // storefront cannot take it, use opposed half-leaves on the same sill.
 int slide()const{
  if(!(tech()||boutique()||trade==Cafe||trade==Bakery))return 0;
  int sign=door>0?-1:1;
  return width*.5f-sign*door>=gap*1.5f+.149f?sign:0;
 }
 bool owns(vec3 v,float margin=0)const{
  auto q=local(v);
  return abs(q.x)<width*.5f+margin&&q.z>=-margin&&q.z<depth+margin&&q.y>-.39f&&q.y<ceiling+.05f;
 }
 // Limit the depth to the first intersection of a line segment with the
 // full-width strip. Testing only the four corners misses concave walls.
 void clip(vec3 a,vec3 b,float clearance=0){
  clipLocal(local(a),local(b),clearance);
 }
 void clipLocal(vec3 a,vec3 b,float clearance){
  float limit=width*.5f+clearance;
  if(a.x>b.x)std::swap(a,b);
  if(a.x>limit||b.x< -limit)return;
  float span=max(.00001f,b.x-a.x);
  float left=mix(a.z,b.z,clamp((-limit-a.x)/span,0.f,1.f));
  float right=mix(a.z,b.z,clamp((limit-a.x)/span,0.f,1.f));
  if(max(left,right)+clearance>.024f)depth=min(depth,min(left,right)-clearance-.045f);
 }
 void avoid(vec3 a,vec3 b,vec3 c,vec3 d){
  clip(a,b);clip(b,c);clip(c,d);clip(d,a);
 }
 void avoid(const Lot&other){
  if(depth<=0||!overlaps(other))return;
  // Nearly parallel returns can intersect in a very thin triangular
  // sliver. Use separating axes for the entire solid, including its front.
  float a=0,b=depth;
  for(int k=0;k<11;k++){
   depth=(a+b)*.5f;
   if(overlaps(other))b=depth;else a=depth;
  }
  depth=max(0.f,a-.018f);
 }
 bool overlaps(const Lot&other)const{
  auto half=width*.5f,reach=depth*.5f;
  auto c=at(0,0,reach);
  frontage::Reservation volume{c,r,half,reach,p.y,p.y+ceiling,true};
  return volume.overlaps(other.at(0,0,other.depth*.5f),other.r,other.width*.5f,other.depth*.5f,
                         other.p.y,other.p.y+other.ceiling);
 }
 // Sliding glass leaves must fit within the returns even when fully
 // retracted. Favour a straight aisle on the longer side of a corner shop.
 float preferredDoor()const{
  float offset=depth<4.4f?0.f:min(.87f,max(0.f,(width-3.04f)*.36f));
  return (id()&1u)?offset:-offset;
 }
 bool setDoor(float x){
  float span=min(width*.5f-abs(x)-.152f,clamp(width*.415f,1.08f,1.91f));
  if(span<1.01f)return false;
  door=x;gap=span;return true;
 }
};

// A name observed at the street can be in a broad or stale category.
// Keep its spelling and placement, and use the service sold there.
inline bool supermarket(const string&upper){
 for(auto word:{"SUPERMARKET","超級市場","超市","惠康","百佳","PARKNSHOP","PARK N SHOP","WELLCOME","MARKET PLACE"})
  if(upper.find(word)!=string::npos)return true;
 return false;
}
inline bool grocer(const string&upper){
 if(sevenEleven(upper)||supermarket(upper))return true;
 for(auto word:{"CIRCLE K","便利店"," MART","MINIMART","GROCERY","士多"})
  if(upper.find(word)!=string::npos)return true;
 return false;
}
inline bool retailTrade(int trade){
 return trade<=Bakery||trade==General||trade==Mobile||trade==Cafe||trade==Watches;
}

// Compute every side together so the allocation is independent of the
// viewer, tile streaming, and render quality. Reserve other tenants' first
// 1.8 m of display space before extending deeper into a block.
inline vector<Lot> allot(const Feature&f,const Architecture&t){
 vector<Lot> lots,allocated;
 if(t.house||f.id==macchina::block||f.sub==3||f.sub>=10||f.p.size()<3||!t.retail)return lots;
 vector<Edge> walls;
 walls.reserve(f.p.size());
 for(int i=0;i<int(f.p.size());i++)walls.emplace_back(f,i,t);
 Mesh unused;
 for(int i=0;i<int(walls.size());i++){
  const auto&e=walls[i];
  if(!e.shop||e.clipped)continue;
  auto row=run(f,i,e,t);
  std::set<string> names;
  for(auto&shop:f.shops)if(shop.edge==i)names.insert(readableLabel(shop.name));
  if(e.transferred)for(auto&shop:*e.transferred)names.insert(readableLabel(shop.name));
  for(auto&s:layout(f,i,row,t)){
   auto point=db.floorPoint(row.b+row.r*s.x,.132f);
   float height=min(5.08f,e.podium-point.y);
   if(height<2.88f||height+point.y>f.b+.01f||s.w<2.52f||s.w>12.5f||point.y<.91f)continue;
   if(frontage::transit().hit(point,row.r,s.w,-1.81f,.24f,height,true))continue;
   Lot shop;
   shop.key={f.id,i,s.id};shop.name=s.name;shop.measured=names.count(s.name);
   auto upper=upperAscii(s.name);
   shop.supermarket=supermarket(upper);shop.seven=sevenEleven(upper);
   shop.trade=grocer(upper)?Grocery:s.kind;
   auto has=[&](const char*word){return upper.find(word)!=string::npos;};
   shop.arcade=has("G1 CATCH")||has("CLAW MACHINE")||has("夾公仔")||has("娃娃機");
   shop.footwear=has("MIRABELL")||has("SHOES")||has("SNEAKER")||has("鞋店");
   if(shop.footwear)shop.trade=Fashion;
   bool beauty=shop.trade==Beauty&&(has("DR PLANT")||has("COSMETIC")||has("SKIN")||has("莎莎")||has("化妝"));
   if(!retailTrade(shop.trade)&&!beauty)continue;
   // Fit the enclosure to the same fascia as the outer face, even when
   // a measured label gives more specific merchandising than its slot.
   Shopfront bay(unused,point,row.r,s.w,height,s.kind,s.name,s.id,2);
   bay.identify(shop.measured,t.street);
   if((bay.closed&&!shop.measured&&shop.trade!=Grocery&&!t.gallery)||bay.laundry)continue;
   shop.colors=bay.color;shop.r=row.r;shop.n=row.n;
   shop.width=s.w-.018f;
   shop.p=point+Y*.05f;
   shop.front=bay.opening-.05f;
   shop.ceiling=min(height-.153f,max(shop.front,3.073f));
   RNG rng(s.id+77361);
   shop.depth=shop.supermarket?rng.range(9.68f,13.85f):
              shop.trade==Grocery?rng.range(7.11f,10.48f):
              shop.trade==Fruit?rng.range(4.79f,7.63f):rng.range(5.14f,8.48f);
   if(!walkway::within(f.p,shop.at(0,0,.32f)))continue;
   auto fit=[&](Lot&site){
    for(int j=0;j<int(walls.size());j++)if(i!=j){
     auto&other=walls[j];
     site.clip(other.a,other.b);
     if(!other.shop)continue;
     auto edge=run(f,j,other,t);
     site.avoid(edge.a,edge.b,edge.b-edge.n*1.785f,edge.a-edge.n*1.785f);
    }
   };
   auto original=shop;
   fit(shop);
   // At an oblique corner the surveyed return often clips only the
   // very end of a bay. Keep the entire fascia in place and use a thin
   // solid pier on the offending side before giving up the storefront.
   float wanted=shop.trade==Grocery?5.15f:2.72f;
   if(shop.depth<wanted&&(shop.measured||shop.trade==Grocery)){
    float limit=min(original.width-2.51f,original.width*.34f);
    for(float width:{.075f,.191f,.373f,.636f,.934f,1.312f,1.839f}){
     if(limit<.021f||shop.depth>=wanted)break;
     for(float side:{-1.f,1.f}){
      Lot candidate=original;
      float a=min(width,limit);
      candidate.inset(side<0?a:0,side>0?a:0);
      fit(candidate);
      if(candidate.depth>=2.72f&&
         (shop.depth<2.72f||candidate.depth*candidate.width>shop.depth*shop.width))shop=std::move(candidate);
     }
     if(width>=limit)break;
    }
   }
   if(shop.depth<2.72f)continue;
   auto reserved=[&](float d){return frontage::transit().hit(shop.p,shop.r,shop.width,-d,.24f,shop.ceiling,true);};
   if(reserved(shop.depth)){
    float a=0,b=shop.depth;
    for(int k=0;k<8;k++){
     float d=(a+b)*.5f;
     if(reserved(d))b=d;else a=d;
    }
    shop.depth=a;
   }
   if(shop.depth>=2.72f)lots.push_back(std::move(shop));
  }
 }
 auto priority=[](const Lot&v){return (v.measured?16:0)+(v.trade==Grocery?4:0)+(v.supermarket||v.seven?2:0);};
 std::stable_sort(lots.begin(),lots.end(),[&](const Lot&a,const Lot&b){
  int x=priority(a),y=priority(b);
  return x!=y?x>y:a.key<b.key;
 });
 // Give a second street a workable depth before a corner shop expands
 // into it, unless doing so would lose a measured grocer entirely.
 for(size_t i=0;i<lots.size();i++){
  auto&room=lots[i];
  for(auto&previous:allocated)room.avoid(previous);
  if(room.depth<2.72f)continue;
  auto shared=room;
  for(size_t j=i+1;j<lots.size();j++){
   auto&other=lots[j];
   if(std::get<1>(other.key)==std::get<1>(room.key))continue;
   auto reserve=other;
   reserve.depth=min(reserve.depth,max(2.81f,min(room.depth*.42f,5.1f)));
   shared.avoid(reserve);
  }
  if(shared.depth>=min(room.depth,room.measured?5.12f:3.64f))room.depth=shared.depth;
  if(std::any_of(allocated.begin(),allocated.end(),[&](const Lot&v){return room.overlaps(v);}))continue;
  room.left=room.right=room.p.y;
  if(!room.setDoor(room.preferredDoor()))room.setDoor(0);
  allocated.push_back(std::move(room));
 }
 return allocated;
}

enum class Fixture {Shelves,Chiller,Produce,Checkout,Pastries,Table,Kitchen,Garments,Phones,Jewels,Island,
                    Baskets,HotDrinks};
struct Piece {
 Fixture kind;
 float x,z,w,d;int face;
 u32 id;
 float halfX()const{return (face?d:w)*.5f;}
 float halfZ()const{return (face?w:d)*.5f;}
 bool hits(vec3 p,float margin)const{
  auto gap=max(abs(vec2(p.x-x,p.z-z))-vec2(halfX(),halfZ()),vec2(0));
  return dot(gap,gap)<sq(margin);
 }
 bool intersects(const Piece&other)const{
  return abs(x-other.x)<halfX()+other.halfX()-.001f&&abs(z-other.z)<halfZ()+other.halfZ()-.001f;
 }
};
struct Plan:Lot {
 vector<Piece> furniture;
 explicit Plan(const Lot&shop):Lot(shop){furnish();}
 bool food()const{return trade==Diner||trade==Cafe||trade==Roast;}
 bool bright()const{return trade==Grocery||trade==Pharmacy||trade==Beauty||tech()||arcade;}
 bool shopFloor(vec3 q,float margin=.18f)const{
  if(abs(q.x)>=width*.5f-.086f-margin||q.z>depth-.083f-margin)return false;
  for(auto&item:furniture)if(item.hits(q,margin))return false;
  return true;
 }
 void furnish(){
  using F=Fixture;
  float sideWidth=.5f*width-.121f;
  float aisle=clamp(.19f*width,.54f,.72f);
  int counterSide=door>0?-1:door<0?1:(id()&4u?1:-1);
  RNG rng(id()+831479);
  auto add=[&](F kind,float x,float z,float w,float d,int side){
   furniture.push_back({kind,x,z,w,d,side,rng.next()});
  };
  auto wall=[&](int side,int bay){
   switch(trade){
    case Bakery:return F::Pastries;
    case Fruit:return F::Produce;
    case Fashion:return F::Garments;
    case Jewellery:case Watches:return F::Jewels;
    case Mobile:case Electronics:return F::Phones;
    case Diner:case Cafe:case Roast:return side==counterSide?F::Kitchen:F::Table;
    case Grocery:
     if(supermarket&&bay==0&&side!=counterSide)return F::Produce;
     if(!supermarket&&bay==0&&side==counterSide&&depth>6.24f)return F::HotDrinks;
     if(side==counterSide&&bay<2)return F::Chiller;
     break;
   }
   return F::Shelves;
  };
  float back=depth-.13f;
  // The door to the building and a clear turn in front of it are
  // collinear with the street entrance. Never put stock in that aisle.
  for(int s:{-1,1}){
   float room=sideWidth-s*door;
   float strip=room-.69f;
   if(strip>.51f&&depth>=3.55f)
    add(trade==Grocery?F::Chiller:food()?F::Kitchen:wall(s,0),s*(sideWidth-strip*.5f),back-.317f,strip,.632f,0);
  }
  float end=back-(depth>=3.55f?.706f:.12f);
  for(int side:{-1,1}){
   float freeWidth=sideWidth-side*door-aisle;
   float near=.46f;
   auto along=[&](F type,float a,float b,float breadth){
    float d=min(freeWidth,breadth);
    if(d>.32f&&b-a>.47f)add(type,side*(sideWidth-d*.5f),(a+b)*.5f,b-a,d,side);
   };
   if(side==counterSide){
    float till=min(near+(food()?1.68f:1.55f),end);
    along(F::Checkout,near,till,1.477f);
    near=till+.09f;
   }else if(trade==Grocery&&depth>4.734f&&freeWidth>.52f){
    along(F::Baskets,near,.972f,.409f);
    near=1.018f;
   }
   const float span=end-near;
   int count=clamp(int(round(span/(food()?1.67f:1.97f))),1,8);
   for(int i=0;i<count;i++){
    auto type=wall(side,i);
    float d=type==F::Table?1.12f:type==F::Produce?.851f:arcade?.88f:type==F::Kitchen||type==F::HotDrinks?.76f:.595f;
    along(type,near+span*i/count,near+span*(i+1)/count-.041f,d);
   }
   // Price rails run parallel to a second walkable aisle. Keep the
   // ends of each island free for a turn around a shopping basket.
   if(!arcade&&(trade==Grocery||trade==Pharmacy||trade==General)&&freeWidth>=2.31f){
    float begin=side==counterSide?2.97f:1.41f;
    float finish=end-1.026f;
    if(finish-begin>1.15f){
     float d=.661f;
     float width=finish-begin;
     int n=width>5.47f?2:1;
     for(int i=0;i<n;i++){
      float z=begin+width*(i+.5f)/n;
      add(F::Island,door+side*(aisle+d*.5f+.107f),z,width/n-(n>1?1.02f:0),d,side);
     }
    }
   }
  }
 }
};

// The same clear interval controls both visible leaves and collisions.
// The safety sensor holds both panels clear while someone is in the track.
struct Door {
 float travel=0,hold=0;
 bool latched=false;
 float open()const{return smoothstep(0.f,1.f,travel);}
 static bool occupied(const Lot&lot,vec3 p){
  auto q=lot.local(p);
  return abs(q.y)<.64f&&abs(q.x-lot.door)<lot.gap*.5f+.24f&&abs(q.z-.083f)<.41f;
 }
 bool operate(const Lot&lot,vec3 p,bool automatic){
  if(automatic){hold=2.f;return true;}
  if(latched&&occupied(lot,p))return false;
  latched=!latched;
  return true;
 }
 bool advance(const Lot&lot,vec3 p,float dt,bool automatic=true){
  auto q=lot.local(p);
  bool sensed=automatic&&abs(q.y)<.56f&&abs(q.x-lot.door)<lot.gap*.5f+.44f&&q.z>=-2.28f&&q.z<1.92f;
  bool begin=sensed&&travel==0&&hold<=0;
  if(automatic){
   latched=false;hold=max(sensed?.89f:0.f,hold-dt);
  }else hold=latched?1.f:0.f;
  if(travel>0&&occupied(lot,p))hold=max(hold,.29f);
  travel=clamp(travel+(hold>0?dt*2.37f:-dt*1.53f),0.f,1.f);
  return begin;
 }
 bool clear(const Lot&lot,vec3 q,float margin=.18f)const{
  float half=lot.gap*.5f,aperture=open()*half;
  float center=lot.door-lot.slide()*(half-aperture);
  return abs(q.z-.083f)>.067f+margin||abs(q.x-center)+margin+.027f<aperture;
 }
};
} // namespace retail
