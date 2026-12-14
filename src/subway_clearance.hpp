#pragma once
#include "highways.hpp"
namespace walkway {
// The compact city guide simplifies survey bends by up to 34 cm, then
// quantises the remaining positions to 2 cm. Only project a subway edge
// onto a matching centreline, keeping its graph ownership unchanged.
inline vec3 Network::subwayPoint(vec3 p,vec3 direction)const{
 auto result=p;float best=1e6f;
 for(auto i:near(key(p))){
  auto&s=strips[i];if(!s.tube()||s.portal())continue;
  auto q=foot(p,s.a,s.b);float gap=dist(q,p);
  if(gap>.38f||abs(q.y-p.y)>7.f)continue;
  float align=abs(dot(s.axis(),direction));
  if(align<.55f)continue;
  float score=gap+.16f*(1.f-align)+.018f*abs(p.y-q.y);
  if(score<best){
   result.y=s.height(dot(q-s.a,s.axis())/s.run());best=score;
  }
 }
 return result;
}

// Opposed ramps can meet a pavement at an oblique angle. Continue the
// common landing until the pavement clears the first wall and handrail.
inline float Network::subwayLanding(const Strip&s,vec3 p,vec3 d){
 float depth=1.06f;
 auto lo=key(p-vec3(3)),hi=key(p+vec3(3));
 for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
  for(auto&f:db.paths.load({x,z})){
   if(f.id==s.id||f.sub!=1||(f.flags&8))continue;
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];
    if(dist(b,p)<dist(a,p))std::swap(a,b);
    if(dist(a,p)>.046f||abs(a.y-p.y)>.62f||dist(a,b)<.31f)continue;
    auto axis=unit(horiz(b-a));float c=dot(axis,d);
    if(c<=0||c>.97f||abs(db.ground(b)-b.y)>.72f)continue;
    float reach=c*(s.half+.48f)/abs(dot(axis,out(d)));
    depth=max(depth,min(4.12f,reach+.18f));
   }
  }
 return depth;
}

// A subway is measured at floor level. Its height above datum does not
// guarantee enough space for a roof below the terrain used by the game.
// Measure cover across the full width, including the two tiled walls. The
// terrain is piecewise planar on the 2.5 m grid split at x+z = 2.5n. Extrema
// therefore occur at a grid vertex or where an edge crosses a grid line.
inline float cover(const Strip&s){
 auto side=out(s.axis())*s.half;
 float depth=1e6f;
 auto sample=[&](vec3 p){depth=min(depth,db.ground(p)-p.y);};
 auto edge=[&](vec3 a,vec3 b){
  sample(a);
  for(auto axis:{X,Z,X+Z}){
   float u=dot(a,axis),v=dot(b,axis);
   for(float k=(floor(min(u,v)/Ground::step)+1)*Ground::step;k<max(u,v);k+=Ground::step)
    sample(mix(a,b,(k-u)/(v-u)));
  }
 };
 edge(s.a-side,s.a+side);edge(s.a+side,s.b+side);
 edge(s.b+side,s.b-side);edge(s.b-side,s.a-side);
 auto lo=min(s.a,s.b)-abs(side),hi=max(s.a,s.b)+abs(side);
 for(float x=ceil(lo.x/Ground::step)*Ground::step;x<hi.x;x+=Ground::step)
  for(float z=ceil(lo.z/Ground::step)*Ground::step;z<hi.z;z+=Ground::step){
   vec3 p{x,0,z};auto q=foot(p,s.a,s.b);
   if(dot(p-s.a,s.axis())>=0&&dot(p-s.b,s.axis())<=0&&dist(p,q)<=s.half)sample(at(p,q.y));
  }
 return depth;
}

