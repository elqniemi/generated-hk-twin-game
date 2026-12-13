#pragma once
#include "interiors.hpp"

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
 struct Result{int idx,rank;float distance;};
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
      if(u.k==indoor::Room||u.k==indoor::Tenant)append(v.words,u.name);
     }
     break;
    }
    while(k<names.size()&&names[k].flags<i)++k;
    for(size_t j=k;j<names.size()&&names[j].flags==i;j++){
     auto&a=names[j];if(a.id!=f.id)continue;
     if(a.sub==0&&v.address.empty())v.address=a.name;
     if(a.sub==1&&v.title.empty())v.title=a.name;
     append(v.words,a.name);
    }
    for(auto&t:f.shops)append(v.words,t.name);
    if(v.title.empty()&&f.shops.size()==1)v.title=f.shops[0].name;
    if(v.address.empty()&&f.id==macchina::block)v.address="告士打道181-185號|181-185 Gloucester Road";
    if(!v.title.empty()){
     auto names=normal(v.title);
     if(!v.words.empty())names+="\n"+v.words;
     v.words=std::move(names);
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
  for(size_t i=0;i<rows.size();i++){
   auto&v=rows[i];int rank=0;
   if(digits&&v.id==number)rank=-1;
   else if(!q.empty()){
    size_t pos=v.words.find(q);if(pos==string::npos)continue;
    bool front=pos==0||v.words[pos-1]=='\n';
    bool full=front&&(pos+q.size()==v.words.size()||v.words[pos+q.size()]=='\n');
    rank=(full?0:front?4:8)+(v.rooms?0:1);
   }
   results.push_back({int(i),rank,dist(v.p,origin)});
  }
  std::sort(results.begin(),results.end(),[](auto&a,auto&b){
   if(a.rank!=b.rank)return a.rank<b.rank;
   if(a.distance!=b.distance)return a.distance<b.distance;
   return a.idx<b.idx;
  });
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
 static Landing arrival(const City&city,const Feature&f,const Row&v){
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
   edges.push_back({a,b,out(unit(horiz(a-b))),(a.y>0?0.f:3.f)-min(len*.09f,1.9f)});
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
};
