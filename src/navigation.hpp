#pragma once
#include "city.hpp"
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
 explicit WalkGraph(const Metro&m){for(auto f:m.links)add(*f);}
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
 bool in=false;
 for(size_t i=0,j=poly.size()-1;i<poly.size();j=i++){
  auto a=poly[i],b=poly[j];
  if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)in=!in;
 }
 return in;
}
struct Controls{
 float fwd=0,strafe=0,vertical=0;bool sprint=false,super=false,duck=false,jump=false;
};
struct Walker{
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
 void setCamera(Camera&c,float bob=1,float baseFov=66)const{
  float move=flying?0:clamp(length(v)/4,0.f,1.35f)*(jump>.01f?.2f:slide>0?.15f:1.f)*bob;
  vec3 r=forward(yaw+PI*.5f);
  float step=phase/PI;
  float a=phase+.13f*gait(step,137);
  float up=sin(2*a)*(.031f+.007f*gait(step,7945))+.005f*sin(4*a);
  float side=.026f*cos(a)+.008f*gait(step,501);
  c.eye=p+Y*(eyeH+jump+up*move-impact*bob)+r*side*move;
  float y=yaw+move*(.0028f*sin(a)+.0023f*gait(step,76));
  float angle=pitch+move*(.0038f*sin(2*a-.9f)+.0018f*gait(step,312))-.045f*impact*bob;
  c.dir=forward(y)*cos(angle)+Y*sin(angle);
  c.fov=baseFov+fov;c.roll=lean*bob+move*(.009f*cos(a+.4f)+.004f*gait(step,852));
  float dh=db.ground(p)-p.y;
  c.interior=indoors()?smoothstep(.2f,3.8f,dh):0;
 }
 bool insideBuilding(const City&city,vec3 q,float margin=.18f)const{
  // An entrance under a podium roof is an accessible void in the solid
  // building footprint. Only bypass the footprint at the link's true level.
  if(macchina::inside(q))return false;
  for(auto&m:city.stations)for(auto&t:m->doorways)
   if(t.linkContains(q,margin))return false;
  for(auto&[k,t]:city.tiles){
   if(t->lod<2||dist(center(k),q)>232)continue;
   for(auto&f:t->buildings){
    if(f.a>q.y+1.6f||f.b<q.y+.35f)continue;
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
 bool supports(City&city,vec3 q,float&y,int&next){
  float ground=city.surfaceHeight(q);float current=p.y;
  if(mode==-1&&macchina::near(q)){
   vec3 local=macchina::local(q);
   if(macchina::approach(local)){
    next=-1;y=macchina::height(local,ground);
    return !macchina::blocked(local);
   }
   if(macchina::exteriorDoor(q)){next=-1;y=macchina::height(local,ground);return true;}
  }
  next=mode;y=ground;
  // At a portal, respect the actual walking surface of the apron even
  // where the sampled terrain lies above or below the station floor.
  if(mode>=-3){
   const Threshold*hit=nullptr;float closest=1e6f;int station=-1;
   for(auto&m:city.stations){
    if(mode>=0&&mode!=m->id)continue;
    if(dist(q,m->s.platform)>620)continue;
    for(auto&t:m->doorways){
     if((mode<-1||abs(current-ground)>=4.4f)&&!t.walkway)continue;
     if(!t.includes(q)||abs(t.height(q)-current)>.52f)continue;
     float delta=t.along(q)-t.along(p);
     if(mode==-1&&t.along(q)<-.09f&&delta>=0)continue;
     float cost=abs(t.lateral(q))+abs(t.height(q)-current)*2.f;
     if(cost<closest){hit=&t;closest=cost;station=m->id;}
    }
   }
   if(hit){
    y=hit->height(q);float d=hit->along(q);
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
   Hit h=floorAt(*m,q,.63f,horiz(q-p));
   if(h.mode>=0){
    for(auto c:m->columns)if(abs(c.y-q.y)<1.9f&&dist(c,q)<.75f)return false;
    y=h.height;return true;
   }
   for(auto&other:city.stations)if(other->id!=mode&&dist(other->s.platform,p)<350){
    Hit h=floorAt(*other,q,.34f);if(h.mode>=0){y=h.height;next=h.mode;return true;}
   }
   bool exit=false;
   for(auto e:m->entries)if(dist(e->p[0],q)<6.5f&&abs(e->p[0].y-current)<1.5f)exit=true;
   if(!exit&&abs(current-ground)>1.05f)return false;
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
     Hit h=floorAt(*m,q,1.05f);if(h.mode>=0){next=m->id;y=h.height;return true;}
    }
   }
  }
  Hit hit;
  for(auto&[k,t]:city.tiles){
   if(t->lod!=2||dist(q,center(k))>245)continue;
   // An elevated OSM way is reachable only from its abutment or an
   // already supported adjacent deck. A crossing under a bridge must never
   // pull the player up onto an unrelated road at a different elevation.
   for(auto&f:t->roads){
    if(f.k!=2||!(f.flags&2048)||f.p.size()<2)continue;
    for(size_t j=1;j<f.p.size();j++){
     vec3 a=f.p[j-1],b=f.p[j];
     if(min(a.y,b.y)>current+.55f||max(a.y,b.y)<current-.55f)continue;
     auto x=foot(q,a,b);float d=dist(q,x);
     if(d>f.a*.5f-.06f||abs(x.y-current)>.56f)continue;
     float score=abs(x.y-current)+d*.012f;
     if(mode!=-4&&mode!=-3){
      // A person walking beneath the deck may cross its plan projection.
      if(abs(x.y-ground)>.27f)continue;
      auto tangent=unit(horiz(b-a));
      if(abs(dot(unit(horiz(q-p)),tangent))<.43f)continue;
     }
     if(score<hit.score)hit={x.y,score,-4,false};
    }
   }
   for(auto&f:t->bridges.edges){
    if(f.sub==10)continue;
    for(size_t j=1;j<f.p.size();j++){
     vec3 a=f.p[j-1],b=f.p[j];
     if(min(a.y,b.y)>current+.62f||max(a.y,b.y)<current-.62f)continue;
     auto x=foot(q,a,b);float d=dist(q,x);if(d>passageWidth(f)*.49f||abs(x.y-current)>.62f)continue;
     float score=d+.46f*abs(x.y-current);
     if(score<hit.score)hit={x.y,score,underground(f)?-2:-3,false};
    }
   }
  }
  if(hit.mode!=-1&&(mode<-1||abs(hit.height-ground)<.65f)){y=hit.height;next=hit.mode;return true;}
  if(mode<-1&&abs(current-ground)>1.07f)return false;
  next=-1;
  if(abs(ground-current)>1.31f&&mode==-1)return false;
  return !insideBuilding(city,q)&&!FairCourt::blocked(at(q,y));
 }
 bool move(City&city,vec3 delta){
  vec3 q=p+delta;int next;float y;
  if(!supports(city,q,y,next))return false;
  p=at(q,y);mode=next;return true;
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
  bool grounded=jump<=0;
  if(in.duck&&!prevDuck&&length(v)>5.1f&&grounded){slide=.77f;v*=1.13f;}
  prevDuck=in.duck;slide=max(0.f,slide-dt);
  float speed=in.super?12.8f:in.sprint?7.4f:3.85f;
  if(in.duck&&slide==0)speed=2.2f;
  if(in.jump&&grounded){fall=6.38f;slide=0;}
  fall-=17.9f*dt;jump+=fall*dt;
  impact*=exp(-12.f*dt);
  if(jump<=0){if(fall<-2)impact=min(.12f,-fall*.013f);fall=0;jump=0;}
  if(indoors()&&jump>1.13f){jump=1.13f;fall=min(fall,0.f);}
  if(slide>0)v=(v+wish*dt*1.65f)*exp(-1.32f*dt);
  else v=mix(v,wish*speed,1.f-exp(-(grounded?length(wish)<.1f?17.f:11.f:3.4f)*dt));
  vec3 step=horiz(v)*dt;
  if(length(step)>.00001f&&!move(city,step)){
   if(!move(city,X*step.x))v.x=0;
   if(!move(city,Z*step.z))v.z=0;
  }
  float run=length(v);
  phase+=run*dt*mix(2.42f,1.24f,smoothstep(3.f,11.f,run));
  lean=mix(lean,-dot(v,r)*.0028f-(slide>0?.048f:0),1-exp(-9*dt));
  fov=mix(fov,min(9.f,max(0.f,run-3.85f)*1.14f),1-exp(-5*dt));
  eyeH=mix(eyeH,slide>0?.82f:in.duck?1.13f:1.66f,1-exp(-15*dt));
 }
};
