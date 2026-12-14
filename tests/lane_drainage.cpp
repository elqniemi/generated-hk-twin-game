#include "pedestrian_tiles.hpp"

namespace {
void require(bool ok,const string&what){if(!ok)throw std::runtime_error(what);}
using namespace streets;

// A sloping lane, an island cut out of its middle, a high kerb and a
// separate cycle track. A point on the edge tests both support planes.
void clipping(){
 Map map;map.origin=corner({3,0});
 auto point=[&](float x,float z){return map.origin+vec3(x,0,z);};
 auto patch=[&](int type,float x,float end){
  Shape f{Land,type,{point(x,4),point(end,4),point(end,18),point(x,18)},{4}};
  if(type==10){
   f.p.insert(f.p.end(),{point(4,9),point(4,11),point(5,11),point(5,9)});
   f.ends.push_back(8);f.finish=2;
  }
  map.fill(f);map.paths.push_back(f);
 };
 patch(10,3,6);patch(3,6,9);patch(8,9,12);patch(1,12,15);
 for(float x:{4.5f,10.5f,13.5f}){
  map.paths.push_back({Channel,1,{point(x,4.5f),point(x,17.5f)},{}});
  map.counts[Channel]++;
 }
 map.marks.push_back({point(6,7),Drain,0});
 map.marks.push_back({point(13.5f,6),Drain,1});
 map.counts[Drain]=2;
 Groups roads,fixtures,nearby;
 Build render(map,roads,fixtures,nearby,2);
 // One occupied wall masks two metres of channel. A podium
 // with its underside several metres above the lane masks none.
 vector<scenery::Building> walls;
 auto block=db.blocks.load({3,0}).front();
 for(int i=0;i<2;i++){
  float z=i?13.f:6.f;
  block.p={point(4,z),point(5,z),point(5,z+2),point(4,z+2)};
  block.a=db.ground(point(4.5f,z))+(i?5.f:-1.f);block.b=block.a+21;
  walls.emplace_back(block);
 }
 Drainage water(render,{},nearby,{},&walls);
 for(auto&f:map.paths)if(f.layer==Land)render.patch(f,&water);
 float run=0,cycle=0,gully=0,cover=0;
 for(auto&group:nearby.parts){
  auto&m=group.second.m;
  for(size_t i=0;i<m.idx.size();i+=3){
   auto&a=m.v.at(m.idx[i]);auto b=m.v.at(m.idx[i+1]).pos,c=m.v.at(m.idx[i+2]).pos;
   auto p=(a.pos+b+c)/3.f-map.origin;
   float area=abs(Drainage::area(flat(b-a.pos),flat(c-a.pos)))*.5f;
   require(area>0&&std::isfinite(area),"degenerate iron triangle");
   float lift;
   if(a.emit==0){run+=area;lift=top(10)+.004f;require(p.x<6&&(p.z<6||p.z>8)&&(p.z<9||p.z>11),"channel over road or hole");}
   else if(a.emit==-2){cycle+=area;lift=top(8)+.004f;require(p.x>9&&p.x<12,"cycle grating misplaced");}
   else if(a.emit==-3){cover+=area;lift=roadway+.0095f;}
   else{gully+=area;lift=top(p.x<6?10:3)+.008f;}
   for(auto q:{a.pos,b,c,(a.pos+b+c)/3.f})
    require(abs(q.y-db.ground(q)-lift)<.0006f,"iron crosses a kerb, floats or clips through the grade");
  }
 }
 require(abs(run-9*2*Drainage::channelHalf)<.001f&&abs(cycle-13*2*Drainage::channelHalf)<.001f,"incomplete channel");
 require(abs(gully-.54f*.614f)<.001f&&abs(cover-.694f*.694f)<.001f,"incomplete utility cover");
}

// Use a separate double-precision separating axis test on the final
// uploaded triangle positions. This also catches errors in the clipper.
template<size_t M,size_t N>
bool separate(const array<vec2,M>&shape,const array<vec2,N>&other){
 for(size_t i=0;i<M;i++){
  auto a=shape[i],b=shape[(i+1)%M];
  auto side=[&](vec2 p){return (double(b.x)-a.x)*(double(p.y)-a.y)-(double(b.y)-a.y)*(double(p.x)-a.x);};
  double sign=side(shape[(i+2)%M]);
  if(std::none_of(other.begin(),other.end(),[&](vec2 p){return sign*side(p)>0;}))return true;
 }
 return false;
}
bool clear(const Drainage::Plate&plate,vec2 a,vec2 b,vec2 c){
 array<vec2,3> triangle{a,b,c};
 return separate(plate.rim,triangle)||separate(triangle,plate.rim);
}

// Two surveyed gullies in the photographed yellow line at D'Aguilar
// Street. Test the actual triangles, including a stroke with no vertex
// near the cover. The line must resume promptly beyond each frame.
void markings(Key k,const vector<vec3>&targets,bool adjacent=false){
 Map map;map.load(k);
 Groups roads,fixtures,nearby;
 Build render(map,roads,fixtures,nearby,2);
 auto ways=highways::load(k);
 Drainage iron(render,ways,nearby,{});
 for(auto&f:map.paths)if(f.layer==PaintLine||f.layer==YellowBox)render.line(f,iron);
 for(auto p:targets){
  auto plate=std::find_if(iron.plates.begin(),iron.plates.end(),[&](auto&f){
   return f.kind==-1&&f.paintOnly==adjacent&&length(f.origin-flat(p))<.015f;
  });
  require(plate!=iron.plates.end(),"missing surveyed gully at "+to_string(p.x)+" "+to_string(p.z));
  float nearest=1e6f;
  for(auto&group:roads.parts){
   auto&m=group.second.m;
   for(size_t i=0;i<m.idx.size();i+=3){
    auto&v=m.v[m.idx[i]];if(v.color!=yellow.pack())continue;
    auto a=v.pos,b=m.v[m.idx[i+1]].pos,c=m.v[m.idx[i+2]].pos;
    require(clear(*plate,flat(a),flat(b),flat(c)),"yellow line over a gully");
    for(auto q:{foot(p,a,b),foot(p,b,c),foot(p,c,a)})nearest=min(nearest,dist(p,q));
   }
  }
  require(nearest>.263f&&nearest<.46f,"incorrect safety margin beside a gully");
 }
}

struct Lane {
 string district;
 vec3 a,b;
 int finish=2;
};
void exercise(City&city,Lane lane){
 auto a=lane.a,b=lane.b;
 city.tiles.clear();pedestrianTiles(city,a);pedestrianTiles(city,b);
 int channels=0,panels=0,poles=0,collars=0,seams=0;
 float phase=0;
 for(auto&entry:city.tiles){
  Key k=entry.first;
  if(k!=key(a)&&k!=key(b))continue;
  auto&t=*entry.second;
  t.survey=Map();t.survey.load(k);
  t.roads=highways::load(k);t.bank.filter(t.roads);
  Groups roads,fixtures,nearby;
  Build{t.survey,roads,fixtures,nearby,2}.create(t.roads,&t.posts.items,&t.shopLimits);
  bearings::survey().collision(k,[&](vec3 a,vec3 b,float radius,float height){
   t.shopLimits.push_back({a,b,radius,height});
  });
  t.footway.build(t.posts.items,t.shopLimits);
  auto near=[&](vec3 p){return dist(foot(p,a,b),p)<3.f;};
  for(auto&f:t.survey.paths)if(f.layer==Land&&f.type==10&&f.finish==lane.finish){
   for(auto p:f.p)if(near(p)){panels++;break;}
  }
  if(lane.district=="Mong Kok"&&k==Key(3,0)){
   // The two surveys overlap at the base of Yau Shing Commercial
   // Centre. A real occupied block must leave no visible slots inside.
   auto wall=std::find_if(t.buildings.begin(),t.buildings.end(),[](auto&f){return f.id==1108246364U;});
   require(wall!=t.buildings.end(),"missing Yau Shing facade");
   for(auto&group:nearby.parts){
    auto&m=group.second.m;
    for(size_t i=0;i<m.idx.size();i+=3){
     auto&v=m.v[m.idx[i]];if((v.color>>24)!=DRAIN_IRON)continue;
     auto mid=(v.pos+m.v[m.idx[i+1]].pos+m.v[m.idx[i+2]].pos)/3.f;
     if(!insidePoly(wall->p,mid))continue;
     float gap=1e6f;auto prev=wall->p.back();
     for(auto q:wall->p){gap=min(gap,dist(foot(mid,prev,q),mid));prev=q;}
     require(gap<.001f,"exposed channel inside the block");
    }
   }
  }
  int rim=0;float low=1e6f,high=-1e6f;
  for(auto&group:nearby.parts)for(auto&v:group.second.m.v)if((v.color>>24)==DRAIN_IRON&&near(v.pos)){
   require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y),"non-finite ironwork UV");
   if(v.emit==0){
    channels++;
    // PP1520129I crosses the z=0 tile edge on a shallow diagonal.
    if(lane.district=="Mong Kok"&&abs(v.pos.z)<.001f&&abs(v.pos.x-535.88f)<.24f){
     float s=v.uv.y-(v.pos.x-535.88f)*.186f;
     if(!seams&&!rim)phase=s;
     require(abs(std::remainder(s-phase,.5f))<.027f,"channel module phase jumped at seam");
     low=min(low,v.pos.x);high=max(high,v.pos.x);rim++;
    }
    require(abs(v.uv.x)<=Drainage::channelHalf+.001f,"off-axis slot");
   }
   if(v.emit==-4&&dist(v.pos,{-211.94f,0,-1332.44f})<.38f)collars++;
  }
  if(rim){
   require(high-low>.42f,"gap in channel bedding at tile edge");
   seams++;
  }
  for(auto&p:t.posts.items)if(p.kind==Lamp&&p.name=="AF3549"){
   require(!LaneClearance::blocksTraffic(p.p,.14f,6.3f),"lamp intersects traffic");
   require(dist(p.p,{-211.94f,0,-1332.44f})<.015f,"moved measured lamp");
   poles++;
  }
 }
 std::cout<<lane.district<<" "<<channels<<" channel vertices, "<<panels<<" lane patches\n";
 require(channels>24&&panels,lane.district+" missing measured lane surface");
 if(lane.district=="Mong Kok")require(seams==2,"missing channel at tile edge");
 if(lane.district=="Sham Shui Po")require(poles==1&&collars>0,"channel slots through AF3549");
 for(int direction=0;direction<2;direction++){
  Walker w;w.place(city.surfacePoint(a),yawOf(b-a));
  int n=int(ceil(dist(a,b)/.061f));
  for(int i=1;i<=n;++i){
   auto q=mix(a,b,float(i)/n);auto p=w.p;
   bool ok=w.move(city,horiz(q-w.p));
   require(ok&&dist(q,w.p)<.026f&&abs(w.p.y-p.y)<.16f,
           lane.district+" interrupted at "+to_string(p.x)+" "+to_string(p.z));
  }
  std::swap(a,b);
 }
}

