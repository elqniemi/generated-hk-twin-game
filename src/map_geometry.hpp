#pragma once
#include "highways.hpp"
#include "guidance.hpp"

// One projection for the map, rotating minimap and cursor. Coordinates in
// this file are HK1980 metres until the last step. The UI scales separately.
namespace chart {
struct Projection{
 vec2 focus,centre,lo,hi;
 float zoom,tilt;
 vec2 right,down;
 bool mini;
 Projection(vec2 focus,vec2 c,vec2 half,float zoom,float yaw=0,float tilt=0,bool small=false):
  focus(focus),centre(c),lo(c-half),hi(c+half),zoom(zoom),tilt(tilt),
  right(cos(yaw),sin(yaw)),down(-sin(yaw),cos(yaw)),mini(small){}
 vec2 operator()(vec2 q)const{
  auto v=q-focus;return centre+vec2(dot(v,right),dot(v,down)*(1.f-.26f*tilt))*zoom;
 }
 vec2 operator()(vec3 p)const{return (*this)(flat(p));}
 vec2 world(vec2 screen)const{
  auto d=(screen-centre)/zoom;return focus+d.x*right+d.y*down/(1.f-.26f*tilt);
 }
 bool inside(vec2 p,float d=0)const{return p.x>=lo.x-d&&p.y>=lo.y-d&&p.x<=hi.x+d&&p.y<=hi.y+d;}
 bool hits(vec2 a,vec2 b,float d=0)const{
  return max(a.x,b.x)>=lo.x-d&&min(a.x,b.x)<=hi.x+d&&max(a.y,b.y)>=lo.y-d&&min(a.y,b.y)<=hi.y+d;
 }
 pair<Key,Key> range(float tile,float pad=0)const{
  auto a=world(lo),b=world(hi),c=world({lo.x,hi.y}),d=world({hi.x,lo.y});
  auto low=floor((min(min(a,b),min(c,d))-pad)/tile),high=floor((max(max(a,b),max(c,d))+pad)/tile);
  return {{int(low.x),int(low.y)},{int(high.x),int(high.y)}};
 }
};
struct Outline{
 vector<vec2> ring;vector<u32> tris;
 vec2 lo,hi;
 float height;
 u32 id;
 u8 kind;
 int index;
 Outline(const Feature&f,int i,u8 style=0):height(f.b-f.a),id(f.id),kind(style),index(i){
  lo=hi=flat(f.p[0]);vector<vector<array<float,2>>> shape(1);
  for(auto p:f.p){
   auto v=flat(p);lo=min(lo,v);hi=max(hi,v);ring.push_back(v);
   shape[0].push_back({v.x,v.y});
  }
  tris=mapbox::earcut<u32>(shape);
 }
 void draw(Canvas&c,const Projection&view,bool highlight)const{
  float heightPx=kind==0?clamp(height*view.zoom*.34f,1.3f,57.f)*view.tilt:0;
  auto a=view(lo),b=view(hi);
  if(!view.hits(a,b,heightPx+4.f)&&!view.mini)return;
  if(view.mini&&!view.inside(view((lo+hi)*.5f),length(hi-lo)*view.zoom*.53f+1.f))return;
  u32 roofs=height>110?0x4c6877:height>60?0x425c6c:height>20?0x374f61:0x2d4556;
  if(kind)roofs=kind==2?0x0a2335:kind==3?0x6f674b:0x1b4e43;
  if(highlight)roofs=0xffcf5a;
  vec2 up(0,-heightPx);
  u32 base=u32(c.m.v.size());
  for(auto p:ring)c.m.vertex(vec3(view(p)+up,0),Z,{},Paint(roofs,UI,1));
  for(auto i:tris)c.m.idx.push_back(base+i);
  if(kind||view.mini)return;
  if(heightPx<.5f&&view.zoom<1.17f&&!highlight)return;
  u32 shade=highlight?amber:0x25394a;
  auto prev=view(ring.back());
  for(auto q:ring){
   auto now=view(q);
   if(view.hits(prev,now,heightPx+1)){
    if(heightPx>.5f&&now.x<prev.x)
     c.m.quad({now,0},{prev,0},{prev+up,0},{now+up,0},
      {highlight?0xc58528u:prev.y>now.y?0x263e52u:0x192f3fu,UI,1});
    c.line(prev+up,now+up,highlight?2.f:.87f,shade,.82f);
   }
   prev=now;
  }
 }
};
struct Stroke{vec2 a,b;float width;int kind;};
struct Tile{
 vector<Outline> parks,blocks;
 vector<Stroke> routes,paths;
 vector<Feature> roads;
 int touch=0;bool loaded=false,footpaths=false;
 void fill(Key key,bool detail){
  if(!loaded){
   loaded=true;
   roads=highways::load(key);
   auto bank=quays::cached(key);
   if(bank)for(auto&f:bank->segments)if(f.k==92)
    for(size_t j=1;j<f.p.size();j++)routes.push_back({flat(f.p[j-1]),flat(f.p[j]),f.a,7|32});
   for(auto&f:roads){
    if(f.k==5&&f.p.size()>=3)parks.emplace_back(f,-1,max(u8(1),f.sub));
    if(f.k!=2||f.sub>9||(f.flags&64)||(bank&&bank->suppresses(f)))continue;
    int type=f.sub|(f.flags&32?32:0)|(f.flags&16?16:0);
    auto plan=highways::plan(f);
    for(size_t j=1;j<f.p.size();j++){
     float width=f.a;
     if(plan)width+=.5f*(abs(plan->gain(j-1))+abs(plan->gain(j)));
     routes.push_back({flat(f.p[j-1]),flat(f.p[j]),width,type});
    }
   }
   auto source=db.blocks.load(key);
   if(bank)bank->fit(source);
   for(int i=0;i<int(source.size());i++)if(source[i].p.size()>2&&source[i].id!=highways::princeEdward)
    blocks.emplace_back(source[i],i);
  }
  if(detail&&!footpaths){
   footpaths=true;
   for(auto&f:db.paths.load(key)){
    if(f.flags&8||f.sub==14||f.sub==10)continue;
    if((f.flags&7)!=1&&f.sub!=2&&f.sub!=4&&f.sub!=12)continue;
    for(size_t i=1;i<f.p.size();i++)paths.push_back({flat(f.p[i-1]),flat(f.p[i]),f.a,f.sub});
   }
  }
 }
};
struct Geography{
 Pack reference;
 vector<Feature> names;
 vector<int> promenades;
 map<Key,vector<Stroke>> network;
 map<Key,Tile> tiles;
 int frame=0;
 void open(){
  if(!names.empty())return;
  reference.open("atlas");names=reference.load({1000,1000});
  for(int i=0;i<int(names.size());i++){
   auto&f=names[i];if(f.sub!=12)continue;
   auto bank=quays::cached(key(f.p.front()));if(!bank)continue;
   for(auto&walk:bank->segments)if(walk.k==90&&walk.id==f.id&&!walk.p.empty()){
    f.p.front()=walk.p.front();promenades.push_back(i);break;
   }
  }
 }
 // Outside stations the closest platform may be a kilometre inland
 // or across the harbour. Resolve an OSM place label at the centre of
 // this 20 m cell so the label does not depend on the arrival path.
 vec2 namedCell{1e8f};
 string locality;
 const string&area(vec3 pos){
  auto cell=floor(flat(pos)/20.f);
  if(cell==namedCell)return locality;
  open();namedCell=cell;locality.clear();
  vec2 p=cell*20.f+vec2(10);
  float best=1750;
  for(auto&f:names){
   if(f.sub<2||f.sub>8||f.p.empty())continue;
   float d=distance(flat(f.p.front()),p);
   if(f.sub==2)d+=88.f;
   if(f.sub==4)d=d*1.72f+182.f;
   if(f.sub==5)d=d*1.24f+94.f;
   if(f.sub>5){
    if(d>(f.sub==6?290.f:430.f))continue;
    d=d*1.38f+127.f;
   }
   if(d>=best)continue;
   string title=wayfinding::nameOf(f.name);
   if(title.empty())continue;
   auto i=f.name.find('|');
   if(i!=string::npos&&i>0&&f.name.substr(0,i)!=title)title+="   "+f.name.substr(0,i);
   best=d;locality=title;
  }
  return locality;
 }
 const vector<Stroke>&coarse(Key k){
  auto it=network.find(k);if(it!=network.end())return it->second;
  auto&out=network[k];
  auto data=reference.decode(k);Reader r(data);
  vec2 base(k.first*1024.f,k.second*1024.f);
  auto point=[&](){float a=r.get<int16_t>()*.125f,b=r.get<int16_t>()*.125f;return base+vec2(a,b);};
  while(r.more()){
   int kind=r.get<u8>();float width=.25f*r.get<u8>();int n=r.get<u16>();
   for(int i=0;i<n;i++)out.push_back({point(),point(),width,kind});
  }return out;
 }
 void relief(Canvas&c,const Projection&v){
  vec2 dim=c.w>0?vec2(c.w,c.h):vec2(1024,776);
  auto uv=[&](vec2 p){return (v.world(p)+vec2(35000,28000))/vec2(64000,48000);};
  c.m.rect(vec3(dim*.5f,0),X*dim.x,-Y*dim.y,{0xffffff,69,1},uv({0,0}),uv(dim));
 }
 void streets(Canvas&c,const Projection&v,bool walking,u32 chosen=0){
  ++frame;
  float zoom=v.zoom;
  bool detail=zoom>=.57f||v.mini;
  if(!v.mini){
   relief(c,v);
   if(zoom<.047f)return;
  }
  vector<Tile*> visible;
  vector<const vector<Stroke>*> lines;
  if(!detail){
   auto [a,b]=v.range(1024,300);open();
   for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++){
    if(reference.index.count({x,z}))lines.push_back(&coarse({x,z}));
   }
  }else{
   auto [a,b]=v.range(T,v.mini?54.f:118.f);
   for(int z=a.second;z<=b.second;z++)for(int x=a.first;x<=b.first;x++){
    auto&t=tiles[{x,z}];
    t.fill({x,z},walking&&(!v.mini||zoom>.6f)&&zoom>.76f);
    t.touch=frame;visible.push_back(&t);lines.push_back(&t.routes);
   }
   for(auto t:visible)for(auto&p:t->parks)p.draw(c,v,false);
   if(tiles.size()>320){
    for(auto it=tiles.begin();it!=tiles.end();){
     if(it->second.touch+3<frame)it=tiles.erase(it);else ++it;
    }
   }
  }
  struct Segment{vec2 a,b;float width;int kind;};
  vector<Segment> paint[3];
  int level=v.mini?7:zoom<.079f?2:zoom<.144f?4:zoom<.21f?5:zoom<.78f?6:9;
  for(auto rows:lines)for(auto&line:*rows){
   int type=line.kind&15;if(type>level)continue;
   auto a=v(line.a),b=v(line.b);if(!v.hits(a,b,24))continue;
   float w=clamp(line.width*zoom*.88f,(type<=3?1.86f:type<=5?1.18f:.79f),v.mini?15.f:93.f);
   paint[line.kind&32?2:type<=3?1:0].push_back({a,b,w,line.kind});
  }
  for(auto&layer:paint)for(int pass:{0,1})for(auto&line:layer){
   int type=line.kind&15;bool main=type<=3,over=line.kind&32;
   auto a=line.a,b=line.b;
   float w=line.width;
   if(!pass&&w<1.6f)continue;
   u32 shade=type<=2?0xa29775:main?0x718794:type<=5?0x50687b:type==6?0x3c5566:0x273b4a;
   if(over&&!main)shade=0x5d7c8f;
   if(v.mini)shade=main?0x8eabb6:type<=6?0x628397:0x365466;
   float width=pass?w:w+(v.mini?1.6f:over?3.f:1.75f);
   u32 color=pass?shade:0x081b28;
   c.line(a,b,width,color);
   if(width>2.65f){c.dot(a,width*.5f,color);c.dot(b,width*.5f,color);}
   if(v.mini||!pass||zoom<1.15f||type>6||distance(a,b)<35)continue;
   vec2 d=normalize(b-a);
   if(line.kind&16){
    auto q=(a+b)*.5f;
    if(v.inside(q)){
     vec2 n(-d.y,d.x);
     for(float side:{-1.f,1.f})c.line(q+d*3.f,q-d*2.35f+n*side*2.5f,1.3f,0xc3d3d4,.67f);
    }
   }else if(width>8){
    float span=distance(a,b);
    for(float i=0;i<span;i+=17.f)c.line(a+d*i,a+d*min(i+8,span),.93f,0xb7d0d5,.33f);
   }
  }
  if(detail){
   vector<const Outline*> blocks;
   for(auto t:visible)for(auto&p:t->blocks){
    if(!v.mini&&!v.hits(v(p.lo),v(p.hi),59))continue;
    blocks.push_back(&p);
   }
   if(v.tilt>.001f)std::stable_sort(blocks.begin(),blocks.end(),[](auto a,auto b){return a->hi.y<b->hi.y;});
   for(auto*p:blocks)p->draw(c,v,chosen&&p->id==chosen);
   if(walking&&zoom>.76f)for(auto t:visible)for(auto&e:t->paths){
    vec2 a=v(e.a),b=v(e.b);if(!v.hits(a,b,1))continue;
    bool stairs=e.kind==12||e.kind==8;
    bool bridge=e.kind==2||e.kind==4;
    float w=(stairs?2.45f:bridge?2.f:1.f)*(v.mini?.82f:1.f);
    u32 color=stairs?0xf9bd72:bridge?0x7cead1:0xa0becc;
    c.line(a,b,w,color,stairs||bridge?.9f:.35f);
    if(stairs&&distance(a,b)>12&&!v.mini){
     auto d=normalize(b-a),n=vec2(-d.y,d.x)*2.1f;
     for(float j=0;j<distance(a,b);j+=4.5f)c.line(a+d*j+n,a+d*j-n,1.f,color);
    }
   }
  }
 }
 string nearest(vec3 p)const{
  string title;float best=84;
  for(auto&[key,t]:tiles)if(t.touch==frame)for(auto&r:t.roads)if(r.k==2&&(r.sub<=7)&&!r.name.empty()&&!(r.flags&64)){
   for(size_t i=1;i<r.p.size();i++){
    float d=dist(foot(p,r.p[i-1],r.p[i]),p);
    if(d<best)best=d,title=wayfinding::nameOf(r.name);
   }
  }
  return title;
 }
};
inline void route(Canvas&c,const Projection&v,const Guidance&g,float time){
 if(!g.connected())return;
 auto&nodes=g.path.points;
 float w=v.mini?3.6f:clamp(4.5f+v.zoom,4.5f,7.f);
 for(int layer:{0,1,2}){
  vec2 a=v(g.projected);float phase=mod(time*14.f,38.f);
  for(size_t j=g.head+1;j<nodes.size();j++){
   vec2 b=v(nodes[j].p);
   float span=distance(a,b);
   if(v.hits(a,b,w+4.f)){
    if(layer<2){
     float d=layer?w:w+3.1f;u32 col=layer?0x50efd4:0x07252b;
     c.line(a,b,d,col);c.dot(a,d*.5f,col);c.dot(b,d*.5f,col);
    }else if(!v.mini&&span>.12f){
     auto dir=(b-a)/span;
     for(float i=phase;i<span;i+=38.f){
      vec2 p=a+dir*i,l=vec2(-dir.y,dir.x)*2.03f;
      if(!v.inside(p))continue;
      c.line(p-dir*2.1f+l,p+dir*1.14f,1.55f,0x0d625e);
      c.line(p-dir*2.1f-l,p+dir*1.14f,1.55f,0x0d625e);
     }
    }
   }
   phase=mod(phase-span,38.f);a=b;
  }
 }
}
}
