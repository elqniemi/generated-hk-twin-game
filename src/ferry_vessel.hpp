#pragma once
#include "citizens.hpp"
#ifdef HARBOUR_FILM_MASTER
#include "night_walker.hpp"
#endif
#include "ferry_cabin.hpp"
#include "ferry_sight.hpp"
#include "ferry_wake.hpp"

namespace ferry {
// Small immutable local meshes are shared by both departures on a line.
// Only the animated passengers and wake history need streamed vertices.
struct Vessels {
 const Crowd*crowd=nullptr;
 struct Model {GPU hull; vector<Light> lights;};
 struct Cache {array<Model,4> levels;array<GPU,4> banks;GPU gate,silhouettes;};
 // These meshes are always submitted in vessel coordinates. On a
 // software renderer the static world packet index would keep a second
 // CPU copy of the vertices and indices, unused for any local draw.
 static void cacheLocal(GPU&gpu,const Mesh&m){
  gpu.upload(m,PacketList::enabled?GL_DYNAMIC_DRAW:GL_STATIC_DRAW);
 }
 array<Cache,3> models;
 GPU gangway,handrails,people;
 array<GPU,6> wash;
 Mesh moving;
 vector<Light> lamps;
 static int detail(const Renderer&r,const Spec&v,float distance,bool aboard){
  float scale=clamp(tan(radians(r.cam.fov)*.5f)*1.5f,.5f,1.9f);
  float rel=distance*scale/v.length;
  if(aboard)return r.quality==0?2:3;
  if(r.quality>=2&&rel<1.46f)return 3;
  float budget=r.quality==0?.48f:r.quality==1?.76f:1.f;
  if(rel<3.41f*budget)return 2;
  if(rel<12.f*budget)return 1;
  return 0;
 }
 void boardBridge(Renderer&r,const Spec&v,const mat4&frame,float openSide){
  float extension=smoothstep(.03f,.79f,abs(openSide));
  if(extension<.008f)return;
  if(!gangway.vao){
   // A ship-side telescopic gangway overlaps the fixed landing by at
   // least 30 cm at every berth. Keep both kerbs inside its 2.04 m gate.
   Mesh m;
   m.block({.5f,-.076f,0},1.f,.144f,1.909f,vessel::steel);
   m.rect({.5f,.006f,0},X,Z*1.751f,{0x515e62,vessel::plate,.034f},{0,0},{2.57f,1.751f});
   for(float d:vessel::sides){
    m.block({.5f,.108f,d*.921f},1.f,.212f,.083f,{0xf5c54a,PLAIN,.217f});
    m.block({.5f,.013f,d*.776f},1.f,.02f,.06f,vessel::white);
   }
   for(int i=1;i<12;i++)m.block({float(i)/12,.013f,0},.011f,.013f,1.512f,vessel::steel);
   cacheLocal(gangway,m);
   m.clear();
   for(float d:vessel::sides){
    float z=d*.921f;
    m.block({.523f,.986f,z},.911f,.063f,.059f,vessel::steel);
    m.block({.523f,.581f,z},.908f,.044f,.042f,vessel::pearl);
    for(float x:{.073f,.526f,.966f})
     m.block({x,.583f,z},.024f,.789f,.055f,vessel::steel);
   }
   cacheLocal(handrails,m);
  }
  mat4 base=translate(frame,{sign(openSide)*(v.beam*.5f-.118f),v.deck,v.access});
  float span=2.57f*extension;
  // Preserve the winding of the reflected vessel frame on both sides.
  if(openSide<0)base=rotate(base,PI,Y);
  r.model(scale(base,{span,1,1}));r.draw(gangway);
  float raised=smoothstep(.601f,.839f,abs(openSide));
  if(raised>.056f){
   r.model(scale(base,{span,raised,1}));r.draw(handrails);
  }
 }
 void doors(Renderer&r,Cache&cache,const Spec&v,const mat4&frame,float openSide){
  if(!cache.gate.vao){
   Mesh m;vessel::Cabin(m,v,2).gateLeaf();cacheLocal(cache.gate,m);
  }
  for(float s:vessel::sides){
   float open=clamp(s*openSide,0.f,1.f);
   float x=s*(deck::sideWall(v,false)+.134f);
   for(float d:vessel::sides){
    float z=v.access+d*deck::gateHalf*(.5f+open);
    auto leaf=translate(frame,{x,v.deck,z});
    r.model(s>0?rotate(leaf,PI,Y):leaf);r.draw(cache.gate);
   }
  }
  boardBridge(r,v,frame,openSide);
 }
 // Beyond the animation radius only a few pixels of a commuter are
 // visible above the bench. Follow the actual seated head joint and use
 // the same hair, clothing and proportions as the fully skinned figure.
 static void passenger(Mesh&m,const Crowd&crowd,const Spec&v,int index,float time,int lod){
  auto&seat=seats(v)[index];
  u32 id=hash32(unsigned(index)+1193u*(int(v.kind)+1));
  RNG rng(id);bool female=rng.yes(.5f);
  auto clip=rng.yes(.38f)?Cycle::Browse:rng.yes(.52f)?Cycle::Hold:Cycle::Seat;
  float frequency=rng.range(.1f,.19f),phase=time*frequency+rng.f();
  vec3 axis=Z*float(seat.facing),p=seat.p+axis*.029f;
  auto&person=crowd.people[female];
  if(lod>=0){
   person.draw(m,p,{X*float(seat.facing),Y,axis},phase,id,female,lod,clip,.051f);
   return;
  }
  Cycle::Look look(id,female);
  auto head=Cycle::sample(person.motion[clip],phase)[4]*vec4(0,female?1.553f:1.657f,female?.04f:.05f,1);
  float y=head.y*look.height+.45f*(1.f-look.height)+.051f,z=head.z*look.depth;
  vec3 shirt=look.color[look.jacket?Cycle::Outer:Cycle::Top];
  float lean=(z-.063f)*seat.facing;
  vessel::Cabin(m,v,2).padding(p,{{.512f,0,.148f,.131f,-.21f},
     {y-.207f,lean,.186f*look.width,.137f,.061f},
     {y-.136f,lean,.113f,.087f,1.f}},shirt);
  vec3 centre=p+axis*z+Y*y;
  m.tube(centre-Y*.111f,centre+Y*.057f,.079f,.096f,look.color[Cycle::Skin]*rgb(0xd9a988),6,false);
  auto crown=centre-axis*.029f;
  m.tube(crown-Y*(female?.052f:.007f),crown+Y*.122f,.111f,.067f,look.color[Cycle::Hair],6);
 }
 void commuters(Renderer&r,const Spec&v,const mat4&frame,int visible,float distance){
  if(!crowd||!crowd->people[0].frames)return;
  auto&list=seats(v);
  float animated=r.quality==0?11.f:21.5f;
  if(distance>animated+v.length*.55f){
   auto&far=models[int(v.kind)].silhouettes;
   if(!far.vao){
    Mesh m;
    for(int i=0;i<int(list.size());i++)if(occupied(v,i))passenger(m,*crowd,v,i,0,-1);
    cacheLocal(far,m);
   }
   r.model(frame);r.draw(far);return;
  }
  moving.clear();
#ifdef HARBOUR_FILM_MASTER
  night_walker::aboard(moving,*crowd,v,distance);
#endif
  for(int i=0;i<int(list.size());i++)if(occupied(v,i)){
   auto&seat=list[i];
#ifdef HARBOUR_FILM_MASTER
   if(night_walker::reserved(v,distance,seat.p))continue;
#endif
   int bank=(seat.p.y==v.upper?2:0)+(seat.p.x>0?1:0);
   if(!(visible&(1<<bank)))continue;
   vec3 centre=vec3(frame*vec4(seat.p,1)),to=centre-r.cam.eye;
   float d2=len2(to);
   if(dot(to,r.cam.dir)<-1.11f)continue;
   if(!r.cam.intersects(centre-vec3(.39f,0,.39f),centre+vec3(.39f,1.48f,.39f)))continue;
   int lod=d2>sq(animated)?-1:Crowd::level(sqrt(d2)*(r.quality<2?2.58f:1.55f));
   passenger(moving,*crowd,v,i,lod<0?0.f:r.visualTime(),lod);
  }
  if(moving.v.empty())return;
  people.upload(moving,GL_STREAM_DRAW);r.model(frame);r.draw(people);
 }
 void hull(Renderer&r,const Spec&v,const mat4&frame,float openSide,int level,float d){
  auto&cache=models[int(v.kind)];
  auto&model=cache.levels[level];
  if(!model.hull.vao){
   Mesh m;vessel::Cabin(m,v,level).build(level<3);
   cacheLocal(model.hull,m);model.lights=std::move(m.lights);
  }
  lamps.clear();
  for(auto lamp:model.lights){
   lamp.p=vec3(frame*vec4(lamp.p,1));lamps.push_back(lamp);
  }
#ifdef HARBOUR_FILM_MASTER
  night_walker::fill(lamps,v,d,frame);
#endif
  r.environment(false,lamps);
  // +X = out(bow), +Y = up, +Z = bow makes a left-handed transform.
  // Correct the box winding during this draw and restore the world default.
  glFrontFace(GL_CW);
  r.model(frame);r.draw(model.hull);
  int visible=15;
  if(level==3){
   visible=vessel::Sight(r.cam,frame).visible(v);
   for(int k=0;k<4;k++)if(visible&(1<<k)){
    auto&bank=cache.banks[k];
    if(!bank.vao){
     Mesh m;vessel::Cabin(m,v,level).seating(k);cacheLocal(bank,m);
    }
    r.draw(bank);
   }
  }
  if(level>=2)doors(r,cache,v,frame,openSide);
  if(level>=2)commuters(r,v,frame,visible,d);
  r.global();glFrontFace(GL_CCW);
 }
 void draw(Renderer&r,const Spec&v,const mat4&frame,float signedSpeed,float openSide,bool aboard,
           const std::function<vec3(float)>&history){
  vec3 center(frame[3]),axis(frame[2]);
  float d=distance(center,r.cam.eye),range=r.quality==0?2048.f:r.quality==1?3360.f:4700.f;
  if(!aboard&&d>range)return;
  float half=v.length*.55f;
  bool showHull=aboard||r.cam.intersects(center-vec3(half,1,half),center+vec3(half,15,half));
  int level=detail(r,v,d,aboard);
  if(showHull)hull(r,v,frame,openSide,level,d);
  if(d>v.length*38.f)return;
  moving.clear();
  wake::draw(moving,r.cam,showHull,center,axis,signedSpeed,v.length,v.beam,!deck::star(v),level,d,[&](float age){
   return history?history(age):center-axis*(signedSpeed*age);
  });
  if(moving.transparent.empty())return;
  if(!showHull)r.global();
  // Deferred glass and foam retain a pointer to the GPU stream until
  // finish(). Always use a different slot for each visible departure.
  for(auto&stream:wash){
   if(std::any_of(r.glassQueue.begin(),r.glassQueue.end(),[&](auto&layer){return layer.mesh==&stream;}))continue;
   stream.upload(moving,GL_STREAM_DRAW);r.draw(stream);break;
  }
 }
};
} // ferry
