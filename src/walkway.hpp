#pragma once
#include "pavement.hpp"
#include "ferry_plaza.hpp"
#include "hillside.hpp"
#include "quays.hpp"
#include "surface_platforms.hpp"

// Structures are stored under the first vertex of the source feature. A
// junction, sometimes even the other end of a flight, can be in another tile.
inline bool shekOSpan(u32 id){return id==290009676u||id==290009678u;}
inline float passageWidth(const Feature&f){
 if(shekOSpan(f.id))return f.id==290009676u?2.16f:2.55f;
 if(f.sub==10)return 1.65f;
 if(f.sub==8)return 1.64f;
 if(f.sub==12)return 2.25f;
 if(f.sub==4)return 4.65f;
 return f.sub==2?3.7f:2.86f;
}
inline bool underground(const Feature&f){return (f.flags&7)==4;}

namespace walkway {
// The low six flag bits are the original kind, roof and external end bits.
// A station link participates in clearance only. Metro draws its own floor.
constexpr u16 stationLink=64,openLanding=128,sheltered=256,duplicateApron=512,steelReturn=1024,levelCrossing=2048;
constexpr u16 roadUnderpass=4096;
// The street crossing and its access flights share a shallow soffit.
// The deepest light fitting hangs 17 cm below it.
constexpr float subwayRoof=2.50f;

// Two sets of folded stairways in the pedestrian survey lie directly on
// the Light Rail centrelines. Move the whole return, including shared end
// vertices on the next span, onto the adjacent strip of public pavement.
inline void surveyedRailAccess(vec3&p){
 // Start the descent to Tuen Mun station on the unobstructed end
 // of the deck. This leaves 6 m of approach to the street landing.
 if(dist(p,{-19578.3f,0,-8280.76f})<.08f&&abs(p.y-11.78f)<.1f){
  p+=vec3(3.50f,0,-3.96f);return;
 }
 if(p.x< -19537.f||p.x> -19504.f||p.y>15.6f)return;
 if(p.z> -8063.f&&p.z< -7988.f&&p.y<11.8f){ // Town Centre
  if(p.x< -19531.f||p.x> -19515.f)p.x+=4.5f;
 }else if(p.x> -19509.5f&&((p.z> -7653.f&&p.z< -7640.f)||
           (p.z> -7583.f&&p.z< -7577.f))){ // On Ting
  // Carry the upper return as well and meet the pavement where
  // the south entrance moves onto higher terrain.
  p.x+=4.25f;
  if(p.y<5.2f)p=db.floorPoint(p,.197f);
 }
}
inline bool within(const vector<vec3>&polygon,vec3 p){
 bool in=false;
 for(size_t i=0,j=polygon.size()-1;i<polygon.size();j=i++){
  auto a=polygon[i],b=polygon[j];
  if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)in=!in;
 }
 return in;
}
struct Strip{
 vec3 a,b;
 float half;
 u32 id;
 u8 type;u16 flags;
 // Offset the built edges of a tight return without moving a single
 // survey point. The original walking line remains inside the clear width.
 float bias=0;
 vec3 offset()const{return out(axis())*bias;}
 Strip footprint()const{
  auto s=*this;s.a+=offset();s.b+=offset();s.bias=0;return s;
 }
 bool portal()const{return flags&stationLink;}
 bool tube()const{return (flags&7)==4;}
 bool covered()const{return tube()||((flags&8)&&!(flags&sheltered));}
 bool escalator()const{return type==8;}
 bool folded()const{return (flags&steelReturn)&&flight();}
 float thickness()const{return flags&hillside::conveyor?.43f:flags&steelReturn?.065f:.31f;}
 // Flat entrance and landing pieces retain the same public access as
 // their parent stair or escalator, including pieces under a podium.
 bool podiumPath()const{
  // The survey can split a flat landing into short type-1 links
  // between the staircase and the footbridge through a podium.
  bool landing=type==1&&!tube()&&!(flags&48)&&run()<3.f;
  return landing||(flags&8)||flight()||type==2||type==8||type==11||type==12||type==13;
 }
 float run()const{return dist(a,b);}
 vec3 axis()const{return unit(horiz(b-a));}
 bool flight()const{
  if(flags&hillside::conveyor)return true;
  float h=abs(b.y-a.y);
  return h>.20f&&((type==8||type==12||type==13)?h>.12f*run():type!=11&&h>.32f*run());
 }
 int count()const{return clamp(int(ceil(abs(b.y-a.y)/(escalator()?.184f:.159f))),1,256);}
 float height(float t)const{
  t=clamp(t,0.f,1.f);
  if(flags&hillside::conveyor)return hillside::byId(id).level(t*run());
  if(flight()){
   float n=float(count());
   t=b.y>a.y?ceil(t*n-.00001f)/n:floor(t*n+.00001f)/n;
  }
  return mix(a.y,b.y,t);
 }
 // A street departure crosses a finite pavement apron. A low crossing
 // strip or an opposing stair can occupy the same surface on the far
 // side. Stay on that pavement until actually entering the next run.
 bool leaving(vec3 q,vec3 heading,float ground)const{
  for(int e:{0,1})if(flags&(16<<e)){
   auto toe=e?b:a;
   bool pad=tube()&&(flags&openLanding);
   if(abs(toe.y-ground)>.58f||(!pad&&(abs(q.x-toe.x)>2.f||abs(q.z-toe.z)>2.f)))continue;
   auto n=axis()*(e?1.f:-1.f);float along=dot(q-toe,n);
   if(pad&&along<=.016f&&along>=-run()-.016f&&abs(dot(q-toe,out(n)))<=half+.02f)return true;
   if(along>.016f&&along<1.52f&&abs(dot(q-toe,out(n)))<min(half,.91f)&&
      dot(heading,n)>.46f)return true;
  }
  return false;
 }
 vec3 mid()const{return (a+b)*.5f;}
 // Height of the slab above the proposed foot position, independent
 // of the current stride or camera bob. Infinity means no overhead deck.
 float overhead(vec3 q,float limit)const{
  if(tube()||min(a.y,b.y)>q.y+limit||max(a.y,b.y)<q.y+.48f)return 1e6f;
  auto d=axis();float along=dot(q-a,d);
  if(along<-.12f||along>run()+.12f||abs(dot(q-a,out(d))-bias)>half+.125f)return 1e6f;
  // Check the lowest tread above the head footprint, including
  // the lower of two adjacent steps at a folded steel nosing.
  float dh=(flags&hillside::conveyor?height(along/run()):folded()?height((along+(a.y<b.y?-.125f:.125f))/run()):foot(q,a,b).y)-q.y;
  return dh<.48f?1e6f:dh;
 }
 // Clip a line in plan and against the actual inclined floor. A different
 // storey at the same map position must never open a hole in a balustrade.
 bool interval(vec3 p,vec3 q,float extra,float end,float low,float high,float&lo,float&hi)const{
  auto d=axis(),r=out(d);float l=run();
  lo=0;hi=1;
  auto clip=[&](float x,float y,float a,float b){
   if(abs(y-x)<.00001f)return x>=a&&x<=b;
   float u=(a-x)/(y-x),v=(b-x)/(y-x);
   lo=max(lo,min(u,v));hi=min(hi,max(u,v));return hi>lo;
  };
  float x=dot(p-a,d),y=dot(q-a,d);
  if(!clip(x,y,-end,l+end)||!clip(dot(p-a,r)-bias,dot(q-a,r)-bias,-half-extra,half+extra))return false;
  float k=(b.y-a.y)/max(l,.01f);
  return clip(p.y-a.y-k*x,q.y-a.y-k*y,low,high);
 }
};

