#pragma once
#include "estates_data.hpp"
#include "terrain.hpp"

// Mapped garden boundaries are scenery only. Preserve the street surface,
// pedestrian network and door volumes. All finishing choices use local RNGs.
namespace estates {
inline void yard(Mesh&m,const Feature&f,int quality){
 RNG rng(f.id^0x83394u);
 bool lawn=f.flags>25||rng.yes(.73f);
 constexpr u32 greens[]={0x839761,0x819470,0x6f835b,0x978c62,0x788c58};
 constexpr u32 stone[]={0xc9c0b5,0xb1b5b4,0xb5ab9e,0xc0ad9c};
 int paving=rng.yes(.6f)?55:53;
 Paint paint=lawn?Paint(rng.pick(greens),GRASS):Paint(rng.pick(stone),paving);
 // Clip concave yards around side returns. A convex yard can be draped in
 // one pass, so all of its triangles share the same terrain intersections.
 auto&p=f.p;
 bool convex=p.size()<=10;
 float sign=0;
 for(size_t i=0;i<p.size()&&convex;i++){
  auto a=p[i],b=p[(i+1)%p.size()],c=p[(i+2)%p.size()];
  float v=cross(b-a,c-a).y;
  if(sign*v<0)convex=false;
  if(abs(v)>.0001f)sign=v;
 }
 float scale=lawn?.37f:.257f;
 size_t start=m.v.size(),first=m.idx.size();
 if(convex)Surface::groundPoly(m,p,paint,.022f,scale);
 else{
  vector<vector<array<float,2>>> ring(1);
  for(auto q:p)ring[0].push_back({q.x,q.z});
  auto ix=mapbox::earcut<u32>(ring);
  for(size_t i=0;i<ix.size();i+=3)
   Surface::groundPoly(m,{p[ix[i]],p[ix[i+1]],p[ix[i+2]]},paint,.022f,scale);
 }
 // On Fast, a courtyard within one elevation step of level can use a
 // single slab. Inspect the clipped mesh, including interior DTM crests.
 if(quality||m.idx.size()-first<=3*(p.size()-2))return;
 float lo=m.v[start].pos.y,hi=lo;
 for(size_t i=start+1;i<m.v.size();i++){
  lo=min(lo,m.v[i].pos.y);hi=max(hi,m.v[i].pos.y);
  if(hi-lo>.101f)return;
 }
 m.v.resize(start);m.idx.resize(first);
 m.polygon(p,{},paint,hi,scale);
}

inline void approach(Mesh&m,Groups&details,const Feature&f,int quality){
 auto a=f.p[0],b=f.p[1],door=f.p[2];
 vec3 gate=(a+b)*.5f,path=unit(door-gate),side=out(path);
 if(dot(side,b-a)<0)side=-side;
 vec3 across=(b-a)*.46f,head=side*min(.79f,length(across));
 RNG rng(f.id^0x5da2feu);
 constexpr u32 hues[]={0xbab8ac,0xe3c4ae,0xc0c1ba,0xbdb7ac,0xc69c85};
 int material=rng.yes(.51f)?53:55;
 Paint surface(rng.pick(hues),material);
 Surface::groundPoly(m,{gate-across,gate+across,door+head,door-head},surface,.043f,.29f);
 if(quality<1)return;
 auto&near=details.get(gate,16);
 for(float s:{-1.f,1.f}){
  auto u=gate+across*s,v=door+head*s;
  Surface::groundPoly(near,{u,v,v-side*s*.094f,u-side*s*.094f},{0x807e76,SLAB},.051f,.49f);
 }
}

inline void portal(Mesh&m,Groups&details,const Feature&f,int quality){
 vec3 a=f.p[0],b=f.p[1],r=unit(b-a);
 RNG rng(f.id^0x6ab93u);
 constexpr u32 caps[]={0x57595b,0x777263,0x545e58,0x80675a};
 constexpr u32 plinth[]={0xd8d5c6,0xcabda9,0xc3b7a4,0xb7b9b4};
 float h=rng.range(1.37f,1.71f),w=min(.34f,dist(a,b)*.158f);
 int finish=rng.yes(.54f)?FACADE:PLASTER;
 Paint wall(rng.pick(plinth),finish),cap(rng.pick(caps),STONE);
 bool lamp=rng.yes(.47f);
 for(int j=0;j<2;j++){
  if(f.flags&(1024<<j))continue;
  auto p=db.floorPoint(j?b:a);
  if(!quality){
   m.rect(p+Y*(h*.5f),r*w,Y*h,wall);
   m.rect(p+Y*(h*.5f),out(r)*w,Y*h,wall);
   continue;
  }
  m.box(p+Y*(h*.5f-.072f),r,w,h+.144f,w,wall);
  auto&near=details.get(p,16);
  auto top=p+Y*h;
  near.box(top,r,w+.066f,.077f,w+.066f,cap);

  if(lamp){
   near.box(top+Y*.147f,r,.142f,.22f,.142f,{0xffe6bc,PLAIN,.65f});
   near.box(top+Y*.269f,r,.19f,.04f,.19f,{0x353c3b,METAL});
  }
  if(j==0){
   auto panel=p+Y*1.12f;
   auto&close=details.detail(p);
   close.box(panel,r,w*.79f,.24f,w+.047f,{0x465059,METAL});
   close.box(panel+Y*.041f,r,w*.64f,.038f,w+.066f,{0x141718,METAL});
  }
 }
}

// Every subcell is split along x+z = 2.5n. Test all three families
// of triangle edges and keep only bends that affect the wall footing.
inline void followGround(vector<vec3>&path,vec3 a,vec3 b){
 float worst=.135f;
 vec3 bend{};
 auto crossings=[&](float start,float end){
  float lo=min(start,end),hi=max(start,end);
  for(float v=Ground::step*(floor(lo/Ground::step)+1);v<hi;v+=Ground::step){
   float t=(v-start)/(end-start);
   if(t<.001f||t>.999f)continue;
   vec3 p=mix(a,b,t),q=db.floorPoint(p);
   float delta=abs(q.y-p.y);
   if(delta>worst&&dist(p,a)>.015f&&dist(p,b)>.015f){worst=delta;bend=q;}
  }
 };
 crossings(a.x,b.x);crossings(a.z,b.z);crossings(a.x+a.z,b.x+b.z);
 if(worst>.135f){
  followGround(path,a,bend);followGround(path,bend,b);
 }else path.push_back(b);
}
inline void boundary(Mesh&m,Groups&details,const Feature&f,int lod,int quality){
 bool fence=f.sub==Fence;
 RNG rng(f.id^0x281efbu);
 constexpr u32 render[]={0xcfc7b7,0xb0aaa1,0xc9c5b8,0xbcb6a8,0xebdecb,0xd0cec5};
 constexpr u32 metal[]={0x364448,0x4b514c,0x3c4741,0x514035,0x727e7f};
 int finish=rng.yes(.46f)?PLASTER:FACADE;
 Paint wall(rng.pick(render),finish),iron(rng.pick(metal),METAL);
 float h=fence?rng.range(.39f,.64f):rng.range(1.19f,1.65f);
 float rail=fence?rng.range(1.19f,1.48f):h;
 bool leafy=(f.flags&768)&&((f.flags&255)>28||rng.yes(fence?.61f:.43f));
 float side=(f.flags&256)?1.f:-1.f;
 bool horizontal=rng.yes(.46f);
 vector<vec3> path{db.floorPoint(f.p[0])};
 for(size_t i=1;i<f.p.size();i++)followGround(path,path.back(),db.floorPoint(f.p[i]));
 for(size_t i=1;i<path.size();i++){
  vec3 a=path[i-1],b=path[i],axis=unit(horiz(b-a)),n=out(axis);
  float span=dist(a,b);
  if(span<.06f||min(a.y,b.y)<1.07f||abs(a.y-b.y)>span*.47f+.25f)continue;
  vec3 d=n*.092f,u=a+Y*h,v=b+Y*h;
  vec2 repeat(span*.32f,h*.43f);
  if(lod==1||!quality){
   auto lift=lod==1?Y*((rail-h)*.68f):vec3(0);
   m.quad(a-Y*.19f,b-Y*.19f,v+lift,u+lift,wall,{0,0},repeat);
  }else{
   m.quad(a+d-Y*.19f,b+d-Y*.19f,v+d,u+d,wall,{0,0},repeat);
   m.quad(b-d-Y*.19f,a-d-Y*.19f,u-d,v-d,wall,{0,0},repeat);
   m.quad(u+d,v+d,v-d,u-d,{wall.c*.89f,SLAB},{0,0},{span*.32f,.11f});
  }
  if(fence&&lod==2){
   m.quad(a+Y*(rail-.074f),b+Y*(rail-.074f),b+Y*rail,a+Y*rail,iron);
   int posts=max(1,int(ceil(span/(quality?2.16f:4.7f))));
   for(int j=0;j<=posts;j++)
    m.rect(mix(a,b,float(j)/posts)+Y*((rail+h)*.5f),axis*.066f,Y*(rail-h+.03f),iron);
   if(!quality)for(int j=1;j<=3;j++){
    auto y=Y*mix(h,rail,.25f*j);
    details.get((a+b)*.5f,16).quad(a+y,b+y,b+y+Y*.071f,a+y+Y*.071f,iron);
   }
  }
  if(lod==1)continue;
  if(leafy&&span>1.15f){
   int count=max(1,int(round(span/1.76f)));
   for(int j=0;j<count;j++){
    RNG plant(f.id+u32(i)*113u+j);
    auto p=db.floorPoint(mix(a,b,(j+.5f)/count)+n*(side*.46f));
    float height=rail+plant.range(.16f,.81f);
    vec3 width=axis*(span/count*1.14f);
    vec3 tint=mix(vec3(.64f,.78f,.68f),vec3(.99f,.97f,.72f),plant.f());
    auto&near=details.get(p,16);
    nature::spray(quality?m:near,p,width,Y*height,plant.yes(.5f)?9:5,tint,.16f,0);
    if(!quality)continue;
    nature::spray(near,p+Y*.04f,width*.91f,n*.27f+Y*height*.91f,6,tint,.11f,.17f);
    nature::spray(near,p+Y*(height*.31f),n*1.29f,Y*height*.65f+axis*.27f,4,tint,.13f,.18f);
   }
  }
  if(!quality)continue;
  auto&near=details.get((a+b)*.5f,16);
  Paint cap(wall.c*.81f,STONE);
  near.bar(u,v,.241f,.075f,cap);
  for(float sign:{-1.f,1.f}){
   auto p=a+d*sign*1.09f,q=b+d*sign*1.09f;
   near.quad(p-Y*.065f,q-Y*.065f,q+Y*.19f,p+Y*.19f,{wall.c*.66f,CONCRETE},{0,0},{span*.37f,.169f});
  }
  int count=max(1,int(ceil(span/(fence?2.16f:3.52f))));
  if(!fence)for(int j=0;j<=count;j++){
    auto p=mix(a,b,float(j)/count);
    near.box(p+Y*(h*.5f-.049f),axis,.233f,h+.19f,.234f,wall);
    if(j&&j<count)near.box(p+Y*(h+.064f),axis,.278f,.056f,.282f,cap);
  }
  if(fence){
   if(horizontal){
    for(int j=0;j<5;j++){
     auto y=Y*mix(h+.10f,rail-.146f,j*.25f);
     near.quad(a+y,b+y,b+y+Y*.078f,a+y+Y*.078f,iron);
    }
   }else{
    auto y=Y*(h+.126f);
    near.bar(a+y,b+y,.048f,.046f,iron);
    int bars=max(1,int(round(span/.152f)));
    for(int j=1;j<bars;j++){
     auto p=mix(a,b,float(j)/bars);
     near.rect(p+Y*((rail+h+.05f)*.5f),axis*.032f,Y*(rail-h-.13f),iron);
    }
   }
  }
 }
}

// A small planting group at a surveyed yard corner, or a tree well
// around an existing garden crown. Never plant a second trunk in a well.
inline void planting(Mesh&m,Groups&details,const Feature&f,int quality){
 auto p=db.floorPoint(f.p[0]);
 if(p.y<1.17f)return;
 RNG rng(f.id^0x714fu);
 bool tree=f.sub==Well;
 float size=tree?.49f:rng.range(.54f,.79f);
 if(scenery::spread(p,.54f,size,true)<size-.001f)return;
 vec3 r=forward(rng.f()*PI),n=out(r);
 if(!tree){
  float height=rng.range(1.05f,1.91f);
  if(!quality){nature::shrub(details.get(p,16),p,f.id,height,9,2);return;}
  if(f.flags>60&&rng.yes(.72f)){
   nature::Tree t(p,f.id,rng.range(2.46f,3.98f));
   t.width=rng.range(1.44f,2.1f);t.radius=.057f;
   if(!t.fit())return;
   t.canopy(m,1,3);
  }else nature::shrub(m,p,f.id,height,9,3);
 }
 auto&near=details.get(p,16);
 auto u=r*size,v=n*size;
 vector<vec3> edge;
 for(int j=0;j<8;j++){
  float t=j*PI*.25f;
  edge.push_back(p+u*cos(t)+v*sin(t));
 }
 Surface::groundPoly(near,edge,{0x49392d,SLAB},.049f,.67f);
 for(int j=0;j<3;j++){
  auto q=db.floorPoint(p+forward(2.0944f*j+yawOf(r))*size*.74f,.042f);
  nature::shrub(near,q,f.id+j+37,rng.range(.37f,.79f),j==0?6:9,2);
 }
 if(quality<2)return;
 auto&close=details.detail(p);
 nature::rosette(close,p+(u+v)*.37f,f.id+56,.76f);
 if(!tree&&rng.yes(.52f)){
  // A glazed clay planter beside the lower planting. Its rim is hollow.
  auto q=db.floorPoint(p-u*.74f-v*.77f,.052f);
  if(scenery::spread(q,.47f,.25f,false)<.249f)return;
  Paint clay(rng.yes(.68f)?0xa45536:0x5e8082,PLASTER);
  close.tube(q,q+Y*.401f,.152f,.226f,clay,8,false);
  close.tube(q+Y*.357f,q+Y*.429f,.239f,.244f,clay,8,false);
  close.circle(q+Y*.406f,r*.222f,n*.222f,0x392c1f,8);
  nature::fern(close,q+Y*.39f,f.id+121,.63f,r,5);
 }
}

inline void draw(Mesh&terrain,Groups&details,Key k,int lod,int quality){
 if(lod<1||(!quality&&lod==1))return;
 for(auto&f:survey().load(k)){
  if(f.sub==Wall||f.sub==Fence)boundary(terrain,details,f,lod,quality);
  if(lod!=2)continue;
  if(f.sub==Gate)portal(terrain,details,f,quality);
  if(f.sub==Plot)yard(terrain,f,quality);
  if(f.sub==Bed||(quality&&f.sub==Well))planting(terrain,details,f,quality);
  if(f.sub==Entry&&quality)approach(terrain,details,f,quality);
 }
}
}
