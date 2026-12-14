#include "navigation.hpp"
#include <iomanip>

// Native CPU regression. Exercise the same tile geometry and movement code
// as the game, including data that the station arrivals test does not load.
namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
int samples=0,probes=0,walks=0,treads=0,ends=0;
std::unique_ptr<Tile> detailTile(Key k){
 auto t=std::make_unique<Tile>();t->lod=2;t->k=k;
 t->roads=db.streets.load(k);
 t->buildings=highways::streetBlocks(k);
 t->buildings.erase(std::remove_if(t->buildings.begin(),t->buildings.end(),natureOpenBay),t->buildings.end());
 t->survey.load(k);t->survey.discardVectors();
 t->bridges.compose(k);
 return t;
}
void load(City&city,vec3 focus){
 city.tiles.clear();city.stations.clear();auto xz=key(focus);
 for(int x=-2;x<=2;x++)for(int z=-2;z<=2;z++){
  Key k{xz.first+x,xz.second+z};if(dist(center(k),focus)>223)continue;
  city.tiles.emplace(k,detailTile(k));
 }
}
void advance(City&city,Walker&w,vec3 goal,const string&what){
 auto p=w.p;
 int n=max(1,int(ceil(dist(p,goal)/.067f)));
 for(int i=1;i<=n;i++){
  auto target=mix(p,goal,float(i)/n);auto before=w.p;
  if(!w.move(city,horiz(target-w.p))){
   std::cerr<<what<<" stopped at "<<w.p.x<<" "<<w.p.y<<" "<<w.p.z<<" mode "<<w.mode<<"\n";
   require(false,"blocked "+what);
  }
  require(abs(w.p.y-before.y)<.53f,"discontinuous step "+what);samples++;
 }
}
void clear(City&city,const walkway::Strip&s){
 // Probe the actual opaque triangles and oriented boxes at the torso
 // and head, including geometry contributed by the adjoining tile.
 fitout::Passage lane(s.a,s.b);
 for(auto&entry:city.tiles){
  auto&b=entry.second->bridges;
  auto&g=s.tube()?b.subways:b.elevated;
  for(auto&cell:g.parts){
   auto&m=cell.second.m;
   if(lane.obstructed(m)){
    std::cerr<<"mesh "<<s.id<<" at "<<s.a.x<<" "<<s.a.y<<" "<<s.a.z<<" -> "<<s.b.x<<" "<<s.b.y<<" "<<s.b.z<<"\n";
    require(false,"mesh across walkway");
   }
  }
 }
 probes++;
}
const Feature& feature(City&city,u32 id){
 for(auto&[k,t]:city.tiles)for(auto&f:t->bridges.edges)if(f.id==id)return f;
 throw std::runtime_error("missing walkway "+to_string(id));
}
void route(City&city,u32 id,bool street=true){
 auto&f=feature(city,id);auto path=f.p;
 if(!underground(f))for(auto&p:path)walkway::railAccess(p);
 if(street?(f.flags&32)!=0:path.back().y<path.front().y)std::reverse(path.begin(),path.end());
 int mode=underground(f)?-2:-3;
 auto&net=walkway::network();
 for(auto&[k,t]:city.tiles)for(auto i:t->bridges.decks){
  auto&s=net.strips[i];if(s.id!=id)continue;
  clear(city,s);
  // A point well inside a tread sits on the level surface, even
  // though the two nearest survey vertices describe an incline.
  if(s.flight()&&s.run()>3.f){
   float u=(s.count()/2+.37f)/s.count();
   auto q=mix(s.a,s.b,u);q.y=s.height(u);
   Walker foot;foot.place(q,0,mode);
   require(foot.move(city,s.axis()*.003f)&&abs(foot.p.y-q.y)<.01f,"unsupported tread "+to_string(id));
  }
 }
 auto a=path.front(),b=path.back();
 if(street)path.insert(path.begin(),city.surfacePoint(a-unit(horiz(path[1]-a))*1.36f));
 for(int pass=0;pass<2;pass++){
  Walker w;w.place(path.front(),0,street&&!pass?-1:mode);
  for(size_t j=1;j<path.size();j++)advance(city,w,path[j],to_string(id));
  if(!pass)require(w.mode==mode&&distance(w.p,b)<.25f,"missing landing "+to_string(id));
  if(pass&&street)require(w.mode==-1&&distance(w.p,path.back())<.025f,"missing pavement "+to_string(id));
  std::reverse(path.begin(),path.end());walks++;
 }
}
// These are ordinary exterior walks with the same full mesh, tread,
// terminal height and reverse-direction checks used at Ferry Street.
// Include a depressed subway, high podiums and turns in cramped shafts.
void foldedRoutes(City&city){
 load(city,{-20195,5,-7785});route(city,180002252);
 load(city,{-19552,5,-7641});route(city,180026811);route(city,180014179);
 route(city,180014555); // Stacked stair returns beside On Ting Light Rail.
 // Both directions of the Causeway Bay stair beside the eastbound
 // tram remain walkable after the track-facing edge is inset.
 load(city,{2256,4.52f,4365});route(city,280009119);
 load(city,{-16191,5,-16129});route(city,190009843);
 load(city,{-6103,7,-4491});route(city,120010827);
 load(city,{-752,5,-127});route(city,240003240);
 load(city,{184,8,-1525});route(city,220021429);
 // One footfall covers the entire short lead-in here. Seating the
 // exterior end must not put four risers into those 14 centimetres.
 load(city,{461,33,-1943});route(city,220021861);
 auto lead=feature(city,220021861).p;
 Walker step;step.place(city.surfacePoint(lead.back()),0);
 require(step.move(city,horiz(lead[lead.size()-2]-step.p))&&step.mode==-3,
         "unsupported short first step");
 load(city,{7398,149,-34});route(city,210014374);
 // Check the underside of an actual folded plate at several treads.
 // Probe just inside the leading edge and include the head radius,
 // which can still contact the lower step before the next nosing.
 load(city,{-3864,7,-4061});
 auto&net=walkway::network();int checks=0;
 for(auto&tile:city.tiles)for(auto i:tile.second->bridges.decks){
  auto&s=net.strips[i];if(s.id!=120024803||!s.folded())continue;
  auto a=s.a,b=s.b;if(a.y>b.y)std::swap(a,b);
  float tread=s.run()/s.count();if(tread<.2f)continue;
  auto d=unit(horiz(b-a));
  for(int j=1;j<s.count();j++){
   auto nosing=mix(a,b,float(j)/s.count());
   for(float dz:{.06f,.16f}){
    auto q=nosing+d*dz-Y*1.95f;
    float ceiling=nosing.y+(dz>.125f?(b.y-a.y)/s.count():0.f);
    require(abs(s.overhead(q,3.f)+q.y-ceiling)<.008f,"folded soffit pitch");
    checks++;
   }
  }
 }
 require(checks>=4,"no folded steel return sampled");
 route(city,120024803);
}
void crossing(City&city){
 load(city,{190,10,448});
 route(city,240008368);route(city,240008374);
 auto stair=feature(city,240008368).p;
 auto ramp=feature(city,240008374).p;
 auto arm=feature(city,240008195).p;
 auto node=stair[0],dir=unit(horiz(stair[1]-node));
 Walker w;w.place(node,0,-3);
 advance(city,w,mix(arm[0],arm[1],.17f),"Ferry Street turn");
 advance(city,w,node,"Ferry Street turn");
 advance(city,w,mix(stair[0],stair[1],.51f),"Ferry Street descent");
 advance(city,w,node,"Ferry Street ascent");
 advance(city,w,mix(ramp[0],ramp[1],.08f),"Ferry Street ramp");
 // At the side the guard stops movement before the capsule reaches
 // the rail. The open part of the junction admits the same movement.
 auto p=w.p,r=out(unit(horiz(ramp[1]-ramp[0])));
 for(int i=0;i<36;i++)if(!w.move(city,r*.06f))break;
 require(dist(w.p,p)>.84f&&dist(w.p,p)<1.32f,"guard clearance");
 // Passing under the bridge never attaches the player to the stair.
 auto under=city.surfacePoint(node+dir*4.f);
 w.place(under,0);
 for(int j=0;j<20;j++)require(w.move(city,dir*.055f)&&w.mode==-1,"bridge stole street support");
 bool blocked=false;
 for(int j=0;j<195;j++)if(!w.move(city,dir*.056f)){blocked=true;break;}
 require(blocked&&w.mode==-1&&dist(under,w.p)>3.2f,"walked through soffit");
 // A stationary jump and releasing crouch both need clearance. Find
 // the real sloping soffit over this street rather than assuming a height.
 auto ceiling=[&](vec3 q){
  float room=1e6f;
  auto&net=walkway::network();
  for(auto j:net.near(key(q))){
   auto&s=net.strips[j];if(s.portal())continue;
   room=min(room,s.overhead(q,4.f)-s.thickness());
  }
  return room;
 };
 require(ceiling(w.p)>1.77f&&ceiling(w.p)<1.9f,"unexpected standing clearance");
 Controls in;in.jump=true;
 for(int k=0;k<65;k++){
  w.tick(city,in,1.f/60);in.jump=false;
  require(w.eyeH+w.jump<ceiling(w.p)-.08f,"jump through soffit");
 }
 in.duck=true;
 for(int k=0;k<40;k++)w.tick(city,in,1.f/60);
 for(int k=0;k<50&&ceiling(w.p)>1.46f;k++)require(w.move(city,dir*.055f),"duck under flight");
 require(ceiling(w.p)<1.47f,"no low space to test");
 for(int k=0;k<45;k++)w.tick(city,{},1.f/60);
 require(w.eyeH<ceiling(w.p)-.08f,"stood through flight");
 advance(city,w,under,"leaving low stair");
 for(int k=0;k<60;k++)w.tick(city,{},1.f/60);
 require(w.eyeH>1.65f,"failed to stand after stair");
 // Use actual keyboard motion and acceleration at different frame
 // rates. A run of steps must not accumulate into a permanent crouch.
 for(float hz:{30.f,60.f,120.f}){
  auto start=city.surfacePoint(stair.back()+dir*1.04f);
  w.place(start,yawOf(-dir));
  Controls drive;drive.fwd=1;drive.sprint=true;
  for(int k=0;k<int(4*hz)&&dot(w.p-node,dir)>.34f;k++){
   w.tick(city,drive,1/hz);samples++;
   require(w.eyeH>1.46f,"stair camera sank");
  }
  require(w.mode==-3&&distance(w.p,node)<.39f,"sprint stopped before landing");
 }
 w.place(node,0,-3);
 require(!w.move(city,dir*5.f+out(dir)*3.95f)&&distance(w.p,node)<.001f,"tunnelled through guard");
}
bool clipped(const City&city,vec3 at){
 for(auto&entry:city.tiles)for(auto&hole:entry.second->bridges.cuts){
  auto v=at-hole.center;
  if(at.y>hole.lo&&at.y<hole.hi&&abs(dot(v,hole.r))<hole.hw&&abs(dot(v,out(hole.r)))<hole.hd)return true;
 }
 return false;
}
void podium(City&city){
 // Harbour View Street turns onto a covered ground path under Exchange
 // Square. The two switchback flights are closer than their nominal width.
 load(city,{-630,6,3865});
 auto path=feature(city,250013073).p;
 auto link=db.paths.load(key(path.front()));
 auto connection=[&](u32 id){
  for(auto&f:link)if(f.id==id)return f.p.back();
  throw std::runtime_error("missing covered pavement");
 };
 path.insert(path.begin(),city.surfacePoint(connection(250013129)));
 path.insert(path.begin(),city.surfacePoint(connection(250011388)));
 bool narrowed=false;int faces=0;
 for(auto&entry:city.tiles)for(u32 i:entry.second->bridges.decks){
  auto&s=walkway::network().strips[i];if(s.id!=250013073)continue;
  clear(city,s);narrowed|=abs(s.bias)>.12f;
  if(!s.flight()||s.run()<5.f)continue;
  // Probe the wall plane and both faces of its finish along the flight.
  // A body-only opening can still leave masonry above the nosings.
  auto deck=s.footprint();auto axis=deck.axis();
  for(auto&tile:city.tiles)for(auto&f:tile.second->buildings)for(size_t j=0;j<f.p.size();j++){
   auto a=f.p[j],b=f.p[(j+1)%f.p.size()];float lo,hi;
   if(!deck.interval(a,b,-.24f,0,-1.e4f,1.e4f,lo,hi)||dist(a,b)*(hi-lo)<2.f)continue;
   for(int k=0;k<48;k++){
    auto p=mix(a,b,mix(lo,hi,(k+.5f)/48.f));
    float y=s.height(dot(p-deck.a,axis)/s.run());
    if(f.a>=y+.13f||f.b<y+1.68f)continue;
    auto normal=out(unit(horiz(b-a)));
    for(float h:{.085f,.72f,1.66f})for(float depth:{-.018f,0.f,.018f})
     require(clipped(city,at(p+normal*depth,y+h)),"podium wall through steps");
    faces++;
   }
  }
 }
 require(narrowed&&faces>32,"unfitted switchback");
 for(int pass=0;pass<2;pass++){
  Walker w;w.place(path.front(),0,pass?-3:-1);
  for(size_t i=1;i<path.size();i++)advance(city,w,path[i],"covered podium turn");
  require(w.mode==(pass?-1:-3)&&distance(w.p,path.back())<.2f,"podium transition");
  std::reverse(path.begin(),path.end());walks++;
 }
}
void roof(City&city){
 // At the Tsim Sha Tsui waterfront a low building shares its roof
 // plane with the landing. The facade and roof both cross this flight.
 load(city,{497,4,2818});
 auto&f=feature(city,240018805);
 auto a=f.p.front(),b=f.p.back(),d=unit(horiz(b-a));
 auto q=mix(a,b,.72f);
 const Feature*building=nullptr;
 for(auto&entry:city.tiles)for(auto&block:entry.second->buildings)
  if(insidePoly(block.p,q)&&abs(block.b-b.y)<.06f)building=&block;
 require(building,"missing stair enclosure");
 require(clipped(city,a+Y*1.35f),"stair mouth still sealed");
 for(float t:{.58f,.72f,.88f}){
  auto p=at(mix(a,b,t),building->b);
  for(float side:{-.51f,0.f,.51f})require(clipped(city,p+out(d)*side),"roof across stair");
 }
 require(!clipped(city,at(mix(a,b,.24f),building->b)),"whole roof removed");
 require(!clipped(city,at(q,building->b)+out(d)*1.36f),"roof opening too wide");
 Walker w;
 require(w.insideBuilding(city,city.surfacePoint(q)),"building solid lost below stairs");
 route(city,f.id);
}
void spur(City&city){
 // Sham Mong Road has two separate sources here. A sloping footway
 // in the street pack ends at the doorway of a surveyed stair tower.
 auto p=vec3(-511.39f,4.7f,-125.54f);
 load(city,p);
 auto&tile=*city.tiles.at(key(p));
 walkway::FootwayEnd spur;
 bool found=false;
 for(auto&f:tile.roads)if(f.k==2){
  auto&m=tile.roadsGeo.get(at((f.p.front()+f.p.back())*.5f,0),38.f);
  Surface::road(m,f,1,&tile.survey);
  if(!found&&(spur.fit(f,0)||spur.fit(f,1)))found=true;
 }
 require(found&&dist(spur.tip,p)<.32f,"missing profiled pavement connection");
 auto a=city.surfacePoint({-511.29f,0,-130.26f}),b=city.surfacePoint({-511.449f,0,-121.4f});
 fitout::Passage through(a,b);
 bool blocked=false;
 for(auto&part:tile.roadsGeo.parts)blocked|=through.obstructed(part.second.m);
 require(blocked,"profile obstruction test no longer exercises a low span");
 streets::Build build{tile.survey,tile.roadsGeo,tile.fixtures,tile.nearby,2};
 build.landFootways(tile.roads);
 auto&s=spur.ramp;
 for(auto&part:tile.roadsGeo.parts){
  require(!through.obstructed(part.second.m),"profiled way across entrance");
  require(!fitout::Passage(s.a,s.b).obstructed(part.second.m),"obstruction on lowered profile");
 }
 Walker w;w.place(a,0);
 advance(city,w,b,"stair tower entrance");require(w.mode==-3,"street to stair tower");
 advance(city,w,a,"stair tower pavement");require(w.mode==-1,"stair tower to street");
 auto start=city.surfacePoint(s.a-s.axis()*.46f);w.place(start,0);
 advance(city,w,s.b,"profile ascent");
 require(w.mode==-4&&distance(w.p,s.b)<.08f,"missing footway grade");
 advance(city,w,start,"profile descent");
 require(w.mode==-1&&distance(w.p,start)<.08f,"missing footway pavement");
 walks+=4;probes+=2;
}
void fence(City&city){
 load(city,{5138,42,-1612});
 auto&f=feature(city,230014065);
 auto a=f.p.front(),d=unit(horiz(f.p[1]-a));
 auto p=city.surfacePoint(a-d*.85f),q=city.surfacePoint(a+d*.81f);
 auto k=key(a);streets::Map map;map.load(k);
 Groups roads,fixtures,detail;
 streets::Build build{map,roads,fixtures,detail,3};build.reserveApproaches();
 bool present=false;
 for(auto&v:map.paths)if(v.layer==streets::Fence){
  for(size_t j=1;j<v.p.size();j++)if(dist(a,foot(a,v.p[j-1],v.p[j]))<.52f)present=true;
  build.rail(v);
 }
 require(present&&!fixtures.parts.empty(),"missing source fence");
 fitout::Passage lane(p,q);
 for(auto g:{&fixtures,&detail})for(auto&part:g->parts)
  require(!lane.obstructed(part.second.m),"street fence across stair foot");
 route(city,230014065);
}
bool bays(const Threshold&t,const Station&station){
 const auto&code=station.code;
 Mesh mesh;linkwayMesh(mesh,t,station);
 mesh.idx.insert(mesh.idx.end(),mesh.transparent.begin(),mesh.transparent.end());
 require(!fitout::Passage(t.p,t.outer()).obstructed(mesh),"station approach mesh "+code);
 bool solid=false;
 for(float side:{-1.f,1.f})if(t.openEnd(side)){
  auto v=t.r*side;
  auto a=t.outer()+t.n*.293f+v*(t.width*.5f-.44f);
  require(!t.guarded(a,a+v*.23f),"blocked connector end "+code);
  require(!fitout::Passage(a,a+v*.74f).obstructed(mesh),"post on the last bay "+code);
  ends++;
 }
 for(float side:{-1.f,1.f})for(int j=0;j<t.bays();j++){
  float z=(j+.5f)*(t.run+.409f)/t.bays()-.116f;
  auto c=t.p+t.n*z;c.y=t.height(c);
  auto v=t.r*side;
  auto a=c+v*(t.width*.5f-.44f),b=a+v*.74f;
  auto guarded=t.guarded(a,a+v*.23f);
  require(guarded==!t.openBay(side,j),"station opening collision "+code);
  require(fitout::Passage(a,b).obstructed(mesh)==guarded,"station opening mesh "+code);
  solid|=guarded;
 }
 return solid;
}
void station(City&city,const string&code,const string&label){
 int id=db.ids.at(code);
 auto metro=std::make_unique<Metro>();metro->load(id,false);
 auto&m=*metro;
 auto it=std::find_if(m.doorways.begin(),m.doorways.end(),[&](const Threshold&t){return t.label==label;});
 require(it!=m.doorways.end(),"missing door "+code);
 auto&t=*it;
 load(city,t.p);city.stations.push_back(std::move(metro));
 Walker w;
 int mode=t.walkway?t.walkway==4?-2:-3:-1;
 auto p=t.outer()+t.n*.85f;
 if(!t.walkway)p=city.surfacePoint(p);
 w.place(p,0,mode);
 advance(city,w,t.p,code+" entrance");
 require(w.mode==id&&distance(w.p,t.p)<.17f,"failed to enter "+code);
 advance(city,w,p,code+" exit");
 require(w.mode==mode&&distance(w.p,p)<.38f,"failed to exit "+code);
 if(t.walkway)require(bays(t,m.s),"station side walls lost");
 else require(t.steps()>0,"expected entrance steps");
}
// Exercise both sides of clear, isolated internal flights. Overlapping
// branches need the mapped route tests in arrivals and transit instead.
int internalRails(City&city,const Metro&m){
 int checks=0;
 for(auto f:m.ramps){
  auto a=f->p[0],b=f->p[1],p=(a+b)*.5f,d=unit(horiz(b-a));float half=f->a*.5f;
  if(half<.72f||abs(a.y-b.y)<1.2f||dist(a,b)<4.f)continue;
  if(std::any_of(m.doorways.begin(),m.doorways.end(),[&](auto&t){return t.includes(p,.64f);}))continue;
  bool crowded=false;
  for(auto g:m.ramps)if(f!=g&&distance(foot(p,g->p[0],g->p[1]),p)<half+g->a*.5f+.31f)crowded=true;
  if(crowded)continue;
  // Check a centre tread away from the nosing. Flight geometry in
  // fitout_access.hpp uses a different pitch for moving stairways.
  int n=clamp(int(round(abs(b.y-a.y)/(f->sub==8?.192f:.158f))),1,160);
  if(n>=10&&dist(a,b)/n<=.81f){
   auto low=a.y<b.y?a:b,high=a.y<b.y?b:a;
   auto q=mix(low,high,(n/2+.37f)/n);
   Walker foot;foot.place(q,0,m.id);
   float surface=mix(low.y,high.y,(n/2+1.f)/n);
   require(foot.move(city,d*.003f)&&abs(foot.p.y-surface)<.009f,"interior tread height "+m.s.code);
   treads++;
  }
  for(float side:{1.f,-1.f}){
   auto r=out(d)*side;Walker w;w.place(p,yawOf(r),m.id);
   for(int j=0;j<int(half/.047f)+10;j++)if(!w.move(city,r*.047f))break;
   require(dist(w.p,p)>half-.49f&&dist(w.p,p)<half-.21f,"interior flight edge "+m.s.code);
   checks++;
  }
 }
 return checks;
}
// Approach a divider from the middle lane in both street and station
// mode. The same transverse motion remains possible on the landing.
int dividerChecks(City&city,const Threshold&t,const Metro&m){
 float split=t.divider();
 if(!split)return 0;
 int checks=0;
 for(float side:{-1.f,1.f}){
  auto c=t.p+t.n*(t.run*.57f);c.y=t.height(c);
  auto r=t.r*side;
  for(int mode:{-1,m.id}){
   Walker w;w.place(c,yawOf(r),mode);
   for(int j=0;j<int(split/.053f)+6;j++)if(!w.move(city,r*.053f))break;
   require(dist(w.p,c)>split-.38f&&dist(w.p,c)<split-.21f,"intermediate stair rail "+m.s.code+" "+t.label);
   checks++;
  }
  auto end=t.outer()+t.n*.91f;
  require(!t.guarded(end+r*(split-.36f),end+r*(split-.12f)),"rail across landing");
 }
 return checks;
}
void allApproaches(){
 int doors=0,panels=0,checks=0,dividers=0;
 for(int id=0;id<int(db.stations.size());id++){
  City city;auto metro=std::make_unique<Metro>();metro->load(id,false);auto&m=*metro;
  city.stations.push_back(std::move(metro));
  checks+=internalRails(city,m);
  map<Key,Passages> tiles;map<Key,Groups> rails;
  for(auto&t:m.doorways){
   doors++;string label=m.s.code+" "+t.label;
   dividers+=dividerChecks(city,t,m);
   if(t.walkway){bays(t,m.s);panels+=2*t.bays();}
   auto a=t.p,b=t.outer(),end=b+t.n*(t.walkway?.87f:2.96f);
   if(!t.walkway)end=db.floorPoint(end,.137f);
   auto k=key(a);
   for(int x=k.first-1;x<=k.first+1;x++)for(int z=k.second-1;z<=k.second+1;z++){
    Key cell{x,z};if(dist(center(cell),a)>179)continue;
    auto[it,added]=tiles.try_emplace(cell);
    auto&bridges=it->second;
    if(added){
     bridges.compose(cell);
     streets::Map map;map.load(cell);Groups roads,detail;
     streets::Build build{map,roads,rails[cell],detail,3};build.reserveApproaches();
     for(auto&f:map.paths)if(f.layer==streets::Fence||f.layer==streets::Planter)build.rail(f);
    }
    for(auto line:{fitout::Passage(a,b),fitout::Passage(b,end)}){
     auto&g=t.walkway==4?bridges.subways:bridges.elevated;
     for(auto&cell:g.parts)require(!line.obstructed(cell.second.m),"exterior obstruction "+label);
     if(!t.walkway)for(auto&panel:rails[cell].parts)
      require(!line.obstructed(panel.second.m),"street obstruction "+label);
    }
   }
  }
 }
 require(doors>500&&panels>600&&checks>2000&&dividers>=8,"incomplete station survey");
 std::cout<<doors<<" entrances, "<<panels<<" side bays, "<<ends<<" open corners, "<<dividers<<" divider approaches, "<<checks<<" interior flight edges, "<<treads<<" interior tread heights\n";
}

