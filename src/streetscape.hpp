#pragma once
#include "pavement.hpp"
#include "lane_clearance.hpp"
#include "lamp_catalog.hpp"
#include "footway_collision.hpp"
#include "roadside.hpp"
#include "walkway_mesh.hpp"
#include "surface_platforms.hpp"

// Road markings follow the layer and RM symbol in the Traffic Aids Drawings.
// Labels and arrows stay geometric in world coordinates and follow the grade.
// 52 is road paint, 53–57 are the five additional measured-surface materials.
namespace streets {
const Paint white(0xe4e3d8,52,.062f),yellow(0xfdc635,52,.045f);
inline Paint material(int type){
 switch(type){
  case 1:return {0x9ca5b0,ASPHALT};
  case 2:return {0x999fa3,57};
  case 3:return {0xc6c7c7,SLAB};
  case 4:return {0xefa78f,53};
  case 5:return {0xadaeac,54};
  case 6:return {0xdad7ce,55};
  case 7:return {0xb2b1ab,54};
  case 8:return {0xa25346,56};
  case 9:return {0xb9b7ac,SLAB};
  default:return {0xa5a5a2,WORN};
 }
}
// The collision cache uses exactly the same placements and entrance
// exclusions as the renderer, even before a tile is visible.
struct Layout {
 Map& map;
 vec3 seat(vec3 p)const{return db.floorPoint(p,top(map.atWorld(p)));}
 bool allowTree(const Mark&m)const{
  auto p=seat(m.p);
  return !inApproach(p,m.radius+.28f)
      &&scenery::trunk(p,clamp(m.radius,.041f,.66f),clamp(m.type*.25f,1.72f,28.f),true);
 }
 vec3 towardRoad(vec3 p,const vector<Feature>&ways)const{
  float best=1e6f;
  vec3 n=Z;
  for(auto&f:ways)if(f.k==2&&f.sub<=6&&!(f.flags&96)){
   for(size_t j=1;j<f.p.size();j++){
    auto q=foot(p,f.p[j-1],f.p[j]);float d=dist(q,p);
    float score=d-.32f*f.a;
    if(score<best){best=score;n=unit(horiz(q-p));}
   }
  }
  return n;
 }
 // The street survey is two dimensional. Reserve only the parts of a
 // stair or ramp that reach head height here. Keep a turning space at
 // the foot and include the actual station aprons.
 vector<walkway::Strip> approaches;
 bool onRailTile=false;
 void reserveApproaches(){
  auto k=key(map.origin);auto&net=walkway::network();
  onRailTile=surface::railProfiles().tiles.count(k)!=0;
  const auto&platforms=surface::trackMap().nearby;
  if(auto found=platforms.find(k);found!=platforms.end())for(auto v:found->second){
   auto edge=v->axis*(v->depth*.5f);
   approaches.push_back({v->p-edge,v->p+edge,v->width()*.5f,0,0,0});
   for(int i:{0,1})if(auto&end=v->ends[i];end.steps){
    auto d=i?v->axis:-v->axis;
    auto a=v->p+d*(v->depth*.5f);
    approaches.push_back({a,at(a+d*end.run,end.toe),v->width()*.5f,0,0,0});
   }
  }
  // Ground drawings can close the full width of a ramp with a planter
  // or grille. Clip only panels that actually meet its inclined surface.
  auto bytes=highways::survey().decode(k);Reader data(bytes);
  while(data.more()){
   vec3 a=data.get<vec3>(),b=data.get<vec3>();
   approaches.push_back({a,b,data.get<float>(),0,0,0});
  }
  for(auto j:net.near(k)){
   auto&s=net.strips[j];
   if(!s.portal()&&!s.flight()&&s.type!=11&&!(s.flags&48))continue;
   float a=s.a.y-db.ground(s.a),b=s.b.y-db.ground(s.b);
   if(min(a,b)>2.55f||max(a,b)<-1.6f)continue;
   approaches.push_back(s);
   // A narrow circulation lane beyond the last step lets a person
   // turn onto the pavement when the surveyed fence crosses a station
   // forecourt. Do not remove the whole fence along a wide frontage.
   if(s.portal()&&s.type==0){
    auto lane=s;
    lane.a=s.b;lane.b=db.floorPoint(s.b+s.axis()*2.57f,.137f);
    if(abs(lane.b.y-lane.a.y)>.83f)continue;
    lane.half=min(1.34f,s.half);
    approaches.push_back(lane);
   }
  }
 }
 // Test the footprint at its actual elevation. Short furniture can remain
 // underneath a viaduct. A taller mast may reach into its concrete bed.
 bool railConflict(vec3 a,vec3 b,float margin,float height,walkway::Gaps*cuts=nullptr)const{
  if(!onRailTile)return false;
  const auto&profiles=surface::railProfiles();
  auto lo=profiles.cell(min(a,b)-margin-1.6f),hi=profiles.cell(max(a,b)+margin+1.6f);
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   auto it=profiles.cells.find({x,z});if(it==profiles.cells.end())continue;
   for(auto&e:it->second){
    auto size=surface::dimensions(e.light?surface::Kind::LightRail:surface::Kind::Tram);
    walkway::Strip corridor{e.a,e.b,size.halfWidth+.125f,0,0,0};
    float u,v;
    if(!corridor.interval(a,b,margin,margin+.14f,-height-.69f,size.height+.16f,u,v))continue;
    if(!cuts)return true;
    cuts->add(u,v);
   }
  }
  return false;
 }
 bool inApproach(vec3 p,float margin)const{
  if(railConflict(p,p,margin,1.71f))return true;
  for(auto&s:approaches){
   float a,b;
   if(s.interval(p,p,margin,.82f,-2.36f,1.71f,a,b))return true;
  }
  return false;
 }
 // A mapped sidewalk centreline has no information about kerb width.
 // On measured paving, keep a fixed post if a person can still get by
 // on either side. Never trade away an actual stair, deck or hiking line.
 bool closesPath(vec3 p,float radius,bool measured)const{
  if(!measured)return trailConflict(p,radius,false);
  auto&field=scenery::local(p);
  return field.test(p,radius,[&](const scenery::Span&s,vec3 nearest,float d2){
   if(!s.walk()||d2>=sq(s.width(true)+radius)||!s.crosses(p,1.8f,nearest))return false;
   if(s.kind==scenery::Deck||s.kind==scenery::Stair||
      (s.kind==scenery::Path&&nature::habitat().ways.count(s.id)))return true;
   auto axis=unit(horiz(s.b-s.a)),side=out(axis);
   for(float sign:{-1.f,1.f}){
    vec3 passing=p+side*(sign*(radius+.39f));
    auto free=[&](vec3 q){
     int type=map.atWorld(q);
     if(!type)return abs(dot(q-nearest,side))<=s.half;
     return raised(type)||type==9;
    };
    if(free(passing)&&free(passing+axis*.38f)&&free(passing-axis*.38f)&&
       free(passing+side*(sign*.32f))&&!field.built(passing,.27f,1.84f))return false;
   }
   return true;
  });
 }
 // Shared by local placement and the offline, long-range lamp index.
 bool measuredLamp(vec3 p,float mast)const{
  return mast>0&&!inApproach(p,.18f)&&!closesPath(p,.14f,true)
      &&!LaneClearance::blocksTraffic(p,.14f,6.3f)&&!railConflict(p,p,.14f,mast);
 }
 template<class Emit> void panels(const Shape&f,Emit emit)const{
  for(size_t i=1;i<f.p.size();i++){
   auto a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.09f)continue;
   vec3 axis=unit(b-a);int n=max(1,int(round(l/2.01f)));
   for(int j=0;j<n;j++){
    auto p=seat(mix(a,b,float(j)/n)),q=seat(mix(a,b,float(j+1)/n));
    walkway::Gaps gaps;
    LaneClearance::cut(p,q,f.layer==Planter?.18f:.065f,gaps);
    railConflict(p,q,f.layer==Planter?.38f:.17f,1.1f,&gaps);
    for(auto&s:approaches){
     float lo,hi;
     if(s.interval(p,q,f.layer==Planter?.38f:.17f,1.13f,-1.47f,1.71f,lo,hi))
      gaps.add(lo,hi);
    }
    gaps.solid([&](float lo,float hi){
     auto start=mix(p,q,lo),end=mix(p,q,hi);
     if(dist(start,end)<.115f)return;
     // Both cut ends need a post, including an opening that begins
     // at the exact boundary between two panels.
     emit(start,end,axis,j==n-1||hi<1||inApproach(end,.22f));
    });
   }
  }
 }
 void posts(const vector<Feature>&ways,vector<Post>&result,Groups*geometry=nullptr,vector<Obstruction>*limits=nullptr)const{
  LaneClearance lanes(key(map.origin),&map);
  // Fixed installations take priority. Nearby signal heads are allowed
  // to share one pole. Inferred fixtures use the remaining free space.
  auto occupied=[&](vec3 p,float radius){
   for(auto&prev:result){
    auto q=prev.kind==Fence?foot(p,prev.p-prev.halfSpan,prev.p+prev.halfSpan):prev.p;
    if(len2(horiz(q-p))<sq(radius+prev.radius()+.036f))return true;
   }
   return false;
  };
  auto add=[&](Post item,bool surveyed=false){
   auto fit=[&](vec3 p){
    float size=item.radius();
    if(inApproach(p,size+.04f)||closesPath(p,size,surveyed))return false;
    if(surveyed){
     if(lanes.blocksTraffic(p,size,item.height()))return false;
    }else{
     if(lanes.conflicts(p,size+.07f)||occupied(p,size)||scenery::blocked(p,size,item.height()))return false;
    }
    if(item.kind==Lamp){
     item.mast=highways::lampHeight(p);
     if(!item.mast)return false;
    }
    // The plate projects to both sides. A car can pass under it, a
    // double-decker cannot. Test the exposed head separately from its post.
    auto span=item.kind==NamePlate?item.face*1.26f:vec3(0);
    float margin=item.kind==Signal?.48f:size;
    if(railConflict(p-span,p+span,margin,item.height()))return false;
    if(item.kind==NamePlate){
     for(float u:{-1.f,-.5f,.5f,1.f}){
      vec3 tip=p+span*u+Y*2.35f;
      if(lanes.blocksTraffic(tip,.09f,.48f)||(!surveyed&&scenery::blocked(tip,.09f,.48f)))return false;
     }
    }
    if(item.kind==Signal&&lanes.blocksTraffic(p+item.face*.22f+Y*(item.height()-.94f),.22f,.94f))return false;
    item.p=p;
    return true;
   };
   if(!fit(item.p)){
    if(surveyed)return;
    // A crossing's source point is in the road. Only the inferred
    // equipment can slide outwards along its cross section to the kerb.
    if(item.kind!=CrossingPost&&item.kind!=Lamp)return;
    vec3 n=item.kind==CrossingPost?out(item.face):-item.face;
    bool found=false;
    for(int step=1;step<=11&&!found;step++){
     auto p=seat(item.p+n*(.2f*step));
     if(abs(p.y-item.p.y)<.64f)found=fit(p);
    }
    if(!found)return;
   }
   if(item.kind==Lamp){
    if(!std::getenv("HARBOUR_NO_SURVEY")&&lamps().nearby(item.p,7.f))return;
    for(auto&other:result)if(other.kind==Lamp&&dist(other.p,item.p)<5.4f)return;
    auto arm=LampArm::fit(*this,item.p,item.mast,item.face);
    item.face=arm.axis();item.type|=int(arm.reach)<<3;
   }
   result.push_back(std::move(item));
  };
  auto row=map.counts[Lamp]?lamps().row(key(map.origin)):LampCatalog::Row{};
  if(row.end-row.start!=u32(map.counts[Lamp]))throw std::runtime_error("Lamp and street surveys disagree");
  for(auto&f:map.marks){
   if(f.layer==Lamp){
    auto i=row.start++;
    auto&book=lamps();
    auto p=seat(f.p);
    float mast=highways::lampHeight(p);
    if(book.live(i)&&measuredLamp(p,mast))
     result.push_back({p,book.face(i),Lamp,book.model(i),book.serial(i),mast});
   }else if(f.layer==Signal||f.layer==NamePlate){
    add({seat(f.p),vec3(cos(f.angle),0,sin(f.angle)),f.layer,f.type,f.name},true);
   }
  }
  // The thin pedestrian grille can shear away one span at a time.
  // Heavy crash barriers (type 2) and concrete planters remain fixed.
  vector<vec3> parapet;
  for(auto&f:map.paths)if(f.layer==Fence&&f.type!=2)
   panels(f,[&](vec3 a,vec3 b,vec3,bool last){
    auto center=(a+b)*.5f;
    if(nature::pavilionEdge(center)){
     if(geometry)nature::pavilionRail(geometry->get(center,18),a,b,parapet);
     if(limits)limits->push_back({a,b,.114f,1.17f});
    }else result.push_back(Post::railing(a,b,last));
   });
  for(auto&f:ways){
   if(f.k==4){
    vec3 p=f.p.front();
    if(f.sub==11&&f.p.size()==2&&!map.nearLayer(p,NamePlate,22.f))
     add({seat(p),unit(horiz(f.p[1]-p)),NamePlate,0,f.name});
    if(f.sub==3&&!map.nearLayer(p,Lamp,7.f))add({seat(p),towardRoad(p,ways),Lamp,int(hash32(f.id)&7)});
    if(f.sub==6)add({seat(p),X,Bin});
    if((f.sub==1||f.sub==2||f.sub==12)&&f.p.size()==2&&
       !map.nearLayer(p,Crossing,8.f)&&!map.nearLayer(p,Signal,12.f)){
     auto d=unit(horiz(f.p[1]-p));
     for(float side:{-1.f,1.f}){
      auto q=seat(p+out(d)*(f.a*.5f+.45f)*side+d*side*1.93f);
      add({q,d*side,CrossingPost,f.sub});
     }
    }
   }
   if(f.k==2&&f.sub>=2&&f.sub<=5&&!(f.flags&(96|256))){
    RNG rng(f.id);
    for(size_t j=1;j<f.p.size();j++){
     auto a=f.p[j-1],b=f.p[j];auto d=unit(horiz(b-a)),r=out(d);float l=dist(a,b);
     if(l<12.f||map.atWorld((a+b)*.5f))continue;
     float s=rng.yes(.5f)?-1:1;
     vec3 off=r*(f.a*.5f+.74f)*s;
     for(float t=8.f;t<l;t+=26.f){
      vec3 q=seat(a+d*t+off);
      add({q,-r*s,Lamp,int(hash32(f.id)&7)});
      if(rng.yes(.32f)){
       float h=rng.range(4.5f,7.f);
       auto trunk=seat(a+d*(t+3.1f)+off);
       nature::Tree t0(trunk,f.id+int(t),h);
       if(!inApproach(trunk,.32f)&&!occupied(trunk,t0.radius)&&t0.fit()){
        if(geometry){auto&m=geometry->get(q,48);t0.crown(m,3);t0.detail(m,false);}
        if(limits)limits->push_back({trunk,trunk,t0.radius,h});
       }
      }
     }
     if(f.sub<5&&rng.yes(.63f)){
      for(float t=3;t<l-4;t+=2.5f){
       vec3 q=seat(a+d*t+off*.956f),v=seat(a+d*(t+2.5f)+off*.956f);
       if(inApproach((q+v)*.5f,1.3f))continue;
       bool free=true;
       for(int j=0;j<=6&&free;j++){
        vec3 p=mix(q,v,j/6.f);
        free=!lanes.conflicts(p,.16f)&&!trailConflict(p,.16f,false)
          &&!scenery::blocked(p,.16f,1.1f);
       }
       if(free)result.push_back(Post::railing(q,v,t+2.5f>=l-4));
      }
     }
    }
   }
  }
 }
 // Produce the same filtered records for a collision-only neighbourhood.
 // No fixture meshes or GPU context are needed for vehicle lookahead.
 void physical(const vector<Feature>&ways,vector<Post>&items,vector<Obstruction>&limits){
  reserveApproaches();
  posts(ways,items,nullptr,&limits);
  for(auto&f:map.paths)if((f.layer==Fence&&f.type==2)||f.layer==Planter)
   panels(f,[&](vec3 p,vec3 q,vec3,bool){
    limits.push_back({p,q,f.layer==Planter?.165f:.055f,f.layer==Planter?.65f:.95f});
   });
  for(auto&m:map.marks)if(m.layer==Tree&&allowTree(m)){
   auto p=seat(m.p);
   limits.push_back({p,p,clamp(m.radius,.041f,.66f),clamp(m.type*.25f,1.72f,28.f)});
  }
 }
};
struct Build:Layout{
 Groups& roads;
 Groups& fixtures;
 Groups& close;
 int quality;
 Build(Map&m,Groups&r,Groups&f,Groups&c,int q):Layout{m,{}},roads(r),fixtures(f),close(c),quality(q){}
 // The kerbstone sits on the footway side of an edge. Test the two sides
 // separately to avoid generating kerbs around every pavement material seam.
 void kerb(const Shape&f){
  int start=0;float level=top(f.type);
  for(int end:f.ends){
   int j=end-1;
   for(int i=start;i<end;j=i++){
    vec3 a=f.p[j],b=f.p[i];float l=dist(a,b);if(l<.065f)continue;
    vec3 u=a-map.origin,v=b-map.origin;
    if((u.x==v.x&&(u.x<.012f||u.x>T-.012f))||(u.z==v.z&&(u.z<.012f||u.z>T-.012f)))continue;
    vec3 axis=unit(b-a),r=out(axis);
    int parts=max(1,int(ceil(l/1.76f)));
    vec3 p=a;
    for(int k=1;k<=parts;k++){
     vec3 q=mix(a,b,float(k)/parts),mid=(q+p)*.5f;
     int side=map.atPoint(mid-r*.372f);
     bool edge=side==1||side==2||side==10;
     auto&g=roads.get(mid,22);
     auto y=db.floorPoint(p,level),z=db.floorPoint(q,level);
     g.quad(y-Y*(level+.015f),z-Y*(level+.015f),z,y,{0x88847b,CONCRETE},{0,0},{l/parts*.52f,.138f});
     if(edge){
      // A chipped granite nosing, joint gap and soiled drainage edge.
      auto c=p+axis*.006f,d=q-axis*.006f;
      if(dist(c,d)>.043f){
       Surface::groundPoly(g,{c,c+r*.143f,d+r*.143f,d},Paint(0xc3bfb4,SLAB),level+.004f,.52f);
       // Negative slab tag marks the low channel that retains rain.
       Surface::groundPoly(g,{p,p-r*.178f,q-r*.178f,q},{0x737572,SLAB,-17},roadway+.006f,.47f);
      }
     }
     p=q;
    }
   }
   start=end;
  }
 }
 void patch(const Shape&f){
  if(f.p.size()<3||f.ends.empty())return;
  vector<vector<array<float,2>>> rings;
  int start=0;
  for(int end:f.ends){
   auto&ring=rings.emplace_back();ring.reserve(end-start);
   for(int j=start;j<end;j++)ring.push_back({f.p[j].x,f.p[j].z});
   start=end;
  }
  auto idx=mapbox::earcut<u32>(rings);
  int finish=f.finish?f.finish:f.type;
  Paint color=material(finish);
  float level=top(f.type);
  float scale=finish==4?.252f:finish==5?.252f:finish==3?.314f:.22f;
  vec3 axis{};
  if(f.finish){
   axis={cos(f.phase),0,sin(f.phase)};
   if(f.finish==2)color.e=-24; // longitudinal joints in a rigid back lane
  }
  // The Kowloon Star Ferry forecourt is one surveyed patch from
  // the terminal to the bus bays. Keep its kerbs, holes and elevation.
  constexpr vec3 forecourt(410.6f,0,2758.1f);
  if(f.layer==Land&&f.type==3&&key(map.origin)==key(forecourt)){
   bool inside=false;
   int first=0;
   for(int end:f.ends){
    auto a=f.p[end-1];
    for(int i=first;i<end;i++){
     auto b=f.p[i];
     if((a.z>forecourt.z)!=(b.z>forecourt.z)&&
        forecourt.x<a.x+(b.x-a.x)*(forecourt.z-a.z)/(b.z-a.z))inside=!inside;
     a=b;
    }
    first=end;
   }
   if(inside){color={0xbdb9ad,STONE};scale=.324f;}
  }
  if(f.layer==Crossing){color=yellow;level=.091f;}
  if(f.layer==Guidance){color={0xdbad4f,TACTILE};level=.194f;scale=.44f;}
  for(size_t i=0;i<idx.size();i+=3){
   auto a=f.p[idx[i]],b=f.p[idx[i+1]],c=f.p[idx[i+2]];
   auto&g=roads.get((a+b+c)/3.f,22);
   size_t start=g.v.size();
   Surface::groundPoly(g,{a,b,c},color,level,scale);
   if(f.finish)for(size_t j=start;j<g.v.size();j++){
    auto&v=g.v[j];
    v.uv=vec2(dot(v.pos,axis),dot(v.pos,out(axis)))*scale;
   }
  }
  if(f.layer==Land&&raised(f.type))kerb(f);
 }
 void line(const Shape&f){
  int code=f.type;
  bool amber=code==40||code==41||code==43||f.layer==YellowBox;
  Paint color=amber?yellow:white;
  float width=.11f,ink=0,gap=0;
  bool dual=(code==1||code==12||code==14||code==40);
  if(code==11||code==12||code==13||code==14||code==15)width=.205f;
  if(code>=35&&code<=37)width=.22f;
  if(code==13||code==15){ink=.60f;gap=.3f;dual=true;}
  if(code==101){ink=2;gap=4;}
  if(code==102){ink=3;gap=6;}
  if(code==103){ink=4;gap=8;}
  if(code==104){ink=4;gap=2;}
  if(code==105){ink=6;gap=3;}
  if(code==106||code==107||code==7||code==48){ink=1;gap=1;}
  if(code==108){ink=1;gap=3.5f;}
  if(code==178){width=.08f;ink=.72f;gap=.64f;}
  if(code==54||code==55||code==58||code==161){ink=.53f;gap=.51f;}
  float phase=f.phase;
  for(size_t j=1;j<f.p.size();j++){
   vec3 a=f.p[j-1],b=f.p[j],axis=unit(b-a),r=out(axis);float l=dist(a,b);
   if(l<.014f)continue;
   auto segment=[&](vec3 p,vec3 q,float off){
    auto&m=roads.get((p+q)*.5f,22);
    Surface::strip(m,p+r*off,q+r*off,r,width,amber?.083f:.086f,color);
   };
   auto stroke=[&](vec3 p,vec3 q){
    if(dual){segment(p,q,width*.91f);segment(p,q,-width*.91f);}
    else if(code==2||code==3)segment(p,q,width*.92f*(code==2?1.f:-1.f));
    else segment(p,q,0.f);
   };
   if(ink==0)stroke(a,b);
   else for(float x=-fmod(phase,ink+gap);x<l;x+=ink+gap){
    float t0=max(0.f,x),t1=min(x+ink,l);
    if(t1>t0+.012f)stroke(a+axis*t0,a+axis*t1);
   }
   if(code==2||code==3)for(float t=-fmod(phase,6.f);t<l;t+=6.f){
    float t0=max(0.f,t),t1=min(t+4.f,l);
    if(t1>t0+.012f)segment(a+axis*t0,a+axis*t1,width*.92f*(code==2?-1.f:1.f));
   }
   phase+=l;
  }
 }
 void symbol(const Mark&f){
  auto p=f.p,d=vec3(cos(f.angle),0,sin(f.angle)),r=out(d);
  int code=f.type;
  auto&m=roads.get(p,22);constexpr float h=.096f;
  auto strip=[&](vec3 a,vec3 b,float w){
   Surface::strip(m,p+a,p+b,out(unit(b-a)),w,h,white);
  };
  auto tri=[&](vec3 a,vec3 b,vec3 c){Surface::groundPoly(m,{p+a,p+b,p+c},white,h,.34f);};
  if(code>=17&&code<=30){
   int kind=(code-17)/2;
   bool straight=kind==0||kind==3||kind==4||kind==6;
   bool left=kind==1||kind==3||kind>=5;
   bool right=kind==2||kind==4||kind>=5;
   float z=code%2?1.f:1.5f;
   strip(-d*(1.9f*z),d*((straight?1.19f:.3f)*z),.204f);
   if(straight)tri(d*(2.1f*z),d*(.74f*z)+r*.277f,d*(.74f*z)-r*.277f);
   for(float side:{-1.f,1.f}){
    if(side<0?!left:!right)continue;
    vec3 sideways=r*side;
    auto q=d*((straight?-.36f:.25f)*z);
    auto corner=q+sideways*.53f+d*(.44f*z);
    strip(q,corner,.218f);
    tri(corner+sideways*.51f,corner-sideways*.163f+d*.42f,corner-sideways*.163f-d*.42f);
   }
   return;
  }
  if(code==115){
   vec3 a=d*1.33f-r*.746f,b=d*1.33f+r*.746f,c=-d*1.58f;
   strip(a,b,.137f);strip(b,c,.146f);strip(c,a,.146f);
   return;
  }
  auto stencil=[&](vec3 pos,string label,float size,float width,float length){
   size_t start=m.v.size();
   m.text(p+pos,r,d*length,size,label,{0xe4e2d6,LABEL,.056f},width);
   for(size_t j=start;j<m.v.size();j++){auto&v=m.v[j];v.pos=db.floorPoint(v.pos,h+.004f);}
  };
  if(code==135||code==136){
   bool right=code==135;
   stencil(-d*.078f,right?"望右 LOOK RIGHT →":"← LOOK LEFT 望左",.25f,2.52f,1.32f);
  }else if(code==33||code==34){
   stencil(d*1.4f,code==33?"BUS":"TRAM",.78f,2.15f,1.9f);
   stencil(d*.25f,"LANE",.78f,2.15f,1.9f);
   stencil(-d*1.32f,code==33?"巴士綫":"電車綫",.91f,2.28f,1.5f);
  }else if(code==47){
   stencil(d*.63f,"BUS STOP",.69f,2.76f,2.f);stencil(-d*.69f,"巴士站",.83f,2.4f,1.61f);
  }
 }
 void panel(vec3 p,vec3 q,vec3 axis,const Shape&f,bool last){
  auto center=(p+q)*.5f;
  auto&m=fixtures.get(center,18);
  if(f.layer==Planter){
   m.bar(p+Y*.24f,q+Y*.24f,.28f,.71f,{0x909286,CONCRETE});
   m.bar(p+Y*.607f,q+Y*.607f,.32f,.074f,{0xb7b5a2,SLAB});
   nature::shrub(m,center+Y*.56f,hash32(int((center.x+36000)*12)),.61f,6,2);
   return;
  }
  if(f.type!=2){
   Post::railing(p,q,last).grille(m,close.get(center,11),quality,true);
   return;
  }
  Paint finish(0x999d99,METAL);
  m.box(p+Y*.405f,axis,.066f,1.08f,.082f,finish);
  if(last)m.box(q+Y*.405f,axis,.066f,1.08f,.082f,finish);
  for(float y:{.48f,.64f})m.bar(p+Y*y,q+Y*y,.114f,.172f,finish);
  m.bar(p+Y*.58f,q+Y*.58f,.149f,.077f,chrome);
 }
 void rail(const Shape&f,vector<Obstruction>*limits=nullptr){
  panels(f,[&](vec3 p,vec3 q,vec3 axis,bool last){
   panel(p,q,axis,f,last);
   if(limits)limits->push_back({p,q,f.layer==Planter?.165f:.055f,f.layer==Planter?.65f:.95f});
  });
 }
 void grating(const Mark&obs,const vector<Feature>&ways){
  auto p=seat(obs.p);
  float level=p.y-db.ground(p);
  auto&m=close.get(p,13);
  if(obs.type==1){
   float size=.346f;
   p.y+=.035f;
   vec3 x=(db.floorPoint(p+X*size)-db.floorPoint(p-X*size))*.5f;
   vec3 z=(db.floorPoint(p+Z*size)-db.floorPoint(p-Z*size))*.5f;
   m.circle(p,x,z,{0x292d2e,METAL},18);
   m.circle(p+Y*.003f,x*.94f,z*.94f,{0x656969,PLATE},18);
   for(float k:{-.48f,.48f})m.rect(p+x*k+Y*.008f,x*.21f,z*.066f,rubber);
   return;
  }
  vec3 n=towardRoad(p,ways),r=out(n);
  auto cap=[&](float a,float b,float w,float h,float lift,Paint c){
   auto v=p+r*a+n*b;
   Surface::groundPoly(m,{v-r*w-n*h,v+r*w-n*h,v+r*w+n*h,v-r*w+n*h},c,level+lift,.84f);
  };
  cap(0,0,.323f,.25f,.028f,{0x555351,METAL});
  cap(0,0,.296f,.214f,.031f,{0x141819,PLAIN});
  for(int j=-4;j<=4;j++)cap(.061f*j,0,.011f,.21f,.035f,{0x656764,METAL});
  cap(0,0,.292f,.015f,.038f,{0x555758,METAL});
 }
 void planting(const Mark&f,vector<Obstruction>*limits=nullptr){
  auto p=seat(f.p);
  auto&m=fixtures.get(p,22);
  float height=clamp(f.type*.25f,1.72f,28.f);
  nature::Tree t(p,f.id,height);
  t.radius=clamp(f.radius,.041f,.66f);
  t.width=clamp(f.spread*1.05f,.97f,height*1.47f);
  if(f.species==4)t.width=min(height*.59f,t.width);
  if(f.species==2)t.fork=p+Y*(height*.64f);
  if(f.species==1)t.tint*=vec3(.85f,.94f,.87f);
  if(!t.fit(true))return;
  if(limits)limits->push_back({p,p,t.radius,height});
  t.crown(m,2);
  if(quality>0)t.detail(close.get(p,15),quality>1&&map.counts[Tree]<108);
  if(raised(map.atPoint(p))){
   auto&grill=close.get(p,11);float w=clamp(t.radius+.37f,.54f,.85f);
   auto x=forward(t.turn)*w,z=out(x);
   m.circle(p+Y*.018f,x,z,{0x393935,SLAB},10);
   for(int k=0;k<8;k++){
    vec3 n=forward(k*PI*.25f+t.turn);
    grill.bar(p+n*t.radius+Y*.032f,p+n*w+Y*.032f,.037f,.024f,{0x666762,METAL});
   }
  }
 }
 // The road mesh is already in its tile group. Cut only the raised
 // end of a pedestrian spur, including the paired parapet instances.
 // The replacement starts at the same section and finishes on grade.
 void landFootways(const vector<Feature>&ways){
  for(auto&f:ways){
   if(f.k!=2||f.sub!=8||(f.flags&2080)!=2080)continue;
   for(int end:{0,1}){
    walkway::FootwayEnd spur;if(!spur.fit(f,end))continue;
    auto&s=spur.ramp;
    auto d=s.axis(),r=out(d),u=r*s.half;
    float half=s.half+.14f;
    fitout::Passage cut(s.b,spur.tip);
    cut.limit={dist(s.b,spur.tip)+.18f,0,half,half,1.f,.336f};
    auto extent=abs(r)*half+abs(d)*.18f;
    cut.lo=min(s.b,spur.tip)-extent-Y*.34f;
    cut.hi=max(s.b,spur.tip)+extent+Y;
    cut.doorway=true;
    vector<fitout::Passage> cuts{cut};
    for(auto&part:roads.parts)fitout::trim(part.second.m,cuts);
    auto&m=roads.get(s.mid(),38.f);
    if(s.flight())walkway::treads(m,s);
    else m.quad(s.a-u,s.a+u,s.b+u,s.b-u,walkway::paving,{0,0},{f.a,s.run()});
    auto a=s.a-Y*.31f,b=s.b-Y*.31f;
    m.quad(a+u,a-u,b-u,b+u,walkway::fascia);
    m.quad(a-u,a+u,s.a+u,s.a-u,walkway::fascia);
    for(float side:{-1.f,1.f}){
     auto z=u*side;
     m.quad(a+z,b+z,s.b+z,s.a+z,walkway::fascia);
     auto p=s.a+z,q=s.b+z;
     m.bar(p+Y*.099f,q+Y*.099f,.102f,.185f,walkway::frame);
     m.bar(p+Y*.948f,q+Y*.73f,.079f,.076f,chrome);
     m.bar(p+Y*.574f,q+Y*.51f,.049f,.052f,chrome);
     int n=max(1,int(ceil(s.run()/1.48f)));
     for(int i=0;i<=n;i++){
      float t=float(i)/n,h=mix(.948f,.73f,t);
      m.box(mix(p,q,t)+Y*(h*.5f),d,.069f,h,.067f,walkway::frame);
     }
    }
   }
  }
 }
 void create(const vector<Feature>&ways,vector<Post>*batch=nullptr,vector<Obstruction>*limits=nullptr){
  landFootways(ways);
  reserveApproaches();
  vector<Post> local;
  posts(ways,batch?*batch:local,&fixtures,limits);
  for(auto&item:local){
   if(item.kind==Fence)item.grille(fixtures.get(item.p,18),close.get(item.p,11),quality,true);
   else if(item.kind==Lamp&&quality>0)item.lamp(fixtures.get(item.p,24),&close.get(item.p,11),quality);
   else item.build(fixtures.get(item.p,24),quality);
  }
  for(auto&f:map.paths){
   if(f.layer<=3)patch(f);
   else if(f.layer==PaintLine||f.layer==YellowBox)line(f);
   else if((f.layer==Fence&&f.type==2)||f.layer==Planter)rail(f,limits);
  }
  for(auto&f:map.marks){
   if(f.layer==Tree&&inApproach(seat(f.p),f.radius+.28f))continue;
   switch(f.layer){
    case Arrow:symbol(f);break;
    case Drain:grating(f,ways);break;
    case Tree:planting(f,limits);break;
   }
  }
 }
};
}