// Sweep the public survey on demand. A tile owns its point covers
// even when their bedding extends into the neighbouring polygon.
void allTiles(){
 // Build an independent list from each real owner, including all
 // neighbours regardless of which stencils the renderer requested.
 std::map<Key,vector<Drainage::Plate>> frames;
 std::map<Key,vector<array<vec2,3>>> strokes;
 size_t tiles=0,castings=0,painted=0;
 for(auto&entry:survey().index){
  Key k=entry.first;
  Map map;map.load(k);
  if(!map.counts[Channel]&&!map.counts[Drain]&&!map.counts[PaintLine]&&
     !map.counts[YellowBox]&&!map.counts[Crossing]&&!map.counts[Arrow])continue;
  ++tiles;
  Groups roads,fixtures,close;
  Build layout(map,roads,fixtures,close,2);
  auto ways=highways::load(k);
  vector<Post> posts;
  layout.reserveApproaches();layout.posts(ways,posts);
  Drainage water(layout,ways,close,posts,&scenery::local(map.origin).mass);
  for(auto&f:water.plates)if(!f.paintOnly&&(f.kind==-1||f.kind==-3)){
   auto a=key(xyz(f.origin-4.f)),b=key(xyz(f.origin+4.f));
   for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++)
    if(Key{x,z}!=k)frames[{x,z}].push_back(f);
  }
  for(auto&f:map.paths){
   if(f.layer==Land){
    auto idx=streetTriangles(f.p,f.ends);
    for(size_t i=0;i<idx.size();i+=3)water.overlay(f.p[idx[i]],f.p[idx[i+1]],f.p[idx[i+2]],f.type);
   }
   if(f.layer==PaintLine||f.layer==YellowBox)layout.line(f,water);
   if(f.layer==Crossing)layout.patch(f,&water);
  }
  for(auto&m:map.marks)if(m.layer==Arrow)layout.symbol(m,water);
  for(auto&group:close.parts){
   auto&m=group.second.m;
   for(size_t i=0;i<m.idx.size();i+=3){
    auto a=m.v.at(m.idx[i]).pos,b=m.v.at(m.idx[i+1]).pos,c=m.v.at(m.idx[i+2]).pos;
    if(abs(Drainage::area(flat(b-a),flat(c-a)))<=1.e-8f)throw std::runtime_error("collapsed drainage triangle");
    ++castings;
   }
   for(auto&v:m.v){
    float above=v.pos.y-db.ground(v.pos);
    if(!(above>=-.0005f&&above<.3f&&(v.color>>24)==DRAIN_IRON&&abs(v.uv.x)<.352f&&std::isfinite(v.uv.y)))
     throw std::runtime_error("invalid cover at "+to_string(v.pos.x)+" "+to_string(v.pos.z));
   }
  }
  for(auto&group:roads.parts){
   auto&m=group.second.m;
   for(size_t i=0;i<m.idx.size();i+=3){
    auto&v=m.v[m.idx[i]];if((v.color>>24)!=52)continue;
    ++painted;
    auto a=flat(v.pos),b=flat(m.v[m.idx[i+1]].pos),c=flat(m.v[m.idx[i+2]].pos);
    auto lo=min(a,min(b,c)),hi=max(a,max(b,c));
    auto u=lo-water.origin,w=hi-water.origin;
    if(min(u.x,u.y)<.6f||max(w.x,w.y)>T-.6f)strokes[k].push_back({a,b,c});
    ++water.serial;
    water.visit(lo,hi,[&](const Drainage::Bin&bin){
     for(int j:bin.plates){
      auto&f=water.plates[j];
      if(f.tested==water.serial||(f.kind!=-1&&f.kind!=-3))continue;
      f.tested=water.serial;
      if(f.hi.x<=lo.x||f.hi.y<=lo.y||f.lo.x>=hi.x||f.lo.y>=hi.y)continue;
      if(!clear(f,a,b,c))throw std::runtime_error("paint on iron at "+to_string(f.origin.x)+" "+to_string(f.origin.y));
     }
    });
   }
  }
 }
 size_t borders=0;
 for(auto&item:strokes)for(auto&f:frames[item.first])for(auto&abc:item.second){
  auto a=abc[0],b=abc[1],c=abc[2];
  auto lo=min(a,min(b,c)),hi=max(a,max(b,c));
  if(f.hi.x<=lo.x||f.hi.y<=lo.y||f.lo.x>=hi.x||f.lo.y>=hi.y)continue;
  ++borders;
  if(!clear(f,a,b,c))throw std::runtime_error("paint across tile edge at "+to_string(f.origin.x)+" "+to_string(f.origin.y));
 }
 require(borders>500,"insufficient cross-tile frame coverage");
 std::cout<<tiles<<" tiles, "<<borders<<" cross-tile checks, "<<castings<<" ironwork and "<<painted<<" marking triangles\n";
}
}
int main(int argc,char**argv){
 db.init();clipping();
 markings({-6,26},{{-906.2f,0,4173.6f},{-906.98f,0,4174.26f}});
 // The line beside Sham Shui Po's tile edge is painted from the
 // west. The gully at its end belongs to the tile to the east.
 markings({-3,-9},{{-320.f,0,-1357.24f}},true);
 City city;city.rail.load();
 exercise(city,{"Mong Kok",{536.24f,0,-5.67f},{548.2f,0,58.11f}});
 exercise(city,{"Mong Kok east",{592.15f,0,-16.3f},{604.46f,0,47.32f}});
 exercise(city,{"Central",{-892.27f,0,4214.04f},{-886.79f,0,4221.72f}});
 exercise(city,{"Tsim Sha Tsui",{697.93f,0,2562.65f},{729.99f,0,2558.37f},4});
 exercise(city,{"Tsim Sha Tsui east",{866.83f,0,2473.05f},{887.82f,0,2471.59f}});
 exercise(city,{"Sham Shui Po",{-216.22f,0,-1335.26f},{-195.55f,0,-1317.18f}});
 if(argc>1&&string(argv[1])=="--all")allTiles();
}
