#pragma once
#include "city.hpp"
#include "portal_paths.hpp"
// The routing graph follows the source XYZ vertices, including stepped and
// sloped links. Sub-centimetre snapping fixes file conversion noise only.
struct Path{
 vector<vec3> points;float length=0;string goal;int lifts=0;
};
struct WalkGraph{
 struct Edge{int to;float cost;int type;};
 vector<vec3> nodes;
 vector<vector<Edge>> links;
 map<array<int,3>,int> lookup;
 int node(vec3 p){
  int x=int(floor(p.x*100)),z=int(floor(p.z*100)),y=int(round(p.y*1000));
  for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++){
   auto it=lookup.find({x+dx,y,z+dz});
   if(it!=lookup.end()&&dist(nodes[it->second],p)<.0101f&&abs(nodes[it->second].y-p.y)<=.0011f)return it->second;
  }
  int id=nodes.size();lookup[{x,y,z}]=id;nodes.push_back(p);links.emplace_back();return id;
 }
 void add(const Feature&f){
  int prev=-1;
  for(vec3 p:f.p){
   int v=node(p);
   if(prev>=0&&v!=prev){
    float length=distance(nodes[prev],p);
    // Some surveyed links represent an entire winding flight by a very short
    // horizontal projection. Prefer a continuous staircase or a real lift.
    float slope=abs(nodes[prev].y-p.y)/max(.01f,dist(nodes[prev],p));
    float cost=length+(f.sub==10?(abs(nodes[prev].y-p.y)>.2f?34.f:0.f):
      slope>1.3f?900.f:slope>.84f?50.f:0.f);
    int type=(f.sub==10&&abs(nodes[prev].y-p.y)<=.26f)?1:f.sub;
    links[prev].push_back({v,cost,type});links[v].push_back({prev,cost,type});
   }prev=v;
  }
 }
 WalkGraph()=default;
 void extend(const Metro&m){for(auto f:m.links)add(*f);}
 explicit WalkGraph(const Metro&m){extend(m);}
 int nearest(vec3 p)const{
  int id=-1;float best=1e9;
  for(int i=0;i<int(nodes.size());i++){
   vec3 d=nodes[i]-p;float cost=dot(d,d)+8*d.y*d.y;
   if(cost<best){best=cost;id=i;}
  }return id;
 }
 Path route(vec3 p,vector<pair<vec3,string>> goals,bool reverse=false)const{
  Path result;float inf=1e9;int source=nearest(p);if(source<0)return result;
  vector<float> costs(nodes.size(),inf);costs[source]=0;
  vector<int> prev(nodes.size(),-1),type(nodes.size(),0);
  using Step=pair<float,int>;
  std::priority_queue<Step,vector<Step>,std::greater<Step>> q;q.push({0,source});
  while(!q.empty()){
   auto [cost,i]=q.top();q.pop();if(cost!=costs[i])continue;
   for(auto e:links[i])if(cost+e.cost<costs[e.to]){
    prev[e.to]=i;costs[e.to]=cost+e.cost;type[e.to]=e.type;q.push({costs[e.to],e.to});
   }
  }
  float best=inf;int chosen=-1;
  for(auto&[pt,name]:goals){
   int i=nearest(pt);if(i<0)continue;
   float gap=distance(pt,nodes[i]);float d=costs[i]+gap;
   if(d<best&&gap<14&&abs(pt.y-nodes[i].y)<2.2f){best=d;chosen=i;result.goal=name;}
  }
  if(chosen<0)return result;
  for(int i=chosen;i>=0;i=prev[i]){
   if(type[i]==10)result.lifts++;
   if(!result.points.empty())result.length+=distance(result.points.back(),nodes[i]);
   result.points.push_back(nodes[i]);
  }
  if(!reverse)std::reverse(result.points.begin(),result.points.end());return result;
 }
 Path toTrain(vec3 start,const Stop&stop,const string&label)const{
  auto path=route(start,{{stop.pad,label}});
  if(path.points.empty())return path;
  float gap=distance(path.points.back(),stop.pad);
  if(gap>.025f)path.points.push_back(stop.pad);
  path.length+=gap;return path;
 }
 // Prefer a real boarding point on the connected part of this level.
 // The final few metres from the graph vertex to the pad are included.
 Path departure(const Metro&m,vec3 p)const{
  Path best;float least=1e9;
  for(auto&board:m.survey.boards)if(board.departing()){
   auto label=board.line+(board.number.empty()?"":"   /   Platform "+board.number);
   auto way=route(p,{{board.pad,label}});
   if(way.points.empty())continue;
   float gap=distance(board.pad,way.points.back());
   float cost=way.length+gap+way.lifts*34.f;
   if(cost>=least)continue;
   if(gap>.025f)way.points.push_back(board.pad);
   way.length+=gap;least=cost;best=std::move(way);
  }
  return best;
 }
 Path exit(const Metro&m,vec3 p,bool reverse=false)const{
  vector<pair<vec3,string>> goals;for(auto f:m.entries)goals.push_back({f->p[0],f->name});
  auto path=route(p,goals,reverse);
  if(!path.points.empty()||goals.empty())return path;
  // A point may be nearer to a tiny disconnected fragment. Walk to another
  // start node only if the entire short approach is on one public floor.
  float best=1e9;
  for(vec3 q:nodes){
   if(distance(p,q)>4.5f||abs(p.y-q.y)>.12f)continue;
   bool visible=false;
   for(auto f:m.floors){
    if(abs(f->p.front().y-p.y)>.12f)continue;
    int j=0;for(;j<=32;j++)if(!contains(*f,mix(p,q,j/32.f)))break;
    if(j==33){visible=true;break;}
   }
   if(!visible)continue;
   auto r=route(q,goals,reverse);
   if(!r.points.empty()&&r.length+distance(q,p)<best){
    best=r.length+distance(q,p);path=std::move(r);path.length=best;
    if(reverse)path.points.push_back(p);else path.points.insert(path.points.begin(),p);
   }
  }
  return path;
 }
};
float rampDistance(vec3 p,const Feature&f,float* height=nullptr){
 auto a=f.p[0],b=f.p[1],q=foot(p,a,b);
 if(height)*height=q.y;return dist(p,q);
}
struct Hit{float height=0,score=1e6f;int mode=-1;bool slope=false;};
Hit floorAt(const Metro&m,vec3 p,float step=.63f,vec3 movement=vec3(0)){
 Hit h;float alignment=1;
 for(auto f:m.ramps){
  float y;float d=rampDistance(p,*f,&y);
  if(d>f->a*.5f+.09f||abs(p.y-y)>step)continue;
  float score=d*.27f+abs(p.y-y)*.57f;
  // At a folded stair, two sloping routes can share the same landing
  // and nearly the same horizontal projection. Use the first step away
  // from that landing to distinguish the flights, then follow the grade.
  if(len2(movement)>.00001f){
   auto a=f->p[0],b=f->p[1];
   if(distance(p,b)<distance(p,a))std::swap(a,b);
   auto axis=unit(horiz(b-a));
   if(distance(a,p)<.43f&&dot(movement,axis)>0)
    score+=min(.19f,max(0.f,1.f-dot(unit(movement),axis))*19.f);
  }
  if(score<h.score){
   h={y,score,m.id,true};
   alignment=abs(dot(unit(horiz(f->p[1]-f->p[0])),unit(movement)));
  }
 }
 // The first metre of a stair can overhang the horizontal return
 // corridor. When walking down that corridor, stay on its measured
 // centreline until the overlapping stair passes out of reach.
 if(h.slope&&alignment<.978f&&abs(h.height-p.y)>.007f&&len2(movement)>.00001f){
  auto heading=unit(movement);
  for(auto f:m.links)for(size_t i=1;i<f->p.size();i++){
   auto a=f->p[i-1],b=f->p[i];
   if(abs(a.y-p.y)>.105f||abs(b.y-p.y)>.105f||abs(a.y-b.y)>.045f)continue;
   if(abs(dot(unit(horiz(b-a)),heading))<.988f)continue;
   auto q=foot(p,a,b);
   if(dist(q,p)<.087f&&abs(q.y-p.y)<.074f)return {q.y,0.f,m.id,false};
  }
 }
 if(h.slope&&h.score<.39f)return h;
 for(auto f:m.floors){
  float y=f->p[0].y;float dy=abs(p.y-y);
  if(dy<=step&&dy+.41f<h.score&&contains(*f,p))h={y,dy+.41f,m.id,false};
 }
 if(h.mode>=0)return h;
 // Thin missing strips at landings remain traversable along actual mapped links.
 for(auto f:m.links){
  if(f->sub==10)continue;
  for(size_t j=1;j<f->p.size();j++){
   vec3 a=f->p[j-1],b=f->p[j];if(p.y<min(a.y,b.y)-step||p.y>max(a.y,b.y)+step)continue;
   auto q=foot(p,a,b);float d=distance(q,p);
   if(d<.89f&&abs(q.y-p.y)<step&&d<h.score)h={q.y,d,m.id,abs(a.y-b.y)>.2f};
  }
 }
 return h;
}
bool insidePoly(const vector<vec3>&poly,vec3 p){
 return walkway::within(poly,p);
}
namespace walkway {
// Follow the pitch used by fitout::flight on an unambiguous stair
// surface. A shared landing, lift or shallow ramp keeps its own level.
inline float stationTread(const Metro&m,vec3 p,float h){
 for(auto f:m.ramps){
  auto a=f->p[0],b=f->p[1];if(a.y>b.y)std::swap(a,b);
  if(h<a.y+.35f||h>b.y-.35f||abs(p.x-a.x)>abs(a.x-b.x)+f->a||
     abs(p.z-a.z)>abs(a.z-b.z)+f->a)continue;
  float run=dist(a,b);if(run<.43f||b.y-a.y<.2f)continue;
  int n=clamp(int(round((b.y-a.y)/(f->sub==8?.192f:.158f))),1,160);
  if(n<7||run/n>.81f)continue;
  float t=proj(p,a,b);
  if(t*n<3.f||t*n>n-3.f)continue;
  auto q=mix(a,b,t);
  if(abs(q.y-h)>.012f||dist(q,p)>f->a*.5f-.09f)continue;
  for(auto g:m.ramps){
   if(g==f)continue;
   auto r=foot(p,g->p[0],g->p[1]);
   if(abs(r.y-h)<.73f&&dist(r,p)<g->a*.5f+.19f)return h;
  }
  return mix(a.y,b.y,ceil(t*n-.00001f)/n);
 }
 return h;
}
// The interior flight mesh carries its grip just inside each stringer.
// Leave the end landings clear for turns. A measured through path has
// priority at a cut-out, as it does when fitting the station mesh.
inline bool stationRail(const Metro&m,vec3 p,vec3 q){
 for(auto f:m.ramps){
  auto a=f->p[0],b=f->p[1];
  if(p.y<min(a.y,b.y)-.49f||p.y>max(a.y,b.y)+.41f||abs(a.y-b.y)<.22f)continue;
  float half=f->a*.5f;
  if(half<.52f||abs(q.x-a.x)>abs(a.x-b.x)+half+.24f||abs(q.z-a.z)>abs(a.z-b.z)+half+.24f)continue;
  float l=dist(a,b);if(l<1.46f)continue;
  auto d=unit(horiz(b-a)),r=out(d);
  float z=dot(q-a,d);if(z<.38f||z>l-.38f)continue;
  float x=dot(q-a,r);
  float grip=(x>0?1.f:-1.f)*(half-(f->sub==8?.063f:.132f));
  float gap=abs(x-grip);
  if(gap>=(f->sub==8?.246f:.223f)||abs(dot(p-a,r)-grip)<=gap+.0001f)continue;
  if(abs(p.y-mix(a.y,b.y,z/l))>.46f)continue;
  // A stair shaft just below a street entrance is hidden by the
  // pavement apron. Do not extend its rail across that approach.
  if(std::any_of(m.doorways.begin(),m.doorways.end(),[&](const auto&t){
   float along=t.along(q);
   return !t.walkway&&along>t.run-.15f&&along<t.run+1.25f&&
          abs(t.lateral(q))<t.width*.5f+.09f&&abs(t.ground-p.y)<.29f;
  }))continue;
  auto opening=[&](const Feature&path){
   auto v=foot(q,path.p[0],path.p[1]);
   return dist(v,q)<.52f&&abs(v.y-p.y)<.29f;
  };
  if(std::any_of(m.survey.inlays.begin(),m.survey.inlays.end(),opening))continue;
  return true;
 }
 return false;
}
}
#include "motion.hpp"
#include "hillside_motion.hpp"
struct Controls{
 float fwd=0,strafe=0,vertical=0;bool sprint=false,super=false,duck=false,jump=false,walk=false;
};
struct Walker{
 Motion motion;
 hillside::Ride conveyor;
 // -1 street, -2 public subway, -3 footbridge, -4 road deck, nonnegative station index.
 vec3 p{},v{};int mode=-1;
 float yaw=3,pitch=.055f,fall=0,jump=0,impact=0,slide=0,eyeH=1.66f,phase=0,lean=0,fov=0;
 bool prevDuck=false,flying=false;
 void place(vec3 pos,float facing,int layer=-1){
  *this=Walker();p=pos;yaw=facing;pitch=0;mode=layer;
 }
 bool indoors()const{return mode>=0||mode==-2;}
 // Interpolate stride-specific motion. Replaying a walk never consumes a
 // random number from the city, and changing frame rate won't shake the lens.
 float gait(float t,u32 channel)const{
  int a=int(floor(t));float f=t-a;
  auto value=[&](int i){return (hash32(seed^hash32(channel+u32(i)))/2147483648.f)-1.f;};
  return mix(value(a),value(a+1),f*f*(3.f-2.f*f));
 }
 void setCamera(Camera&c,float bob=1,float baseFov=66,int lens=0)const{
  bool body=lens==cameraMode::Body;
  bool film=lens==cameraMode::Film;
  float speed=length(v);
  float amplitude=.62f*smoothstep(.04f,1.62f,speed)+.39f*smoothstep(1.62f,4.f,speed)+.32f*smoothstep(4.f,9.f,speed);
  float move=flying?0:amplitude*(jump>.01f?.2f:slide>0?.15f:1.f)*bob;
  vec3 r=forward(yaw+PI*.5f);
  float step=phase/PI;
  float a=phase+.13f*gait(step,137);
  float up=sin(2*a)*(.031f+.007f*gait(step,7945))+.005f*sin(4*a);
  float side=.026f*cos(a)+.008f*gait(step,501);
  float inertia=flying?0:bob*(body?2.45f:film?.71f:1.f);
  move*=body?1.49f:film?.73f:1.f;
  float mount=body&&!flying?min(.294f,max(0.f,eyeH-.82f)):.0f;
  float plant=motion.load*inertia;
  c.eye=p+Y*(eyeH-mount+jump+up*move-impact*bob-.032f*plant)+r*side*move;
  c.eye+=forward(yaw)*(.011f*move*cos(2*a)-motion.push.y*.00062f*inertia);
  float y=yaw+move*(.0028f*sin(a)+.0023f*gait(step,76));
  float angle=pitch+move*(.0038f*sin(2*a-.9f)+.0018f*gait(step,312))-.045f*impact*bob;
  float roll=lean*bob+move*(.009f*cos(a+.4f)+.004f*gait(step,852));
  angle+=inertia*(.006f*motion.grade-.00057f*motion.push.y)-.0105f*plant;
  roll-=inertia*(motion.turn.x*.0021f+motion.push.x*.00054f);
  if(body){
   y+=.012f*move*sin(a-.27f)-motion.turn.x*.015f*inertia;
   angle+=.014f*move*sin(2*a-.4f)-motion.turn.y*.012f*inertia-.042f;
   roll+=.019f*move*cos(a);
  }
  angle=clamp(angle,-1.553f,1.553f);
  c.dir=forward(y)*cos(angle)+Y*sin(angle);
  c.fov=clamp(baseFov+fov+(body?27.f:film?-9.f:lens==cameraMode::Tape?14.f:0.f),35.f,114.f);
  c.roll=clamp(roll,-.168f,.168f);
  float dh=db.ground(p)-p.y;
  c.interior=indoors()?smoothstep(.2f,3.8f,dh):0;
 }
 bool insideBuilding(const City&city,vec3 q,float margin=.18f)const{
  // An entrance under a podium roof is an accessible void in the solid
  // building footprint. Only bypass the footprint at the link's true level.
  if(macchina::inside(q))return false;
  for(auto&[k,t]:city.tiles)
   if(t->lod==2&&t->bridges.groundOpening(q,margin))return false;
  for(auto&m:city.stations)for(auto&t:m->doorways)
   if(t.linkContains(q,margin))return false;
  for(auto&[k,t]:city.tiles){
   if(t->lod<2||dist(center(k),q)>232)continue;
   for(auto&f:t->buildings){
    if(f.a>q.y+1.6f||f.b<q.y+.35f)continue;
    // At the ferry arcade the columns carry a roof over two public
    // levels. Its rectangular map outline is not a solid wall.
    if(f.id==ferry::arcade::building)continue;
    // The survey records the parapet above the open podium.
    if(f.id==choi_hung::garage&&q.y>=choi_hung::level-.12f)continue;
    if(dist(f.p[0],q)>86&&f.p.size()<15)continue;
    if(insidePoly(f.p,q))return true;
    if(margin>0)for(size_t i=0;i<f.p.size();i++){
     auto a=f.p[i],b=f.p[(i+1)%f.p.size()];
     if(abs(q.x-a.x)>abs(b.x-a.x)+margin||abs(q.z-a.z)>abs(b.z-a.z)+margin)continue;
     if(dist(foot(q,a,b),q)<margin)return true;
    }
   }
  }return false;
 }
 bool supports(City&city,vec3 q,float&y,int&next,float&stance){
  if(int held=conveyor.support(p,q,mode,y)){next=-3;return held>0;}
  if((mode==-1||mode==-3)&&ferry::arcade::blocked(p,q))return false;
  if(mode==-1){
   if(ozone::inside(p)){next=-1;y=ozone::level;return ozone::clear(q);}
   if(ferry::pierBlocked(p,q))return false;
   if(ferry::pierSupport(p,q,y)){next=-1;return true;}
  }
  float ground=city.surfaceHeight(q);float current=p.y;
  if(mode==-1&&!surface::trackMap().support(p,q,ground))return false;
  if(mode==-1&&lkf::blocked(q)&&!lkf::blocked(p))return false;
  if(mode==-1&&times_square::blocked(q)&&!times_square::blocked(p))return false;
  if(mode==-1&&temple_street::blocked(q)&&!temple_street::blocked(p))return false;
  if((mode==-1||mode==-3)&&choi_hung::onDeck(p)&&!choi_hung::opening(choi_hung::local(q))){
   next=-3;y=choi_hung::level;return choi_hung::clear(q);
  }
  if(mode==-1&&macchina::near(q)){
   vec3 local=macchina::local(q);
   if(macchina::approach(local)){
    next=-1;y=macchina::height(local,ground);
    return !macchina::blocked(local);
   }
   if(macchina::exteriorDoor(q)){next=-1;y=macchina::height(local,ground);return true;}
  }
  if(mode==-1){
   // A seamless street shop stays on the outdoor simulation clock.
   // Only the sill can cross the usual solid building footprint.
   if(int supported=city.stores.step(p,q,y)){next=-1;return supported>0;}
  }
  next=mode;y=ground;
  if(mode>=0)if(auto station=city.station(mode)){
   // Change ownership at the surveyed boundary, before a redundant
   // landing cap or an exit label can keep us on the previous floor.
   for(auto&join:interchange::joins(mode)){
    if(abs(p.y-join.p.y)>.49f||dist(q,join.p)>2.3f)continue;
    float z=join.along(q),x=abs(join.lateral(q));
    if(z<=.001f||z<=join.along(p)||x>join.half()+.19f)continue;
    auto other=city.station(join.other);if(!other)continue;
    if(x>join.half()-.23f)return false;
    auto hit=floorAt(*other,q,.49f,horiz(q-p));
    if(hit.mode<0)return false;
    y=hit.height;next=join.other;return true;
   }
   if(portals::mappedStep(*station,p,q,y)){
    y=walkway::stationTread(*station,q,y);next=mode;return true;
   }
  }
  // At a portal, respect the actual walking surface of the apron even
  // where the sampled terrain lies above or below the station floor.
  if(mode>=-3){
   const Threshold*hit=nullptr;float closest=1e6f;int station=-1;
   for(auto&m:city.stations){
    if(mode>=0&&mode!=m->id)continue;
    if(dist(q,m->s.platform)>620)continue;
    for(auto&t:m->doorways){
     if(t.transfer>=0&&mode>=0&&city.station(t.transfer))continue;
     if((mode<-1||abs(current-ground)>=4.4f)&&!t.walkway)continue;
     if(t.guarded(p,q))return false;
     if(!t.includes(q)||abs(t.height(q)-current)>.52f)continue;
     float delta=t.along(q)-t.along(p);
     if(mode==-1&&t.along(q)<-.09f&&delta>=0)continue;
     float cost=abs(t.lateral(q))+abs(t.height(q)-current)*2.f;
     if(cost<closest){hit=&t;closest=cost;station=m->id;}
    }
   }
   if(hit){
    y=hit->height(q);float d=hit->along(q);
    // Visiting an exit can place the walker just outside the named
    // station, facing back in. Turning away should also lead into the
    // adjoining concourse, not to the end of an artificial subway.
    if(hit->transfer>=0&&mode==-2&&d>.13f&&d>=hit->along(p)-.0001f)
     if(auto other=city.station(hit->transfer)){
      auto h=floorAt(*other,q,.51f,horiz(q-p));
      if(h.mode>=0){y=h.height;next=h.mode;return true;}
     }
    if(hit->walkway){
     // An internal path can cross this link again before it reaches
     // the platform. Keep the station floor connected at side openings.
     next=(d<.12f||(mode==station&&d<hit->run-.38f))?station:hit->walkway==4?-2:-3;
    }
    else next=d<.12f?station:d>hit->run-.06f?-1:mode;
    return true;
   }
  }
  if(mode>=0){
   auto*m=city.station(mode);if(!m)return false;
   if(walkway::stationRail(*m,p,q))return false;
   Hit h=floorAt(*m,q,.63f,horiz(q-p));
   if(h.mode>=0){
    for(auto c:m->columns)if(abs(c.y-q.y)<1.9f&&dist(c,q)<.75f)return false;
    y=h.slope?walkway::stationTread(*m,q,h.height):h.height;return true;
   }
   bool exit=false;
   for(auto e:m->entries)if(dist(e->p[0],q)<6.5f&&abs(e->p[0].y-current)<1.5f)exit=true;
   // A surveyed exit label can be at the foot of a staircase, several
   // metres below the street. Losing support beside that label must not
   // send the walker through the ceiling. Real apron and bridge surfaces
   // have already been checked above.
   if(abs(current-ground)>(exit?1.31f:1.05f))return false;
   next=-1;
  }else{
   for(auto&m:city.stations)if(dist(m->s.platform,q)<520){
    for(auto f:m->ramps){
     auto a=f->p[0],b=f->p[1];if(dist(q,a)>2&&dist(q,b)>2)continue;
     float height;
     if(rampDistance(q,*f,&height)>f->a*.46f||abs(height-current)>.78f)continue;
     auto top=abs(a.y-current)<abs(b.y-current)?a:b;
     if(dist(top,q)>2.18f)continue;
     if(dist(q,top)<dist(p,top)||dot(horiz(q-p),horiz(foot(q,a,b)-top))>0){
      next=m->id;y=height;return true;
     }
    }
    for(auto e:m->entries){
     if(dist(e->p[0],q)>2.55f||abs(e->p[0].y-current)>1.4f)continue;
     // This broad fallback is for approaching an opening. On the way
     // out it can pull the player back onto an overlapping station slab.
     bool apron=false;
     if(mode==-1&&dist(e->p[0],q)>dist(e->p[0],p)+.0001f){
      for(auto&t:m->doorways)if(!t.walkway&&t.along(p)>t.run&&t.along(q)>t.along(p)&&
         t.along(q)<t.run+.71f&&abs(t.lateral(q))<t.width*.5f-.23f&&
         abs(p.y-t.ground)<.2f&&abs(t.p.y-ground)>.24f){apron=true;break;}
     }
     if(apron&&!insideBuilding(city,q))continue;
     Hit h=floorAt(*m,q,1.05f);if(h.mode>=0){next=m->id;y=h.height;return true;}
    }
   }
  }
  bool leaving=false,approaching=false;
  Hit hit,pedestrian;const walkway::Strip*support=nullptr;
  auto heading=unit(horiz(q-p));
  auto&spans=walkway::network().strips;
  for(auto&[k,t]:city.tiles){
   if(t->lod!=2||dist(q,center(k))>245)continue;
   // An elevated OSM way is reachable only from its abutment or an
   // already supported adjacent deck. A crossing under a bridge must never
   // pull the player up onto an unrelated road at a different elevation.
   for(auto&f:t->roads){
    if(f.k!=2||!(f.flags&2048)||f.p.size()<2)continue;
    for(size_t j=1;j<f.p.size();j++){
     vec3 a=f.p[j-1],b=f.p[j];
     bool pastEnd=false,atFoot=false;
     if(f.sub==8&&(j==1||j+1==f.p.size())&&dist(q,foot(q,a,b))<f.a*.5f+.31f){
      for(int e:{0,1})if(e?j+1==f.p.size():j==1){
       auto tip=e?b:a;
       if(dist(q,tip)>6.38f)continue;
       walkway::FootwayEnd spur;if(!spur.fit(f,e))continue;
       auto&s=spur.ramp;
       float l=dot(q-s.a,s.axis());
       // Use the finite first step and the actual stepped grade.
       if(l<s.run()){
        if(l<-.012f){pastEnd=true;break;}
        atFoot=l<.42f;
        auto side=out(s.axis())*s.half;
        for(float sign:{-1.f,1.f}){
         auto z=side*sign;
         walkway::Barrier bar{s.a+z,s.b+z,.059f,.98f,-.31f};
         if(bar.blocks(p,q,eyeH+jump+.115f))return false;
        }
        a=at(s.a,s.height(l/s.run()));b=at(s.b,a.y);
        break;
       }
      }
     }
     if(pastEnd||min(a.y,b.y)>current+.55f||max(a.y,b.y)<current-.55f)continue;
     auto x=foot(q,a,b);float d=dist(q,x);
     if(d>f.a*.5f-.06f||abs(x.y-current)>.56f)continue;
     float score=abs(x.y-current)+d*.012f;
     if(mode!=-4&&mode!=-3){
      // A person walking beneath the deck may cross its plan projection.
      if(abs(x.y-ground)>(atFoot?.39f:.27f))continue;
      auto tangent=unit(horiz(b-a));
      if(abs(dot(unit(horiz(q-p)),tangent))<.43f)continue;
     }
     if(score<hit.score)hit={x.y,score,-4,false};
    }
   }
   t->bridges.ensure(k);
   // Use the finite tread or ramp rectangle. Clamped feet on a
   // centreline alone create semicircular invisible decks at every end.
   for(u32 index:t->bridges.decks){
    auto&s=spans[index];if(s.flags&hillside::conveyor)continue;
    if(min(s.a.y,s.b.y)>current+.62f||max(s.a.y,s.b.y)<current-.62f)continue;
    if(s.flags&48){
     if(s.leaving(q,heading,ground))leaving=true;
     if(s.leaving(q,-heading,ground))approaching=true;
    }
    auto d=s.axis();float l=s.run(),along=dot(q-s.a,d),side=abs(dot(q-s.a,out(d))-s.bias);
    if(along<-.016f||along>l+.016f||side>s.half+.003f)continue;
    float height=s.height(along/l),dy=abs(height-current);
    if(dy>.52f)continue;
    if(mode==-1){
     if(abs(height-ground)>.48f){
      // A street landing may be raised a kerb above the terrain.
      // Continue up the first riser only from the actual tread under
      // the previous foot, including the lip of an adjoining landing.
      float prev=dot(p-s.a,d);
      float surface=prev<.016f?s.a.y:prev>l-.016f?s.b.y:s.height(prev/l);
      if(abs(current-ground)<.12f||dy>.21f||abs(surface-current)>.025f)continue;
     }
     // Enter a sloping flight at a landing, not through its side.
     if(abs(s.b.y-s.a.y)>.25f&&min(along,l-along)>.52f&&abs(dot(heading,d))<.56f)continue;
    }
    float score=abs(dot(q-s.a,out(d)))+.25f*dy+.09f*(1.f-abs(dot(heading,d)));
    if(score<pedestrian.score){
     pedestrian={height,score,s.tube()?-2:-3,s.flight()};support=&s;
    }
   }
   for(auto&c:t->bridges.corners)if(abs(c.p.y-current)<.43f&&c.contains(q)&&
     (mode<-1||abs(c.p.y-ground)<.45f)&&pedestrian.mode==-1)
    pedestrian={c.p.y,4.f,c.tube?-2:-3,false};
  }
  // At a shared road abutment a flight can begin only centimetres
  // above the road. Follow the actual ramp when stepping into its mouth.
  bool joining=support&&(mode==-1||(mode==-4&&abs(current-ground)<.56f))&&
    (support->flags&48)&&support->podiumPath()&&
    min(dist(support->a,q),dist(support->b,q))<.64f&&abs(dot(heading,support->axis()))>.75f;
  if(pedestrian.mode!=-1&&(hit.mode==-1||mode==-3||mode==-2||joining||
    abs(current-pedestrian.height)<abs(current-hit.height)))hit=pedestrian;
  // Keep the actual top of an at-grade landing underfoot as it
  // merges into the street. A separate road above it isn't an exit.
  // Two descending arms can meet end to end. The other arm's pavement
  // reservation ends at the first tread of this one.
  bool descending=support&&(support->flags&walkway::roadUnderpass)&&hit.mode==-2&&support->flight()&&
      dot(heading,support->axis())*(support->b.y-support->a.y)<-.21f;
  if(leaving&&!descending&&abs(current-ground)<.53f&&
     (hit.mode==-4||hit.height<ground+.46f)){
   if(hit.mode!=-1&&hit.height<ground+.46f)y=max(ground,hit.height);
   next=-1;
  }else if(hit.mode!=-1&&(mode<-1||abs(hit.height-ground)<.65f)){
   y=hit.height;next=hit.mode;
  }else{
   if(mode<-1&&abs(current-ground)>.59f)return false;
   next=-1;
   if(abs(ground-current)>1.31f&&mode==-1)return false;
  }
  auto dest=at(q,y);
  float head=eyeH+.115f+jump;
  bool canDuck=jump==0&&(support||leaving||approaching||mode==-3);
  for(auto&[k,t]:city.tiles){
   if(t->lod!=2||dist(q,center(k))>245)continue;
   if(next==-1&&t->bank.guarded(p,dest,head))return false;
   if(mode==-1&&next==-1&&t->footway.blocks(t->posts.items,t->shopLimits,city.damage,p,dest,jump,head))return false;
   for(auto&bar:t->bridges.barriers)if(bar.blocks(p,dest,head))return false;
   // Check the underside separately from surface selection. A walking
   // player may pass below a high flight, but not through the low end.
   for(u32 index:t->bridges.decks){
    auto&s=spans[index];
    float dh=s.overhead(dest,head+s.thickness());
    if(dh>head+s.thickness()){
     // Ease the camera before crossing the leading edge. Look ahead
     // only across a public walking surface and only while moving.
     if(canDuck&&(s.flags&walkway::steelReturn)&&
        head>1.3f&&distance(p,dest)>.001f){
      float ahead=s.overhead(dest+heading*.38f,head+s.thickness())-s.thickness()-.135f;
      if(ahead>=1.13f&&ahead<stance)
       stance=mix(stance,ahead,min(1.f,dist(p,dest)*7.f));
     }
     continue;
    }
    // The deck skin above a flight was cut back to its actual width.
    if(support&&support->flight()&&!s.flight()&&dh<2.45f)continue;
    // A public staircase can fold over the approach with only enough
    // room for a crouched walker. Duck under that lip while keeping the
    // full physical clearance test everywhere else.
    if(canDuck&&(s.flags&walkway::steelReturn)){
     float room=dh-s.thickness()-.135f;
     if(room>=1.13f){stance=min(stance,room);continue;}
    }
    // Recover only when moving out of an existing overlap. Measure
    // both positions against the same finite, possibly folded soffit.
    if(s.overhead(p,head+s.thickness())<=dh)continue;
    return false;
   }
  }
  if(next==-4||next==-2)return true;
  if(FairCourt::blocked(dest))return false;
  if(!insideBuilding(city,dest))return true;
  // A measured station apron can end closer to the facade than our
  // shoulder margin. Allow the last step away from that edge. Neither
  // foot may pass through the solid building beyond the opening.
  if(next==-1&&mode==-1&&!insideBuilding(city,dest,0)){
   for(auto&m:city.stations)for(auto&t:m->doorways)
    if(!t.walkway&&t.includes(p,.41f)&&t.along(p)>=t.run&&t.along(q)>t.along(p)&&
       abs(t.ground-p.y)<.22f&&insideBuilding(city,p,.18f))return true;
  }
  if(next!=-3||!support||abs(dot(dest-support->a,out(support->axis()))-support->bias)>support->half-.19f)return false;
  // A mapped public corridor through a podium is a void only at this
  // level. Require a fitted aperture to enter through its exterior wall.
  for(auto&[k,t]:city.tiles)if(t->lod==2&&dist(q,center(k))<245&&t->bridges.openAt(dest))return true;
  if(mode==-3)for(auto&m:city.stations)for(auto&t:m->doorways)
   if(t.linkContains(p))return true;
  if(mode!=-3||!support->podiumPath())return false;
  if(insideBuilding(city,p,0.f))return true;
  // A flight can rise through the base of a raised podium while
  // remaining inside its plan. No exterior wall was crossed.
  if(insideBuilding(city,at(p,y),0.f)&&insideBuilding(city,dest,0.f))return true;
  // The first step can be under a podium, beyond the end of the
  // pavement opening but still within the surveyed stair footprint.
  for(auto&entry:city.tiles)if(entry.second->lod==2&&
    entry.second->bridges.groundOpening(p,0.f))return true;
  return false;
 }
 bool move(City&city,vec3 delta){
  // Long frame or replay deltas must not tunnel through a rail. Preserve
  // the all-or-nothing result used by the sliding fallback in tick().
  auto start=p;int layer=mode;float stance=eyeH;
  int parts=max(1,int(ceil(length(horiz(delta))/.175f)));
  for(int j=1;j<=parts;j++){
   auto q=at(start+delta*(float(j)/parts),p.y+delta.y/parts);int next;float y;
   if(mode==-3)conveyor.pass(p,q);
   if(!supports(city,q,y,next,stance)){p=start;mode=layer;return false;}
   p=at(q,y);mode=next;
  }
  eyeH=stance;return true;
 }
 void tick(City&city,Controls in,float dt){
  auto dir=forward(yaw),r=forward(yaw+PI*.5f);vec3 wish=dir*in.fwd+r*in.strafe;
  if(length(wish)>1)wish=normalize(wish);
  if(flying){
   vec3 fly=(dir*cos(pitch)+Y*sin(pitch))*in.fwd+r*in.strafe+Y*in.vertical;
   if(length(fly)>1)fly=normalize(fly);
   v=mix(v,fly*(in.super?94.f:in.sprint?36.f:9.f),1-exp(-6.f*dt));p+=v*dt;
   p=clamp(p,vec3(-34900,-120,-27900),vec3(28600,2200,19900));return;
  }
  vec3 initial=v;
  bool grounded=jump<=0;
  if(in.duck&&!prevDuck&&length(v)>5.1f&&grounded){slide=.77f;v*=1.13f;}
  prevDuck=in.duck;slide=max(0.f,slide-dt);
  bool walking=in.walk&&!in.sprint&&!in.super;
  float speed=in.super?12.8f:in.sprint?7.4f:walking?1.6f:3.85f;
  if(in.duck&&slide==0)speed=walking?1.04f:2.2f;
  if(in.jump&&grounded){fall=6.38f;slide=0;}
  fall-=17.9f*dt;jump+=fall*dt;
  impact*=exp(-12.f*dt);
  if(jump<=0){if(fall<-2)impact=min(.12f,-fall*.013f);fall=0;jump=0;}
  if(indoors()&&jump>1.13f){jump=1.13f;fall=min(fall,0.f);}
  if(slide>0)v=(v+wish*dt*1.65f)*exp(-1.32f*dt);
  else v=mix(v,wish*speed,1.f-exp(-(grounded?length(wish)<.1f?17.f:11.f:3.4f)*dt));
  vec3 step=horiz(v)*dt;
  conveyor.carry(p,mode,dt,jump==0);
  float before=p.y;
  if(length(step)>.00001f&&!move(city,step)){
   if(!move(city,X*step.x))v.x=0;
   if(!move(city,Z*step.z))v.z=0;
  }
  // Feet land on the rendered treads. Ease the lens over each nosing
  // with the existing eye spring, without changing jump or fall physics.
  float stance=slide>0?.82f:in.duck?1.13f:1.66f;
  if(motion.footfall(p.y-before,length(step),grounded&&jump<=0,dt)){
   // Fast stair runs should not gradually push a standing eye into
   // crouch, or cancel the act of crouching when descending.
   float correction=clamp((before-p.y)*.71f,-.139f,.139f);
   float low=max(.77f,min(eyeH,stance-.18f)),high=max(eyeH,stance+.16f);
   eyeH=clamp(eyeH+correction,low,high);
  }
  float run=length(v);
  motion.integrate(yaw,pitch,v,initial,p.y-before,dt);
  phase+=run*dt*Motion::cadence(run,walking);
  lean=mix(lean,-dot(v,r)*.0028f-(slide>0?.048f:0),1-exp(-9*dt));
  fov=mix(fov,min(9.f,max(0.f,run-3.85f)*1.14f),1-exp(-5*dt));
  bool rising=eyeH<stance-.00001f;
  eyeH=mix(eyeH,stance,1-exp(-15*dt));
  // A change of posture need not involve horizontal motion. Stop a
  // jump or standing up under a low stair before the camera reaches it.
  if((jump>0||rising)&&(mode>=-3)){
   float room=mode==-1?min(city.stores.headroom(p),ferry::pierCeiling(p)):1e6f;
   if(mode==-2){
    auto&net=walkway::network();
    for(u32 j:net.near(key(p))){
     auto&s=net.strips[j];float a,b;
     if(!s.tube()||s.portal()||!s.interval(p,p,.04f,.035f,-.08f,.22f,a,b))continue;
     room=min(room,foot(p,s.a,s.b).y+walkway::subwayRoof-.30f-p.y);
    }
   }
   if(mode==-1||mode==-3){
    const auto&net=walkway::network();
    auto&near=net.near(key(p));
    bool onFlight=false;
    if(mode==-3&&hillside::underfoot(p))room=min(room,2.117f);
    if(mode==-3)for(u32 j:near){
     auto&s=net.strips[j];float a,b;
     if(!s.portal()&&!s.tube()&&s.flight()&&s.interval(p,p,0,.016f,-.04f,.21f,a,b)){
      onFlight=true;break;
     }
    }
    for(u32 j:near){
     auto&s=net.strips[j];if(s.portal())continue;
     float height=s.overhead(p,3.54f);
     if(onFlight&&!s.flight()&&height<2.45f)continue;
     room=min(room,height-s.thickness()-.124f);
    }
   }
   for(auto&m:city.stations)for(auto&t:m->doorways)
    if(t.includes(p,.12f)&&abs(t.height(p)-p.y)<.38f&&abs(t.along(p))<.55f)
     room=min(room,t.p.y+2.24f-p.y);
   if(eyeH+jump>room){
    eyeH=min(eyeH,max(.77f,room));jump=max(0.f,room-eyeH);fall=min(fall,0.f);
   }
  }
 }
};
