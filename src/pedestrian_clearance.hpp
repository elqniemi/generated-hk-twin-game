#pragma once
#include "footway_collision.hpp"
#include "traffic.hpp"
#include "walkway.hpp"

// Walkers retain their surveyed centreline and timetable. At a local
// obstruction, intersect its footprint with the walker's lateral axis and
// take the closest free interval. No camera-dependent route state.
namespace pedestrians {
// The same lateral track is used in both directions. Ease the final
// stride and turn through the endpoint without reversing the track.
struct Step {
 float station,turn;
 bool returning;
 Step(float t,float span,u32 id){
  returning=t>span;
  station=returning?2*span-t:t;
  constexpr float radius=.47f;
  float u=min(station,span-station)/radius;
  turn=0;
  if(u>=1.f)return;
  bool end=station>span*.5f;
  float s=radius*u*u*(2.f-u);
  station=end?span-s:s;
  float sign=(end!=returning)?1.f:-1.f;
  turn=sign*((id&1u)?.5f:-.5f)*PI*(1.f-smoothstep(0.f,1.f,u));
 }
 static vec3 facing(vec3 d,float turn){return turn==0?d:d*cos(turn)+out(d)*sin(turn);}
};
struct Box {
 vec2 center,axis,half;
 static bool range(float x,float slope,float extent,float&lo,float&hi){
  if(abs(slope)<.00001f)return abs(x)<=extent;
  float a=(-extent-x)/slope,b=(extent-x)/slope;
  lo=max(lo,min(a,b));hi=min(hi,max(a,b));
  return lo<=hi;
 }
 bool section(vec2 q,vec2 d,float&lo,float&hi)const{
  vec2 side(-axis.y,axis.x),v=q-center;
  lo=-1e3f;hi=1e3f;
  return range(dot(v,axis),dot(d,axis),half.x,lo,hi)&&range(dot(v,side),dot(d,side),half.y,lo,hi);
 }
};
struct Clearance {
 static constexpr float reach=1.36f,lead=1.274f,shoulder=.32f;
 vec3 p,d,r;
 bool umbrella;
 array<Box,32> boxes;
 int count=0;
 bool overflow=false;
 Clearance(vec3 point,vec3 facing,bool wet):p(point),d(unit(horiz(facing),Z)),r(out(d)),umbrella(wet){}
 vec2 local(vec3 v)const{return {dot(r,v),dot(d,v)};}
 void box(vec3 center,vec3 along,float a,float b,float margin){
  if(len2(horiz(center-p))>sq(a+b+margin+2.172f))return;
  auto c=local(center-p),axis=local(along);
  a+=margin;b+=margin;
  if(abs(c.x)>abs(axis.x)*a+abs(axis.y)*b+reach||abs(c.y)>abs(axis.y)*a+abs(axis.x)*b+lead)return;
  if(count==int(boxes.size())){overflow=true;return;}
  boxes[count++]={c,axis,{a,b}};
 }
 void segment(vec3 a,vec3 b,float radius,float height){
  if(p.y+2.11f<min(a.y,b.y)||p.y>max(a.y,b.y)+height-.032f)return;
  if(abs(p.z-a.z)>abs(b.z-a.z)+radius+2.68f)return;
  auto nearest=foot(p,a,b);
  if(p.y>nearest.y+height-.034f||p.y+2.108f<nearest.y)return;
  bool canopy=umbrella&&nearest.y+height>p.y+1.79f;
  box((a+b)*.5f,unit(horiz(b-a),r),dist(a,b)*.5f,0,radius+(canopy?.614f:shoulder));
 }
 void vehicle(vec3 center,vec3 axis,float length,float width){
  if(abs(center.y-p.y)>1.48f)return;
  box(center,unit(horiz(axis),d),length,width,shoulder+.056f);
 }
 template<class Lot>void shop(const Lot&v){
  if(abs(p.y-v.p.y)>.697f)return;
  // Include fitted returns, the actual motor track and a clear landing.
  auto center=v.frontage()-v.n*(v.depth*.5f);
  box(center,v.r,v.span()*.5f,v.depth*.5f,umbrella?.721f:.432f);
  box(v.entry(-.252f),v.r,v.gap*.5f,.219f,.321f);
 }
 bool free(vec2 at)const{
  if(overflow)return false;
  for(int i=0;i<count;i++){
   auto&b=boxes[i];
   vec2 v=at-b.center;
   if(abs(dot(v,b.axis))<b.half.x&&abs(v.x*b.axis.y-v.y*b.axis.x)<b.half.y)return false;
  }
  return true;
 }
 // Select the connected interval around the nominal path. A softened
 // extension in front of and behind each obstacle blends the sidestep
 // before contact. Real intersections always retain their full width.
 vec2 offsets(float z,bool anticipate)const{
  vec2 range(0);
  bool changed;
  int passes=0;
  do{
   changed=false;
   for(int i=0;i<count;i++){
    auto&b=boxes[i];
    float lo,hi;
    bool direct=b.section({0,z},{1,0},lo,hi);
    if(!direct&&anticipate){
     float a,c;
     if(!b.section({0,z},{0,1},a,c))continue;
     float near=clamp(0.f,a,c);
     if(abs(near)>=lead)continue;
     float target=z+clamp(near+(near>0?.29f:-.29f),a,c);
     if(!b.section({0,target},{1,0},lo,hi))continue;
     if(lo< -reach&&hi>reach)continue;
     float fade=1.f-smoothstep(0.f,lead,abs(near));
     lo*=fade;hi*=fade;
    }else if(!direct)continue;
    if(lo>range.y||hi<range.x)continue;
    if(lo<range.x){range.x=lo;changed=true;}
    if(hi>range.y){range.y=hi;changed=true;}
   }
  }while(changed&&++passes<count);
  return range;
 }
 // A wide obstacle may leave no way past on either side. Stay on the
 // route at the approaching edge instead of weaving through its centre.
 float wait()const{
  float stop=0;
  for(int pass=0;pass<count;pass++){
   float next=stop;
   for(int i=0;i<count;i++){
    float a,b;
    if(boxes[i].section({0,0},{0,1},a,b)&&a<=stop&&b>=stop)next=min(next,a-.056f);
   }
   if(next==stop)break;
   stop=next;
  }
  return stop;
 }
 template<class Allow>
 bool choose(u32 id,vec2&shift,Allow&&allow)const{
  if(overflow)return false;
  shift=vec2(0);
  if(!count)return true;
  auto candidates=offsets(0,true);
  // Nearly symmetrical passages use a persistent side. Otherwise an
  // angled fence can reverse the preferred shoulder in a few centimetres.
  bool reverse=abs(d.x)>abs(d.z)?d.x<0:d.z<0;
  bool even=abs(candidates.x+candidates.y)<.146f*(candidates.y-candidates.x);
  bool right=even?(bool(id&1u)!=reverse):abs(candidates.x)>candidates.y;
  for(int i:{0,1}){
   float delta=candidates[right!=bool(i)];
   if(abs(delta)>0)delta+=delta>0?.006f:-.006f;
   if(abs(delta)<=reach&&free({delta,0})&&allow(p+r*delta)){shift={delta,0};return true;}
  }
  if(free({0,0}))return true;
  float stop=wait();
  if(stop< -2.13f||stop>=0||!free({0,stop})||!allow(p+d*stop))return false;
  shift={0,stop};return true;
 }
};

// Reserve only the cloth, after all bodies have passed the original
// clearance test. An umbrella cannot claim another walker's side of the
// perpendicular bisector, even if they turn round in the same frame.
struct Canopy {
 vec3 p,rim;
 float radius,available;
 Canopy(vec3 carrier,vec3 centre,float width):p(carrier),rim(centre),radius(width),available(width){}
 void person(vec3 q,bool umbrella){
  vec3 v=horiz(q-p);
  float d2=len2(v);
  if(d2<.001f||d2>4.41f||abs(q.y-p.y)>.75f)return;
  if(umbrella)available=min(available,(.5f*d2-dot(rim-p,v))/sqrt(d2)-.026f);
  else available=min(available,dist(rim,q)-.208f);
 }
 template<class Lot>void shop(const Lot&v){
  if(abs(p.y-v.p.y)>.732f)return;
  vec3 q=v.local(rim);
  if(q.z< -radius-.245f||q.z>v.depth+radius)return;
  float side=max(q.x-v.rightPier,-q.x-v.leftPier)-.5f*v.width;
  // Include corner returns and the entrance header, even with both
  // leaves fully retracted.
  float door=abs(q.x-v.door)-.5f*v.gap;
  float wall=max(side,max(-q.z,q.z-v.depth));
  available=min(available,min(wall-.039f,max(door,max(q.z-.128f,-q.z-.242f))));
 }
 void roof(float gap){
  // Spread the runner travel across the last full walking stride.
  available=min(available,radius*clamp(gap/1.82f,0.f,1.f));
 }
 void deck(const walkway::Strip&s){
  if(abs(p.x-s.a.x)>abs(s.b.x-s.a.x)+s.half+abs(s.bias)+1.4f||
     abs(p.z-s.a.z)>abs(s.b.z-s.a.z)+s.half+abs(s.bias)+1.4f)return;
  vec3 axis=s.axis();
  float along=dot(p-s.a,axis),length=s.run();
  float gap=max(abs(dot(p-s.a,out(axis))-s.bias)-s.half,max(-along,along-length));
  if(gap>1.17f)return;
  float above=s.height(along/max(length,.01f))-p.y;
  // A covered way at the walker's level, or a deck immediately overhead.
  if((abs(above)<.62f&&(s.covered()||(s.flags&walkway::sheltered)))||(above>1.57f&&above<5.68f))roof(gap);
 }
 float opening()const{return clamp(available/radius,0.f,1.f);}
};

template<class Town,class Vehicles,class Ped>
bool place(const Town&city,const Vehicles&cars,Ped&w){
 if(w.inside)return true;
 Clearance lane(w.p,w.d,w.wet);
 auto lo=key(w.p-vec3(3.71f)),hi=key(w.p+vec3(3.71f));
 for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
  auto it=city.tiles.find({x,z});if(it==city.tiles.end()||it->second->lod!=2)continue;
  auto&t=*it->second;
  t.footway.nearby(w.p.x,3.01f,[&](int i){
   if(i>=0){
    auto&o=t.posts.items[i];
    if(!city.damage.broken(o))lane.segment(o.p-o.halfSpan,o.p+o.halfSpan,o.radius(),o.height());
   }else{
    auto&o=t.shopLimits[-i-1];lane.segment(o.a,o.b,o.radius,o.height);
   }
   return false;
  });
  for(auto&bar:t.bridges.barriers){
   if(abs(w.p.x-bar.a.x)>abs(bar.b.x-bar.a.x)+bar.width+2.71f)continue;
   lane.segment(bar.a+Y*bar.base,bar.b+Y*bar.base,bar.width,bar.top-bar.base);
  }
 }
 for(auto&[id,s]:city.stores.live)lane.shop(s->plan);
 for(auto&v:cars){
  auto center=(v.a+v.b)*.5f;
  if(abs(center.x-w.p.x)>abs(v.b.x-v.a.x)*.5f+v.width+3.f||
     abs(center.z-w.p.z)>abs(v.b.z-v.a.z)*.5f+v.width+3.f)continue;
  lane.vehicle(center,v.b-v.a,(dist(v.a,v.b)+v.width)*.5f,v.width*.5f);
 }
 auto&traffic=roadflow::response::world;
 auto&player=traffic.car;
 if(traffic.edition==seed&&len2(player.d)>.5f)lane.vehicle(player.p,player.d,player.halfLength,player.halfWidth);
 auto road=[&](vec3 p){
  auto it=city.tiles.find(key(p));
  if(it==city.tiles.end())return false;
  int surface=it->second->survey.atPoint(p);return surface==1||surface==2;
 };
 auto allowed=[&](vec3 q){
  if(dist(q,w.p)<.001f)return true;
  if(w.idle)return false;
  float shift=dot(q-w.p,lane.r);
  // Classifying a single pavement texel can alternate between kerb and
  // road every step. Evaluate the intended side at fixed stations along
  // the obstruction. The decision stays stable throughout the pass.
  if(abs(shift)>.001f){
   for(int i=0;i<lane.count;i++){
    auto&b=lane.boxes[i];
    float a,c;
    if(!b.section({0,0},{0,1},a,c)||a>Clearance::lead||c< -Clearance::lead)continue;
    for(float t:{.067f,.28f,.5f,.72f,.933f}){
     float z=mix(a,c,t),lo,hi;
     if(!b.section({0,z},{1,0},lo,hi))continue;
     float x=shift<0?lo-.006f:hi+.006f;
     if(abs(x)>Clearance::reach)continue;
     vec3 path=w.p+lane.d*z;
     if(!road(path)&&road(path+lane.r*x))return false;
    }
   }
  }
  if(!road(w.p)&&road(q)&&road(mix(w.p,q,.72f)))return false;
  return abs(city.surfaceHeight(q)-w.p.y)<.407f;
 };
 vec2 shift;
 if(!lane.choose(w.id,shift,allowed))return false;
 if(shift==vec2(0))return true;
 w.p+=lane.r*shift.x+lane.d*shift.y;
 w.p.y=city.surfaceHeight(w.p)+.013f;
 if(shift.y<0)w.phase+=shift.y/2.6f;
 if(abs(shift.x)>.014f){
  auto next=lane.offsets(.197f,true);
  float slope=(next[shift.x>0]-shift.x)/.197f;
  w.d=unit(lane.d+lane.r*clamp(slope,-.42f,.42f));
 }
 return true;
}
} // namespace pedestrians
