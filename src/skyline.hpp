#pragma once
#include "metro.hpp"
#include "skyline_wheel.hpp"
#include "skyline_sectors.hpp"
#include "skyline_detail.hpp"
#include "skyline_central.hpp"
#include "skyline_piers.hpp"
#include "skyline_arcade_shops.hpp"
#include "ferry_piers.hpp"
#include "skyline_harbour.hpp"
#include "skyline_sites.hpp"
#include "skyline_lights.hpp"
#include "skyline_media.hpp"
#include "facade_districts.hpp"
#include "ozone_plan.hpp"

// A photographic shell can end on the roof of another part, or on a pier
// deck. The survey coordinates stay unchanged. These few lower courses and
// pilings use the matching footprint in blocks.hk.
struct Landmark {
 int layer=-1,lod=-1,skin=-1;
 bool close=false;
 u32 building=0;
 // RGB is unused on photographic material 44. Carry constant per-model
 // window registration there instead of allocating more vertex streams.
 float storey=3.85f,grade=0.f,cornice=0.f;
 string name;
 vec3 lo{},hi{};
 vector<Feature> supports;
 GLuint texture=0;
 GPU mesh;

 void releaseSkin(){
  if(texture){glDeleteTextures(1,&texture);texture=0;}
  skin=-1;
 }
 void release(){
  releaseSkin();mesh.release();mesh.packets=PacketList();lod=-1;
 }
 ~Landmark(){release();}

 void foundation(Mesh&m,int level)const{
  for(const auto&f:supports){
   bool pier=f.sub==1;
   float deck=pier?f.b-.76f:f.a;
   if(pier)m.polygon(f.p,{},layer==24?Paint(0xbdb9ad,STONE):Paint(0x887f73,SLAB));
   bool masked=pier&&landmark_detail::Piers::central(layer);
   if(masked)landmark_detail::Piers::apron(m,f,layer,level);
   vec3 a=f.p.back();
   for(auto b:f.p){
    float len=dist(a,b);
    if(len<.02f){a=b;continue;}
    vec3 r=unit(b-a);
    m.quad(at(a,deck),at(b,deck),b,a,{pier?0x696b66u:0x817e78u,CONCRETE},{0,0},{len*.29f,(f.b-deck)*.29f});
    if(pier&&!masked){
     // The ring is CCW in (east,south). Columns are set inside its edge.
     vec3 inward=out(r);
     int count=max(1,int(round(len/6.f)));
     for(int i=0;i<count;i++){
      vec3 p=mix(a,b,(i+.5f)/count)+inward*.74f;
      if(level){
       m.box(at(p,(deck+f.a)*.5f),r,1.04f,deck-f.a,1.02f,{0x5a5a55,CONCRETE});
       m.box(at(p-inward*.73f,deck-.69f),r,.43f,2.24f,.45f,0x303335);
      }else{
       vec3 u=p-r*.57f,v=p+r*.57f;
       m.quad(at(u,f.a),at(v,f.a),at(v,deck),at(u,deck),0x454947);
      }
     }
    }
    a=b;
   }
  }
 }

