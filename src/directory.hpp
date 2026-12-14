#pragma once
#include <optional>
#include "interiors.hpp"
#include "ozone_plan.hpp"

// One row per footprint, including parts that share a BuildingID. Tile and
// ordinal are the identity. The search index is built only when requested.
struct Directory {
 struct Row {
  Key tile{};
  u32 id=0,part=0;
  vec3 p{};
  string title,address,words;
  u16 rooms=0,shops=0;
  u8 use=0;
  bool cafe=false;
  string name()const{
   if(!title.empty())return indoor::english(title);
   if(!address.empty())return indoor::english(address);
   return indoor::useName(use)+"  "+to_string(id);
  }
  string secondary()const{
   if(!address.empty()&&!title.empty())return indoor::english(address);
   auto at=title.find('|');
   return at!=string::npos?title.substr(0,at):indoor::useName(use)+"   ·   "+to_string(id);
  }
 };
 enum Source {Room,Tenant,Frontage,Alternative,Escalator};
 struct Label{
  string name;
  Source kind;
  int floor;
  u32 ref;
  vec3 p;
  string title()const{
   auto s=indoor::english(name);
   if(kind==Escalator)return "Central–Mid-Levels Escalator";
   if(kind==Alternative)return s;
   return (kind==Frontage?string("Street"):indoor::floorName(floor))+"   ·   "+s;
  }
 };
 struct Result{int idx,rank;float distance;int match=-1;};
 std::unordered_map<int,vector<Label>> labels;
 vector<Row> rows;
 vector<Result> results;
 int selection=0,top=0;
 string query;
 vec3 origin{};
 static string normal(const string&s){
  string r;
  for(unsigned char c:s){
   if(c>='a'&&c<='z')r+=char(c-32);
   else if(c>=128||(c>='A'&&c<='Z')||(c>='0'&&c<='9'))r+=char(c);
   else if(c=='|')r+='\n';
  }
  return r;
 }
 static void append(string&words,const string&label){
  if(label.empty())return;
  string s=normal(label);
  if(!s.empty()){if(!words.empty())words+='\n';words+=s;}
 }
 const Row* current()const{return results.empty()?nullptr:&rows.at(results.at(selection).idx);}
 const Label* label(const Result&r)const{
  return r.match<0?nullptr:&labels.at(r.idx).at(r.match);
 }
 const Label* selected()const{return results.empty()?nullptr:label(results.at(selection));}
 bool escalator()const{return selected()&&selected()->kind==Escalator;}
 // Split out the cold path so ordinary play never pays for a global scan.
 void load(const Pack&indoorData){
  if(!rows.empty())return;
  rows.reserve(284000);
  Pack addresses;
  if(std::ifstream("data/addresses.hk",std::ios::binary))addresses.open("addresses");
  indoor::Survey method;
  for(auto&[tile,dir]:db.blocks.index){
   auto blocks=db.blocks.load(tile),meta=indoorData.load(tile),names=addresses.load(tile);
   std::unordered_multimap<u32,size_t> observations;
   for(size_t j=0;j<meta.size();j++)if(meta[j].k==indoor::Building)observations.emplace(meta[j].id,j);
   size_t k=0;
   for(size_t i=0;i<blocks.size();i++){
    auto&f=blocks[i];if(f.k!=1||f.p.size()<3)continue;
    auto&v=rows.emplace_back();v.id=f.id;v.tile=tile;v.part=u32(i);
    auto add=[&](const string&name,Source kind,int level,u32 ref,vec3 p){
     if(name.empty())return;
     append(v.words,name);
     labels[int(rows.size()-1)].push_back({name,kind,level,ref,p});
    };
    v.title=f.name;v.shops=f.shops.size();v.use=method.infer(f);
    for(auto p:f.p)v.p+=horiz(p-f.p.front());
    v.p=horiz(f.p.front())+v.p/float(f.p.size());
    auto range=observations.equal_range(f.id);
    for(auto pos=range.first;pos!=range.second;++pos){
     size_t j=pos->second;auto&b=meta[j];
     if(b.p.empty()||dist(b.p.front(),f.p.front())>=.01f)continue;
     if(b.sub)v.use=b.sub;
     if(!b.name.empty()){if(!v.title.empty()&&v.title!=b.name)append(v.words,v.title);v.title=b.name;}
     for(++j;j<meta.size()&&meta[j].k!=indoor::Building;j++){
      auto&u=meta[j];
      if(u.k==indoor::Room)++v.rooms;
      if((u.k==indoor::Room||u.k==indoor::Tenant)&&!u.p.empty())
       add(u.name,u.k==indoor::Room?Room:Tenant,int(u.flags)-512,u.id,indoor::mean(u.p));
     }
     break;
    }
    while(k<names.size()&&names[k].flags<i)++k;
    for(size_t j=k;j<names.size()&&names[j].flags==i;j++){
     auto&a=names[j];if(a.id!=f.id)continue;
     if(a.sub==0&&v.address.empty())v.address=a.name;
     if(a.sub==1&&v.title.empty())v.title=a.name;
     if(a.sub==0&&a.name!=v.address)add(a.name,Alternative,0,0,v.p);
     else append(v.words,a.name);
    }
    for(auto&t:f.shops)if(t.edge<f.p.size())
     add(t.name,Frontage,0,t.edge,mix(f.p[t.edge],f.p[(t.edge+1)%f.p.size()],t.t));
    if(v.title.empty()&&f.shops.size()==1)v.title=f.shops[0].name;
    if(v.address.empty()&&f.id==macchina::block)v.address="告士打道181-185號|181-185 Gloucester Road";
    if(!v.title.empty()){
     auto names=normal(v.title);
     if(!v.words.empty())names+="\n"+v.words;
     v.words=std::move(names);
    }
    // Attach the public connection to Central Market without renumbering
    // building discovery IDs or replacing the market's independent entry.
    if(f.id==1103123720u){
     for(auto alias:{"中環至半山自動扶梯系統|Central-Mid-Levels Escalator","中環半山扶手電梯|Mid-Levels","半山扶梯|Escalator"})
      add(alias,Escalator,0,0,hillside::start(1));
    }
    if(f.id==ozone::tower){
     // Keep the original footprint, serial number and bilingual aliases.
     v.words+="\nOZONE\nICC\nINTERNATIONALCOMMERCECENTRE\nINTERNATIONALCOMMERCECENTER\nRITZCARLTON\nTHERITZCARLTONHONGKONG\n環球貿易廣場\n香港麗思卡爾頓酒店\n";
     v.title="環球貿易廣場|Ozone · ICC";
     v.address="西九龍|The Ritz-Carlton, Hong Kong";
    }
    if(f.id==macchina::block&&dist(v.p,macchina::origin)<55.f){
     Row cafe=v;cafe.cafe=true;cafe.title="中怡大廈  ·  4 號舖|Macchina";
     cafe.address="灣仔告士打道181-185號|Shop 4, Centre Point, 181-185 Gloucester Road";
     cafe.p=macchina::place({macchina::door,0,0});cafe.use=indoor::Store;cafe.rooms=0;cafe.shops=1;
     cafe.words="MACCHINA\nCAFEMACCHINA\nMACCHINACAFE\n";append(cafe.words,cafe.address);
     rows.push_back(std::move(cafe));
    }
   }
  }
 }
 void open(const Pack&indoorData,vec3 p,string q={}){
  load(indoorData);origin=horiz(p);query=std::move(q);search();
 }
 // Normalise only ASCII case, spacing and punctuation. Preserve Han glyphs.
 // Numeric # labels identify a unique compact-pack row, even across wings.
 void search(){
  results.clear();selection=top=0;
  string q=normal(query);
  bool serial=query.size()&&query.front()=='#';
  bool digits=!q.empty()&&q.size()<=10&&q.find_first_not_of("0123456789")==string::npos;
  uint64_t number=0;if(digits)for(char c:q)number=number*10+c-'0';
  if(serial&&digits){
   if(number&&number<=rows.size())results.push_back({int(number-1),0,dist(origin,rows[number-1].p)});
   return;
  }
  // An exact second-language or tenant label outranks a partial hit
  // earlier in the row. Expand only rows with a match in the compact text.
  auto strength=[&](const string&s){
   int best=99;
   for(size_t p=s.find(q);p!=string::npos;p=s.find(q,p+1)){
    bool front=!p||s[p-1]=='\n';
    if(front&&(p+q.size()==s.size()||s[p+q.size()]=='\n'))return 0;
    best=min(best,front?1:2);
   }
   return best;
  };
  // A grocery-chain lookup is usually a request for the public street
  // shop. Prefer the actual frontage over a duplicate tenant record,
  // preserving the general indoor-first order for non-retail queries.
  bool grocery=retail::grocer(retail::upperAscii(query))||q=="CIRCLEK"||q=="MART";
  auto priority=[&](Source s){return s==Escalator?-3:grocery&&s==Frontage?-1:int(s);};
  for(size_t i=0;i<rows.size();i++){
   auto&v=rows[i];int rank=0,match=-1;
   if(digits&&v.id==number)rank=-1;
   else if(!q.empty()){
    int how=strength(v.words);if(how==99)continue;
    auto it=labels.find(int(i));
    if(it!=labels.end()&&(grocery||strength(normal(v.title))>how||v.shops==1)&&strength(normal(v.address))>how){
     auto&items=it->second;
     for(int j=0;j<int(items.size());j++){
      auto&label=items[j];
      if(match>=0&&priority(items[match].kind)<=priority(label.kind))continue;
      if(strength(normal(label.name))==how)match=j;
     }
    }
    rank=how*8+(match>=0?priority(it->second[match].kind)+2:v.rooms?0:1);
   }
   results.push_back({int(i),rank,dist(v.p,origin),match});
  }
  std::sort(results.begin(),results.end(),[](auto&a,auto&b){
   if(a.rank!=b.rank)return a.rank<b.rank;
   if(a.distance!=b.distance)return a.distance<b.distance;
   return a.idx<b.idx;
  });
  if(grocery)preferStreetShop(q);
 }
 void preferStreetShop(const string&q){
  // Among like-for-like branches, lead with a usable street room. Some
  // observations are labels on a clipped corner or an upper podium.
  // Keep those results and the exact search for their individual IDs.
  int checked=0;
  for(auto it=results.begin();it!=results.end()&&checked<8;++it){
   auto*shop=label(*it);
   if(!shop||shop->kind!=Frontage||!retail::grocer(retail::upperAscii(shop->name)))continue;
   if(q!="MART"&&it->rank>=results.front().rank+8)break;
   ++checked;
   auto&row=rows[it->idx];
   auto blocks=db.blocks.load(row.tile);
   if(row.part>=blocks.size())continue;
   auto&building=blocks[row.part];
   auto name=retail::readableLabel(shop->name);
   for(auto&v:retail::allot(building,Architecture(building))){
    if(!v.measured||v.name!=name||v.depth<4.27f||v.width<3.12f)continue;
    std::rotate(results.begin(),it,it+1);
    return;
   }
  }
 }
 static constexpr int page=7;
 void move(int delta){
  selection=clamp(selection+delta,0,max(0,int(results.size())-1));
  top=clamp(top,max(0,selection-page+1),selection);
 }
 void erase(){
  if(query.empty())return;
  size_t i=query.size()-1;while(i>0&&(query[i]&192)==128)--i;
  query.erase(i);search();
 }
 struct Landing{vec3 street,door,normal;bool good=false,nearby=false;};
 // A tower, a podium and a shop can have the same street approach. Keep
 // the explicit choice near that approach, even if the owning tile streams
 // out. Never keep raw references into the tile cache or mutable search UI.
 struct DoorChoice{
  std::optional<Feature> building;
  std::optional<Label> shop;
  string name;
  Key tile{};
  Landing landing{};
  void remember(const Row&row,const Feature&f,const Landing&at,const Label*match=nullptr){
   *this={};
   if(!at.good||row.cafe)return;
   building=f;tile=row.tile;landing=at;name=row.name();
   if(match&&match->kind!=Alternative){
    shop=*match;name=indoor::english(match->name);
   }
  }
  bool facing(const Walker&w)const{
   return building&&!w.flying&&w.mode==-1&&length(w.p-landing.street)<1.55f&&
          dot(forward(w.yaw),-landing.normal)>.55f;
  }
  string prompt()const{
   return string(landing.nearby?"E    Enter ":"E    Visit from here    ·    ")+name;
  }
  Interiors::Target target()const{
   return {building?&*building:nullptr,tile,landing.door,landing.normal};
  }
 };
 static Landing arrival(const City&city,const Feature&f,const Row&v,const Label*shop=nullptr){
  // The actual exposed edge and facing direction matter. An upper tower
  // can lie entirely inside a much wider podium. In that case the outside
  // return point belongs to the public ground close to the complex.
  Landing result{};float cost=1e9f;
  Walker test;
  auto clear=[&](vec3 q){
   return q.y>.87f&&!insidePoly(f.p,q)&&!test.insideBuilding(city,q,.29f);
  };
  struct Edge{vec3 a,b,n;float priority;};
  vector<Edge> edges;edges.reserve(f.p.size());
  for(size_t j=0;j<f.p.size();j++){
   vec3 a=f.p[j],b=f.p[(j+1)%f.p.size()];float len=dist(a,b);if(len<.2f)continue;
   bool target=shop&&shop->kind==Frontage&&shop->ref==j;
   edges.push_back({a,b,out(unit(horiz(a-b))),target?-6.f:(a.y>0?0.f:3.f)-min(len*.09f,1.9f)});
  }
  std::stable_sort(edges.begin(),edges.end(),[](auto&a,auto&b){return a.priority<b.priority;});
  for(auto&e:edges){
   if(e.priority>=cost)break;
   vec3 q=horiz((e.a+e.b)*.5f);
   auto tryEdge=[&](vec3 q,float distance,float extra){
    vec3 street=city.surfacePoint(q+e.n*distance);
    float score=e.priority+abs(street.y-f.a)*.36f+extra;
    if(score>=cost||!clear(street))return;
    if(abs(db.ground(q)-street.y)>1.24f)score+=3;
    if(score>=cost)return;
    cost=score;result={street,at(q,street.y),e.n,true,true};
   };
   if(e.priority==-6.f){
    tryEdge(horiz(shop->p),2.72f,0);tryEdge(horiz(shop->p),1.67f,.23f);
    if(result.good)return result;
   }
   tryEdge(q,2.1f,0);tryEdge(q,1.12f,.29f);
   if(dist(e.a,e.b)>4.4f)for(float t:{.24f,.76f})tryEdge(horiz(mix(e.a,e.b,t)),1.92f,.34f);
  }
  if(result.good)return result;
  if(edges.empty())return result;
  auto&e=edges[0];vec3 threshold=horiz((e.a+e.b)*.5f);
  for(float radius:{3.9f,7.f,13.f,19.f,28.f,41.f,60.f,82.f,106.f,145.f,195.f}){
   for(int i=0;i<32;i++){
    vec3 p=city.surfacePoint(threshold+forward(yawOf(e.n)+2.f*PI*i/32.f)*radius);
    if(clear(p))return {p,at(threshold,p.y),unit(horiz(p-threshold)),true,false};
   }
  }
  return {v.p,at(threshold,f.a),e.n,false,false};
 }
 // Only use a door the plan actually assigned to this observation.
 // In particular a generic empty bay beside a shop is not that shop.
 static bool atShop(Interiors&rooms,Walker&player,const Label&shop){
  if(!rooms.active()||shop.kind==Alternative)return false;
  if(shop.floor!=rooms.plan.level){
   if(shop.floor<rooms.survey.low||shop.floor>rooms.survey.high||
      !rooms.loadFloor(player,shop.floor,true))return false;
  }
  auto&plan=rooms.plan;
  const indoor::Unit*pick=nullptr;
  for(auto&u:plan.units){
   if(u.name!=shop.name||(shop.kind==Room&&(!u.mapped||u.id!=shop.ref)))continue;
   if(!pick||dist(u.door,shop.p)<dist(pick->door,shop.p))pick=&u;
  }
  if(!pick)return false;
  indoor::Plan::Grid grid(plan);
  int reachable=grid.component(plan.exit.spawn());
  if(!reachable)return false;
  for(float back:{1.86f,1.33f,.92f,.58f,.39f,-.41f,-.75f})for(float dx:{0.f,.37f,-.37f}){
   auto q=pick->local(dx,-back);
   if(!plan.free(q)||grid.component(q)!=reachable||!plan.segment(q,pick->local(0,.27f),.08f))continue;
   player.place(q,yawOf(pick->local(0,1.75f)-q));player.pitch=-.085f;
   return true;
  }
  return false;
 }
};
