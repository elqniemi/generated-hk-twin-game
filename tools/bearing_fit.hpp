#pragma once
#include "highways.hpp"
#include "nature_data.hpp"
#include "rail.hpp"
#include "threshold.hpp"

// Plan supports against the finished transport networks. This is run by
// harbour_grade_fit, never by the streaming thread. The world index is
// deliberately temporary. Only the fitted support frames ship.
namespace bearing_fit {
using namespace bearings;
struct Setting {
 u16 end,fraction;
 int16_t offset;
 u16 depth;
 float along()const{return fraction/65535.f;}
};
inline Pier fit(vec3 a,vec3 b,Setting s,float slab,float width,float depth,float span,float run){
 auto p=mix(a,b,s.along());
 return {p-Y*slab,out(unit(horiz(b-a))),(b.y-a.y)/max(.01f,dist(a,b)),width,depth,span,run,s.depth*.001f,s.offset*.01f};
}
inline bearings::Pier pier(const Feature&f,Setting s){
 auto a=f.p.at(s.end-1),b=f.p.at(s.end);
 if(!(f.flags&2048)){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
 float width=f.a;
 if(auto data=highways::plan(f))width+=abs(mix(data->gain(s.end-1),data->gain(s.end),s.along()));
 bool drive=f.sub<=6;
 return fit(a,b,s,drive?.71f:.31f,drive?min(3.12f,width*.38f):.84f,
                      drive?1.57f:.92f,width*.83f,drive?2.16f:1.04f);
}
inline Packed encode(const Pier&p){
 auto mm=[](float d){
  if(!(d>0&&d<=65.535f))throw std::runtime_error("Invalid support dimensions");
  return u16(round(d*1000));
 };
 return {p.seat,int16_t(round(atan2(p.r.z,p.r.x)*10000)),int16_t(round(clamp(p.grade,-3.27f,3.27f)*10000)),
         int16_t(round(p.offset*1000)),mm(p.width),mm(p.depth),mm(p.span),mm(p.run),mm(p.drop)};
}
enum Use {Clear,Street,Deck,Trail,Walk,Bus,Track,Platform,Quay,Column,Building,Shallow,Count};
struct Pad {
 vec3 p,r;
 float w,d,low,high;
 vec3 extent()const{return abs(r)*w+abs(out(r))*d;}
 bool overlaps(const Pad&b)const{
  if(low>=b.high||b.low>=high)return false;
  auto v=b.p-p;float x=abs(dot(r,b.r)),z=abs(dot(r,out(b.r)));
  return abs(dot(v,r))<w+x*b.w+z*b.d&&abs(dot(v,out(r)))<d+x*b.d+z*b.w&&
         abs(dot(v,b.r))<b.w+x*w+z*d&&abs(dot(v,out(b.r)))<b.d+x*d+z*w;
 }
};
struct Lane {
 vec3 a,b,u,v; // centreline and half-sections, including bend mitres
 float height;
 Use use;
 bool surface;
 // Clip the lane against the full rectangular shaft or transverse head.
 // A centre-line distance misses an outside lane and the ends of beams.
 bool hits(const Pad&pad)const{
  if(!surface&&(min(a.y,b.y)>pad.high||max(a.y,b.y)+height<pad.low))return false;
  vec3 radius=pad.extent()+max(abs(u),abs(v));
  if(pad.p.x<min(a.x,b.x)-radius.x||pad.p.x>max(a.x,b.x)+radius.x||
     pad.p.z<min(a.z,b.z)-radius.z||pad.p.z>max(a.z,b.z)+radius.z)return false;
  vec3 work[2][24]={{a-u,a+u,b+v,b-v}};
  int count=4,index=0;
  for(vec3 axis:{pad.r,out(pad.r)})for(float sign:{-1.f,1.f}){
   auto n=axis*sign;float length=axis==pad.r?pad.w:pad.d;
   auto p=work[index],q=work[1-index];index=1-index;
   auto prev=p[count-1];float s=dot(n,prev-pad.p)-length;int keep=0;
   for(int i=0;i<count;i++){
    auto next=p[i];float t=dot(n,next-pad.p)-length;
    if((s<0)!=(t<0))q[keep++]=prev+(next-prev)*(s/(s-t));
    if(t<0)q[keep++]=next;
    prev=next;s=t;
   }
   count=keep;if(!keep)return false;
  }
  float lo=1e6f,hi=-1e6f;
  for(int j=0;j<count;j++){
   auto p=work[index][j];
   float floor=surface?db.ground(p)+(use==Street?streets::roadway:.18f):p.y;
   lo=min(lo,floor);hi=max(hi,floor);
  }
  return lo<pad.high&&hi+height>pad.low;
 }
};
struct Cell {
 vector<u32> lanes,blocks;
 vector<Pad> columns;
};
struct Field {
 map<Key,Cell> index;
 vector<Lane> lanes;
 vector<Feature> blocks;
 static Key cell(vec3 p){return {int(floor(p.x/40)),int(floor(p.z/40))};}
 template<class F> void cover(vec3 a,vec3 b,F emit){
  auto lo=cell(a),hi=cell(b);
  for(int i=lo.first;i<=hi.first;i++)for(int j=lo.second;j<=hi.second;j++)emit(index[{i,j}]);
 }
 void put(Lane l){
  if(dist(l.a,l.b)<.005f)return;
  auto extent=max(abs(l.u),abs(l.v));
  cover(min(l.a,l.b)-extent,max(l.a,l.b)+extent,[&](Cell&c){c.lanes.push_back(u32(lanes.size()));});
  lanes.push_back(l);
 }
 void strip(vec3 a,vec3 b,float half,float height,Use use,bool surface=false){
  auto u=out(unit(horiz(b-a)))*half;
  put({a,b,u,u,height,use,surface});
 }
 void roads(){
  for(auto&[k,_]:db.streets.index){
   auto ways=highways::load(k);quays::Strip bank;bank.load(k);bank.filter(ways);
   for(auto&f:ways){
    if(f.k!=2||(f.flags&64))continue;
    bool drive=f.sub<=6,bridge=f.flags&32;
    auto plan=highways::plan(f);
    for(size_t j=1;j<f.p.size();j++){
     auto a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.05f)continue;
     if(bridge&&!(f.flags&2048)){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
     if(bridge){a.y+=.064f;b.y+=.064f;}
     auto d=horiz(b-a)/length;
     auto [u,v]=highways::axes(f,plan,j,out(d));
     u*=.5f*(f.a+(plan?abs(plan->gain(j-1)):0.f));
     v*=.5f*(f.a+(plan?abs(plan->gain(j)):0.f));
     put({a-d*.09f,b+d*.09f,u,v,drive?4.62f:2.22f,drive?(bridge?Deck:Street):Trail,!bridge});
    }
   }
  }
  // The actual buses can swing outward on a bend. Protect the body
  // as well as the tagged road, even at an unmarked terminus.
  for(auto&l:surface::routes)if(surface::isBus(l.kind)){
   auto body=surface::dimensions(l.kind);
   for(float s=0;s<l.length+1.f;s+=1.f){
    auto p=l.pos(s),end=unit(horiz(l.dir(s)))*(body.halfLength+.61f);
    strip(p-end,p+end,body.halfWidth+.17f,body.height+.12f,Bus);
   }
  }
  for(auto&[k,_]:db.stops.index)for(auto&stop:db.stops.load(k)){
   if(stop.p.empty())continue;
   float half=stop.flags&1?3.5f:stop.flags&2?2.16f:.77f;
   auto p=stop.p.front();strip(p-X*half,p+X*half,half,3.55f,Platform,true);
  }
  auto types=slurp("data/vehicles.hk");std::set<u32> seen;
  for(auto&[k,_]:db.traffic.index)for(auto&f:db.traffic.load(k)){
   if(!seen.insert(f.id).second)continue;
   int type=types.at(f.id-1);if(!type)continue;
   for(size_t j=1;j<f.p.size();j++)strip(f.p[j-1],f.p[j],type==3?1.31f:type==2?1.15f:.94f,
                                       type==3?4.62f:type==2?3.05f:1.75f,Street,true);
  }
 }
 void paths(){
  for(auto&[key,_]:db.paths.index)for(auto&f:db.paths.load(key)){
   if((f.flags&15)!=1||f.sub==10)continue;
   for(size_t j=1;j<f.p.size();j++)strip(f.p[j-1],f.p[j],.58f,2.2f,Trail);
  }
  for(auto&s:walkway::network().strips){
   if((s.flags&walkway::duplicateApron)||s.tube())continue;
   auto p=s.footprint();strip(p.a,p.b,p.half,p.covered()?3.32f:2.27f,Walk);
  }
  for(auto&[k,_]:quays::data().index)for(auto&f:quays::data().load(k))if(f.k==87){
   for(size_t j=2;j<f.p.size();j+=3){
    auto a=f.p[j-2],b=f.p[j-1],c=f.p[j];
    put({(a+b)*.5f,c,(a-b)*.5f,{},2.25f,Quay,false});
   }
  }
 }
 void rails(const Railway&rail){
  for(auto&svc:rail.services)for(size_t j=1;j<svc.path.size();j++){
   auto&a=svc.path[j-1];if(a.has(RailSample::Tube|RailSample::Chamber|RailSample::Shared))continue;
   strip(a.p-Y*1.30f,svc.path[j].p-Y*1.30f,2.12f,4.78f,Track);
  }
  for(auto&[_,t]:surface::railProfiles().tracks)for(size_t j=1;j<t.path.size();j++)
   strip(t.path[j-1],t.path[j],t.flags[j-1]&2?1.57f:1.26f,6.06f,Track);
  for(auto&[_,stops]:surface::trackMap().platforms)for(auto&island:stops){
   auto&v=island;
   auto a=v.p-v.axis*(v.depth*.5f+v.ends[0].run),b=v.p+v.axis*(v.depth*.5f+v.ends[1].run);
   strip(a,b,v.width()*.5f,2.62f,Platform);
  }
 }
 void buildings(){
  for(auto&[k,_]:db.blocks.index)for(auto&f:highways::streetBlocks(k)){
   if(f.p.size()<3)continue;
   auto lo=f.p.front(),hi=lo;
   for(auto p:f.p){lo=min(lo,p);hi=max(hi,p);}
   bool used=false;
   cover(lo,hi,[&](Cell&c){
    if(c.lanes.empty())return;
    c.blocks.push_back(u32(blocks.size()));used=true;
   });
   if(used)blocks.push_back(std::move(f));
  }
 }
 void load(const Railway&rail){
  roads();paths();rails(rail);buildings();
 }
 // Check every occupied cell in the measured carriageway. Cell centres
 // alone are insufficient at a rotated shaft corner. Bins straddling a
 // map seam use the survey on either side, regardless of the owner tile.
 bool measured(const Pad&pad){
  constexpr float step=1.f/streets::Map::scale;
  auto d=pad.extent();auto lo=ivec2(floor(flat(pad.p-d)/step)),hi=ivec2(floor(flat(pad.p+d)/step));
  for(int i=lo.x;i<=hi.x;i++)for(int j=lo.y;j<=hi.y;j++){
   vec3 p{(i+.5f)*step,0,(j+.5f)*step};
   auto k=key(p);auto&slot=raster[(k.first&3)+4*(k.second&3)];
   if(slot.id!=k){slot.id=k;slot.map={};slot.map.load(k,false,true);slot.map.discardVectors();}
   int type=slot.map.atPoint(p);if(type!=1&&type!=2&&type!=8)continue;
   float floor=db.ground(p)+streets::roadway;
   if(pad.overlaps({p,X,step*.5f,step*.5f,floor,floor+4.62f}))return true;
  }
  return false;
 }
 struct Raster {Key id{1000,1000};streets::Map map;};
 array<Raster,16> raster;
 Use blocked(const Pad&pad){
  auto d=pad.extent();auto lo=cell(pad.p-d),hi=cell(pad.p+d);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   auto it=index.find({x,z});if(it==index.end())continue;
   auto&c=it->second;
   for(auto&p:c.columns)if(pad.overlaps(p))return Column;
   for(u32 j:c.lanes){auto&l=lanes[j];if(l.hits(pad))return l.use;}
   for(u32 j:c.blocks){
    auto&f=blocks[j];if(f.a>=pad.high||f.b<=pad.low)continue;
    if(walkway::within(f.p,pad.p))return Building;
    auto a=f.p.back();
    for(auto b:f.p){
     Lane edge{at(a,f.a),at(b,f.a),{}, {},f.b-f.a,Building,false};
     if(edge.hits(pad))return Building;
     a=b;
    }
   }
  }
  if(measured(pad))return Street;
  return Clear;
 }
 static array<Pad,2> pads(const Pier&p){
  // Preserve 10 cm of lateral clearance for rounding and kerb returns.
  // The taller of the two sloping edges must not break through the slab.
  return {Pad{p.post(),p.r,p.width*.5f+.10f,p.depth*.5f+.10f,p.base().y,p.seat.y-.04f},
          Pad{p.seat,p.r,p.span*.5f+.06f,p.run*.5f+.06f,p.low(),p.seat.y+abs(p.grade)*p.run*.5f+.02f}};
 }
 Use conflict(const Pier&p){
  if(p.seat.y-db.ground(p.post())<1.53f)return Shallow;
  for(auto pad:pads(p))if(auto issue=blocked(pad))return issue;
  return Clear;
 }
 void place(const Pier&p){
  for(auto pad:pads(p)){
   auto d=pad.extent();cover(pad.p-d,pad.p+d,[&](Cell&c){c.columns.push_back(pad);});
  }
 }
};
}