 bool surveyed()const{return layer<landmark_detail::Site::firstLayer;}
 Mesh geometry(const Pack&models,int level,bool onFoot=false)const{
  if(!surveyed())return landmark_detail::Site::build(supports.at(0),level);
  string raw=models.decode({layer,0});Reader read(raw);
  u32 nv=read.get<u32>(),near=read.get<u32>(),far=read.get<u32>();
  if(!nv||nv>65535||!near||!far||raw.size()!=12+size_t(nv)*20+(size_t(near)+far)*6)
   throw std::runtime_error("Invalid landmark "+name);
  vector<vec3> pos(nv);vector<vec2> tex(nv);
  read.bytes(pos.data(),pos.size()*12);read.bytes(tex.data(),tex.size()*8);
  if(!level)read.cur+=size_t(near)*6;
  u32 count=level?near:far;
  Mesh geo;
  geo.idx.reserve(count*3);geo.v.reserve(min(count*3,nv));
  // Share vertices only across faces with the same normal. This keeps the
  // facets of a crown sharp while avoiding a copy per triangle on a wall.
  // Negative emission is a hint to the photographic shader. An occupied
  // window pattern on the clock dial or across a dome is inappropriate.
  float wash=0;
  switch(layer){
   case 9:wash=-.94f;break;
   case 10:case 15:case 21:case 36:case 37:case 68:case 69:wash=-.34f;break;
   case 24:case 27:case 28:case 31:case 32:case 38:case 39:
   case 56:case 57:case 58:case 59:case 60:case 61:case 62:
   case 63:case 64:case 109:case 136:case 137:wash=-.17f;break;
  }
  vector<u32> last(nv,~0u);
  vec3 registerRGB=vec3(float(layer+1),round((storey-2.6f)*100.f),clamp(round(grade*2.f),0.f,255.f))/255.f;
  Paint skin(registerRGB,44,wash<0?wash:max(.02f,cornice));
  for(u32 i=0;i<count;i++){
   array<u16,3> pt;read.bytes(pt.data(),6);
   if(pt[0]>=nv||pt[1]>=nv||pt[2]>=nv)throw std::runtime_error("Invalid triangle "+name);
   vec3 a=pos[pt[0]],b=pos[pt[1]],c=pos[pt[2]];
   vec3 n=unit(cross(b-a,c-a),Y);
   // The clock dome is the only closed part above the open concourse.
   // Keep its surveyed vertex heights and replace the conflicting shell.
   if(layer==62&&min(a.y,min(b.y,c.y))<27.9f)continue;
   if(layer==24&&ferry::clipPierWall<fitout::Passage>(geo,a,b,c,tex[pt[0]],tex[pt[1]],tex[pt[2]],n,skin))continue;
   if(layer==69&&onFoot&&abs(n.y)<.012f&&landmark_detail::courtFace(geo,a,b,c))continue;
   if(layer==147&&onFoot&&level&&abs(n.y)<.012f){
    landmark_detail::clubFoot(geo,a,b,tex[pt[0]],tex[pt[1]]);
    landmark_detail::clubFoot(geo,b,c,tex[pt[1]],tex[pt[2]]);
    landmark_detail::clubFoot(geo,c,a,tex[pt[2]],tex[pt[0]]);
   }
   // Reuse the crest, skylights, vents and pitched planes of both ferry
   // roofs. Their survey atlas is too small to resolve the roof finish.
   if(layer==61||layer==63){
    if(layer==61&&abs(n.y)<.05f)continue;
    if(abs(n.y)>.05f&&min(a.y,min(b.y,c.y))>15.18f){
     if(n.y<0)std::swap(a,b);
     geo.tri(a,b,c,abs(n.y)>.999f?Paint(0xd2cbb8,PLAIN):Paint(0x51786c,METAL));continue;
    }
   }
   if(layer==28&&abs(n.y)<.01f){
    // Each vertical panel has exactly one top and one bottom triangle.
    if(a.y>20&&b.y>20)landmark_detail::culturalWall(geo,a,b,n,level,onFoot);
    if(b.y>20&&c.y>20)landmark_detail::culturalWall(geo,b,c,n,level,onFoot);
    if(c.y>20&&a.y>20)landmark_detail::culturalWall(geo,c,a,n,level,onFoot);
    continue;
   }
   u32 normal=packSnorm4x8(vec4(n,0));
   for(auto j:pt){
    auto&slot=last[j];
    if(slot==~0u||geo.v[slot].normal!=normal){
     slot=u32(geo.v.size());geo.vertex(pos[j],n,tex[j],skin);
    }
    geo.idx.push_back(slot);
   }
  }
  if(layer==3){
   // LandsD's photo mesh stops at the broad mast. The documented 374 m
   // tip stands above this tier, measured from the surveyed 4.5 m grade.
   auto tip=landmark_detail::plazaMast;
   geo.tube(at(tip,353.5f),tip,.57f,.17f,{0xb7b9ba,METAL},6);
  }
  if(layer==10){
   landmark_detail::Harbour::flower(geo,onFoot);
   landmark_detail::Harbour::monument(geo,level);
  }
  landmark_detail::Harbour::quay(geo,layer,level);
  if(layer==28)landmark_detail::promenade(geo,level,onFoot);
  if(layer>=58&&layer<=63)landmark_detail::Piers::build(geo,layer,level);
  if(layer==62&&level)ferry::arcade::gallery(geo,onFoot);
  if(layer!=62)foundation(geo,level);
  if(layer==61||layer==63)landmark_detail::Piers::passages(geo,layer);
  return geo;
 }