// Clip before constructing the individual posts, rails and end returns.
// This also supplies the precise solid portions for pedestrian collision.
struct Gaps{
 vector<pair<float,float>> gaps;
 void add(float a,float b){if(b>a)gaps.emplace_back(max(0.f,a),min(1.f,b));}
 void reserve(const Strip&other,vec3 a,vec3 b,bool wall){
  // Leave room to turn around the final post even on a short return
  // where the end of one centreline brushes the next deck edge.
  float x,y;
  if(other.flags&hillside::conveyor){
   // A diagonal return can approach an escalator from below its rise.
   // Protect both handrails, including their curved end housings.
   if(other.interval(a,b,.091f,.418f,-2.72f,2.62f,x,y))add(x,y);
  }else if(other.interval(a,b,.49f+abs(other.bias)-other.half,.44f,wall?-3.36f:-1.38f,2.55f,x,y))add(x,y);
  // Reserve the pavement at an exposed stair foot as well. A short
  // rail return from a neighbouring run can curl back across the toe.
  for(int end:{0,1})if(other.flags&(16<<end)){
   auto p=end?other.b:other.a;
   if(abs(p.y-db.ground(p))>.69f)continue;
   auto d=other.axis()*(end?1.f:-1.f);
   // Include the shoulder radius at the end of the last post. A
   // bevel between two return flights can otherwise close this gap.
   Strip toe{p,p+d*1.52f,.51f,0,0,0};
   if(toe.interval(a,b,0,.076f,-1.34f,2.25f,x,y))add(x,y);
  }
  if(other.portal()&&!other.type){
   // A public ramp may meet a station pavement at right angles. Fit
   // the opening where the apron continues onto the level footpath.
   Strip approach{other.b,other.b+other.axis()*2.57f,min(other.half,1.34f),0,0,0};
   if(approach.interval(a,b,.045f,.21f,-1.34f,1.58f,x,y))add(x,y);
  }
 }
 template<class F> void solid(F emit){
  std::sort(gaps.begin(),gaps.end());
  float t=0;
  for(auto [lo,hi]:gaps){
   if(lo>t)emit(t,lo);
   t=max(t,hi);
  }
  if(t<1)emit(t,1.f);
 }
};