namespace bearing_fit {
struct Profile {
 vector<float> chain{0};
 explicit Profile(const vector<vec3>&p){
  for(size_t j=1;j<p.size();j++)chain.push_back(chain.back()+dist(p[j-1],p[j]));
 }
 Setting site(float t,u16 depth)const{
  if(t<0||t>chain.back()||chain.size()<2)return {};
  int end=int(std::lower_bound(chain.begin()+1,chain.end(),t)-chain.begin());
  float span=chain.at(end)-chain.at(end-1);if(span<.05f)return {};
  return {u16(end),u16(round(clamp((t-chain[end-1])/span,0.f,1.f)*65535.f)),0,depth};
 }
};
struct Statistics {
 int nominal=0,moved=0,omitted=0;
 array<int,Count> conflicts{};
};
struct Solver {
 Field field;
 map<Span,vector<Packed>> result;
 array<Statistics,5> stats{};
 // A short cap can clear a bus even if the nominal full-depth one
 // cannot. The post can also shift sideways under the same crosshead.
 // Relocate along the span only where the complete footprint fits.
 template<class Make>float select(Span key,int group,const Profile&profile,float t,float radius,
                                  u16 depth,float lo,float hi,Make make){
  auto&c=stats[group];c.nominal++;
  for(int j=0;j<=int(radius/.75f)*2;j++){
   float target=t+(j&1?-1.f:1.f)*((j+1)/2)*.75f;
   if(target<lo||target>hi)continue;
   Setting setting=profile.site(target,depth);if(!setting.end)continue;
   auto nominal=make(setting);
   float margin=clamp(.5f*(nominal.span-nominal.width)-.09f,0.f,6.8f);
   int n=int(ceil(margin/.43f));
   for(int step=0;step<=2*n;step++){
    float shift=margin*((step+1)/2)/max(1,n)*(step&1?-1.f:1.f);
    setting.offset=int16_t(round(100*shift));
    for(int pass=0;pass<2;pass++){
     setting.depth=pass==0?depth:u16(min(int(depth),group==0?175:132));
     auto packed=encode(make(setting));auto p=packed.get();
     if(auto issue=field.conflict(p)){
      if(!j&&!step&&!pass)c.conflicts[issue]++;
      if(issue==Shallow||issue==Building)break;
      continue;
     }
     c.moved+=j!=0||step!=0||pass!=0;
     field.place(p);result[key].push_back(packed);return target;
    }
   }
  }
  c.omitted++;return -1e6f;
 }
 void bridges(bool drive){
  for(auto&[tile,_]:db.streets.index){
   auto ways=highways::load(tile);quays::Strip bank;bank.load(tile);bank.filter(ways);
   for(auto&f:ways){
    if(f.k!=2||(f.flags&96)!=32||(f.sub<=6)!=drive||f.p.size()<2)continue;
    if(f.id==nature::lugardViaduct)continue;
    auto plan=highways::plan(f);Profile profile(f.p);
    vector<float> sites;
    if(plan)sites=plan->piers;
    else{
     float spacing=drive?27.f:18.f;
     for(float t=spacing-fmod(f.b,spacing);t<=profile.chain.back();t+=spacing)sites.push_back(t);
    }
    float previous=-1e6f;
    for(size_t j=0;j<sites.size();j++){
     auto s=profile.site(sites[j],495);if(!s.end)continue;
     auto p=pier(f,s);
     if(p.seat.y-db.ground(p.seat)<1.6f)continue;
     float minSpace=drive?10.5f:6.5f;
     float lo=max(.05f,previous+minSpace),hi=profile.chain.back()-.05f;
     if(j+1<sites.size())hi=min(hi,sites[j+1]-minSpace);
     float chosen=select({f.id,f.b,Road},drive?0:1,profile,sites[j],drive?10.f:7.f,
                         495,min(lo,sites[j]),max(hi,sites[j]),[&](Setting s){return pier(f,s);});
     if(chosen>=0)previous=chosen;
    }
   }
  }
 }
 void passages(){
  const auto&net=walkway::network();
  for(size_t i=0;i<net.strips.size();i++){
   // A narrow comb plate shares the main escalator's existing bearings.
   auto&s=net.strips[i];
   if(s.portal()||s.tube()||s.flight()||(s.flags&(walkway::duplicateApron|hillside::landing)))continue;
   auto d=s.footprint();float l=d.run();
   if(l<=10.f||d.mid().y-db.ground(d.mid())<=3.36f)continue;
   Profile profile({d.a,d.b});
   select({s.id,float(i),Walkway},2,profile,l*.5f,min(15.f,.38f*l),403,.12f*l,.88f*l,
          [&](Setting setting){return fit(d.a,d.b,setting,d.thickness(),.59f,.64f,max(.61f,d.half*1.7f),.74f);});
  }
 }
 void trains(const Railway&rail){
  for(auto&svc:rail.services)for(size_t j=1;j<svc.path.size();j+=5){
   auto&a=svc.path[j-1];auto b=svc.path[j].p;
   using R=RailSample;
   if(a.has(R::Tube|R::Chamber|R::Platform|R::Canopy|R::Shared|R::NoPier)||!a.has(R::Bridge))continue;
   if(a.p.y-db.ground(a.p)<=3.72f)continue;
   Profile profile({a.p,b});
   select({u32(svc.id),float(j),bearings::Metro},3,profile,0.f,min(7.5f,profile.chain.back()),535,0.f,profile.chain.back(),
          [&](Setting s){return fit(a.p,b,s,2.11f,1.34f,1.46f,3.83f,1.62f);});
  }
  for(auto&item:surface::railProfiles().tracks){
   auto&id=item.first;
   auto&track=item.second;
   Profile profile(track.path);
   for(float t:track.piers)select({id.first,id.second,LightRail},4,profile,t,5.25f,276,.01f,profile.chain.back(),
    [&](Setting s){return fit(track.path.at(s.end-1),track.path.at(s.end),s,.68f,.85f,.85f,1.79f,1.02f);});
  }
 }
 // The back of a rail island and an unoccupied pavement bay under a
 // concourse are candidates, never permission to obstruct a route.
 bool column(const Feature&f,vec3 p,vec3 r,bool terminal){
  if(!walkway::within(f.p,p))return false;
  auto a=f.p.back();
  for(auto b:f.p){
   if(dist(foot(p,a,b),p)<1.f)return false;
   a=b;
  }
  auto seat=at(p,f.a-.295f);
  auto post=encode(terminal?Pier{seat,r,0,.73f,.78f,1.35f,1.32f,.22f,0}:
                            Pier{seat,r,0,.39f,.39f,1.39f,1.24f,.55f,0});
  if(field.conflict(post.get()))return false;
  field.place(post.get());
  result[{f.id,0,bearings::Station}].push_back(post);
  return true;
 }
 void stations(){
  for(auto&f:field.blocks){
   if(!surface::stationBase(f.id))continue;
   auto origin=f.p.front();
   if(f.id!=surface::queenswayPlaza){
    for(auto&[tile,stops]:surface::trackMap().platforms)for(auto&island:stops){
     if(!island.light()||island.width()<.72f||dist(origin,island.p)>490)continue;
     auto d=island.axis,r=out(d);
     for(float run:{-4.45f,4.45f}){
      // Stay outside the platform tread and both end stairs.
      auto p=island.p+d*run-r*(island.width()*.5f+.31f);
      for(float shift:{0.f,.67f,-.67f,1.34f,-1.34f}){
       if(column(f,p+d*shift,d,false)||column(f,p+d*shift-r*.55f,d,false))break;
      }
     }
    }
    continue;
   }
   vec3 axis=X;float longest=0;
   for(size_t j=0;j<f.p.size();j++){
    auto d=horiz(f.p[(j+1)%f.p.size()]-f.p[j]);
    if(length(d)>longest){axis=unit(d);longest=length(d);}
   }
   auto r=out(axis);vec2 lo(0),hi(0);
   for(auto q:f.p){
    vec2 local(dot(q-origin,axis),dot(q-origin,r));
    lo=min(lo,local);hi=max(hi,local);
   }
   for(float x=lo.x+5.7f;x<hi.x;x+=11.4f)for(float y=lo.y+7.6f;y<hi.y;y+=15.2f){
    auto seat=origin+axis*x+r*y;
    for(auto offset:{0.f,1.f,-1.f,2.f,-2.f,3.f,-3.f}){
     if(column(f,seat+axis*offset,r,true))break;
    }
   }
  }
 }
 string pack(){
  string data;
  auto save=[&](auto v){data.append(reinterpret_cast<const char*>(&v),sizeof(v));};
  for(auto&[span,v]:result){
   save(span.id);save(span.phase);save(span.kind);save(u16(v.size()));
   data.append(reinterpret_cast<const char*>(v.data()),sizeof(Packed)*v.size());
  }
  static const char* names[]={"flyover","footbridge","passage","metro","tram"};
  static const char* uses[]={"clear","road","deck","path","passage","bus","rail","platform","quay","support","building","ground"};
  for(int i=0;i<5;i++){
   auto&c=stats[i];std::cout<<names[i]<<" "<<c.nominal<<" candidate sites, "<<c.moved<<" relocated, "
                            <<c.omitted<<" kept open, "<<c.nominal-c.omitted<<" piers";
   for(int j=1;j<Count;j++)if(c.conflicts[j])std::cout<<", "<<c.conflicts[j]<<" "<<uses[j]<<" conflicts";
   std::cout<<"\n";
  }
  return data;
 }
 string build(){
  Railway rail;rail.load();surface::load();field.load(rail);
  bridges(true);trains(rail);bridges(false);passages();stations();return pack();
 }
};
}
