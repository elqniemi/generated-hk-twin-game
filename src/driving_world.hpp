#pragma once
#include "navigation.hpp"
#include "road_tunnel_path.hpp"

// Keep the contact map independent of the visible tile set. A frame loading
// facades, a render skip or a change of quality must not remove a crash rail.
namespace driving_detail {
struct Road {
 vec3 a,b,d;
 float half,span;
 int flags,kind;
 u32 id;
 bool deck()const{return (flags&32)!=0;}
 float lift()const{return kind==6?.053f:.064f;}
};
struct Barrier {
 vec3 a,b;
 float radius,low,high;
 bool groundFixture=false;
};
struct Solid {
 vec2 lo,hi;
 float base,roof;
 vector<vec3> outline;
 bool near(vec3 q,float pad=0)const{
  return q.x>=lo.x-pad&&q.x<=hi.x+pad&&q.z>=lo.y-pad&&q.z<=hi.y+pad;
 }
};
struct District {
 vector<Road> roads;
 vector<Barrier> walls;
 vector<Solid> buildings;
 vector<Feature> loops;
 streets::Map survey;
 quays::Strip bank;
 bool detailed=false;
 void load(Key k){
  for(auto&f:db.blocks.load(k)){
   if(f.p.empty()||natureOpenBay(f))continue;
   vec3 a=f.p.back();
   auto lo=flat(a),hi=lo;
   for(auto b:f.p){
    lo=min(lo,flat(b));hi=max(hi,flat(b));
    walls.push_back({a,b,.055f,f.a,f.b});
    a=b;
   }
   buildings.push_back({lo,hi,f.a,f.b,std::move(f.p)});
  }
  for(auto&f:db.streets.load(k)){
   // Supported bores use their own continuous grade and parapets.
   // Never project an unmodelled tunnel onto the terrain above it.
   if(f.k!=2||f.sub>6||(f.flags&64))continue;
   float phase=f.b;
   for(size_t j=1;j<f.p.size();j++){
    vec3 a=f.p[j-1],b=f.p[j];
    float l=dist(a,b);if(l<.05f)continue;
    if((f.flags&32)&&!(f.flags&2048)){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
    vec3 d=horiz(b-a)/l;
    roads.push_back({a,b,d,f.a*.5f,l,f.flags,f.sub,f.id});
    // Match Surface::road's piers, including the arclength phase at a tile cut.
    if(f.flags&32)for(float t=27.f-fmod(phase,27.f);t<=l;t+=27.f){
     auto p=mix(a,b,t/l);
     float floor=db.ground(p),height=p.y-.71f;
     if(height-floor<1.6f)continue;
     vec3 axis=out(d)*max(0.f,min(3.12f,f.a*.38f)*.5f-.48f);
     walls.push_back({p-axis,p+axis,.78f,floor,height});
    }
    phase+=l;
   }
  }
 }
 void detail(Key k){
  detailed=true;survey.load(k);bank.load(k);loops=db.traffic.load(k);
  auto fence=[&](vec3 a,vec3 b,float radius,float height){
   float y=db.ground((a+b)*.5f);
   walls.push_back({a,b,radius,y-.35f,y+height,true});
  };
  for(auto&f:survey.paths)if(f.layer==streets::Fence||f.layer==streets::Planter)
   for(size_t i=1;i<f.p.size();i++){
    vec3 a=f.p[i-1],b=f.p[i];
    int n=1+int(dist(a,b)/4.f);
    for(int j=0;j<n;j++)
     fence(mix(a,b,float(j)/n),mix(a,b,float(j+1)/n),f.layer==streets::Fence?.055f:.165f,1.08f);
   }
  for(auto&m:survey.marks){
   if(m.layer==streets::Tree)fence(m.p,m.p,clamp(m.radius,.06f,.66f),4.f);
   if(m.layer==streets::Signal||m.layer==streets::Lamp||m.layer==streets::NamePlate)
    fence(m.p,m.p,.098f,3.8f);
  }
  survey.discardVectors();
 }
};

struct SurfaceHit {
 bool valid=false,deck=false;
 float height=0,rough=0;
 vec3 normal{};
};
struct Contact {
 vec3 normal{};
 float depth=0;
 vec3 velocity{};
};
// The same rounded footprint serves moving cars, scenery and a person
// walking round a parked car. Include the ends of the thin front wing.
inline Contact footprint(vec3 p,vec3 d,vec3 a,vec3 b,float radius){
 Contact result;
 if(dist(p,foot(p,a,b))>radius+2.54f)return result;
 auto disc=[&](vec3 c,float r){
  vec3 delta=horiz(c-foot(c,a,b));
  float l=length(delta),depth=radius+r-l;
  if(depth>result.depth)result={unit(delta,-d),depth,vec3(0)};
 };
 disc(p+1.29f*d,1.01f);
 disc(p+.32f*d,.91f);
 disc(p-.66f*d,.96f);
 disc(p-1.54f*d,.86f);
 for(float s:{-1.f,1.f}){
  disc(p+2.02f*d+out(d)*(.57f*s),.305f);
  disc(p-1.78f*d+out(d)*(.76f*s),.304f);
 }
 return result;
}
struct Traffic {
 vec3 a,b,velocity;
 float radius;
 u32 id;int type;float travel;
};
struct Streets {
 map<Key,District> cache;
 vector<const Road*> roads;
 vector<const Barrier*> walls;
 vector<const Solid*> solids;
 vector<const Feature*> loops;
 vector<Traffic> cars;
 vec3 focus{1e6f};
 float covered=0;
 static float tileDistance(Key k,vec3 p){
  return length(max(abs(flat(center(k)-p))-vec2(T*.5f),vec2(0)));
 }
 void collect(vec3 p,float radius=18){
  if(covered==radius&&dist(focus,p)<8.f)return;
  focus=p;covered=radius;
  roads.clear();walls.clear();solids.clear();loops.clear();
  // Road fragments are owned by their first vertex and may span almost
  // 190 metres. Only decode dense pavement vectors within the contact area.
  for(auto it=cache.begin();it!=cache.end();){
   if(tileDistance(it->first,p)>radius+215.f)it=cache.erase(it);
   else ++it;
  }
  auto base=key(p);
  int count=int(ceil((radius+196.f)/T));
  std::set<u32> seen;
  for(int i=-count;i<=count;i++)for(int j=-count;j<=count;j++){
   Key k(base.first+i,base.second+j);
   float d=tileDistance(k,p);if(d>radius+196.f)continue;
   auto [it,first]=cache.try_emplace(k);
   auto& area=it->second;
   if(first)area.load(k);
   if(d<radius+14.f){
    if(!area.detailed)area.detail(k);
    for(auto&f:area.loops)if(seen.insert(f.id).second)loops.push_back(&f);
   }
   for(auto&r:area.roads)if(dist(p,foot(p,r.a,r.b))<radius+r.half+7)roads.push_back(&r);
   for(auto&w:area.walls)if(dist(p,foot(p,w.a,w.b))<radius+w.radius)walls.push_back(&w);
   for(auto&f:area.buildings)if(f.near(p,radius))solids.push_back(&f);
  }
 }
 int material(vec3 q)const{
  auto it=cache.find(key(q));
  return it==cache.end()?0:it->second.survey.atPoint(q);
 }
 float terrain(vec3 q)const{
  float h=db.ground(q);
  auto it=cache.find(key(q));
  return it==cache.end()?h:it->second.bank.onBank(q,h);
 }
 float ground(vec3 q)const{
  int k=material(q);return terrain(q)+(k?streets::top(k):.064f);
 }
 // A sloping lane can climb into the underside of an elevated podium
 // without crossing a single wall. Check the volume at the new level.
 bool occupied(vec3 q,float height=1.12f)const{
  if(road_tunnels::locate(q).level(q))return false;
  if(macchina::forecourt(q)||FairCourt::blocked(q))return true;
  for(auto*f:solids)
   if(f->base<q.y+height&&f->roof>q.y+.12f&&f->near(q)&&insidePoly(f->outline,q))return true;
  return false;
 }
 // Resolve each surface by its horizontal footprint and its actual grade.
 // Only nearby abutments can transfer a vehicle from ground to a deck.
 SurfaceHit support(vec3 q,vec3 facing,bool deck,float step=.43f)const{
  auto bore=road_tunnels::locate(q);
  if(bore.level(q,step)&&(deck||bore.depth()<0)){
   // Cut-and-cover ends meet the ordinary road at grade. Within the
   // tube, stay on the same level even under a quay or another bridge.
   return {true,true,bore.p.y,0,-sign(bore.offset)*out(bore.dir)};
  }
  const int type=material(q);
  float floor=terrain(q);
  float y=floor+(type?streets::top(type):.064f);
  float edge=1e6f,match=1e6f;
  vec3 inward{};
  SurfaceHit bridge;
  for(auto*r:roads){
   vec3 near=foot(q,r->a,r->b),delta=horiz(near-q);
   float gap=length(delta)-r->half;
   if(!r->deck()){
    if(gap<edge){
     edge=gap;inward=unit(delta,-facing);
     if(!type)y=floor+r->lift();
    }
    continue;
   }
   float t=dot(q-r->a,r->d);
   float end=max(-t,t-r->span);
   // Mitered joins extend a little past the perpendicular at bends.
   // Accept an overhang only when already supported by that deck.
   if(end>(deck?.39f:.09f)||gap>1.5f)continue;
   float level=near.y+r->lift(),diff=abs(level-q.y);
   if(diff>step)continue;
   if(!deck){
    if(abs(dot(facing,r->d))<.64f||gap>-.94f)continue;
    // The survey stores an abutment at the centreline. A lane can
    // have a few more centimetres of crossfall by the outside kerb.
    if(abs(level-y)>.28f&&(end<-.7f||abs(near.y-db.ground(near))>.14f))continue;
   }
   float score=diff+.32f*max(gap+.98f,0.f)+.008f*abs(dot(q-near,out(r->d)));
   if(score>=match)continue;
   match=score;
   bridge={gap<-.94f,true,level,0,unit(delta,-facing)};
  }
  if(bridge.deck&&(bridge.valid||abs(y-q.y)>.33f))return bridge;
  bool road=type==1||type==2||type==10;
  bool okay=(road||edge<1.85f)&&floor>.76f&&abs(y-q.y)<step;
  float rough=streets::raised(type)?1.f:road?0.f:smoothstep(-.82f,.83f,edge);
  return {okay,false,y,rough,inward};
 }
 void traffic(vec3 p,float clock,float range=15.f){
  sampleTraffic(cars,p,clock,range);
 }
 void sampleTraffic(vector<Traffic>&output,vec3 p,float clock,float range)const{
  output.clear();
  for(auto*f:loops)roadflow::vehicles(*f,clock,[&](const roadflow::Car&car,roadflow::Motion motion,float t){
   vec3 d=X,q=along(f->p,t,f->a,d);
   if(dist(q,p)>range+car.length*.5f)return;
   auto a=along(f->p,t+2.6f,f->a,d),b=along(f->p,t+f->a-2.6f,f->a,d);
   d=unit(horiz(a-b));q=db.floorPoint(q,.074f);
   vec3 axis=d*((car.length-car.width)*.5f);
   Traffic body{q-axis,q+axis,d*motion.speed,car.width*.5f,car.id,car.type,motion.travel};
   for(auto&c:output){
    float gap=body.radius+c.radius+.44f;
    if(distance(body.a,foot(body.a,c.a,c.b))<gap||distance(body.b,foot(body.b,c.a,c.b))<gap||
       distance(c.a,foot(c.a,body.a,body.b))<gap||distance(c.b,foot(c.b,body.a,body.b))<gap)return;
   }
   output.push_back(body);
  });
 }
 Contact contact(vec3 p,vec3 d,float margin=0,bool vehicles=true,bool deck=false)const{
  Contact result;
  auto hit=[&](vec3 a,vec3 b,float radius,vec3 velocity){
   auto next=footprint(p,d,a,b,radius+margin);
   if(next.depth>result.depth)result={next.normal,next.depth,velocity};
  };
  auto bore=road_tunnels::locate(p);
  for(auto&seg:road_tunnels::network().nearby(p)){
   auto&a=seg.a();auto&b=seg.b();
   auto q=foot(p,a.p,b.p);
   if(p.y<q.y-1.08f||p.y>q.y+.92f||dist(p,q)>seg.bore->half+max(a.flare,b.flare)+3.f+margin)continue;
   for(float side:{-1.f,1.f}){
    float x=side*(seg.bore->half+.12f);
    hit(a.rim(x),b.rim(x),.12f,vec3(0));
   }
  }
  if(!bore.level(p))for(auto*w:walls)if(w->low<p.y+1.02f&&w->high>p.y+.11f){
   // Surveyed posts belong to the street underneath an overpass.
   // No tall post at a crossing should become an invisible deck wall.
   if(deck&&w->groundFixture&&p.y-w->low>1.55f)continue;
   hit(w->a,w->b,w->radius,vec3(0));
  }
  if(vehicles&&!(bore.level(p)&&bore.depth()>=0))for(auto&c:cars)if(abs(c.a.y-p.y)<1.14f)hit(c.a,c.b,c.radius,c.velocity);
  return result;
 }
 float cameraRange(vec3 start,vec3 end)const{
  float fraction=1.f;
  vec3 ray=end-start,travel=horiz(ray);
  float l2=len2(travel);if(l2<.0001f)return fraction;
  // Cast a lens with a small radius against the same rounded obstacles
  // as the wheels. A centre-line intersection misses grazing angles, the
  // ends of short fences and any obstacle containing just the eye.
  auto trim=[&](vec3 a,vec3 b,float radius,float low,float high){
   if(high<min(start.y,end.y)-.17f||low>max(start.y,end.y)+.17f)return;
   float clearance=radius+.17f;
   auto limit=[&](float t){
    if(t<=0||t>=fraction)return;
    float y=start.y+t*ray.y;
    if(y>=low-.17f&&y<=high+.17f)fraction=t;
   };
   auto cap=[&](vec3 centre){
    vec3 delta=horiz(centre-start);
    float t=dot(delta,travel)/l2;
    float h2=sq(clearance)-len2(delta-travel*t);
    if(h2>0)limit(t-sqrt(h2/l2));
   };
   vec3 edge=horiz(b-a);
   float span=len2(edge);
   if(span<.0001f){
    // Let a narrow lamp post pass across the scene without yanking the
    // chase camera upwards. Only shorten the boom close to the lens.
    if(dist(a,end)<clearance+.23f||radius>.36f)cap(a);
    return;
   }
   vec3 n=out(edge);
   float side=dot(start-a,n),speed=dot(travel,n);
   if(side*speed<0){
    float t=(abs(side)-clearance*sqrt(span))/abs(speed);
    float at=dot(start-a+travel*t,edge);
    if(at>=0&&at<=span)limit(t);
   }
   cap(a);cap(b);
  };
  auto bore=road_tunnels::cameraPosition(start);
  for(auto&seg:road_tunnels::network().nearby(start)){
   auto&a=seg.a();auto&b=seg.b();
   float h=seg.bore->depth(.5f*(a.s+b.s))>=0?road_tunnels::clearance:
     max(seg.bore->parapet(a.s),seg.bore->parapet(b.s));
   for(float side:{-1.f,1.f}){
    float x=side*(seg.bore->half+.12f);
    trim(a.rim(x),b.rim(x),.14f,min(a.p.y,b.p.y)-.1f,max(a.p.y,b.p.y)+h);
   }
  }
  if(bore&&bore.depth()>=0)return fraction;
  for(auto*w:walls)trim(w->a,w->b,w->radius,w->low,w->high);
  for(auto&c:cars)trim(c.a,c.b,c.radius,c.a.y,c.a.y+(c.type==2?4.4f:c.type==3?2.9f:1.55f));
  return fraction;
 }
 // Limit a high orbit under a flyover. The underside and the camera ray
 // are both linear along the portion inside each road segment, so checking
 // the two clipped endpoints also covers a beam crossing the middle.
 float cameraCeiling(vec3 start,vec3 end)const{
  vec3 ray=end-start;
  float cap=end.y;
  auto bore=road_tunnels::cameraPosition(start);
  if(bore){
   auto eye=road_tunnels::locate(end,.45f);
   if(bore.depth()>-8.f||(eye&&eye.depth()>=0)){
    // Reserve room below the chamfers, lane signals and fan housings.
    return min(cap,(eye?eye.p.y:bore.p.y)+4.02f);
   }
  }
  for(auto*f:solids){
   float slab=f->base-.18f;
   if(slab<=start.y+.04f||slab>=cap)continue;
   vec3 crossing=start+ray*((slab-start.y)/ray.y);
   if(f->near(crossing)&&insidePoly(f->outline,crossing))cap=slab;
  }
  for(auto*r:roads)if(r->deck()){
   float first=0,last=1;
   auto clip=[&](vec3 axis,float lo,float hi){
    float a=dot(start-r->a,axis),slope=dot(ray,axis);
    if(abs(slope)<.0001f)return a>=lo&&a<=hi;
    float x=(lo-a)/slope,y=(hi-a)/slope;
    first=max(first,min(x,y));last=min(last,max(x,y));
    return first<=last;
   };
   if(!clip(r->d,-.14f,r->span+.14f)||!clip(out(r->d),-r->half-.16f,r->half+.16f))continue;
   for(float t:{first,last})if(t>.0001f){
    float u=clamp(dot(start+ray*t-r->a,r->d)/r->span,0.f,1.f);
    float slab=mix(r->a.y,r->b.y,u)-.71f-.18f;
    if(slab>start.y+.14f)cap=min(cap,start.y+(slab-start.y)/t);
   }
  }
  return cap;
 }
};
} // namespace driving_detail
