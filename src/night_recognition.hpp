#pragma once
#if defined(HARBOUR_FILM_MASTER)&&!defined(__EMSCRIPTEN__)
#include "night_uniform.hpp"

namespace night_walker::recognition {
using wardrobe::Piece;
using wardrobe::Portrait;

// The focus pull fills nearly half the image with the face. The crowd
// pack stores 16-bit indices. Refine the visible skin on the 32-bit film
// mesh instead. The two endpoints of every new edge still follow the
// moving eyelids, lips and brow in the original skinned performance.
struct Face {
 struct Edge {u32 a,b,tint;};
 vector<Edge> nodes;
 vector<u32> triangles;
 size_t count=0,original=0;

 explicit Face(const Piece&body){
  Portrait source;
  if(!source.pixels||source.w<64||source.h<64)return;
  count=body.samples.size();
  original=body.indices.size();
  Cycle::Look look(employee,false);
  auto tint=look.color[Cycle::Skin];
  vec3 reference=source.pixel(Portrait::map({.036f,1.618f,.13f}));
  auto balance=clamp(vec3(192,139,122)/max(reference,vec3(57)),vec3(.69f),vec3(1.34f));
  auto paint=[&](vec3 p,vec3 c){
   float x=abs(p.x),y=p.y-1.6565f;
   float front=smoothstep(.076f,.111f,p.z)*(1.f-smoothstep(.055f,.071f,x));
   float skin=smoothstep(1.524f,1.542f,p.y)*(1.f-smoothstep(1.717f,1.74f,p.y));
   float eye=smoothstep(.88f,1.29f,length(vec2((x-.0315f)/.0168f,y/.00585f)));
   float coverage=front*skin*eye;
   if(coverage>.001f){
    // Retain the photographed pore and brow contrast across bilinear
    // sampling, while the actual shop lamps still provide the key light.
    auto uv=Portrait::map(p);
    vec2 dx(3.47f/source.w,0),dy(0,3.47f/source.h);
    vec3 base=source.pixel(uv);
    auto surround=.25f*(source.pixel(uv+dx)+source.pixel(uv-dx)+source.pixel(uv+dy)+source.pixel(uv-dy));
    auto albedo=(base+.93f*clamp(base-surround,vec3(-21),vec3(21)))*balance;
    c=mix(c,clamp(albedo,vec3(15),vec3(247)),coverage);
   }
   return Paint(clamp(c*tint/255.f,vec3(0),vec3(1)),Cycle::Flesh).pack();
  };
  vector<vec3> position,albedo;
  unordered_map<uint64_t,u32> split;
  for(const auto&s:body.samples){
   position.push_back(s.p);albedo.push_back(s.c);
   bool face=s.slot==Cycle::Skin&&s.a==4&&s.p.z>.073f;
   nodes.push_back({0,0,face?paint(s.p,s.c):0});
  }
  auto midpoint=[&](u32 i,u32 j){
   uint64_t key=(uint64_t(min(i,j))<<32)|max(i,j);
   auto it=split.find(key);if(it!=split.end())return it->second;
   vec3 p=.5f*(position[i]+position[j]),c=.5f*(albedo[i]+albedo[j]);
   auto index=u32(nodes.size());
   position.push_back(p);albedo.push_back(c);
   nodes.push_back({i,j,paint(p,c)});
   split.emplace(key,index);return index;
  };
  auto lengthSquared=[&](u32 i,u32 j){
   auto p=(position[i]+position[j])*.5f;
   if(p.z<.084f||p.y<1.53f||p.y>1.732f||abs(p.x)>.069f)return 0.f;
   float y=p.y-1.6565f,x=abs(p.x);
   float brow=exp(-sq((x-.0315f)/.031f)-sq((y-.017f)/.013f));
   float mouth=exp(-sq(x/.027f)-sq((y+.078f)/.012f));
   float step=.00091f-.000511f*max(brow,mouth)+.00084f*smoothstep(.054f,.069f,x);
   return len2((position[i]-position[j])*vec3(1,1,.25f))/sq(step);
  };
  auto refine=[&](auto&self,u32 a,u32 b,u32 c,int depth)->void{
   if(depth<10){
    float ab=lengthSquared(a,b),bc=lengthSquared(b,c),ca=lengthSquared(c,a);
    if(max(ab,max(bc,ca))>1.f){
     if(bc>ab&&bc>=ca){std::swap(a,b);std::swap(b,c);}
     else if(ca>ab){std::swap(a,c);std::swap(b,c);}
     auto mid=midpoint(a,b);
     self(self,a,mid,c,depth+1);self(self,mid,b,c,depth+1);
     return;
    }
   }
   triangles.insert(triangles.end(),{a,b,c});
  };
  for(size_t i=0;i<original;i+=3){
   auto a=body.indices[i],b=body.indices[i+1],c=body.indices[i+2];
   const auto&s=body.samples[a];
   int depth=s.slot==Cycle::Skin&&s.a==4&&body.samples[b].a==4&&body.samples[c].a==4?0:10;
   refine(refine,a,b,c,depth);
  }
 }