void lowReturns(City&city){
 // Each stair has a folded turn or a narrow steel soffit. Full height
 // would cross the slab, so require a genuine stance change in motion.
 struct Case{u32 id;vec3 p;};
 for(auto item:{Case{120026350,{-3383,7,-4845}},Case{220021859,{490,36,-1952}},
                Case{200022943,{2326,6,1894}},Case{210013745,{6688,10,306}},
                Case{210012755,{6727,9,560}}}){
  load(city,item.p);auto&f=feature(city,item.id);auto path=f.p;
  if(f.flags&32)std::reverse(path.begin(),path.end());
  path.insert(path.begin(),city.surfacePoint(path.front()-unit(horiz(path[1]-path[0]))*.91f));
  Walker w;w.place(path.front(),0);float lowest=w.eyeH;
  for(int j:{0,1}){
   for(size_t k=1;k<path.size();k++){
    advance(city,w,path[k],"folded return "+to_string(item.id));
    lowest=min(lowest,w.eyeH);
   }
   require(distance(w.p,path.back())<.72f,"wrong folded stair landing");
   require(w.mode==(j?-1:-3),"folded stair left walking surface");
   std::reverse(path.begin(),path.end());walks++;
  }
  require(lowest>=1.13f&&lowest<1.66f,"walking head clearance "+to_string(item.id));
 }
}
// Optional inventory. The pack contains many tightly folded surveys,
// sometimes with less than a person's height between turns. Keep their
// coordinates available for diagnosis without changing the route data.
void survey(City&city,const char*file){
 std::ofstream out;
 if(file){
  out.open(file);require(out.good(),"could not open survey report");
  out<<std::fixed<<std::setprecision(3);
  out<<"feature\ttype\tflags\tstart\toutward\treturn\tx\ty\tz\tlayer\n";
 }
 Key last{5000,5000};
 auto prepare=[&](vec3 p){
  Key k=key(p);if(k==last)return;last=k;
  auto&tiles=city.tiles;
  for(auto it=tiles.begin();it!=tiles.end();){
   if(abs(it->first.first-k.first)>1||abs(it->first.second-k.second)>1)it=tiles.erase(it);
   else ++it;
  }
  for(int x=k.first-1;x<=k.first+1;x++)for(int z=k.second-1;z<=k.second+1;z++){
   Key cell{x,z};if(tiles.count(cell))continue;
   auto tile=detailTile(cell);tile->bank.load(cell);
   tile->bridges.elevated.parts.clear();tile->bridges.subways.parts.clear();
   tiles.emplace(cell,std::move(tile));
  }
 };
 int count=0,tubes=0,fromToe=0,forward=0,back=0,street=0,full=0,refitted=0,replayed=0;
 for(auto&entry:db.structures.index)for(auto&f:db.structures.load(entry.first)){
  if(!(f.flags&48)||(f.sub!=8&&f.sub!=11&&f.sub!=12&&f.sub!=13)||f.p.size()<2)continue;
  auto&path=f.p;float run=0;bool steep=false;
  for(size_t j=1;j<path.size();j++){
   float l=dist(path[j],path[j-1]);run+=l;
   if(abs(path[j].y-path[j-1].y)>l*1.12f+.07f)steep=true;
  }
  if(steep||run<3.2f||abs(path.front().y-path.back().y)<.81f)continue;
  auto grade=[](vec3 p){return abs(db.ground(p)-p.y);};
  if((f.flags&32)&&(!(f.flags&16)||grade(path.back())<grade(path.front())))std::reverse(path.begin(),path.end());
  if(grade(path.front())>1.1f)continue;
  count++;tubes+=underground(f);
  prepare(path.front());Walker w;
  auto toe=city.surfacePoint(path.front()),d=unit(horiz(path[1]-toe));
  auto start=city.surfacePoint(toe-d*.91f);
  // A straight extension of a turning flight can be inside an unrelated
  // wall. Report these starts separately from pavement-to-deck walks.
  bool inside=w.insideBuilding(city,start);
  if(inside){start=toe;fromToe++;}
  w.place(start,yawOf(d));
  auto towards=[&](vec3 goal)->const char*{
   vec3 a=w.p;int n=max(1,int(ceil(dist(a,goal)/.113f)));
   for(int i=1;i<=n;i++){
    auto q=mix(a,goal,float(i)/n);prepare(q);samples++;
    if(!w.move(city,horiz(q-w.p)))return "blocked";
    if(abs(w.p.y-q.y)>1.46f)return "grade";
   }
   return nullptr;
  };
  const char*issue=nullptr;
  for(auto q:path)if((issue=towards(q)))break;
  if(!issue&&(w.mode!=(underground(f)?-2:-3)||abs(w.p.y-path.back().y)>.72f))issue="landing";
  const char*reverse="untried";
  if(!issue){
   forward++;street+=!inside;reverse=nullptr;
   for(size_t j=path.size()-1;j>0;j--)if((reverse=towards(path[j-1])))break;
   if(!reverse&&!inside)reverse=towards(start);
   if(!reverse&&(abs(w.p.y-start.y)>.48f||(!inside&&w.mode!=-1)))reverse="landing";
   if(!reverse){back++;full+=!inside;}
  }
  if(file)out<<f.id<<'\t'<<int(f.sub)<<'\t'<<f.flags<<'\t'<<(inside?"toe":"street")
   <<'\t'<<(issue?issue:"ok")<<'\t'<<(reverse?reverse:"ok")<<'\t'<<w.p.x<<'\t'<<w.p.y<<'\t'<<w.p.z<<'\t'<<w.mode<<'\n';
  // Keep the original survey result above. Where the source elevation
  // no longer matches a raised crossing, also walk its built centreline.
  if(issue&&!underground(f)&&(string(issue)=="grade"||string(issue)=="landing")){
   auto fitted=path;auto&net=walkway::network();
   for(auto&p:fitted){
    walkway::railAccess(p);
    float best=.04f;
    for(auto j:net.near(key(p)))if(net.strips[j].id==f.id){
     auto&s=net.strips[j];
     for(auto q:{s.a,s.b})if(float d=dist(q,p);d<best){best=d;p.y=q.y;}
    }
   }
   int originalSamples=samples;replayed++;
   prepare(fitted.front());
   auto p=city.surfacePoint(fitted.front()),axis=unit(horiz(fitted[1]-p));
   auto origin=city.surfacePoint(p-axis*.91f);
   bool atFoot=w.insideBuilding(city,origin);
   if(atFoot)origin=p;
   w.place(origin,yawOf(axis));
   bool ok=true;
   for(auto q:fitted)if(towards(q)){ok=false;break;}
   if(w.mode!=-3||abs(w.p.y-fitted.back().y)>.72f)ok=false;
   for(size_t j=fitted.size()-1;ok&&j>0;j--)if(towards(fitted[j-1]))ok=false;
   if(ok&&!atFoot&&(towards(origin)||w.mode!=-1))ok=false;
   if(ok&&abs(w.p.y-origin.y)<=.48f)refitted++;
   samples=originalSamples;
  }
 }
 if(file){out.flush();require(out.good(),"incomplete survey report");}
 require(count>0&&samples>0,"empty walkway survey");
 std::cout<<count<<" surveyed flights and ramps, "<<tubes<<" subway approaches, "<<samples<<" moves\n"
          <<forward<<" reached the far landing, "<<back<<" returned to their starting level\n"
          <<count-fromToe<<" pavement starts, "<<street<<" reached the landing, "<<full<<" complete pavement round trips\n"
          <<fromToe<<" stair-foot starts, "<<forward-street<<" reached the landing, "<<back-full<<" returned to the foot\n"
          <<refitted<<" of "<<replayed<<" grade or landing mismatches completed a separate round trip on the fitted path\n";
}

}
int main(int argc,char**argv){
 db.init();surface::load();City city;
 if(argc>=2&&string(argv[1])=="--survey"){
  survey(city,argc>=3?argv[2]:nullptr);return 0;
 }
 std::cerr<<std::fixed<<std::setprecision(3);
 crossing(city);foldedRoutes(city);lowReturns(city);
 load(city,{-538,11,3876});route(city,250011887);route(city,250012063);
 load(city,{-213,13,4385});route(city,250016821);
 load(city,{744,4,4281});route(city,280004879);
 load(city,{-1039,22,3964});route(city,250012830,false);
 fence(city);spur(city);podium(city);roof(city);
 load(city,{-23241,12,3203});route(city,110006382,false);route(city,110008035,false);
 load(city,{3784,8,-7066});route(city,150012835);
 station(city,"KOB","B");station(city,"HUH","D1");station(city,"MKK","D");station(city,"TKO","B2");
 require(internalRails(city,*city.stations.front())>0,"missing interior rail checks");
 if(argc==2&&string(argv[1])=="--all")allApproaches();
 std::cout<<walks<<" walks, "<<samples<<" movement samples, "<<probes<<" deck and flight probes\n";
}