struct Network{
 vector<Strip> strips;
 vector<u32> driveBearings;
 map<Key,vector<u32>> tiles;
 vector<pair<vec3,vec3>> platformJoints;
 map<Key,vector<pair<vec3,float>>> railGrades;
 void add(Strip s){
  if(s.run()<.05f)return;
  // Include neighbours for rails and street furniture just across a seam.
  vec3 halo(max(5.f,s.half+2.42f));
  auto lo=key(min(s.a,s.b)-halo),hi=key(max(s.a,s.b)+halo);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
   tiles[{x,z}].push_back(u32(strips.size()));
  strips.push_back(s);
 }
 const vector<u32>& near(Key k)const{
  static const vector<u32> empty;
  auto it=tiles.find(k);return it==tiles.end()?empty:it->second;
 }
 // Visit the strips around both ends and the interior exactly once, in
 // survey order, independently of camera position or tile load order.
 vector<u32> neighbours(const Strip&s)const{
  vector<u32> result;
  auto lo=key(min(s.a,s.b)),hi=key(max(s.a,s.b));
  auto l=min(s.a,s.b)-vec3(s.half+abs(s.bias)+3.f),h=max(s.a,s.b)+vec3(s.half+abs(s.bias)+3.f);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
   for(u32 i:near({x,z})){
    auto&t=strips[i];
    if(&t!=&s&&all(lessThan(min(t.a,t.b),h))&&all(greaterThan(max(t.a,t.b),l)))
     result.push_back(i);
   }
  if(lo!=hi){
   std::sort(result.begin(),result.end());
   result.erase(std::unique(result.begin(),result.end()),result.end());
  }
  return result;
 }
 void read(){
  for(auto&tile:db.structures.index)for(auto&f:db.structures.load(tile.first)){
   // A lift shaft is not a sloping pedestrian deck.
   if(f.sub==10)continue;
   if(!underground(f))for(auto&p:f.p)surveyedRailAccess(p);
   // The two short footbridges across the Shek O catchwater have
   // intermediate samples below the deck, including a 1.7 m rise in
   // 62 cm. Interpolate between the surveyed abutments in plan. Keep
   // the actual centreline and both ends of each connected walk.
   if(shekOSpan(f.id)&&f.p.size()>2){
    auto a=f.p.front(),b=f.p.back();
    for(auto&p:f.p)p.y=foot(p,a,b).y;
   }
   // A sub-tolerance duplicate at either end would otherwise drop
   // the exterior flag along with the discarded sliver.
   while(f.p.size()>2&&dist(f.p[0],f.p[1])<.05f&&abs(f.p[0].y-f.p[1].y)<.05f)
    f.p.erase(f.p.begin()+1);
   while(f.p.size()>2&&dist(f.p.back(),f.p[f.p.size()-2])<.05f&&abs(f.p.back().y-f.p[f.p.size()-2].y)<.05f)
    f.p.erase(f.p.end()-2);
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];
    int parts=max(1,int(ceil(dist(a,b)/96.f)));
    for(int i=0;i<parts;i++){
     u8 flags=u8(f.flags&15);
     if(j==1&&i==0)flags|=f.flags&16;
     if(j+1==f.p.size()&&i+1==parts)flags|=f.flags&32;
     add({mix(a,b,float(i)/parts),mix(a,b,float(i+1)/parts),passageWidth(f)*.5f,f.id,f.sub,flags});
    }
   }
  }
 }
 void addPortals();
 // The pedestrian survey can describe a parallel walkway in the same
 // strip as a boarding island. Keep its connected approaches, fitting
 // the through path just behind the platform handrail. Do this before
 // resolving the staircase landings or indexing the final geometry.
 void fitRailPlatforms(){
  if(surface::routes.empty())return;
  for(auto&[tile,stops]:surface::trackMap().platforms)for(auto&v:stops){
   if(!v.light())continue;
   auto edge=v.axis*(v.depth*.5f),right=out(v.axis);
   for(auto i:near(tile)){
    auto&s=strips[i];float lo,hi;
    if(s.tube()||s.portal()||s.run()<3.f||abs(dot(v.axis,s.axis()))<.91f)continue;
    if(!s.interval(v.p-edge,v.p+edge,v.width()*.5f-.25f,.2f,-2.24f,2.1f,lo,hi))continue;
    auto move=[&](vec3 p,vec3 q){
     platformJoints.emplace_back(p,q);
     for(auto j:near(key(p))){
      auto&t=strips[j];if(t.tube()||t.portal())continue;
      if(distance(p,t.a)<.046f)t.a=q;
      if(distance(p,t.b)<.046f)t.b=q;
     }
    };
    if(s.flight()&&(s.flags&48)){
     // Keep the upper concourse fixed. Use the next landing on it
     // where possible so the street end stays out of the carriageway.
     bool first=s.flags&16;
     auto toe=first?s.a:s.b;
     auto&top=first?s.b:s.a;
     auto original=top;
     float best=3.1f;
     for(auto j:near(key(original))){
      auto&t=strips[j];if(t.tube()||t.flight())continue;
      for(int e:{0,1}){
       if(distance(e?t.b:t.a,original)>.046f)continue;
       auto p=e?t.a:t.b,delta=p-original;
       float side=-dot(delta,right);
       if(side>1.3f&&side<best&&abs(dot(delta,v.axis))<.32f&&abs(delta.y)<.15f)
        top=p,best=side;
      }
     }
     s.half=min(s.half,.59f);
     if(top!=original)platformJoints.emplace_back(original,top);
     float along=dot(top-v.p,v.axis),extent=v.depth*.5f+v.ends[along>0].run+.68f;
     float fraction=clamp((abs(along)-extent)/s.run(),.46f,1.f);
     float shift=dot(mix(top,toe,fraction)-v.p,right)+v.width()*.5f+s.half+.12f;
     move(toe,db.floorPoint(toe-right*(shift/fraction),.197f));
    }else if(!s.flight()){
     s.half=min(s.half,.56f);
     float offset=v.width()*.5f+s.half+.16f;
     for(auto p:{s.a,s.b})move(p,p-right*(dot(p-v.p,right)+offset));
     // A folded path can occupy the outside of this same strip.
     // Trim only that side of its deck, retaining its walking line.
     for(auto j:neighbours(s)){
      auto&t=strips[j];
      if(t.tube()||abs(dot(t.axis(),s.axis()))<.93f||t.run()<3.f)continue;
      if(!t.interval(s.a,s.b,s.half+.12f,0,-2.21f,2.21f,lo,hi))continue;
      float side=dot(mix(s.a,s.b,(lo+hi)*.5f)-t.a,out(t.axis()));
      float keep=abs(side)-s.half-.16f;
      if(keep<.55f||keep>t.half)continue;
      t.bias=sign(side)*(keep-t.half)*.5f;
      t.half=(keep+t.half)*.5f;
     }
    }
   }
  }
 }
 static float subwayLanding(const Strip&s,vec3 p,vec3 d);
 vec3 subwayPoint(vec3 p,vec3 direction)const;
 void railAccess(vec3&p)const;
 void fitCrossings();
 void fitSubways();
 // The surveyed centreline runs to the middle of the crossing deck.
 // Keep a level head on a turning flight, starting the descent at the
 // fascia instead. Limit the setback on unusually short, steep surveys.
 float landing(vec3 p,vec3 d,const Strip&s)const{
  float depth=0;
  for(u32 i:near(key(p))){
   auto&other=strips[i];if(&other==&s||other.portal())continue;
   bool first=distance(other.a,p)<.046f;
   if(!first&&distance(other.b,p)>=.046f)continue;
   auto axis=first?other.axis():-other.axis();
   float c=dot(axis,d);
   if(c<-.93f)continue;
   float sine=abs(dot(out(axis),d));
   float inset=(other.half+abs(c)*s.half)/max(sine,.15f);
   if(c<-.03f)inset=min(inset,s.half*sine/-c);
   depth=max(depth,min(2.52f,inset+.018f));
  }
  return depth;
 }
 void resolve(const Network&raw){
  strips.reserve(raw.strips.size());
  for(const auto&source:raw.strips){
   auto s=source;
   if(s.portal()){add(s);continue;}
   // External nodes meet the rendered pavement. Do not bend a free
   // crossing of the terrain, an interior joint or a high podium to it.
   auto seat=[&](vec3&v,vec3 inward){
    // The west stair at Pier 7 opens on the built stone quay.
    // The DTM falls away below the projecting landing here.
    if(s.id==ferry::pier::westStair){v.y=ferry::pier::quayHeight;return .589f;}
    float y=db.ground(v)+.197f;
    if(!s.tube())if(auto bank=quays::cached(key(v))){
     float landing=bank->pedestrian(v,db.ground(v),.197f);
     if(landing>1.3f&&abs(v.y-landing)<1.24f)y=landing;
    }
    // A first riser buried in the terrain cannot be reached on
    // descent. Seat a low end only if it still rises away from the
    // pavement. Leave short reversals and upper returns intact.
    if(abs(y-v.y)>1.24f&&!(y>v.y&&y-v.y<1.46f&&s.flight()&&
         ((s.tube()&&min(s.a.y,s.b.y)<v.y-.5f)||
          (!s.tube()&&max(s.a.y,s.b.y)>v.y+.26f))))return 0.f;
    bool shared=false;
    for(u32 i:raw.near(key(v))){
     auto&t=raw.strips[i];if(&t==&source)continue;
     bool first=distance(t.a,v)<.046f,last=distance(t.b,v)<.046f;
     if(!first&&!last)continue;
     if(t.portal()||(first&&!(t.flags&16))||(last&&!(t.flags&32)))return 0.f;
     shared=true;
    }
    // Where two surveyed arms share a landing above the pavement,
    // retain some of the kerb height instead of flattening both arms.
    if(shared){
     // A shared pad needs a transition on both limbs. Limit the
     // correction to four risers plus the thickness of a paving tile.
     float delta=v.y-y;
     y+=clamp(delta-clamp(delta,-.64f,.68f),-.41f,.34f);
    }else if(!s.tube()&&s.flight()&&v.y<y){
     // Under a close return, seat the first warning tile on the
     // actual paving finish instead of assuming a raised footway.
     for(u32 j:raw.near(key(v))){
      auto&t=raw.strips[j];if(&t==&source||t.overhead(at(v,y),2.3f)>2.16f)continue;
      streets::Map pavement;pavement.load(key(v));
      y=db.ground(v)+streets::top(pavement.atPoint(v))+.018f;
      break;
     }
    }
    v.y=y;
    // Two opposed flights can share one pavement vertex. They need a
    // level side entrance instead of two continuous runs of handrail.
    if(shared)return s.tube()?subwayLanding(s,v,inward):1.06f;
    // Leave room for a level warning tile before the first riser.
    // The pavement can meet a wall at this very same vertex.
    return !s.tube()&&s.flight()&&s.run()>2.2f?.589f:0.f;
   };
   float streetA=s.flags&16?seat(s.a,s.axis()):0.f,streetB=s.flags&32?seat(s.b,-s.axis()):0.f;
   auto d=s.axis();float l=s.run(),rise=abs(s.a.y-s.b.y);
   if(rise<.16f||rise<l*.045f||l<.55f){add(s);continue;}
   float front=max(streetA,raw.landing(source.a,d,source));
   float back=max(streetB,raw.landing(source.b,-d,source));
   float budget=min(l*.36f,max(l*.12f,l-rise*1.52f));
   float scale=min(1.f,budget/max(.01f,front+back));
   front*=scale;back*=scale;
   // At a short shared street entrance keep at least one footfall
   // on the pavement before starting the sloping run.
   if(streetA>1&&streetB==0&&front<.78f){front=min(.78f,budget);back=budget-front;}
   if(streetB>1&&streetA==0&&back<.78f){back=min(.78f,budget);front=budget-back;}
   // An upper flight above a parallel lower run needs to start
   // rising promptly. Carry the turn on the adjoining strip instead
   // of extending a level soffit over the first lower risers.
   if(s.type==12&&rise>.20f){
    bool low=s.a.y<s.b.y;
    float&pad=low?front:back;
    auto p=low?s.a:s.b;
    if(pad>.36f)for(u32 j:raw.near(key(p))){
     auto&t=raw.strips[j];if(&source==&t||t.tube()||abs(dot(d,t.axis()))<.91f)continue;
     auto q=foot(p,t.a,t.b);
     if(dist(p,q)<.58f&&p.y-q.y>1.3f&&p.y-q.y<2.32f){pad=.32f;break;}
    }
   }
   if(front>.115f){
    Strip cap=s;cap.b=s.a+d*front;cap.flags&=~32;if(streetA>0)cap.flags|=openLanding;
    add(cap);s.a=cap.b;s.flags&=~16;
   }
   if(back>.115f){
    Strip cap=s;cap.a=s.b-d*back;cap.flags&=~16;if(streetB>0)cap.flags|=openLanding;
    add(cap);s.b=cap.a;s.flags&=~32;
   }
   add(s);
  }
 }
 // Seating a stair can put the whole change of level into the
 // first few centimetres of a finely sampled straight flight.
 // Spread it along that run, retaining the survey vertices and
 // stopping at the first corner, landing or side connection.
 void gradeEnds(){
  for(auto&s:strips){
   if(s.type!=12||s.portal()||!(s.flags&48)||(s.flags&48)==48||s.run()>.55f||
      abs(s.b.y-s.a.y)<=s.run())continue;
   bool reverse=s.flags&32;
   auto start=reverse?s.b:s.a,axis=s.axis()*(reverse?-1.f:1.f);
   if(abs(start.y-db.ground(start))>.58f)continue;
   auto*part=&s;
   vector<pair<vec3*,vec3*>> joints;
   auto end=[&]()->vec3&{return reverse?part->a:part->b;};
   while(dist(start,end())<.55f&&joints.size()<8){
    auto&p=end();Strip*next=nullptr;
    for(u32 j:near(key(p))){
     auto&t=strips[j];if(&t==part||min(distance(t.a,p),distance(t.b,p))>.046f)continue;
     if(next||t.id!=s.id||distance(reverse?t.b:t.a,p)>.005f||
        dot(s.axis(),t.axis())<.999f){next=nullptr;break;}
     next=&t;
    }
    if(!next||next->portal()||(next->flags&(reverse?32:16))||
       abs(next->a.y-next->b.y)<.01f||(s.b.y-s.a.y)*(next->b.y-next->a.y)<0)break;
    joints.emplace_back(&p,reverse?&next->b:&next->a);part=next;
   }
   float run=dot(end()-start,axis);
   if(run<.55f||abs(end().y-start.y)>run*.95f)continue;
   for(auto [a,b]:joints)a->y=b->y=mix(start.y,end().y,dot(*a-start,axis)/run);
  }
 }
 // Some mapped G/F footways duplicate the pavement directly outside a
 // station. A second concrete bridge here puts a rail across the stairs
 // and a roof through the lintel. Retain the actual station apron instead.
 void forecourts(){
  // Where a missing terrain sheet made an ordinary pavement look like
  // a footbridge, restore the pavement without duplicating it as a
  // fenced tray. Keep the public route, stairs and upper storeys intact.
  for(auto&s:strips){
   if(s.portal()||s.tube()||s.flight()||(s.type!=1&&s.type!=12))continue;
   auto p=s.mid();if(!db.infill.count(key(p))||p.y-db.measured(p)<.33f)continue;
   if(abs(p.y-db.ground(p))<.38f&&abs(s.a.y-db.ground(s.a))<.38f&&
      abs(s.b.y-db.ground(s.b))<.38f)s.flags|=duplicateApron;
  }
  for(auto&entry:tiles){
   auto&ids=entry.second;
   vector<u32> entrances;
   for(auto i:ids)if(strips[i].portal()&&strips[i].type==0)entrances.push_back(i);
   if(entrances.empty())continue;
   for(auto i:ids){
    auto&s=strips[i];
    if(s.type!=1||s.portal()||s.tube()||s.run()>16.f||s.flight())continue;
    for(auto j:entrances){
     auto&t=strips[j];float x,y;
     if(!t.interval(s.a,s.b,s.half,2.38f,-1.76f,2.1f,x,y))continue;
     float a=abs(s.a.y-db.ground(s.a)),b=abs(s.b.y-db.ground(s.b));
     if(max(a,b)>1.63f&&(min(a,b)>.76f||max(a,b)>2.12f))continue;
     s.flags|=duplicateApron;break;
    }
   }
  }
  for(auto&entry:tiles){
   auto&ids=entry.second;
   ids.erase(std::remove_if(ids.begin(),ids.end(),[&](u32 i){return strips[i].flags&duplicateApron;}),ids.end());
  }
 }
 // The standard widths can overhang the lower flight of a switchback.
 // Inset each obstructing edge independently, retaining the original
 // walk lines. Resolve all widths against the unmodified survey first.
 std::set<u32> fitReturns(){
  std::set<u32> winding;
  struct Fit{u32 id;float left,right;};
  vector<Fit> fitted;
  for(u32 i=0;i<strips.size();i++){
   auto&s=strips[i];if(s.portal()||s.tube()||(s.flags&duplicateApron))continue;
   float left=s.half,right=s.half;
   // On a very close pair, use a flush glass edge rather than a
   // projecting grip. Leave room for the capsule on each walking line.
   auto inset=[&](float a,float b,float margin,bool pair,bool crossing){
    if(a*b<=0&&!crossing)return;
    for(float side:{-1.f,1.f}){
     float lo=min(a*side,b*side),hi=max(a*side,b*side);
     if(hi<.365f)continue;
     float&edge=side<0?left:right;
     float gap=pair?lo*.496f:lo-margin;
     // Leave space between the inside face of the glass and the
     // walking line even where a second folded run crowds that side.
     float minimum=lo>.18f?.235f:.327f;
     edge=min(edge,max(minimum,gap));
    }
   };
   for(u32 j:neighbours(s)){
    auto&t=strips[j];if(t.portal()||t.tube())continue;
    float x,y;
    // A landing above this flight already shelters it. Keep a second
    // set of canopy rafters out of the upper walking volume.
    if(s.covered()&&s.run()<=24.f&&t.interval(s.a,s.b,s.half,.08f,-3.88f,-1.23f,x,y))s.flags|=sheltered;
    // A deep concrete section can obstruct the lower limb of a
    // folded stair. Use a shallow steel tray over the shared volume.
    // A winding stair can loop directly above its own approach.
    // Include the lowest returns before deciding which tray to fit.
    bool stair=s.type==12&&s.id==t.id;
    if(stair&&s.interval(t.a,t.b,.15f,.15f,-1.45f,-.95f,x,y))winding.insert(s.id);
    float gap=stair?-.95f:-1.20f;
    if(s.interval(t.a,t.b,.15f,.15f,-2.72f,gap,x,y))s.flags|=steelReturn;
    if(s.run()>48.f)continue;
    // At a folded return, a low stringer can hang over the pavement
    // one step before the surveyed beginning of the lower flight.
    // Carry the width check as far as the rail opening on that side.
    if(t.flags&48)for(int e:{0,1})if(t.flags&(16<<e)){
     auto toe=e?t.b:t.a;
     if(abs(toe.y-db.ground(toe))>.69f)continue;
     auto approach=toe+t.axis()*(e?1.52f:-1.52f);
     if(s.interval(toe,approach,.15f,.15f,-2.42f,gap,x,y))s.flags|=steelReturn;
     if(!s.interval(toe,approach,.32f,.16f,-2.16f,-.41f,x,y))continue;
     auto r=out(s.axis());
     float a=dot(mix(toe,approach,x)-s.a,r),b=dot(mix(toe,approach,y)-s.a,r);
     inset(a,b,.302f,false,true);
    }
    bool pair=abs(dot(s.axis(),t.axis()))>.944f&&
      (s.id==t.id||(s.type==12&&t.type==12)||(s.flight()&&t.flight()));
    // A compact turn can shift by another riser during the
    // headroom fit. Keep the end of the next stringer back from
    // the walking line even at a one-riser corner.
    bool turn=s.type==12&&s.id==t.id&&abs(dot(s.axis(),t.axis()))<.24f;
    bool above=s.interval(t.a,t.b,.25f,.19f,-2.34f,turn?-.205f:-.41f,x,y);
    if(!above&&!(pair&&s.interval(t.a,t.b,.25f,.19f,.41f,2.34f,x,y)))continue;
    auto r=out(s.axis());
    float a=dot(mix(t.a,t.b,x)-s.a,r),b=dot(mix(t.a,t.b,y)-s.a,r);
    inset(a,b,.19f,pair,above&&(s.id==t.id||s.type==12));
   }
   if(left+right<.65f){
    // Retain a protected lane when both sides meet another flight.
    left=max(left,.327f);right=max(right,.327f);
   }
   if(left<s.half||right<s.half)fitted.push_back({i,left,right});
  }
  for(auto f:fitted){
   auto&s=strips[f.id];s.half=(f.left+f.right)*.5f;s.bias=(f.right-f.left)*.5f;
  }
  return winding;
 }
 // The terrain and the pedestrian survey use different surface heights.
 // Inset the near edge of a parallel stair and reserve room for the
 // vehicle and contact wire beneath an actual crossing. Apply a change
 // to every welded vertex before fitting headroom on the stair returns.
 void fitRailClearance(){
  // The game loads its services first. Offline lane generation uses
  // only the survey, independent of any previous transit pack on disk.
  if(surface::routes.empty())return;
  vector<float> lift(strips.size()*2);
  std::priority_queue<pair<float,u32>> todo;
  auto endpoint=[&](u32 e)->vec3&{return e%2?strips[e/2].b:strips[e/2].a;};
  // Keep the street end of long approach ramps on the pavement and
  // preserve the machine room at the head of the On Ting escalator.
  auto fixed=[&](u32 e){
   auto p=endpoint(e);
   return ((strips[e/2].flags&(16<<(e%2)))&&abs(p.y-db.ground(p))<.73f)||
          distance(p,{-19506.3f,11.50f,-7590.02f})<.07f;
  };
  auto raise=[&](u32 e,float h){
   if(h<=lift[e]+.001f||fixed(e))return;
   lift[e]=h;todo.emplace(h,e);
  };
  for(auto&line:surface::routes){
   if(!surface::isRail(line.kind))continue;
   float rail=surface::dimensions(line.kind).halfWidth;
   for(size_t n=1;n<line.path.size();n++){
    auto a=line.path[n-1],b=line.path[n];
    for(u32 i:near(key(a))){
     auto&s=strips[i];
     if(s.tube()||s.portal()||(s.flags&(duplicateApron|levelCrossing)))continue;
     if(a.x<min(s.a.x,s.b.x)-6||a.x>max(s.a.x,s.b.x)+6||
        a.z<min(s.a.z,s.b.z)-6||a.z>max(s.a.z,s.b.z)+6)continue;
     float x,y;
     if(!s.interval(a,b,rail+.43f,.24f,-6.14f,1.10f,x,y))continue;
     auto r=out(s.axis()),p=mix(a,b,x),q=mix(a,b,y);
     float left=dot(p-s.a,r),right=dot(q-s.a,r);
     float gap=min(abs(left),abs(right))-rail,inset=max(s.escalator()?.38f:.325f,gap-.43f);
     if(left*right>0&&gap>=inset+.23f&&abs(dot(s.axis(),unit(horiz(b-a))))>.78f){
      float l=s.half-s.bias,h=s.half+s.bias;
      if(left<0)l=min(l,inset);else h=min(h,inset);
      s.half=(l+h)*.5f;s.bias=(h-l)*.5f;
      continue;
     }
     if(s.flight()||s.type==12||s.type==8)continue;
     if(!s.interval(a,b,.18f,.18f,-6.14f,1.10f,x,y)&&
        !s.interval(a,b,rail+.25f,.2f,-surface::dimensions(line.kind).height-.49f,1.10f,x,y))continue;
     p=mix(a,b,x);q=mix(a,b,y);
     if((s.flags&48)&&abs(s.a.y-db.ground(s.a))<.55f&&abs(s.b.y-db.ground(s.b))<.55f){
      // At Shan King the pedestrian crossing is at track level.
      // Seat the exposed paving below the rail heads. Preserve the
      // height of any welded landing and omit guards over the tracks.
      if(s.flags&16)s.a.y=min(s.a.y,db.ground(s.a)+.078f);
      if(s.flags&32)s.b.y=min(s.b.y,db.ground(s.b)+.078f);
      s.flags|=levelCrossing;continue;
     }
     float h=6.14f+max(p.y-foot(p,s.a,s.b).y,q.y-foot(q,s.a,s.b).y);
     auto ratio=[&](u32 e){
      auto a=endpoint(e),b=endpoint(e^1);
      return fixed(e)?max(.38f,min(proj(p,a,b),proj(q,a,b))):1.f;
     };
     raise(i*2,h/ratio(i*2+1));raise(i*2+1,h/ratio(i*2));
    }
   }
  }
  while(!todo.empty()){
   auto [h,e]=todo.top();todo.pop();
   if(h<lift[e])continue;
   auto&s=strips[e/2];auto p=endpoint(e);
   for(auto i:near(key(p)))if(!strips[i].portal()&&!strips[i].tube()){
    for(u32 j:{2*i,2*i+1})if(distance(p,endpoint(j))<.046f)raise(j,h);
   }
   auto q=endpoint(e^1);
   if((s.flags&(16<<((e^1)%2)))&&q.y<db.ground(q)+.73f)continue;
   float fall=s.run()>.82f?s.run()*.11f:0;
   if(s.id==180021148)fall=max(0.f,s.run()*.93f+q.y-p.y);
   else if(s.flight())fall=q.y>p.y?(q.y-p.y)*.65f:max(0.f,s.run()*.94f+q.y-p.y);
   raise(e^1,h-fall);
  }
  for(u32 e=0;e<lift.size();e++)if(lift[e]>0){
   auto&point=endpoint(e);
   railGrades[key(point)].emplace_back(point,point.y+lift[e]);
   point.y+=lift[e];
  }
 }
 // A winding flight may have less than standing room under one of its
 // own turns. Redistribute up to three risers between the adjoining runs.
 // A complete level landing moves as a unit. Ends, branches and podium
 // connections are fixed, as are all horizontal survey coordinates.
 void fitHeadroom(const std::set<u32>&winding){
  struct Bend{float low=-.318f,high=.477f,shift=0;bool fullRange=false;};
  vector<Bend> bends{{0,0,0}};
  map<u32,u32> owner;
  auto endpoint=[&](u32 e)->vec3&{return e%2?strips[e/2].b:strips[e/2].a;};
  auto bend=[&](u32 start)->u32{
   if(auto i=owner.find(start);i!=owner.end())return i->second;
   u32 index=bends.size();auto&limit=bends.emplace_back();
   // A short riser at a tight turn can otherwise weld multiple floors
   // together. Keep the actual flat landings rigid and allow both turns
   // to contribute up to three risers to the headroom between them.
   bool tight=winding.count(strips[start/2].id);
   if(tight){limit.low=-.477f;limit.fullRange=true;}
   vector<u32> ends{start};owner[start]=index;
   for(size_t h=0;h<ends.size();h++){
    auto e=ends[h];auto&s=strips[e/2];auto p=endpoint(e);
    auto include=[&](u32 k){if(owner.emplace(k,index).second)ends.push_back(k);};
    int joined=0;
    for(u32 j:near(key(p)))if(j!=e/2){
     auto&t=strips[j];
     for(u32 k:{j*2,j*2+1})if(distance(p,endpoint(k))<.046f){
      if(t.id==s.id){include(k);joined++;}
      else limit.low=limit.high=0;
     }
    }
    if(joined!=1||(s.flags&(16<<(e%2)))||s.portal()||s.tube()||
       (s.type!=12&&s.type!=13&&s.type!=11))limit.low=limit.high=0;
    float rise=endpoint(e^1).y-p.y;
    if(abs(rise)<(tight?.10f:.25f)||s.run()<.32f){include(e^1);continue;}
    // Two moving ends must neither reverse the grade nor make an
    // already steep flight steeper.
    float fall=.8f*abs(rise),lift=max(0.f,(s.run()*.95f-abs(rise))*.8f);
    limit.low=max(limit.low,-(rise>0?lift:fall));
    limit.high=min(limit.high,rise>0?fall:lift);
   }
   return index;
  };
  struct Clearance{array<u32,4> nodes;array<float,4> weight;float deficit;};
  vector<Clearance> gaps;
  for(u32 i=0;i<strips.size();i++){
   auto&s=strips[i];if(!(s.flags&steelReturn)||s.run()>32.f)continue;
   for(u32 j:neighbours(s)){
    auto&t=strips[j];if(t.tube()||t.portal())continue;
    auto reserve=[&](vec3 a,vec3 b,bool street){
     float lo,hi;
     float threshold=winding.count(s.id)&&s.id==t.id?.95f:1.24f;
     if(!s.interval(a,b,.14f,.14f,-2.25f,-threshold,lo,hi))return;
     for(float v:{lo,hi}){
      auto q=mix(a,b,v);float u=proj(q,s.a,s.b);
      float nosing=s.flight()?min(.16f,.13f*abs(s.b.y-s.a.y)/s.run()):0;
      float need=1.89f+s.thickness()+nosing+(t.flight()&&!street?.16f:0.f);
      float gap=mix(s.a.y,s.b.y,u)-q.y;
      if(gap<threshold||gap>need+.24f)continue;
      auto x=bend(2*i),y=bend(2*i+1);
      if(street)bends[x].fullRange=bends[y].fullRange=true;
      auto z=street?0:bend(2*j),w=street?0:bend(2*j+1);
      gaps.push_back({{x,y,z,w},{1-u,u,v-1,-v},need-gap});
     }
    };
    reserve(t.a,t.b,false);
    for(int e:{0,1})if(t.flags&(16<<e)){
     auto p=e?t.b:t.a;if(abs(db.ground(p)-p.y)>.69f)continue;
     auto q=p+t.axis()*(e?1.52f:-1.52f);
     reserve(db.floorPoint(p,.16f),db.floorPoint(q,.16f),true);
    }
   }
  }
  // Reserve the third riser for unusually low returns and turns
  // directly above a fixed pavement.
  for(auto&b:bends)if(!b.fullRange)b.high=min(b.high,.318f);
  // Couple the two ends of the same inclined section. Keep its
  // direction, and never steepen a flight past its original pitch
  // if it already exceeds the normal maximum.
  const size_t slopes=gaps.size();
  for(auto [e,a]:owner)if((e%2)==0&&owner.count(e+1)){
   u32 b=owner.at(e+1);if(a==b)continue;
   float rise=endpoint(e+1).y-endpoint(e).y;
   if(rise<0){std::swap(a,b);rise=-rise;}
   gaps.push_back({{b,a,0,0},{1,-1,0,0},-.8f*rise});
   gaps.push_back({{a,b,0,0},{1,-1,0,0},min(0.f,rise-.95f*strips[e/2].run())});
  }
  for(int pass=0;pass<12;pass++)for(auto&c:gaps){
   float need=c.deficit,total=0;
   for(int k=0;k<4;k++){
    auto&b=bends[c.nodes[k]];float w=c.weight[k];
    need-=w*b.shift;
    if(w>0?b.shift<b.high:b.shift>b.low)total+=w*w;
   }
   if(need<=0||total<.001f)continue;
   for(int k=0;k<4;k++){
    auto&b=bends[c.nodes[k]];
    b.shift=clamp(b.shift+.55f*c.weight[k]*need/total,b.low,b.high);
   }
  }
  // In an over-constrained shaft, preserve the grade before
  // headroom. Removing excess changes can only bring the bends
  // closer to their original survey heights.
  for(bool changed=true;changed;){
   changed=false;
   for(size_t j=slopes;j<gaps.size();j++){
    auto&c=gaps[j];auto&a=bends[c.nodes[0]].shift;auto&b=bends[c.nodes[1]].shift;
    float excess=c.deficit-a+b;
    if(excess<.0001f)continue;
    float take=min(max(0.f,-a),excess);a+=take;b-=excess-take;
    changed=true;
   }
  }
  for(auto [e,index]:owner)endpoint(e).y+=bends[index].shift;
 }
};
}
#include "subway_clearance.hpp"
#include "hillside_links.hpp"
namespace walkway {
inline const Network& network(){
 static const Network index=[](){
  Network raw,result;raw.read();raw.fitRailPlatforms();result.resolve(raw);result.addPortals();result.gradeEnds();result.forecourts();
  result.platformJoints=std::move(raw.platformJoints);
  result.fitSubways();
  auto winding=result.fitReturns();
  result.fitRailClearance();result.fitHeadroom(winding);
  // Keep the original survey plan, return joints, indices and bearings.
  // Only the heels at the projecting ferry landings and in the two
  // covered stair wells need to meet the new public paving.
  for(auto&s:result.strips)if(s.id>=250019633&&s.id<=250019886){
   if(s.id==250019633||s.id==250019641||s.id==250019646||s.id==250019647){
    auto seat=[](vec3&v){
     if(v.y>5.85f)return;
     auto uv=ferry::pier::Plaza::grid(v);
     if(ferry::pier::Plaza::contains(uv))v.y=ferry::pier::plaza().sample(uv);
    };
    seat(s.a);seat(s.b);
   }
   for(auto&landing:ferry::pier::landings)if(s.id==landing.id){
    landing.seat(s.a);landing.seat(s.b);
   }
  }
  hillside::install(result);return result;
 }();
 return index;
}
// Convert a source footbridge point to the same landing used by the
// generated panels and collision mesh, including shifted escalators.
inline void Network::railAccess(vec3&p)const{
 surveyedRailAccess(p);
 for(auto&joint:platformJoints)if(distance(p,joint.first)<.046f){p=joint.second;break;}
 // A shifted street landing can lead to a deck raised over the contact
 // wire. Follow the same vertical correction at each shared vertex.
 auto it=railGrades.find(key(p));
 if(it!=railGrades.end())for(auto&grade:it->second)
  if(distance(p,grade.first)<.046f){p.y=grade.second;return;}
}
inline void railAccess(vec3&p){network().railAccess(p);}
// Some profiled pedestrian ways in the streets pack end above the
// pavement at the entrance to a surveyed public stair. Rebuild only the
// last few metres, leaving a clear turning space in front of the door.
// Motor roads and through spans retain their original grade and rails.
struct FootwayEnd{
 Strip ramp{};
 vec3 tip{};
 bool fit(const Feature&f,int end){
  if(f.k!=2||f.sub!=8||(f.flags&2080)!=2080||f.a>4.5f||f.p.size()<2)return false;
  tip=end?f.p.back():f.p.front();
  auto previous=end?f.p[f.p.size()-2]:f.p[1];
  float l=dist(tip,previous);if(l<3.12f)return false;
  auto&net=network();
  for(auto j:net.near(key(tip))){
   auto&s=net.strips[j];
   if(s.portal()||s.tube()||!(s.flags&48)||(s.type!=12&&s.type!=8&&s.type!=11&&s.type!=13))continue;
   for(int e:{0,1})if(s.flags&(16<<e)){
    auto toe=e?s.b:s.a;
    if(dist(toe,tip)>.71f||tip.y-toe.y<.31f||tip.y-toe.y>1.68f||abs(toe.y-db.ground(toe))>.58f)continue;
    // A lower height difference is already closed by the existing slab.
    auto d=unit(horiz(previous-tip));
    float setback=min(l*.41f,max(1.49f,s.half+.53f));
    auto heel=db.floorPoint(tip+d*setback,.16f);
    auto top=mix(tip,previous,min(l-.19f,5.63f)/l);
    if(top.y<heel.y+.12f||top.y-heel.y>dist(top,heel)*.66f)continue;
    ramp={heel,top,f.a*.5f,f.id,12,2};return true;
   }
  }
  return false;
 }
};
}