 // The shadow collector also calls load() for off-screen buildings. A depth
 // pass needs only geometry. Decode the JPEG on the first visible frame.
 void load(const Pack&models,int level,bool onFoot=false){
  mesh.upload(geometry(models,level,onFoot));lod=level;close=onFoot;
 }
 void bind(){
  if(!surveyed())return;
  if(skin==lod){glBindTexture(GL_TEXTURE_2D,texture);return;}
  int w,h,n;
  const auto file="data/landmarks/"+to_string(layer)+"-"+to_string(lod)+".jpg";
  auto pixels=stbi_load(file.c_str(),&w,&h,&n,3);
  if(!pixels)throw std::runtime_error("Missing "+file);
  if(!texture)glGenTextures(1,&texture);
  glBindTexture(GL_TEXTURE_2D,texture);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,pixels);
  stbi_image_free(pixels);
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  skin=lod;
 }
 // Both the shadow collector and colour pass request the same mesh.
 // Otherwise the Ultra tier alternated between its full and distant
 // survey every frame as the player crossed the 420–546 m annulus.
 pair<int,bool> detail(vec3 focus,int quality)const{
  float d=distance(focus,clamp(focus,lo,hi));
  int level=d<sight::landmarkDetail(quality)?1:0;
  bool pedestrian=level&&quality&&((layer==28&&d<78)||
       ((layer==62||layer==69||layer==147)&&d<110)||
       (layer==10&&distance(focus,vec3(946,8,3844))<107));
  return {level,pedestrian};
 }
 void ensure(const Pack&models,vec3 focus,int quality){
  auto choice=detail(focus,quality);
  if(lod!=choice.first||close!=choice.second)load(models,choice.first,choice.second);
 }
 float range(int quality)const{
  if(!surveyed()){
   if(supports.front().sub==landmark_detail::Site::Planter)return 188;
   return quality==0?2350.f:quality==1?3850.f:quality==2?5260.f:6320.f;
  }
  vec3 span=hi-lo;
  float reach=950+span.y*(quality>=2?28:20)+max(span.x,span.z)*11;
  // Keep the bases beneath the tall towers visible from the opposite shore.
  switch(layer){
   case 52:case 70:case 78:case 83:case 85:case 89:case 90:
   case 96:case 102:case 135:case 145:reach=4850;break;
  }
  if(sight::master&&quality==3)reach*=1.6f;
  return min(quality==0?2850.f:sight::skylineRange(quality),max(1550.f,reach));
 }
};

