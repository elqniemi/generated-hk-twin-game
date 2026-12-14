#pragma once
#include "terrain.hpp"
#include "walkway_mesh.hpp"
#include "surface_platforms.hpp"
#include "choi_hung_plan.hpp"
struct Passages{
 vector<Feature> edges;
 Groups elevated,subways;
 vector<RectHole> cuts;
 vector<u32> decks;
 vector<walkway::Barrier> barriers;
 vector<walkway::Corner> corners;
 vector<walkway::Strip> approaches;
 bool prepared=false;

 // The outside of a turn is the sector wider than a half-circle between
 // two outgoing arms. A bevel closes the missing triangle. The inside
 // edges of the same turn are clipped by the other arm below.
 void turn(const walkway::Strip&s,vec3 p,vec3 d,const vector<u32>&near,Mesh&m,Groups&g){
  using namespace walkway;
  float best=2*PI;const Strip*next=nullptr;vec3 side{};
  for(auto j:near){
   auto&t=network().strips[j];if(t.portal()||t.tube()!=s.tube())continue;
   bool first=distance(t.a,p)<.046f;
   if(!first&&distance(t.b,p)>=.046f)continue;
   auto axis=first?t.axis():-t.axis();
   float angle=atan2(dot(axis,out(d)),dot(axis,d));
   if(angle<0)angle+=2*PI;
   if(angle<best){best=angle;next=&t;side=-out(axis);}
  }
  if(!next||best<PI-.001f)return;
  auto a=p+s.offset()+out(d)*s.half,b=p+next->offset()+side*next->half;
  if(dist(a,b)<.038f)return;
  if(best>PI+.001f){
   corners.push_back({p,a,b,s.tube()});
   m.tri(p,b,a,s.tube()?Paint(0xb7b9b5,TERRAZZO):paving);
   if(!s.tube())m.tri(p-Y*min(s.thickness(),next->thickness()),a-Y*s.thickness(),b-Y*next->thickness(),fascia);
   if(s.covered()&&next->covered()){
    auto lift=Y*(s.tube()?subwayRoof:roof);
    m.tri(p+lift,a+lift,b+lift,soffit);
   }
  }
  auto n=out(unit(b-a));if(dot(n,(a+b)*.5f-p)<0)n=-n;
  // A short inside arm can bring a third strip through this bevel.
  Gaps gaps;
  if(!s.tube())quays::reserve(gaps,a,b);
  gaps.reserve(s,a,b,s.tube());
  for(u32 j:near){
   auto&t=network().strips[j];
   gaps.reserve(t,a,b,s.tube());if(&t==next)continue;
   float x,y;
   if(t.interval(a,b,.022f,.015f,-.5f,1.94f,x,y))gaps.add(x,y);
  }
  gaps.solid([&](float x,float y){edge(m,g,s,mix(a,b,x),mix(a,b,y),n,barriers);});
 }

