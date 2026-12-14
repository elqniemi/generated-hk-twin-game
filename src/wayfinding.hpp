#pragma once
#include "base.hpp"
#include "quays.hpp"
#include "walkway.hpp"
#include <limits>

// The walking and road graphs are independent. They contain real measured
// levels, not intersections inferred by flattening lines onto a map.
namespace wayfinding {
inline string distanceText(float metres){
 if(metres<995)return to_string(max(0,int(metres+.5f)))+" m";
 int n=int(metres*.01f+.5f);return to_string(n/10)+"."+to_string(n%10)+" km";
}
inline string timeText(float seconds){
 int t=max(1,int(ceil(seconds/60.f)));
 if(t<60)return to_string(t)+" min";
 return to_string(t/60)+" h"+(t%60?" "+to_string(t%60)+" min":"");
}
inline string nameOf(const string&name){
 size_t i=name.find_last_of('|');
 return i==string::npos||i+1==name.size()?name:name.substr(i+1);
}
struct Step{
 vec3 p;
 u32 edge;
 float left=0;
};
struct Cue{
 enum Direction{Ahead,Left,Right,KeepLeft,KeepRight,Reverse,StepsUp,StepsDown,Bridge,Subway,Cross,Arrive};
 Direction direction=Ahead;
 float distance=0;
 string road;
 string text()const{
  static const char*names[]={"Continue","Turn left","Turn right","Bear left","Bear right",
   "Turn around","Climb the stairs","Descend the stairs","Take footbridge","Enter subway","Cross here","Destination"};
  return names[direction];
 }
};
struct Path{
 vector<Step> points;
 vector<pair<size_t,Cue>> instructions;
 float total=0,time=0;
 bool motor=false;
 explicit operator bool()const{return points.size()>=2;}
};
struct Network{
 const walkway::Network* walkways=nullptr;
 // CSR representation with a shared name table. Only one graph is resident.
 vector<vec3> xyz;
 vector<u32> first,to,component;
 vector<u8> kind;
 vector<u16> street;
 vector<string> names;
 vector<float> cost;
 vector<int> previous;
 vector<u32> backlink;
 unordered_map<u32,pair<int,int>> cells;
 bool motor=false;
 static u32 cell(int x,int z){return u32(u16(x))<<16|u16(z);}
 static int axis(float x){return int(floor(x/64.f));}
 static int32_t number(const u8*data,size_t n,size_t i){
  return int32_t(u32(data[i])|u32(data[i+n])<<8|u32(data[i+2*n])<<16|u32(data[i+3*n])<<24);
 }
 void load(bool drive){
  if(!xyz.empty()&&motor==drive)return;
  auto decks=walkways;*this=Network{};walkways=decks;motor=drive;
  string bytes;
  {Pack pack;pack.open("routes");bytes=pack.decode({int(motor),0});}
  Reader r(bytes);
  if(r.get<u32>()!=0x32524b48)throw std::runtime_error("Bad routing data");
  u32 n=r.get<u32>(),e=r.get<u32>(),k=r.get<u32>();
  if(n>2000000||e>8000000||k>65536||!n||!e||!k)throw std::runtime_error("Invalid routing counts");
  for(u32 j=0;j<k;j++)names.push_back(r.str());
  bool named=motor||k>1; // the original walking pack had one empty string
  if(size_t(r.end-r.cur)!=size_t(n)*13+e*(named?7:5))throw std::runtime_error("Incomplete routing graph");
  xyz.resize(n);first.resize(n+1);to.resize(e);kind.resize(e);
  for(int d=0;d<3;d++){
   const u8*arr=(const u8*)r.cur;
   int64_t p=0;
   for(u32 j=0;j<n;j++){
    p+=number(arr,n,j);
    if(p< -3000000||p>3000000)throw std::runtime_error("Invalid route vertex");
    xyz[j][d]=float(p)*.02f;
   }
   r.cur+=4*n;
  }
  cells.reserve(n/10);
  for(u32 j=0;j<n;j++){
   auto v=xyz[j];auto&span=cells[cell(axis(v.x),axis(v.z))];
   if(!span.second)span.first=j;span.second=int(j+1);
   first[j+1]=first[j]+r.get<u8>();
  }
  if(first[n]!=e)throw std::runtime_error("Invalid route degrees");
  component.resize(n);std::iota(component.begin(),component.end(),0);
  auto root=[this](u32 x){
   while(x!=component[x]){component[x]=component[component[x]];x=component[x];}return x;
  };
  for(u32 j=0;j<n;j++)for(u32 t=first[j];t<first[j+1];t++){
   u32 v=to[t]=j+number((const u8*)r.cur,e,t);
   if(v>=n)throw std::runtime_error("Invalid route arc");
   auto a=root(j),b=root(v);
   if(a!=b)component[max(a,b)]=min(a,b);
  }
  for(u32 j=0;j<n;j++)component[j]=root(j);
  r.cur+=4*e;r.bytes(kind.data(),e);
  // Use the physical height at underground graph nodes for routing and
  // connection costs. Never join two arcs on the basis of XZ proximity.
  if(walkways&&!motor)for(u32 j=0;j<n;j++)
   for(u32 t=first[j];t<first[j+1];t++)if(kind[t]&192){
    if(kind[t]&128)xyz[j]=walkways->subwayPoint(xyz[j],unit(horiz(xyz[to[t]]-xyz[j])));
    else walkways->railAccess(xyz[j]);
    break;
   }
  if(named){
   street.resize(e);
   for(u32 j=0;j<e;j++){
    street[j]=u8(r.cur[j])|(u16(u8(r.cur[e+j]))<<8);
    if(street[j]>=k)throw std::runtime_error("Invalid street name");
   }
  }
  cost.resize(n);previous.resize(n);backlink.resize(n);
 }
 string name(u32 edge)const{
  if(edge>=street.size())return {};
  const auto&s=names[street[edge]];
  auto cut=s.find('|');auto english=nameOf(s);
  if(cut!=string::npos&&cut&&english.size()<=23&&cut<=18&&s.substr(0,cut)!=english)
   return english+"   "+s.substr(0,cut);
  return english;
 }
 float weight(u32 edge)const{
  int k=kind[edge]&63;
  if(motor){
   constexpr float rates[]={1.52f,1.f,1.08f,1.19f,1.35f,1.52f,1.79f};
   return rates[min(6,k)];
  }
  return k==12||k==13?1.52f:k==8?1.26f:k>=30&&k<=33?1.12f:1.f;
 }
 struct Snap{int node;u32 edge;vec3 p;float gap,penalty;};
 vector<Snap> near(vec3 p,bool start,vec3 heading=vec3(0),bool retry=false)const{
  vector<Snap> result;
  // Project onto the real arc. A one-way street only permits starting
  // towards its head, and arriving from its tail.
  float radius=motor?104.f:78.f;
  bool streetLevel=!motor&&abs(p.y-quays::walkHeight(p))<1.46f;
  for(int i=axis(p.x-radius-21);i<=axis(p.x+radius+21);i++)
  for(int j=axis(p.z-radius-21);j<=axis(p.z+radius+21);j++){
   auto it=cells.find(cell(i,j));if(it==cells.end())continue;
   for(int a=it->second.first;a<it->second.second;a++){
    if(dist(xyz[a],p)>radius+21)continue;
    for(u32 k=first[a];k<first[a+1];k++){
     int b=to[k],stop=start?b:a;
     auto pos=foot(p,xyz[a],xyz[b]);
     if(walkways&&!motor&&(kind[k]&128))
      pos=walkways->subwayPoint(pos,unit(horiz(xyz[b]-xyz[a])));
     float dy=abs(pos.y-p.y);
     float gap=length(vec2(dist(pos,p),dy*(motor?3.5f:1.75f)));
     if(gap>radius)continue;
     // A shortcut onto the middle of a bridge or subway can win over
     // walking to its entrance, especially beside a wide waterfront road.
     if(streetLevel&&dy>2.25f&&(kind[k]&192)&&abs(pos.y-quays::walkHeight(pos))>1.65f)continue;
     float facing=motor&&start?max(0.f,-dot(heading,unit(horiz(xyz[b]-xyz[a]))))*25.f:0;
     float extra=gap*(motor?4.8f:3.1f)+facing;
     result.push_back({stop,k,pos,gap,extra+distance(xyz[stop],pos)*weight(k)});
    }
   }
  }
  std::sort(result.begin(),result.end(),[](auto&a,auto&b){
   return a.gap!=b.gap?a.gap<b.gap:a.edge<b.edge;
  });
  if(!result.empty()){
   float maxGap=result.front().gap+(motor?(start?7.f:19.f):10.f);
   // A podium pin can be over a bus bay whose one-way loop has no
   // outlet, as at Tsing Yi. Search nearby public roads on a second
   // attempt. Keep the start of an on-road driver in the current lane.
   if(retry&&motor&&(!start||result.front().gap>4.f||len2(heading)<.1f))
    maxGap=result.front().gap+(start?25.f:29.f);
   while(result.size()>1&&(result.size()>(retry?140u:96u)||result.back().gap>maxGap))result.pop_back();
  }
  return result;
 }
 void cues(Path&p)const{
  if(!p)return;
  auto&v=p.points;
  float seconds=0;
  for(int j=int(v.size())-2;j>=0;j--){
   float m=distance(v[j].p,v[j+1].p);
   v[j].left=v[j+1].left+m;
   int k=kind[v[j+1].edge]&63;
   seconds+=m*(motor?weight(v[j+1].edge)/15.4f:weight(v[j+1].edge)/1.36f);
   if(!motor&&k==30&&(kind[v[j].edge]&63)!=30)seconds+=15;
  }
  p.total=v.front().left;p.time=seconds;
  // Ignore survey jitter and space out instructions on tight bends.
  float last=p.total+80;
  for(size_t j=1;j+1<v.size();j++){
   int a=kind[v[j].edge],b=kind[v[j+1].edge];
   auto q=v[j].p;size_t lo=j-1,hi=j+1;
   while(lo>0&&dist(v[lo].p,q)<(motor?9.f:3.f))lo--;
   while(hi+1<v.size()&&dist(v[hi].p,q)<(motor?9.f:3.f))hi++;
   auto before=unit(horiz(q-v[lo].p)),after=unit(horiz(v[hi].p-q));
   float angle=atan2(dot(out(before),after),dot(before,after));
   auto type=Cue::Ahead;
   if(!motor&&(b&63)==12&&(a&63)!=12)type=v[j+1].p.y>q.y?Cue::StepsUp:Cue::StepsDown;
   else if(!motor&&(b&128)&&!(a&128))type=Cue::Subway;
   else if(!motor&&(b&64)&&!(a&64))type=Cue::Bridge;
   else if(!motor&&(b&63)>=30&&(b&63)<=33&&(a&63)<30)type=Cue::Cross;
   else if(last-v[j].left>(motor?18:6)&&v[j].left>(motor?9:3)){
    if(abs(angle)>2.72f)type=Cue::Reverse;
    else if(abs(angle)>.83f)type=angle>0?Cue::Right:Cue::Left;
    else if(abs(angle)>.51f&&motor&&first[to[v[j].edge]+1]-first[to[v[j].edge]]>1)
      type=angle>0?Cue::KeepRight:Cue::KeepLeft;
   }
   if(type==Cue::Ahead)continue;
   string road=name(v[j+1].edge);
   // A refuge island can split one crossing into two or three survey
   // segments. Keep a second instruction if it crosses a different street.
   if(type==Cue::Cross&&!p.instructions.empty()&&last-v[j].left<18.f){
    auto&previous=p.instructions.back().second;
    if(previous.direction==Cue::Cross&&previous.road==road)continue;
   }
   last=v[j].left;
   for(size_t i=j+2;motor&&road.empty()&&i<v.size()&&last-v[i].left<36;i++)road=name(v[i].edge);
   p.instructions.push_back({j,{type,last,road}});
  }
  p.instructions.push_back({v.size()-1,{Cue::Arrive,0,""}});
 }
 Path plan(vec3 from,vec3 goal,bool drive=false,vec3 heading=vec3(0)){
  load(drive);
  auto path=search(from,goal,heading,false);
  if(motor&&!path&&dist(from,goal)>85.f)return search(from,goal,heading,true);
  return path;
 }
 Path search(vec3 from,vec3 goal,vec3 heading,bool retry){
  Path path;path.motor=motor;
  auto a=near(from,true,heading,retry),b=near(goal,false,vec3(0),retry);
  // A weak component check prevents expensive searches across open water.
  a.erase(std::remove_if(a.begin(),a.end(),[&](auto&s){
   for(auto&t:b)if(component[s.node]==component[t.node])return false;
   return true;
  }),a.end());
  if(a.empty())return path;
  constexpr float infinity=std::numeric_limits<float>::max();
  std::fill(cost.begin(),cost.end(),infinity);
  std::priority_queue<pair<float,int>,vector<pair<float,int>>,std::greater<pair<float,int>>> open;
  auto push=[&](int i,float g,int prev,u32 edge){
   if(g>=cost[i])return;
   cost[i]=g;previous[i]=prev;backlink[i]=edge;
   open.push({g+distance(xyz[i],goal),i});
  };
  int best=-1,side=-1,same=-1;float limit=infinity;
  for(int j=0;j<int(a.size());j++){
   auto&s=a[j];push(s.node,s.penalty,-j-1,s.edge);
   for(int k=0;k<int(b.size());k++){
    auto&t=b[k];
    if(s.edge!=t.edge||dot(t.p-s.p,xyz[s.node]-xyz[t.node])<0)continue;
    float c=s.penalty+t.penalty-distance(xyz[t.node],xyz[s.node])*weight(s.edge);
    if(c<limit)limit=c,same=j,side=k;
   }
  }
  unordered_map<int,int> ends;
  for(int j=0;j<int(b.size());j++){
   int i=b[j].node;
   auto it=ends.find(i);if(it==ends.end()||b[it->second].penalty>b[j].penalty)ends[i]=j;
  }
  while(!open.empty()){
   auto [f,i]=open.top();open.pop();
   if(f>=limit)break;
   if(f>cost[i]+distance(xyz[i],goal)+.0001f)continue;
   auto it=ends.find(i);
   if(it!=ends.end()){
    float score=cost[i]+b[it->second].penalty;
    if(score<limit)limit=score,best=i,side=it->second,same=-1;
   }
   for(u32 k=first[i];k<first[i+1];k++){
    int j=to[k];if(j==previous[i])continue;
    float t=distance(xyz[i],xyz[j])*weight(k);
    if(motor&&previous[i]>=0&&first[i+1]-first[i]>1){
     auto dir=unit(horiz(xyz[i]-xyz[previous[i]]));
     t+=6.f*(1.f-dot(dir,unit(horiz(xyz[j]-xyz[i]))));
    }
    push(j,cost[i]+t,i,k);
   }
  }
  if(side<0)return path;
  auto add=[&](vec3 p,u32 k){
   // Surveyed bridge and subway levels must survive, even when a street
   // directly below the route paints the same pixels on the city map.
   if(!(kind[k]&192))p.y=motor?db.ground(p)+.13f:quays::walkHeight(p,.13f);
   // The compact graph may span an entire new stair in one edge.
   // Follow each fitted descent before reversing the backtracked route.
   if(walkways&&!motor&&!path.points.empty()&&(kind[path.points.back().edge]&128)){
    auto from=path.points.back();
    int n=int(ceil(dist(from.p,p)/.71f));
    auto d=unit(horiz(p-from.p));
    for(int j=1;j<n;j++){
     auto q=mix(from.p,p,float(j)/n);
     auto surface=walkways->subwayPoint(q,d);
     if(abs(surface.y-q.y)>.046f)path.points.push_back({surface,from.edge});
    }
   }
   if(path.points.empty()||distance(p,path.points.back().p)>.025f)path.points.push_back({p,k});
  };
  add(b[side].p,b[side].edge);
  while(best>=0){add(xyz[best],backlink[best]);best=previous[best];}
  auto&s=a[same>=0?same:-1-best];add(s.p,s.edge);
  std::reverse(path.points.begin(),path.points.end());
  cues(path);return path;
 }
};
}