struct Skyline {
 Pack models,sky;
 HarbourWheel wheel;
 harbour_media::Displays signs;
 landmark_detail::Clock clock,pierClock;
 map<int,landmark_detail::Lighting> accents;
 map<u32,Landmark> landmarks;
 struct Cell { Cluster geo;int detail=-1,local=-1; };
 map<Key,Cell> visible;
 skyline_sectors::Index sectors;
 map<Key,skyline_sectors::Batch> batches;
 bool initialized=false;
 void init(){
  if(initialized)return;
  sky.open("skyline");models.open("landmarks");
  skyline_sectors::partition(sectors,sky);
  for(auto&s:split(slurp("data/landmarks.txt"),'\n')){
   auto t=split(s,'\t');if(t.size()!=11)throw std::runtime_error("Invalid model table");
   auto id=u32(stoul(t[0]));auto&o=landmarks[id];
   if(o.layer>=0)throw std::runtime_error("Repeated model "+t[0]);
   o.building=id;o.layer=stoi(t[1]);o.name=t[2];
   o.lo={stof(t[5]),stof(t[6]),stof(t[7])};o.hi={stof(t[8]),stof(t[9]),stof(t[10])};
   o.grade=o.lo.y;o.cornice=o.hi.y;
   if(o.layer==3)o.hi.y=landmark_detail::plazaMast.y;
   if(o.layer==28){o.lo=min(o.lo,vec3(485,-.88f,2740));o.hi=max(o.hi,vec3(670,61,2897));}
   for(auto p:landmark_detail::Harbour::edge(o.layer)){
    o.lo=min(o.lo,p-vec3(11,.87f,11));o.hi=max(o.hi,p+vec3(11,6,11));
   }
   if(landmark_detail::Piers::central(o.layer)){
    o.lo-=vec3(9.5f,0,9.5f);o.hi+=vec3(9.5f,.28f,9.5f);
   }
   if(o.layer==62){
    o.hi.y=max(o.hi.y,ferry::arcade::mastTop);
    for(int i:{0,ferry::pier::Plaza::cols})for(int j:{0,ferry::pier::Plaza::rows}){
     auto p=ferry::pier::Plaza::site(i,j);
     o.lo=min(o.lo,p);o.hi=max(o.hi,p);
    }
   }
   o.supports=models.load({o.layer,1});
   for(auto&f:o.supports)for(auto p:f.p){
    o.lo=min(o.lo,at(p,f.a));o.hi=max(o.hi,p);
   }
  }
  std::ifstream profile("data/storeys.txt");
  u32 id;float base,top;int count,use;
  while(profile>>id>>base>>top>>count>>use){
   auto it=landmarks.find(id);if(it==landmarks.end()||!count)continue;
   auto&o=it->second;
   float pitch=(top-base)/count;
   if(pitch>2.62f&&pitch<5.12f){
    o.grade=base;o.cornice=top;o.storey=pitch;
   }else if(!use)o.storey=3.25f;
  }
  // Reconstructions share the same bounds, shadow pass and block exclusion.
  for(auto&f:models.load({-1,2})){
   if(f.k!=17||f.p.size()<3||has(f.id))throw std::runtime_error("Invalid landmark site");
   auto&o=landmarks[f.id];
   o.building=f.id;o.layer=landmark_detail::Site::firstLayer+f.sub;o.name=f.name;
   o.lo=vec3(1e6f);o.hi=-o.lo;
   for(auto p:f.p){
    float base=f.sub==landmark_detail::Site::Planter?db.ground(p)-.42f:f.a-3.6f;
    o.lo=min(o.lo,at(p,base));o.hi=max(o.hi,at(p,f.b));
   }
   o.lo-=vec3(1.7f,0,1.7f);o.hi+=vec3(1.7f,.15f,1.7f);
   o.supports.push_back(std::move(f));
  }
  initialized=true;
 }
 bool has(u32 id)const{return landmarks.find(id)!=landmarks.end();}

 static void block(Mesh&m,const Feature&f,int lod){
  float h=f.b-f.a;
  bool shore=f.flags&4096,podium=f.flags&8192;
  float cutoff=lod==2?6.f:lod==1?(shore?12.f:32.f):78.f;
  if(h<cutoff&&!podium&&!harbour_media::roofHost(f.id))return;
  auto roof=f.p;
  // A skyline ring stores edge deltas in Y. Street features passed by
  // interior views have road classes there instead. Neither is a height.
  for(auto&v:roof)v.y=0;
  vec3 center(0);float longest=0,area=0;vec3 axis=X;
  for(size_t j=0;j<roof.size();++j){
   auto p=roof[j],q=roof[(j+1)%roof.size()];
   auto a=p-roof[0],b=q-roof[0];
   center+=p;area+=a.x*b.z-b.x*a.z;
   if(dist(p,q)>longest){longest=dist(p,q);axis=unit(q-p);}
  }
  center/=float(roof.size());
  RNG rng(f.id);
  bool glass=townscape::curtainWall(f);
  auto finish=townscape::Finish(f);
  vec3 tint=finish.paint;
  // The skyline fragment path owns its emission. Carry actual occupancy
  // type here so sky-blue flats and bronze offices keep the right glazing.
  float occupancy=glass?1.f:-1.f;
  int storeys=f.flags&255;
  float pitch=storeys?h/storeys:0;
  bool valid=pitch>(glass?2.74f:2.46f)&&pitch<(glass?4.94f:4.14f);
  int floors=clamp(valid?storeys:int(round(h/(glass?3.75f:3.08f))),1,120);
  float bay=glass?finish.towerPitch():finish.residentialPitch(f.id);
  if(!glass)rng.next(); // preserve existing roof setback choices
  // A small recessed plant room gives a stepped profile within the
  // published height. Skip narrow and irregular sites without enough roof.
  float setback=0;
  if(lod&&h>73&&!harbour_media::roofHost(f.id)&&abs(area)>795&&longest>16&&roof.size()<=8&&rng.yes(.62f)){
   // Fit the inset within every edge half-plane. Even a narrow concave
   // building must never get a plant room hanging off the roof.
   float room=14;
   auto p=roof.back();
   for(auto q:roof){
    vec3 n=out(unit(q-p));
    room=min(room,dot(center-p,n)*(area>0?1.f:-1.f));p=q;
   }
   if(room>4.5f){
    setback=rng.range(2.7f,5.4f);
    vec3 r=axis*min(10.f,room*.74f),n=out(axis)*min(6.f,room*.45f);
    vec3 c=at(center,f.b);
    m.quad(c-r-n,c-r+n,c+r+n,c+r-n,{tint*.77f,45});
    auto a=c-r-n;
    for(auto b:{c-r+n,c+r+n,c+r-n,c-r-n}){
     m.quad(a-Y*setback,b-Y*setback,b,a,{tint*.68f,45,occupancy},{0,0},{max(2.f,round(dist(a,b)/bay)),1});
     a=b;
    }
   }
  }
  float top=f.b-setback,bottom=f.a-(podium||f.a<14?4.f:1.55f);
  for(auto&p:roof)p=at(p,top);
  m.polygon(roof,{},Paint(mix(tint,vec3(.49f),.65f),45));
  int source=-1;
  for(size_t j=0;j<roof.size();j++){
   auto p=roof[j],q=roof[(j+1)%roof.size()];
   float w=dist(p,q),bays=max(1.f,round(w/bay));
   vec3 c=tint;
   // Office circuits use the original green byte as a floor key. A
   // darkened end wall must not change its occupants in the far mesh.
   if(w<3.6f&&!glass)c*=.78f;
   source+=1+(f.k==15?int(f.p[j].y):0);
   u32 edge=hash32(f.id^hash32(u32(source)+174));
   vec2 address=glass?finish.towerAddress(edge):
                vec2(256+4*((edge>>8)%67),512*(1+int(finish.skin))+4*((edge>>16)%71));
   m.quad(at(q,bottom),at(p,bottom),p,q,{c,45,occupancy},address,
          address+vec2(min(bays,160.f),float(floors)));
  }
 }