 // Several paths can share one opening in a podium or stair tower.
 // Keep its trim out of each route, including the space to turn a corner.
 bool roomForTrim(vec3 a,vec3 b,float clearance)const{
  auto&net=walkway::network();
  auto lo=key(min(a,b)),hi=key(max(a,b));
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
   for(u32 j:net.near({x,z})){
    auto&t=net.strips[j];float u,v;
    if(t.interval(a,b,clearance+abs(t.bias)-t.half,.29f,-.21f,2.38f,u,v))return false;
   }
  return true;
 }
 // The upper landing is sometimes also the roof of a small enclosure.
 // Open only the roof skin over the final steps. The first and last
 // affected treads determine the well length, even on a steep stair.
 void roofWell(const walkway::Strip&s,const Feature&f,Mesh&m){
  auto a=s.a,b=s.b;if(a.y>b.y)std::swap(a,b);
  if(f.b<a.y+.085f||f.b>b.y+2.53f||f.sub>=10)return;
  float rise=b.y-a.y,lo=0,hi=1;
  if(rise>.01f){
   lo=max(0.f,(f.b-2.53f-a.y)/rise);
   hi=min(1.f,(f.b-.085f-a.y)/rise);
   if(s.flight()){
    lo=floor(lo*s.count())/s.count();
    hi=floor(hi*s.count())/s.count();
   }
  }
  if(lo>=hi)return;
  auto d=unit(horiz(b-a)),r=out(d);float l=s.run();
  vector<float> split{lo,hi};
  for(size_t i=0;i<f.p.size();i++){
   auto p=f.p[i],q=f.p[(i+1)%f.p.size()];
   float x=dot(p-a,r),y=dot(q-a,r);
   if((x>0)==(y>0))continue;
   float t=dot(mix(p,q,x/(x-y))-a,d)/l;
   if(t>lo&&t<hi)split.push_back(t);
  }
  std::sort(split.begin(),split.end());
  for(size_t j=1;j<split.size();j++){
   float x=split[j-1],y=split[j],depth=(y-x)*l;
   auto c=at(mix(a,b,(x+y)*.5f),f.b);
   if(depth<.052f||!walkway::within(f.p,c))continue;
   float half=s.half-.138f;
   cuts.push_back({c,r,half,depth*.5f+.009f,f.b-.035f,f.b+.044f});
   // A narrow return closes the otherwise paper-thin concrete edge.
   if(!s.flight())continue;
   for(float side:{-1.f,1.f}){
    auto p=c+r*(side*(half+.036f))-Y*.083f;
    if(roomForTrim(p-d*(depth*.5f),p+d*(depth*.5f),.46f))
     m.box(p,d,depth,.163f,.071f,walkway::fascia);
   }
   auto start=c-d*(depth*.5f+.047f)-Y*.081f;
   if(x==lo&&lo>0&&roomForTrim(start-r*(half+.064f),start+r*(half+.064f),.46f))
    m.box(start,r,half*2.f+.128f,.159f,.092f,walkway::rim);
  }
 }
 // A square-on street mouth takes a folded steel surround. Its light
 // sits above the walking volume, between the two side returns.
 void entranceFrame(Mesh&m,const walkway::Strip&s,vec3 a,vec3 b,float lintel){
  if(!(s.flags&48)||s.half<.72f||s.run()<.31f)return;
  auto d=s.axis(),axis=unit(horiz(b-a));if(abs(dot(d,axis))>.24f)return;
  bool first=s.flags&16;
  auto toe=first?s.a:s.b,wall=foot(toe,a,b);
  if(dist(toe,wall)>.203f||min(dist(a,wall),dist(b,wall))<s.half)return;
  if(abs(db.ground(toe)-toe.y)>.49f||lintel-toe.y>2.86f)return;
  auto n=out(axis);if(dot(n,first?d:-d)>0)n=-n;
  auto c=at(wall,lintel)+n*.096f;
  float width=(s.half-.155f)*2.f/abs(dot(n,d));
  if(!roomForTrim(c-axis*(width*.5f+.18f),c+axis*(width*.5f+.18f),.38f))return;
  for(float side:{-1.f,1.f}){
   auto p=c+axis*(side*(width*.5f+.056f))-n*.028f;
   if(!roomForTrim(p,at(p,toe.y),.46f))return;
  }
  m.box(c+Y*.104f,axis,width+.346f,.209f,.323f,walkway::frame);
  m.box(c+n*.155f+Y*.058f,axis,width+.371f,.057f,.043f,walkway::rim);
  m.rect(c+Y*.003f+n*.021f,axis*min(1.38f,width*.79f),n*.21f,fluoro);
  m.light(c-Y*.174f+n*.047f,vec3(.69f,.72f,.67f),4.09f);
  for(float side:{-1.f,1.f}){
   auto p=c+axis*(side*(width*.5f+.056f))-n*.028f;
   float h=lintel-toe.y;
   m.box(p-Y*(h*.5f),axis,.116f,h,.153f,walkway::frame);
   m.box(p-Y*(h-.17f),axis,.138f,.353f,.178f,walkway::rim);
   m.box(p-Y*.047f,axis,.137f,.093f,.184f,chrome);
  }
 }
 // Precompute bounds once per loaded footprint. Large podiums can
 // reach into an adjacent tile. Avoid scanning every one of their
 // walls for every tread, cap and street approach in that tile.
 struct Block{
  Feature f;
  vec3 lo,hi;
  explicit Block(Feature&&source):f(std::move(source)),lo(f.p.front()),hi(lo){
   for(auto p:f.p){lo=min(lo,p);hi=max(hi,p);}
  }
  bool near(vec3 a,vec3 b,float margin)const{
   return max(a.x,b.x)+margin>=lo.x&&min(a.x,b.x)-margin<=hi.x&&
          max(a.z,b.z)+margin>=lo.z&&min(a.z,b.z)-margin<=hi.z;
  }
 };
 using Blocks=map<Key,vector<Block>>;
 // A covered public route may lead into a podium. Only open the part of
 // an actual wall crossed by the route, above its measured walking plane.
 // The width leaves both side rails outside the static geometry mask.
 unsigned entryCuts(const walkway::Strip&s,const vector<Block>&blocks,Mesh*mesh=nullptr){
  unsigned ends=0;
  auto d=s.axis(),r=out(d);float l=s.run();
  float half=s.half-.155f;
  for(auto&block:blocks){
   if(!block.near(s.a,s.b,s.half+2.17f))continue;
   auto&f=block.f;
   if(f.a>=max(s.a.y,s.b.y)+2.46f||f.b<min(s.a.y,s.b.y)+.11f)continue;
   if(f.p.size()<15&&dist(foot(f.p.front(),s.a,s.b),f.p.front())>89.f)continue;
   if(mesh)roofWell(s,f,*mesh);
   // The entire last flight can lie inside the footprint. In this case
   // it is the attached street path, not the stair, that crosses the wall.
   if((s.flags&16)&&walkway::within(f.p,s.a))ends|=16;
   if((s.flags&32)&&walkway::within(f.p,s.b))ends|=32;
   for(size_t i=0;i<f.p.size();i++){
    auto a=f.p[i],b=f.p[(i+1)%f.p.size()];
    float x=dot(a-s.a,r),y=dot(b-s.a,r);
    // A folded stair can run along a podium wall with the facade
    // inside its clear width even when neither endpoint crosses it.
    float clearance=min(half,.61f);
    if((x>clearance&&y>clearance)||(x<-clearance&&y<-clearance))continue;
    float first=0,last=1;
    if(abs(y-x)>.0001f){
     float u=(-half-x)/(y-x),v=(half-x)/(y-x);
     first=max(first,min(u,v));last=min(last,max(u,v));
    }
    if(first>last)continue;
    float u=dot(mix(a,b,first)-s.a,d),v=dot(mix(a,b,last)-s.a,d);
    float extent=f.shops.empty()?.376f:1.817f;
    float start=max(-.24f,min(u,v)-extent),end=min(l+.24f,max(u,v)+extent);
    if(end<=start)continue;
    float low=s.height(start/l),high=s.height(end/l);
    if(f.a>max(low,high)+2.55f||f.b<min(low,high)+.12f)continue;
    if(start<1.01f)ends|=s.flags&16;
    if(end>l-1.01f)ends|=s.flags&32;
    // Clip the facade skin on both sides of the surveyed wall plane.
    // The wider clearance boxes span several steps each. Their lower
    // faces otherwise leave a tooth of wall above every second nosing.
    // This thin cut is too narrow to admit a walker in openAt().
    float from,to;
    if(s.flight()&&abs(high-low)>.07f&&s.interval(a,b,-.155f,0,-1.e4f,1.e4f,from,to)){
     auto p=mix(a,b,from),q=mix(a,b,to);
     float length=dist(p,q);
     if(length>.035f){
      float base=min(low,high)+.014f;
      auto n=out(unit(horiz(q-p)));
      cuts.push_back({at((p+q)*.5f,base),n,.023f,length*.5f+.009f,base,max(low,high)+.63f});
     }
    }
    int count=clamp(int(ceil(max(abs(high-low)/.39f,(end-start)/6.f))),1,16);
    // Keep a straight lintel over a sloped cut. Widening the hole
    // below the steps would cut the pavement on the other side.
    float lintel=max(low,high)+2.596f;
    if(mesh&&f.b>lintel+.26f&&f.a<low+.28f&&f.shops.empty())entranceFrame(*mesh,s,a,b,lintel);
    for(int j=0;j<count;j++){
     float u=mix(start,end,float(j)/count),v=mix(start,end,float(j+1)/count);
     float base=max(s.height(u/l),s.height(v/l))+.019f;
     auto c=at(s.a+d*((u+v)*.5f),base);
     if(!cuts.empty()&&distance(cuts.back().center,c)<.018f&&
        abs(cuts.back().hd-(v-u)*.5f)<.024f&&abs(dot(r,cuts.back().r))>.999f)continue;
     cuts.push_back({c,r,half,(v-u)*.5f+.009f,base,min(lintel,base+4.83f)});
    }
   }
  }
  return ends;
 }
 // At a podium the exposed end can turn a corner into a short covered
 // street path. Continue the opening only on measured, connected ground
 // links. Unrelated addresses inside the building retain solid walls.
 void streetEnd(vec3 p,u32 id,map<Key,vector<Feature>>&paths,const Blocks&buildings){
  if(abs(p.y-db.ground(p))>.69f)return;
  vector<pair<vec3,float>> nodes{{p,0}};
  auto lo=key(p-vec3(9)),hi=key(p+vec3(9));
  for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
   auto[it,added]=paths.try_emplace(Key{x,z});
   if(added)it->second=db.paths.load(it->first);
  }
  for(size_t i=0;i<nodes.size()&&i<12;i++){
   auto [q,cost]=nodes[i];
   for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
    for(auto&f:paths.at({x,z})){
     if(f.id==id||(f.flags&8)||f.p.size()<2)continue;
     if(f.sub!=12&&f.sub!=11&&f.sub!=1)continue;
     for(size_t j=1;j<f.p.size();j++){
      auto a=f.p[j-1],b=f.p[j];
      if(dist(b,q)<dist(a,q))std::swap(a,b);
      if(dist(a,q)>.045f||abs(a.y-q.y)>(i?.075f:1.14f))continue;
      float l=dist(a,b),budget=8.5f-cost;
      if(l<.05f||budget<.05f||abs(a.y-b.y)>l*.21f+.17f)continue;
      if(l>budget)b=mix(a,b,budget/l);
      if(abs(b.y-db.ground(b))>1.19f)continue;
      if(std::any_of(nodes.begin(),nodes.end(),[&](auto&v){return dist(v.first,b)<.047f;}))continue;
      walkway::Strip s{db.floorPoint(a,.154f),db.floorPoint(b,.154f),.914f,f.id,f.sub,0};
      if(abs(s.b.y-s.a.y)>.21f*s.run()+.17f)continue;
      if(l<budget)nodes.emplace_back(b,cost+l);
      approaches.push_back(s);
      // Spend the limited shader apertures only at facade crossings.
      // An existing opening at the stair mouth already fits its treads.
      auto street=s;
      if(!i&&l>.58f&&openAt(p))street.a+=street.axis()*.46f;
      if(street.run()>.05f)for(auto&entry:buildings)entryCuts(street,entry.second);
     }
    }
  }
 }
 bool groundOpening(vec3 q,float margin)const{
  for(auto&s:approaches){
   float a,b;
   if(s.interval(q,q,-margin,.136f,-.21f,.21f,a,b))return true;
  }
  return false;
 }
 bool openAt(vec3 q)const{
  for(auto&hole:cuts){
   if(q.y>hole.lo+.2f||q.y<hole.lo-.61f)continue;
   auto v=q-hole.center;
   if(abs(dot(v,hole.r))<hole.hw-.074f&&abs(dot(v,out(hole.r)))<hole.hd+.18f)return true;
  }
  return false;
 }

 void compose(Key k){
  using namespace walkway;
  prepared=true;
  if(edges.empty())edges=db.structures.load(k);
  auto&net=network();
  vector<Feature> roads;bool loaded=false;
  Blocks buildings;map<Key,vector<Feature>> paths;
  for(u32 i:net.near(k)){
   auto&s=net.strips[i];if(s.portal()||key(s.mid())!=k)continue;
   decks.push_back(i);
   if(s.type==1&&choi_hung::perimeter(s.id)&&choi_hung::onDeck(s.mid()))continue;
   auto deck=s.footprint();
   auto a=deck.a,b=deck.b,p=deck.mid(),d=s.axis(),r=out(d),u=r*s.half;
   float w=2*s.half,l=s.run();
   auto&g=s.tube()?subways:elevated;
   auto&m=g.get(p);
   auto near=net.neighbours(s);
   if((!s.tube()&&s.podiumPath())||(s.tube()&&(s.flags&48))){
    // Building ownership follows the block, not the walkway tile.
    unsigned ends=0;
    // Large podium footprints can extend from the neighbouring
    // tile across the entire flight, past a nominal block radius.
    auto lo=key(min(a,b)-vec3(T)),hi=key(max(a,b)+vec3(T));
    for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++){
     auto [it,inserted]=buildings.try_emplace(Key{x,z});
     if(inserted)for(auto&f:db.blocks.load(it->first)){
      if(f.p.empty())continue;
      Block block(std::move(f));
      if(block.near(corner(k),corner(k)+vec3(T),60.f))it->second.push_back(std::move(block));
     }
     ends|=entryCuts(deck,it->second,s.tube()?nullptr:&m);
    }
    for(int end:{0,1})if(ends&(16<<end)){
     auto toe=end?s.b:s.a;
     if(abs(toe.y-db.ground(toe))>.69f)continue;
     // Keep the final half-step onto the street free within the width
     // of the fitted aperture, including a shoulder's clearance.
     auto land=db.floorPoint(toe,.154f);
     approaches.push_back({land,land+d*(end?.37f:-.37f),min(s.half-.12f,.91f),s.id,0,0});
     // If the public stair ends just inside a facade, carry the
     // opening to the street side of the actual wall. A turn entirely
     // inside the podium still requires a connected street path.
     auto outer=db.floorPoint(land+d*(end?1.26f:-1.26f),.154f);
     if(abs(outer.y-land.y)<.35f){
      Strip apron{land,outer,min(s.half,.92f),s.id,0,0};
      for(auto&entry:buildings){
       bool through=false;
       for(auto&block:entry.second){
        auto&f=block.f;
        if(!block.near(land,outer,0)||f.a>land.y+1.6f||f.b<land.y+.35f)continue;
        if(within(f.p,land)&&within(f.p,land+apron.axis()*.29f)&&!within(f.p,outer)){through=true;break;}
       }
       if(through){approaches.push_back(apron);entryCuts(apron,entry.second);}
      }
     }
     streetEnd(toe,s.id,paths,buildings);
    }
   }
   Panels floor,ceiling;
   Gaps sides[2];
   if(!s.tube()){
    quays::reserve(sides[0],a-u,b-u);
    quays::reserve(sides[1],a+u,b+u);
   }
   for(u32 j:near){
    auto&t=net.strips[j];
    bool overlaps=false;
    for(int e=0;e<2;e++){
     float x,y;auto off=u*(e?1.f:-1.f);
     sides[e].reserve(t,a+off,b+off,s.tube());
     // A shallow overlap between two parallel runs can have coincident
     // outside edges. Retain a single rail on that side.
     if(!t.interval(a+off,b+off,.03f,t.portal()?.19f:.005f,-.74f,2.1f,x,y))continue;
     overlaps=true;
     if(!t.portal()&&i<j&&abs(dot(d,t.axis()))>.9995f&&
        abs(dot(p+off-t.a,out(t.axis()))-t.bias)>t.half-.044f)continue;
     sides[e].add(x,y);
    }
    float x,y;
    // A lower canopy crosses a higher route at a different vertical
    // range than the deck surfaces. Clip it even on a long overpass.
    if(s.covered()&&t.interval(a,b,s.half,.05f,-3.56f,-.79f,x,y))
     ceiling.exclude(t,3.54f,-.72f);
    if(!overlaps&&!t.interval(a,b,s.half,0,t.portal()?-1.75f:-.8f,2.4f,x,y))continue;
    bool prefer=t.portal()||(s.flight()!=t.flight()?t.flight():i>j);
    if(prefer){
     if(s.tube()&&t.tube())subwayJoint(m,deck,t);
     floor.exclude(t,t.portal()?1.75f:.42f,t.portal()||t.flight()?2.45f:.61f);
     if(t.covered())ceiling.exclude(t,.7f,1.61f);
    }
   }
   if(s.flight()){
    treads(m,deck);
    for(int end:{0,1}){
     auto z=end?b:a,n=end?d:-d;
     auto c=z+n*.319f;
     for(auto j:near){
      auto&t=net.strips[j];if(t.flight()||t.portal())continue;
      float lo,hi;
      if(!t.interval(c-u*.83f,c+u*.83f,0,.01f,-.041f,.041f,lo,hi)||hi-lo<.98f)continue;
      if(abs(foot(c+n*.176f,t.a,t.b).y-c.y)>.054f)continue;
      m.rect(c+Y*.019f,r*(w-.242f),n*.385f,yellow,{0,0},{w*1.52f,.68f});
      break;
     }
    }
   }
   else{
    floor.quad(m,a-u,a+u,b+u,b-u,s.tube()?Paint(0xb7b9b5,TERRAZZO):paving,{w*.33f,l*.33f});
    if(s.tube()||s.type==2||s.type==11){
     // Ribbed guidance path and darker granite perimeter strip.
     auto off=s.tube()?-u*.61f:vec3(0);
     if(l>.17f)m.quad(a+off-r*.14f+Y*.013f,a+off+r*.14f+Y*.013f,
                       b+off+r*.14f+Y*.013f,b+off-r*.14f+Y*.013f,yellow,{0,0},{.62f,l*1.5f});
    }
   }
   // Close the heel down to the local pavement. The two sides of a
   // landing often sit on different terrain triangles.
   for(int end:{0,1})if(s.flags&(16<<end)){
    auto v=end?b:a,left=v-u,right=v+u;
    if(abs(v.y-db.ground(v))<.65f)
     m.quad(db.floorPoint(left,-.18f),db.floorPoint(right,-.18f),right,left,fascia);
   }
   if(s.tube()){
    if((s.flight()||s.type==11||((s.flags&roadUnderpass)&&s.type==12))&&
       abs(max(a.y,b.y)-db.ground(a.y>b.y?a:b))<2.7f)
     cuts.push_back({p,r,s.half+.022f,l*.5f+.18f,min(a.y,b.y)-.1f,max(a.y,b.y)+2.7f});
    // At low-lying landings the harbour plane crosses the tunnel wall
    // even when a full roof fits under the road. Cut only that plane.
    else if(min(a.y,b.y)<.71f&&max(a.y,b.y)+subwayRoof>.67f)
     cuts.push_back({at(p,.69f),r,s.half+.05f,l*.5f+.19f,.65f,.73f});
   }else{
    if(!s.folded())floor.quad(m,a+u,a-u,b-u,b+u,s.flags&steelReturn?frame:fascia,{w*.4f,l*.4f},-s.thickness());
    // Keep piers off other walking surfaces and out of traffic lanes.
    if(!s.flight()&&l>10.f&&p.y>db.ground(p)+3.36f){
     if(!loaded){roads=highways::load(k);loaded=true;}
     for(float fraction:{.5f,.32f,.68f,.18f,.82f}){
      auto c=mix(a,b,fraction);if(key(c)!=k)continue;
      auto base=db.floorPoint(c);if(c.y-base.y<3.36f)continue;
      if(surface::trackMap().occupied(base,.64f))continue;
      bool clear=true;
      for(auto j:net.near(key(c))){
       if(i==j)continue;
       auto&t=net.strips[j];auto q=foot(c,t.a,t.b);
       if(dist(q,c)<t.half+.62f&&q.y<c.y-.17f&&q.y>=base.y-1.6f)clear=false;
      }
      for(auto&f:roads)if(f.k==3&&(f.sub==1||f.sub==2)){
       float clearWidth=surface::dimensions(f.sub==1?surface::Kind::Tram:surface::Kind::LightRail).halfWidth+.76f;
       for(size_t h=1;h<f.p.size();h++)
        if(dist(c,foot(c,f.p[h-1],f.p[h]))<clearWidth)clear=false;
      }else if(f.k==2&&f.sub<=6&&!(f.flags&64)){
       auto plan=highways::plan(f);
       for(size_t h=1;h<f.p.size();h++){
        float width=f.a;
        if(plan)width+=max(abs(plan->gain(h-1)),abs(plan->gain(h)));
        if(dist(c,foot(c,f.p[h-1],f.p[h]))<width*.5f+.54f)clear=false;
       }
      }
      if(!clear)continue;
      // The bearing joins the underside of the actual tray. The
      // vertical post itself stops under the cap, short of the slope.
      m.box((base+c)*.5f-Y*.25f,r,.59f,c.y-base.y-.49f,.64f,fascia);
      if(s.flags&steelReturn)m.box(c-Y*.195f,r,.56f,.27f,.32f,frame);
      m.box(c-Y*.51f,r,w*.85f,.404f,.74f,fascia);
      m.box(c-Y*.781f,r,1.02f,.149f,.74f,rim);
      barriers.push_back({base,base,.43f,c.y-base.y-.308f,0});break;
     }
    }
   }
   if(s.flags&levelCrossing)continue;
   for(int e=0;e<2;e++){
    auto n=r*(e?1.f:-1.f),off=n*s.half;
    if(s.flags&openLanding){
     // A level street pad has a low kerb on the sides but no rail.
     if(!s.tube())m.quad(a+off,b+off,db.floorPoint(b+off,-.088f),db.floorPoint(a+off,-.088f),fascia);
     continue;
    }
    sides[e].solid([&](float x,float y){
     edge(m,g,s,mix(a,b,x)+off,mix(a,b,y)+off,n,barriers);
    });
   }
   turn(s,s.a,d,near,m,g);turn(s,s.b,-d,near,m,g);
   if(!s.covered())continue;
   float headroom=s.tube()?subwayRoof:roof;
   ceiling.quad(m,a+u,a-u,b-u,b+u,soffit,{.96f,l*.2f},headroom);
   if(!s.tube())ceiling.quad(m,a-u,a+u,b+u,b-u,frame,{w*.62f,l*.26f},roof+.118f);
   if(!s.tube())for(int end:{0,1})if(s.flags&(16<<end)){
    auto z=(end?b:a)+Y*roof;
    m.box(z+Y*.013f,r,w+.088f,.239f,.11f,frame);
    m.box(z-Y*.096f,r,w+.11f,.039f,.139f,chrome);
   }
   if(l<1.38f)continue;
   int count=max(1,int(round(l/4.15f)));
   for(int j=0;j<count;j++){
    auto q=mix(a,b,(j+.5f)/count);
    bool clear=true;
    for(u32 h:near){
     auto&t=net.strips[h];auto x=foot(q,t.a,t.b);
     if(dist(x+t.offset(),q)>t.half+s.half+.12f)continue;
     float height=x.y-q.y;
     if(height>.82f&&height<3.52f)clear=false;
     if(dist(x+t.offset(),q)<t.half+.08f&&abs(height)<1.86f&&(t.portal()||h<i))clear=false;
    }
    if(!clear)continue;
    auto c=q+Y*headroom;
    m.box(c-Y*.054f,r,w,.109f,.121f,frame);
    m.box(c-Y*.126f,r,min(w*.82f,1.77f),.083f,.267f,rim);
    for(float side:{-1.f,1.f})
     m.rect(c-Y*.171f+d*(side*.057f),r*min(w*.76f,1.66f),d*.079f,fluoro);
    m.light(q+Y*(headroom-.508f),vec3(.64f,.68f,.68f),5.26f);
   }
  }
 }
 // CPU clients can load just the source edges. Prepare the same collision
 // surfaces once on first use and discard the unuploaded drawing data.
 void ensure(Key k){
  // The source is indexed by the first vertex. A fitted run can end
  // in an adjoining tile without a single source vertex of its own.
  if(prepared)return;
  compose(k);elevated.parts.clear();subways.parts.clear();
 }
 void build(Key k){
  compose(k);
  subways.bake();elevated.bake();
 }
};