// Some survey lines describe the mouths of an underpass with a single
// straight, nearly level chord. A fixed endpoint on either pavement
// prevents a uniform downward correction. Find the portion occupied by
// traffic and give each exposed end its own approach to the buried run.
inline void Network::fitCrossings(){
 struct Lane{vec3 a,b;float half;bool deck;};
 map<Key,vector<Lane>> roads;
 const auto count=strips.size();
 for(size_t i=0;i<count;i++){
  auto s=strips[i];
  if(!s.tube()||s.portal())continue;
  // A through corridor can be recorded as several ramps or indoor
  // walkways. Keep their measured mouths and fit the connected floor.
  bool through=(s.type==11||s.type==1)&&!(s.flags&48)&&
      min(db.ground(s.a)-s.a.y,db.ground(s.b)-s.b.y)>.48f;
  if((s.type!=4&&!through)||cover(s)>=subwayRoof+.11f)continue;
  if(s.flight()&&(s.flags&48)){
   auto toe=(s.flags&16)?s.a:s.b;
   if(abs(db.ground(toe)-toe.y)<.72f||abs(s.b.y-s.a.y)>.86f*s.run())continue;
  }
  auto d=s.axis(),side=out(d)*s.half;
  float start=s.run(),end=0;
  // Street fragments are owned by their source tile. A bend such as a
  // slip road can cross the next tile well beyond the width of a lane.
  // Keep only nearby carriageway segments during the fit.
  if(roads.size()>96)roads.clear();
  auto lo=key(min(s.a,s.b)-vec3(T)),hi=key(max(s.a,s.b)+vec3(T));
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   auto [it,load]=roads.try_emplace(Key{x,z});
   if(load)for(auto&f:highways::load({x,z})){
    if(f.k!=2||f.sub>6||(f.flags&64))continue;
    for(size_t j=1;j<f.p.size();j++)
     it->second.push_back({f.p[j-1],f.p[j],f.a*.5f+.18f,bool(f.flags&2048)});
   }
   for(auto&lane:it->second){
    auto a=lane.a,b=lane.b;float half=lane.half;
    if(dist(a,b)<.045f||dist(s.mid(),foot(s.mid(),a,b))>s.run()*.5f+half+s.half)continue;
    Strip road{a,b,half,0,0,0};
    auto r=out(road.axis())*half;
    // Inspect all intersection vertices. Either rectangle may be
    // completely inside the other, particularly at short tile seams.
    auto edge=[&](const Strip&box,vec3 p,vec3 q){
     float u,v;
     if(!box.interval(p,q,0,0,-1.e5f,1.e5f,u,v))return;
     for(float t:{u,v}){
      auto k=mix(p,q,t),floor=foot(k,s.a,s.b);
      float depth=lane.deck?foot(k,a,b).y-.64f-floor.y:db.ground(k)-floor.y;
      if(depth>subwayRoof+.38f||depth< -3.64f)continue;
      float l=clamp(dot(k-s.a,d),0.f,s.run());
      start=min(start,l);end=max(end,l);
     }
    };
    for(float sign:{-1.f,1.f}){
     edge(road,s.a+side*sign,s.b+side*sign);
     edge(s,a+r*sign,b+r*sign);
    }
    edge(road,s.a-side,s.a+side);edge(road,s.b-side,s.b+side);
    edge(s,a-r,a+r);edge(s,b-r,b+r);
   }
  }
  if(end-start<.055f)continue;
  s.flags|=roadUnderpass;
  if(through){strips[i].flags=s.flags;continue;}
  auto section=s;
  for(int e:{0,1}){
   auto p=e?s.b:s.a;
   float clearance=db.ground(p)-p.y,space=(e?s.run()-end:start)-.22f;
   bool exterior=s.flags&(16<<e);
   if(clearance>(exterior?subwayRoof+.11f:2.1f)||clearance< -3.64f)continue;
   // A portal shared with a neighbouring strip must retain its grade.
   bool shared=false;
   if(exterior)for(u32 j:near(key(p)))if(j!=i){
    auto&t=strips[j];
    if(min(distance(p,t.a),distance(p,t.b))<.046f||
       (t.portal()&&distance(p,foot(p,t.a,t.b))<t.half+.11f)){shared=true;break;}
   }
   // Allow a short transition inside a longer run where a fixed
   // landing or an approach on the next arm limits its displacement.
   float room=s.run()*((s.flags&48)==48?.486f:exterior?.62f:(s.flags&48)?.33f:.44f);
   // A through arm can start less than a metre behind the kerb.
   // Localise the change of grade on that arm as well. Otherwise a
   // short stair at the kerb can pin the opposite end of the subway.
   if(room<1.6f)continue;
   float apron=min(room,clamp(space,exterior?4.05f:2.16f,7.85f));
   auto joint=mix(s.a,s.b,e?1.f-apron/s.run():apron/s.run());
   auto toe=exterior&&!shared&&!s.flight()?db.floorPoint(p,.197f):p;
   if(abs(toe.y-joint.y)>apron*.82f)toe=p;
   auto stairs=s;
   stairs.type=12;stairs.flags&=~(e?16:32);
   if(e){stairs.a=joint;stairs.b=toe;section.b=joint;}
   else{stairs.a=toe;stairs.b=joint;section.a=joint;}
   section.flags&=~(16<<e);
   add(stairs);
  }
  strips[i]=section;
 }
}