 void pose(Mesh&m,size_t vertex,size_t index)const{
  if(nodes.empty())return;
  u32 offset=u32(m.v.size()-count);
  auto global=[&](u32 i){return i+(i<count?u32(vertex):offset);};
  m.v.reserve(m.v.size()+nodes.size()-count);
  for(size_t i=0;i<count;i++)if(nodes[i].tint)m.v[vertex+i].color=nodes[i].tint;
  for(size_t i=count;i<nodes.size();i++){
   auto&node=nodes[i];
   const auto&a=m.v[global(node.a)],&b=m.v[global(node.b)];
   auto n=unit(vec3(unpackSnorm4x8(a.normal)+unpackSnorm4x8(b.normal)));
   m.v.push_back({.5f*(a.pos+b.pos),.5f*(a.uv+b.uv),packSnorm4x8(vec4(n,0)),node.tint,.5f*(a.emit+b.emit)});
  }
  auto end=m.idx.size();
  m.idx.resize(end+triangles.size()-original);
  for(size_t j=0;j<triangles.size();j++)m.idx[j<original?index+j:end+j-original]=global(triangles[j]);
 }
};

struct Wisp {vec3 root,d,bend,tint;float width;};

// The native film is projected at 720 lines. A fibre narrows well below
// a pixel before it reaches its tip. Spread that coverage over a soft
// ribbon, so the nod never toggles a whole dark pixel on and off. The
// narrow falloff is the same one used by the renderer's contact decals.
inline void fringe(Mesh&m,const vector<Wisp>&wisps,const Camera&cam,const mat4x3&head){
 float pitch=2.f*tan(radians(cam.fov)*.5f)/720.f;
 for(const auto&w:wisps){
  auto root=head*vec4(w.root,1);
  auto d=mat3(head)*w.d,bend=mat3(head)*w.bend;
  float pixel=dot(root-cam.eye,cam.dir)*pitch;
  vec3 tone=w.tint*vec3(.000397f,.000332f,.000286f);
  for(int j=0;j<=5;j++){
   float t=j*.2f;
   auto p=root+d*t+bend*(4.f*t*(1.f-t));
   auto view=unit(cam.eye-p);
   auto side=unit(cross(view,d+bend*(4.f-8.f*t)),X);
   float half=w.width*(1.f-.97f*t);
   float radius=sqrt(sq(1.72f*half)+sq(pixel*1.39f));
   // SHADOW with E=2 has peak alpha .76 and a horizontal area
   // of .68 per half-width. Its vertical rolloff spans .245 UV.
   float coverage=min(1.f,half/(.76f*.68f*radius));
   auto i=u32(m.v.size());
   for(int k=0;k<2;k++)
    m.vertex(p+side*((k?1.f:-1.f)*radius),view,{float(k),1.f-.245f*coverage},{tone,SHADOW,2});
   if(j)m.transparent.insert(m.transparent.end(),{i-2,i-1,i,i-1,i+1,i});
  }
 }
}

// The close-up uses a short, loose part. Attachment and flow are defined
// in bind space, so even stray fibres keep their roots through the nod.
inline void groom(Piece&hair,vector<Wisp>&wisps){
 RNG rng(employee+1081);
 for(auto&v:hair.samples){
  auto p=v.p;
  float top=smoothstep(1.717f,1.779f,p.y);
  float brow=smoothstep(.086f,.121f,p.z)*(1.f-smoothstep(1.728f,1.758f,p.y));
  v.p.y-=top*(.0081f+.0035f*sin(p.x*86.f+p.z*39.f))+
         brow*(.0047f+.0035f*sin(p.x*129.f-.8f)+.00181f*sin(p.x*307.f));
  v.p.z+=brow*.0044f;
  v.c*=vec3(.399f,.431f,.443f);
 }
 auto lock=[&](vec3 root,vec3 n,vec3 d,vec3 curve,vec3 tint,float width){
  // Locks that cross the temples also narrow against bare skin.
  // Route them through the same filter as individual fringe hairs.
  auto tip=root+d;
  float temple=smoothstep(.038f,.065f,abs(tip.x));
  if(tip.z>.102f&&abs(tip.x)>.023f&&tip.y<1.7265f-.023f*temple){
   wisps.push_back({root,d,curve,tint,width*.45f});return;
  }
  if(hair.samples.size()+10>65535)return;
  auto axis=unit(cross(n,d),X);
  u16 start=u16(hair.samples.size());
  for(int j=0;j<=4;j++){
   float t=j*.25f;
   auto q=root+d*t+curve*(t*(1.f-t)*4.f);
   auto shade=tint*(.81f+.25f*sin(t*PI)+.17f*t);
   for(float sign:{-1.f,1.f}){
    auto p=q+axis*(sign*width*(1.f-.94f*t));
    hair.samples.push_back({p,unit(n+axis*(.33f*sign)-unit(d)*(.35f-.63f*t)),shade,Cycle::Hair,4,4,0});
   }
   if(j){
    auto k=u16(start+j*2);
    hair.indices.insert(hair.indices.end(),{u16(k-2),u16(k-1),k,u16(k-1),u16(k+1),k});
   }
  }
 };
 const auto count=hair.indices.size();
 map<pair<u16,u16>,int> edges;
 for(size_t i=0;i<count;i+=3){
  auto ix=hair.indices.data()+i;
  for(int k=0;k<3;k++){
   u16 a=ix[k],b=ix[(k+1)%3];edges[{min(a,b),max(a,b)}]++;
  }
  auto a=hair.samples[ix[0]],b=hair.samples[ix[1]],c=hair.samples[ix[2]];
  float area=length(cross(b.p-a.p,c.p-a.p))*.5f;
  int roots=min(64,int(area*41600.f+rng.f()));
  for(int j=0;j<roots;j++){
   float u=sqrt(rng.f()),v=u*rng.f();
   auto p=a.p*(1-u)+b.p*(u-v)+c.p*v;
   vec3 n=unit(a.n*(1-u)+b.n*(u-v)+c.n*v);
   float crest=smoothstep(1.684f,1.745f,p.y);
   float wave=.413f*sin(p.x*117.f+p.z*68.f)+.311f*cos(p.y*210.f+p.x*187.f);
   auto flow=mix(vec3(.091f,-1,-.38f),vec3(.93f+wave,.24f+wave,-.829f),crest);
   flow.x+=rng.range(-.42f,.42f);
   auto d=unit(flow-dot(flow,n)*n,Z);
   auto across=unit(cross(n,d),X);
   auto size=rng.range(.007f,.019f)*(1.f+crest*.49f);
   float arc=rng.range(.00089f,.00364f);
   if(rng.yes(.076f))arc*=1.83f;
   auto bend=arc*n+across*rng.range(-.0021f,.0021f);
   vec3 tone=(a.c+b.c+c.c)*rng.range(.237f,.61f);
   lock(p-n*.00041f,n,d*size,bend,tone,rng.range(.00021f,.00069f));
   if(crest>.44f&&rng.yes(.57f))lock(p+n*.0001f,n,d*(size*.87f)+across*.0017f,bend*.77f,
                                     tone*.87f,rng.range(.000134f,.000346f));
  }
 }
 // The wisps follow the open edge of the actual scalp mesh.
 for(auto&[edge,uses]:edges)if(uses==1){
  auto a=hair.samples[edge.first],b=hair.samples[edge.second];
  if(min(a.p.z,b.p.z)<.101f||min(a.p.y,b.p.y)<1.675f)continue;
  int bunches=int(distance(a.p,b.p)/.00176f);
  for(int k=0;k<bunches;k++){
   auto t=(float(k)+rng.f())/bunches;
   auto p=mix(a.p,b.p,t);
   float wave=sin(p.x*153.f+p.y*61.f);
   auto n=unit(vec3(8.15f*p.x,.42f,1.f));
   float h=rng.range(.0037f,.0123f)*(.87f+.228f*wave);
   float sweep=.279f+.393f*wave+rng.range(-.41f,.34f);
   int fibres=4+rng.i(5);
   for(int j=0;j<fibres;j++){
    float l=h*rng.range(.57f,1.31f);
    vec3 start=p+Y*.002f+X*rng.range(-.0028f,.0028f);
    vec3 tip=vec3(sweep+rng.range(-.41f,.41f),-1.f,.488f)*l;
    float curl=l*(-.211f+.154f*wave+rng.range(-.13f,.19f));
    vec3 bend=X*curl+n*rng.range(.00037f,.00181f);
    auto tint=a.c*rng.range(.81f,1.72f);
    wisps.push_back({start,tip,bend,tint,rng.range(.000078f,.000195f)});
   }
  }
 }
}

// The checkout spectacles share their dimensions with the everyday rig.
// Round the bridge into the acetate and curve the arms behind the lens
// before they flare towards the ears. At this scale the original four-sided
// temples would form a bright angular gap beside the clerk's cheek.
inline void spectacles(Piece&frame){
 frame={};
 auto tube=[&](auto curve,int steps,vec3 guide,vec2 radius,u8 slot,vec3 color){
  constexpr int facets=10;
  for(int j=0;j<=steps;j++){
   float t=float(j)/steps;
   auto center=curve(t);
   vec3 tangent=unit(curve(t+.001f)-curve(t-.001f));
   vec3 side=unit(cross(tangent,guide)),front=cross(side,tangent);
   u16 base=u16(frame.samples.size());
   for(int k=0;k<facets;k++){
    float a=2*PI*k/facets;
    auto d=front*(radius.x*cos(a))+side*(radius.y*sin(a));
    auto n=unit(front*(radius.y*cos(a))+side*(radius.x*sin(a)));
    frame.samples.push_back({center+d,n,color,slot,4,4,0});
    if(j){
     u16 h=base+k,i=base+(k+1)%facets;
     frame.indices.insert(frame.indices.end(),{u16(h-facets),u16(i-facets),h,h,u16(i-facets),i});
    }
   }
  }
 };
 tube([](float t){
  float x=t*2-1;
  return vec3(.0102f*x,1.6624f-.00292f*sq(x),.1675f-.0013f*sq(x));
 },19,Z,{.00184f,.00124f},Cycle::Rim,vec3(215));
 for(float side:{-1.f,1.f}){
  tube([&](float t){
   float a=2*PI*t;
   float x=side*.035f+.026f*sign(cos(a))*pow(abs(cos(a)),.67f);
   float y=1.655f+.018f*sign(sin(a))*pow(abs(sin(a)),.72f);
   return vec3(x,y,.167f-.012f*sq(x/.062f));
  },64,Z,{.00197f,.00136f},Cycle::Rim,vec3(214));
  tube([&](float t){
   vec3 a(.0595f,1.663f,.156f),b(.0686f,1.665f,.155f);
   vec3 c(.0682f,1.663f,.151f),d(.0774f,1.657f,.039f);
   return vec3(side,1,1)*mix(mix(mix(a,b,t),mix(b,c,t),t),mix(mix(b,c,t),mix(c,d,t),t),t);
  },29,Y,{.00163f,.00118f},Cycle::Rim,vec3(228));
  tube([&](float t){
   return vec3(side*(.0774f-.0018f*t),1.657f-.015f*t*t,.04f-.032f*t);
  },11,Y,{.00187f,.0013f},Cycle::Rim,vec3(197));
  tube([&](float t){
   return vec3(side*(.0632f+.0024f*t),1.6637f,.15709f-.00124f*t);
  },2,Y,{.00055f,.00049f},Cycle::Fixed,vec3(188,152,101));
 }
}

struct Actor {
 Crowd crowd;
 vector<Wisp> wisps;
 explicit Actor(const Crowd&extras){
  crowd.people[0]=wardrobe::cast(extras).people[0];
  auto&rig=crowd.people[0].mesh[0];
  rig[Cycle::Crop]=extras.people[0].mesh[0][Cycle::Crop];
  groom(rig[Cycle::Crop],wisps);
  spectacles(rig[Cycle::Specs]);
 }
};
inline const Actor& actor(const Crowd&extras){
 static const Actor close(extras);
 return close;
}

inline void detail(Mesh&m,const Cycle&rig,size_t first,size_t index){
 static const Face face(rig.mesh[0][Cycle::Body]);
 // Let the actual fibres carry highlights, keeping the crowd material's
 // repeating 4 mm groove below the close lens's resolving limit.
 for(size_t j=first;j<m.v.size();j++){
  auto&v=m.v[j];
  if((v.color>>24)==Cycle::Locks)v.uv.x=11.4f*v.uv.x+6.32f*v.uv.y;
 }
 face.pose(m,first,index);
}
}
#endif