 void bake(Cell&cell,Key key,int lod,int local=0){
  for(const auto&f:sky.load(key)){
   // Low podiums are omitted from level zero city shells at 420 m.
   if(f.b-f.a>=13&&(local&(1<<((f.flags>>8)&15))))continue;
   block(cell.geo.m,f,lod);
  }
  cell.geo.gpu.packets.kind=PacketList::Skyline;
  cell.detail=lod;cell.local=local;cell.geo.bake();
 }
 void reset(){
  visible.clear();batches.clear();
  signs.release();wheel.release();clock.release();pierClock.release();accents.clear();
  for(auto&entry:landmarks)entry.second.release();
 }
 // The 160 m block stream is snapped to a 4 m grid. Cull whole parent
 // tiles where the detailed shells cover them to avoid a second roof.
 static int covered(Key cell,vec3 eye,int quality){
  if(quality==0)return 0;
  float radius=quality>=2?797.f:529.f;
  if(dist(center(cell)*3.f,eye)>radius+230)return 0;
  int mask=0;
  for(int j=0;j<3;j++)for(int i=0;i<3;i++)
   if(dist(center({3*cell.first+i,3*cell.second+j}),eye)<radius)mask|=1<<(3*j+i);
  return mask;
 }

 // Cache only distant geometry in the depth panorama. An 80 m grid
 // corner is at most 56.57 m from the camera, so 192 m keeps every
 // part within 135 m of a walker in the live pass. The partition depends
 // solely on the panorama key, never the pose on a previous walk.
 enum class Pass { Full, Nearby, Background };
 static bool nearby(const Landmark&s,vec3 anchor){
  return dist(anchor,clamp(anchor,s.lo,s.hi))<192;
 }
 void drawNear(Renderer&r,vec3 anchor){draw(r,Pass::Nearby,anchor);}
 void drawFar(Renderer&r,vec3 anchor){draw(r,Pass::Background,anchor);}
 void draw(Renderer&r,Pass pass=Pass::Full,vec3 anchor=vec3(0)){
  const auto&cam=r.cam;
  auto eye=cam.eye;
  auto focus=round(eye/vec3(4,16,4))*vec3(4,16,4);
  // Realtime keeps a shorter horizon in low-visibility conditions.
  float limit=sight::skyLimit(r.quality,r.weather);
  float inner=r.quality==0?252:416;
  if(pass==Pass::Full||(pass==Pass::Nearby)==(dist(anchor,HarbourWheel::hub)<226))wheel.draw(r);
  glActiveTexture(GL_TEXTURE11);
  // Finish texture creation before the first draw. Switching between
  // mipmap generation and the world program for each building is costly
  // on a cold frame. Opaque shells then draw from front to back.
  vector<pair<float,Landmark*>> order;
  order.reserve(landmarks.size());
  for(auto&entry:landmarks){
   auto&s=entry.second;
   if(s.building==ozone::tower&&ozone::inside(eye))continue;
   if(pass!=Pass::Full&&(pass==Pass::Nearby)!=nearby(s,anchor))continue;
   float d=distance(clamp(eye,s.lo,s.hi),eye),range=s.range(r.quality);
   if(d>range+200){if(s.lod>=0)s.release();continue;}
   float retire=sight::landmarkDetail(r.quality)+76.f;
   if(d>retire&&s.lod==1)s.release();
   else if(d>retire&&s.skin==1)s.releaseSkin();
   if(d>=range||!cam.intersects(s.lo,s.hi))continue;
   s.ensure(models,focus,r.quality);
   if(s.surveyed()&&s.skin!=s.lod)s.bind();
   order.emplace_back(d,&s);
  }
  std::stable_sort(order.begin(),order.end(),[](auto&a,auto&b){return a.first<b.first;});
  for(auto&[d,part]:order){
   auto&s=*part;
   s.bind();
   r.draw(s.mesh);
   if(s.layer==9&&d<117&&r.quality)clock.draw(r);
   if(s.layer==62&&d<117&&r.quality)pierClock.draw(r,true);
   if(presets[r.weather].day<.55f&&landmark_detail::Lighting::supported(s.layer))
    accents[s.layer].draw(r,s.layer);
  }
  if(pass!=Pass::Background)signs.draw(r);
  if(pass==Pass::Nearby)return;
  using namespace skyline_sectors;
  // Retain a small overlap so a single step back across a cell boundary
  // never triggers a full decode. A teleport releases both representations.
  for(auto it=visible.begin();it!=visible.end();){
   if(dist(center(it->first)*3.f,eye)>min(limit+590,4600.f))it=visible.erase(it);else ++it;
  }
  for(auto it=batches.begin();it!=batches.end();){
   float d=dist(midpoint(it->first),eye);
   if(d>limit+1100||d<3260)it=batches.erase(it);else ++it;
  }
  r.world.set("inner",inner);
  // A few piers span multiple cells. These bounds cover the complete
  // source atlas, including its longest overhang (checked by view_distance).
  constexpr vec3 low(1115,80,1115),high(1115,1080,1115);
  for(auto&[sector,cells]:sectors){
   vec3 mid=midpoint(sector);
   if(dist(mid,eye)>limit+680||!cam.intersects(mid-low,mid+high))continue;
   if(remote(sector,focus)){
    auto [slot,cold]=batches.try_emplace(sector);
    if(cold){
     Mesh mesh;
     for(auto k:cells)for(auto&f:sky.load(k))block(mesh,f,0);
     slot->second.upload(mesh,mid);
    }
    continue;
   }
   for(auto k:cells){
    vec3 p=center(k)*3.f;
    float distance=dist(p,cam.eye);
    if(distance>limit||distance<inner-360)continue;
    if(!cam.intersects(p-vec3(632,80,632),p+vec3(632,1080,632)))continue;
    int mask=covered(k,focus,r.quality);
    if(mask==511&&distance<162)continue;
    auto&slot=visible[k];
    int lod=distance<(r.quality==0?805:r.quality==3?2020:1710)?2:distance<(r.quality==0?1350:2930)?1:0;
    if(slot.detail!=lod||slot.local!=mask)bake(slot,k,lod,mask);
    if(slot.geo.visible(cam,limit+456))r.draw(slot.geo.gpu);
   }
  }
  // Draw only one representation at the transition. Use a single state
  // change for the entire distant pass, after closer opaque geometry.
  glUniform1i(r.inst,0);
  for(auto&[sector,batch]:batches){
   if(remote(sector,focus)&&dist(midpoint(sector),eye)<=limit+680)batch.draw(r,limit);
  }
  r.global();
 }
} skyline;
