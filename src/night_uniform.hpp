#pragma once
#ifndef __EMSCRIPTEN__
#include "shop_cashier.hpp"

namespace night_walker {
// Measured Mong Kok checkout at the "seven" launch. Preserve its ID so
// the face shape, build, spectacles, and register actions agree.
inline constexpr u32 employee=2815491716u;
inline constexpr u32 shirt=0x086351;
namespace wardrobe {
using Sample=Cycle::Sample;
using Piece=Cycle::Piece;

inline void ribbon(Piece&cloth){
 // Folded, cotton-bound stand behind the collar points already supplied
 // by the character pack. Both vertebrae influence the back of the neck.
 constexpr int steps=27;
 for(int k=0;k<=steps;k++){
  float a=PI*k/steps,c=cos(a),s=sin(a);
  for(int j=0;j<6;j++){
   constexpr float radial[]={.073f,.083f,.091f,.098f,.098f,.093f};
   constexpr float level[]={1.505f,1.525f,1.523f,1.485f,1.482f,1.476f};
   constexpr u32 tint[]={0x064438,0x18927a,0x0d735f,0x096252,0x63ac94,0x064133};
   float t=(j>=3?1.f:0.f),r=radial[j];
   vec3 q(c*r,level[j]+s*.005f,.016f-s*(r*.773f+.014f*t));
   vec3 n=unit(vec3(c,j==1?1.62f:.27f,-s));
   auto i=u16(cloth.samples.size());
   cloth.samples.push_back({q,n,255.f*rgb(tint[j])/rgb(shirt),Cycle::Top,2,3,mix(.385f,.158f,t)});
   if(j&&k)cloth.indices.insert(cloth.indices.end(),{u16(i-7),i,u16(i-6),u16(i-7),u16(i-1),i});
  }
 }
}

inline void comb(Piece&hair){
 // The silhouette needs broken-up edges in the shoulder shot. Grow
 // tapered locks directly on the existing short cut, with a coherent
 // sweep from crown to nape and a tighter clipping above either ear.
 RNG rng(employee+19);
 // The hair above the temples follows a lightly uneven side part.
 // The crown and nape retain their shape when seen from the deck.
 for(auto&v:hair.samples){
  auto p=v.p;
  float front=smoothstep(.082f,.129f,p.z)*(1.f-smoothstep(1.717f,1.755f,p.y));
  v.p.y+=front*(.00344f*sin(p.x*151.f-.81f)+.00136f*sin(331.f*p.x)-.00117f);
 }
 const auto count=hair.indices.size();
 for(size_t i=0;i<count;i+=3){
  auto a=hair.samples[hair.indices[i]],b=hair.samples[hair.indices[i+1]],c=hair.samples[hair.indices[i+2]];
  float area=length(cross(b.p-a.p,c.p-a.p))*.5f;
  int strands=min(32,int(area*24700.f+rng.f()));
  for(int j=0;j<strands;j++){
   float u=sqrt(rng.f()),v=u*rng.f();
   auto start=a.p*(1-u)+b.p*(u-v)+c.p*v;
   vec3 n=unit(a.n*(1-u)+b.n*(u-v)+c.n*v);
   float crown=smoothstep(.23f,.84f,n.y);
   vec3 flow=mix(vec3(.101f,-1,-.28f),vec3(.513f,.018f,-1),crown);
   float front=smoothstep(.093f,.128f,start.z)*(1.f-smoothstep(1.729f,1.762f,start.y));
   flow.x+=rng.range(-.21f,.21f)+front*(.378f+.285f*sin(start.x*107.f));
   auto d=unit(flow-dot(flow,n)*n,Z);
   auto side=unit(cross(n,d),X);
   auto length=rng.range(.008f,.019f)*(1.f+crown*.415f);
   float width=rng.range(.000328f,.000738f),arc=rng.range(.0005f,.00213f);
   vec3 colour=(a.c+b.c+c.c)*rng.range(.278f,.423f);
   // Thin broken locks at the hairline, rather than a row of wires.
   int fibres=front>.6f?3:1;
   for(int fibre=0;fibre<fibres;fibre++){
    float fan=fibres==1?0.f:float(fibre-1);
    auto id=u16(hair.samples.size());
    for(int row=0;row<3;row++){
     float t=.5f*row;
     auto q=start+d*length*t*(1.f-.16f*front-.136f*fan)+n*(-.00027f+4.f*arc*t*(1-t)-.00063f*t*t);
     q+=side*(.0038f*front*t*t+.00126f*fan*(1.f-.47f*t));
     for(float sideSign:{1.f,-1.f}){
      auto p=q+side*(width*(1-.944f*t)*(1.f-.39f*front)*sideSign);
      hair.samples.push_back({p,unit(n+side*.273f*sideSign-d*(.283f-t*.48f)),colour,Cycle::Hair,a.a,a.b,a.w});
     }
    }
    for(int k:{0,2}){
     auto h=u16(id+k);
     hair.indices.insert(hair.indices.end(),{h,u16(h+1),u16(h+2),u16(h+1),u16(h+3),u16(h+2)});
    }
   }
  }
 }
}

inline void polo(Piece&cloth,const Piece&collar){
 u16 offset=u16(cloth.samples.size());
 cloth.samples.insert(cloth.samples.end(),collar.samples.begin(),collar.samples.end());
 // The nameplate replaces the breast pocket on the civilian shirt.
 for(size_t j=0;j<collar.indices.size();j+=3){
  auto p=collar.samples[collar.indices[j]].p;
  if(p.x>.035f&&p.y<1.33f)continue;
  for(size_t k=j;k<j+3;++k)cloth.indices.push_back(u16(collar.indices[k]+offset));
 }
 ribbon(cloth);
}

// Clip each shoulder tape into the posed cloth at its rest coordinates.
// This keeps it flush as the shoulders roll, without a decal offset or
// skin weights changing discontinuously at the boundary between joints.
inline void tailor(Mesh&m,size_t start){
 struct Knot{Vertex v;float y;};
 struct Strip{array<Knot,6> p;int n=0;void add(Knot a){p[n++]=a;}};
 constexpr float heights[]={1.337f,1.343f,1.371f,1.382f,1.409f,1.415f};
 constexpr u32 colours[]={0,0xede8da,0xc33220,0xfff5dd,0xf4761b,0xf5eddb,0};
 vector<u32> body(m.idx.begin()+start,m.idx.end());m.idx.resize(start);
 auto emit=[&](const Strip&s,u32 colour){
  if(s.n<3)return;
  auto base=u32(m.v.size());
  for(int j=0;j<s.n;j++){
   auto v=s.p[j].v;
   if(colour)v.color=Paint(colour,Cycle::Cloth).pack();
   m.v.push_back(v);
  }
  for(int j=2;j<s.n;++j)m.idx.insert(m.idx.end(),{base,base+j-1,base+j});
 };
 for(size_t i=0;i<body.size();i+=3){
  auto ix=body.data()+i;
  if((m.v[ix[0]].color>>24)!=Cycle::Cloth){
   m.idx.insert(m.idx.end(),ix,ix+3);continue;
  }
  Strip s;float lo=1e6f,hi=-1e6f;
  for(int j=0;j<3;j++){
   const auto&v=m.v[ix[j]];
   float x=abs(v.uv.x);
   float y=v.uv.y+min(.19f,x)*.107f+max(.0f,x-.19f)*.393f;
   lo=min(lo,y);hi=max(hi,y);s.add({v,y});
  }
  if(lo>=heights[5]||hi<=heights[0]){
   m.idx.insert(m.idx.end(),ix,ix+3);continue;
  }
  for(int k=0;k<6&&s.n>2;k++){
   float h=heights[k];
   if(lo>=h)continue;
   Strip below,above;
   for(int j=0;j<s.n;++j){
    const auto&a=s.p[j];const auto&b=s.p[(j+1)%s.n];
    if(a.y<=h)below.add(a);
    if(a.y>=h)above.add(a);
    if((a.y<h&&b.y>h)||(a.y>h&&b.y<h)){
     float t=(h-a.y)/(b.y-a.y);
     auto n=packSnorm4x8(mix(unpackSnorm4x8(a.v.normal),unpackSnorm4x8(b.v.normal),t));
     auto c=packUnorm4x8(mix(unpackUnorm4x8(a.v.color),unpackUnorm4x8(b.v.color),t));
     Knot edge={{mix(a.v.pos,b.v.pos,t),mix(a.v.uv,b.v.uv,t),n,c,mix(a.v.emit,b.v.emit,t)},h};
     below.add(edge);above.add(edge);
    }
   }
   emit(below,colours[k]);s=above;
  }
  emit(s,0);
 }
}

// The portrait is optional. Bake its diffuse albedo onto the articulated
// face once, preserving the existing eyes, blinking lids, jaw and ears.
// Only face triangles are refined. No GPU texture slot or film-specific
// change to the game's material shaders is needed.
struct Portrait {
 int w=0,h=0,channels=0;
 std::unique_ptr<stbi_uc,decltype(&stbi_image_free)> pixels{
  stbi_load("art/film/clerk.jpg",&w,&h,&channels,3),stbi_image_free};
 vec3 pixel(vec2 uv)const{
  vec2 p=clamp(uv*vec2(w-1,h-1),vec2(0),vec2(w-2,h-2));
  auto sample=[&](int i,int j){
   auto index=((int(p.y)+j)*w+int(p.x)+i)*3;
   auto c=pixels.get()+index;return vec3(c[0],c[1],c[2]);
  };
  return mix(mix(sample(0,0),sample(1,0),fract(p.x)),mix(sample(0,1),sample(1,1),fract(p.x)),fract(p.y));
 }
 static vec2 map(vec3 q){
  float x=q.x/.0315f;
  // Source features measured on the square, front-lit portrait.
  // Align the irises, nose base and closed lips independently.
  float y=1.6565f-q.y;
  float t=y<0?.4728f+4.17f*y:y<.049f?.4728f+3.263f*y:.6327f+3.655f*(y-.049f);
  return {.510f-.110f*x,t};
 }
 void paint(Piece&face)const{
  if(!pixels||w<64||h<64)return;
  // Share each new edge between its original neighbours. Rounded
  // midpoints preserve a smooth chin and a crisp nose in profile.
  unordered_map<u32,u16> split;
  auto midpoint=[&](u16 i,u16 j){
   u32 key=u32(min(i,j))<<16|max(i,j);
   auto it=split.find(key);if(it!=split.end())return it->second;
   auto a=face.samples[i],b=face.samples[j];Sample v=a;
   v.n=unit(a.n+b.n,a.n);
   float bend=clamp(dot(b.p-a.p,b.n-a.n)*.108f,-.00039f,.00049f);
   v.p=(a.p+b.p)*.5f+v.n*bend;v.c=(a.c+b.c)*.5f;
   v.shape=Cycle::sculpt(v.p,false);
   u16 index=u16(face.samples.size());split.emplace(key,index);face.samples.push_back(v);
   return index;
  };
  auto indices=std::move(face.indices);face.indices.clear();
  auto refine=[&](auto&self,u16 i,u16 j,u16 k,int depth)->void{
   auto a=face.samples[i],b=face.samples[j],c=face.samples[k];
   if(a.slot==Cycle::Hair)return; // The portrait supplies the real brows.
   if(depth<11&&face.samples.size()<60258&&a.slot==Cycle::Skin&&a.a==4&&b.a==4&&c.a==4){
    auto size=[&](const Sample&u,const Sample&v){
     auto p=(u.p+v.p)*.5f;
     if(p.z<.076f||p.y<1.516f||p.y>1.738f)return .0f;
     float step=.00291f+.00237f*smoothstep(.046f,.078f,abs(p.x));
     return len2(u.p-v.p)/sq(step);
    };
    float ab=size(a,b),bc=size(b,c),ca=size(c,a);
    if(max(ab,max(bc,ca))>1.f){
     if(bc>ab&&bc>=ca){std::swap(i,j);std::swap(j,k);}
     else if(ca>ab){std::swap(i,k);std::swap(j,k);}
     auto h=midpoint(i,j);self(self,i,h,k,depth+1);self(self,h,j,k,depth+1);return;
    }
   }
   face.indices.insert(face.indices.end(),{i,j,k});
  };
  for(size_t i=0;i<indices.size();i+=3)refine(refine,indices[i],indices[i+1],indices[i+2],0);
  vec3 reference=pixel(map({.036f,1.618f,.13f}));
  auto balance=clamp(vec3(204,157,129)/max(reference,vec3(57)),vec3(.69f),vec3(1.34f));
  for(auto&v:face.samples)if(v.slot==Cycle::Skin&&v.a==4){
   auto p=v.p;float x=abs(p.x);
   float front=smoothstep(.073f,.112f,p.z)*(1.f-smoothstep(.052f,.071f,x));
   float neck=smoothstep(1.525f,1.547f,p.y)*(1.f-smoothstep(1.679f,1.715f,p.y));
   float lid=smoothstep(.0041f,.0093f,abs(p.y-1.6565f)+.35f*abs(x-.0315f));
   auto color=clamp(pixel(map(p))*balance,vec3(27),vec3(247));
   v.c=mix(v.c,color,.927f*front*neck*lid);
  }
 }
};

inline const Crowd& cast(const Crowd&extras){
 static const Crowd performer=[&]{
  Crowd c;c.people[0]=extras.people[0];
  auto&rig=c.people[0].mesh[0];
  polo(rig[Cycle::Short],rig[Cycle::Collar]);comb(rig[Cycle::Crop]);
  Portrait{}.paint(rig[Cycle::Body]);
  for(auto part:{Cycle::Body,Cycle::Crop})for(auto&v:rig[part].samples)
   if(v.slot==Cycle::Hair)v.c*=vec3(.426f,.519f,.607f);
  return c;
 }();
 return performer;
}
}
}
#endif