inline void Network::fitSubways(){
 fitCrossings();
 // Solve for additional depth, never raising a floor. A shared landing
 // has one displacement no matter which direction or tile is built first.
 // A flight can absorb more change than a through hall. Fit the original
 // level endpoints first, then carry any excess along the connected runs.
 struct Edge{u32 to;float forward,reverse;};
 struct Node{
  float drop=0,limit=1e6f;
  vector<Edge> edges;
 };
 vector<Node> nodes;
 vector<int> ends(strips.size()*2,-1);
 for(u32 i=0;i<strips.size();i++){
  auto&s=strips[i];if(!s.tube()||s.portal())continue;
  for(int e:{0,1}){
   auto p=e?s.b:s.a;int id=-1;
   bool fixed=(s.flags&(openLanding|(16<<e)))&&abs(p.y-db.ground(p))<.72f;
   for(u32 j:near(key(p))){
    auto&t=strips[j];if(j==i)continue;
    if(t.portal()){
     if(distance(p,foot(p,t.a,t.b))<t.half+.11f&&
        abs(p.y-foot(p,t.a,t.b).y)<.48f)fixed=true;
     continue;
    }
    for(int k:{0,1})if(distance(k?t.b:t.a,p)<.046f){
     if(!t.tube())fixed=true;
     else if(ends[2*j+k]>=0)id=ends[2*j+k];
    }
   }
   if(id<0){id=int(nodes.size());nodes.emplace_back();}
   ends[2*i+e]=id;
   if(fixed)nodes[id].limit=0;
  }
  auto a=ends[2*i],b=ends[2*i+1];
  if(a==b)continue;
  float rise=s.b.y-s.a.y,run=s.run();
  // The source can put several risers onto one very short vertex
  // interval. On a rebuilt crossing, start by lowering that high point
  // and let the next approach take up the surplus run.
  float grade=s.escalator()?.63f:s.type==12||s.type==13?.86f:s.type==11?.22f:.108f;
  float change=max(grade*run,abs(rise));
  if((s.flags&roadUnderpass)&&change>.86f*run){
   change=.86f*run;
   auto&upper=nodes[rise>0?b:a];
   upper.drop=max(upper.drop,abs(rise)-change);
  }
  // Keep the normal gentle grade for a through route. Where even a
  // repositioned approach cannot fit beneath a crossing, allow extra
  // steps on that arm before sacrificing the required headroom.
  // A short final approach can be recorded as the last straight
  // section of the tunnel. It can take steps up to a fixed pavement.
  bool approach=s.type==4&&(s.flags&48)&&!(s.flags&openLanding);
  float allowed=approach?max(change,.86f*run):(s.flags&roadUnderpass)?max(change,.82f*run):change;
  allowed=max(allowed,abs(rise));
  nodes[a].edges.push_back({u32(b),change-rise,allowed+rise});
  nodes[b].edges.push_back({u32(a),change+rise,allowed-rise});
  bool transition=(s.flags&roadUnderpass)&&!(s.flags&48);
  if(!transition&&(s.flight()||s.type==11||s.type==12||s.type==8||s.type==13))continue;
  // Elevated terminal halls and open-air parts of underpasses are also
  // classified as subway. Only excavate a below-ground corridor.
  if(!(s.flags&roadUnderpass)&&min(db.ground(s.a)-s.a.y,db.ground(s.b)-s.b.y)<.64f)continue;
  float need=subwayRoof+.11f-cover(s);
  // The ground model can sit above a pedestrian bridge, particularly
  // across a channel. Keep the same headroom under its actual soffit.
  if(!s.flight())for(auto j:neighbours(s)){
   auto&t=strips[j];float lo,hi;
   if(t.tube()||t.portal()||t.type!=2||abs(dot(t.axis(),s.axis()))>.93f)continue;
   if(!t.interval(s.a,s.b,s.half,.08f,-subwayRoof-.42f,-.79f,lo,hi))continue;
   for(float w:{lo,hi}){
    auto q=mix(s.a,s.b,w);
    need=max(need,q.y+subwayRoof+.11f+t.thickness()-foot(q,t.a,t.b).y);
   }
  }
  if(need<=0)continue;
  for(int id:{a,b})nodes[id].drop=max(nodes[id].drop,need);
 }
 // The first pass finds the least excavation satisfying all cover and
 // grade constraints. Limit it by how far each fixed mouth can descend
 // along those same edges, so a staircase can never detach from a kerb.
 std::priority_queue<pair<float,u32>> todo;
 for(u32 i=0;i<nodes.size();i++)if(nodes[i].drop>0)todo.emplace(nodes[i].drop,i);
 while(!todo.empty()){
  auto [h,i]=todo.top();todo.pop();
  if(h<nodes[i].drop)continue;
  for(auto [j,room,reverse]:nodes[i].edges)if(h-room>nodes[j].drop){
   nodes[j].drop=h-room;todo.emplace(h-room,j);
  }
 }
 for(u32 i=0;i<nodes.size();i++)if(nodes[i].limit==0)todo.emplace(0,i);
 while(!todo.empty()){
  auto [h,i]=todo.top();todo.pop();
  if(-h>nodes[i].limit)continue;
  for(auto [j,forward,room]:nodes[i].edges){
   float d=-h+room;
   if(d<nodes[j].limit){nodes[j].limit=d;todo.emplace(-d,j);}
  }
 }
 for(u32 e=0;e<ends.size();e++)if(ends[e]>=0){
  auto&v=nodes[ends[e]];
  (e%2?strips[e/2].b:strips[e/2].a).y-=min(v.drop,v.limit);
 }
 for(auto&s:strips)if(s.tube()&&!s.portal()&&((s.flags&roadUnderpass)||(s.type==4&&(s.flags&48)))&&
                      abs(s.a.y-s.b.y)>(s.type==11?.22f:.19f)*s.run())s.type=12;
}
}
