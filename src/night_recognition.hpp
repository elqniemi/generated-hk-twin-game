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
    // The source photograph has a long curl over one temple. Blend
    // adjacent bare forehead into that patch under the shorter crop.
    float patch=smoothstep(.031f,.044f,y)*smoothstep(.038f,.052f,p.x);
    auto photo=[&](vec2 q){
     auto c=source.pixel(q);
     if(patch>0.f)c=mix(c,source.pixel(q+vec2(.063f,.024f)),patch);
     return c;
    };
    vec2 dx(3.47f/source.w,0),dy(0,3.47f/source.h);
    vec3 base=photo(uv);
    auto surround=.25f*(photo(uv+dx)+photo(uv-dx)+photo(uv+dy)+photo(uv-dy));
    float brow=exp(-sq((x-.0315f)/.032f)-sq((y-.017f)/.011f));
    float forehead=smoothstep(.021f,.031f,y);
    float gain=.93f+.29f*brow+.29f*forehead;
    auto albedo=(base+gain*clamp(base-surround,vec3(-21),vec3(21)))*balance;
    albedo+=vec3(23,18,14)*brow*(1.f-smoothstep(69.f,129.f,base.y));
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
   float detail=max(max(.00054f*brow,.000511f*mouth),.000227f*smoothstep(.021f,.033f,y));
   float step=.00091f-detail+.00084f*smoothstep(.054f,.069f,x);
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

// Round the low-poly crown and both sideburns with Loop subdivision.
// Preserve the open scalp contour so there is a continuous line of
// roots across the forehead when the actor lifts his head.
inline void smoothCrop(Piece&hair){
 // At most one midpoint for every edge of the source triangles.
 if(hair.samples.size()+hair.indices.size()>65535)return;
 auto old=hair.samples;
 vector<u16> indices;indices.swap(hair.indices);
 struct Neighbours {int count=0;vec3 sum{},rim{};};
 struct Edge {u16 mid=0;int uses=0;vec3 sum{};};
 vector<Neighbours> around(old.size());
 map<pair<u16,u16>,Edge> edges;
 auto split=[&](u16 a,u16 b,u16 c){
  auto&edge=edges[{min(a,b),max(a,b)}];
  if(!edge.uses){
   auto v=old[a];
   v.p=.5f*(v.p+old[b].p);v.n=unit(v.n+old[b].n);v.c=.5f*(v.c+old[b].c);
   edge.mid=u16(hair.samples.size());hair.samples.push_back(v);
   around[a].count++;around[a].sum+=old[b].p;
   around[b].count++;around[b].sum+=old[a].p;
  }
  ++edge.uses;edge.sum+=old[c].p;
  return edge.mid;
 };
 hair.indices.reserve(indices.size()*4);
 for(size_t i=0;i<indices.size();i+=3){
  auto a=indices[i],b=indices[i+1],c=indices[i+2];
  auto h=split(a,b,c),j=split(b,c,a),k=split(c,a,b);
  hair.indices.insert(hair.indices.end(),{a,h,k,h,b,j,k,j,c,h,j,k});
 }
 for(auto&[ends,e]:edges){
  auto [a,b]=ends;
  auto&p=hair.samples[e.mid].p;
  if(e.uses==1){around[a].rim+=old[b].p;around[b].rim+=old[a].p;}
  else p=.75f*p+.125f*e.sum;
 }
 for(size_t i=0;i<old.size();i++){
  auto&n=around[i];auto&p=hair.samples[i].p;
  if(len2(n.rim)>0.f)p=.75f*p+.125f*n.rim;
  else if(n.count)p=mix(p,n.sum/float(n.count),n.count==3?.5625f:.375f);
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
 smoothCrop(hair);smoothCrop(hair);
 RNG curl(employee+12873);
 for(auto&v:hair.samples){
  auto p=v.p;
  float side=smoothstep(.058f,.07f,abs(p.x))*(1.f-smoothstep(1.634f,1.688f,p.y));
  float wave=.00132f*sin(p.x*97.f+p.z*81.f)+.00074f*sin(p.x*341.f+p.y*263.f);
  v.p.y+=.0081f*side+wave*smoothstep(.071f,.121f,p.z);
  v.c*=vec3(1.f)+side*vec3(2.97f,3.54f,3.78f);
  vec3 variation;for(int j=0;j<3;j++)variation[j]=curl.range(-.203f,.203f);
  v.n=unit(v.n+variation);
 }
 struct Seam {u16 a,b,inside;};
 map<pair<u16,u16>,pair<int,u16>> seam;
 for(size_t i=0;i<hair.indices.size();i+=3){
  auto ix=hair.indices.data()+i;
  for(int k=0;k<3;k++){
   u16 a=ix[k],b=ix[(k+1)%3];
   auto&e=seam[{min(a,b),max(a,b)}];e.first++;e.second=ix[(k+2)%3];
  }
 }
 vector<Seam> rim;
 for(auto&[edge,faces]:seam)if(faces.first==1)rim.push_back({edge.first,edge.second,faces.second});
 auto edgeDistanceSquared=[&](vec3 p){
  float best=sq(.021f);
  if(p.y>1.753f||p.z<.051f)return best;
  for(auto edge:rim){
   auto a=hair.samples[edge.a].p,ab=hair.samples[edge.b].p-a;
   float t=clamp(dot(p-a,ab)/max(len2(ab),1.e-9f),0.f,1.f);
   best=min(best,len2(p-a-t*ab));
  }
  return best;
 };
 // Show some scalp through the clipped temples. The individual
 // hairs regain their colour as they descend towards the ears.
 for(auto&v:hair.samples){
  float side=smoothstep(.043f,.068f,abs(v.p.x));
  float exposed=1.f-smoothstep(.001f,.004f+.009f*side,sqrt(edgeDistanceSquared(v.p)));
  v.c=mix(v.c,vec3(476,449,436),(.16f+.79f*side)*exposed);
 }
 auto lock=[&](vec3 root,vec3 n,vec3 d,vec3 curve,vec3 tint,float width){
  // Keep the larger, opaque locks away from the visible hairline.
  if(edgeDistanceSquared(root+d)<sq(.011f)||edgeDistanceSquared(root)<sq(.011f))return;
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
 for(size_t i=0;i<count;i+=3){
  auto ix=hair.indices.data()+i;
  auto a=hair.samples[ix[0]],b=hair.samples[ix[1]],c=hair.samples[ix[2]];
  float area=length(cross(b.p-a.p,c.p-a.p))*.5f;
  // The key light is reflected by many close, narrow locks over the
  // front of the crown. Concentrate limited 16-bit vertex space there.
  float forward=smoothstep(.018f,.082f,a.p.z)*smoothstep(1.69f,1.746f,a.p.y);
  float density=mix(29300.f,107000.f,forward);
  int roots=min(64,int(area*density+rng.f()));
  for(int j=0;j<roots;j++){
   float u=sqrt(rng.f()),v=u*rng.f();
   auto p=a.p*(1-u)+b.p*(u-v)+c.p*v;
   vec3 n=unit(a.n*(1-u)+b.n*(u-v)+c.n*v);
   float crest=smoothstep(1.684f,1.745f,p.y);
   float wave=.54f*sin(p.x*117.f+p.z*68.f)+.311f*cos(p.y*210.f+p.x*187.f);
   auto flow=mix(vec3(.091f,-1,-.38f),vec3(.43f+.96f*wave,.19f+.97f*wave,-.981f),crest);
   flow.x+=rng.range(-.42f,.42f);
   auto d=unit(flow-dot(flow,n)*n,Z);
   // The top has a loose part, with changing directions over short
   // distances. Break up broad parallel highlights between the tufts.
   float turn=.46f*sin(p.x*371.f+p.z*177.f)+.35f*cos(p.y*281.f-p.z*463.f);
   float swing=crest*(turn+curl.range(-.69f,.69f));
   d=unit(d*cos(swing)+cross(n,d)*sin(swing));
   auto across=unit(cross(n,d),X);
   auto size=rng.range(.005f,.0156f)*(1.f-.179f*crest);
   float arc=rng.range(.00057f,.00263f);
   if(rng.yes(.076f))arc*=1.76f;
   auto bend=arc*n+across*rng.range(-.0021f,.0021f);
   vec3 tone=(a.c+b.c+c.c)*rng.range(.237f,.61f);
   lock(p-n*.00041f,n,d*size,bend,tone,rng.range(.00024f,.00085f));
   if(crest>.44f&&rng.yes(.57f))lock(p+n*.0001f,n,d*(size*.87f)+across*.0017f,bend*.77f,
                                     tone*.87f,rng.range(.000134f,.000346f));
  }
 }
 // Give each small patch its own direction. Grow into the open side of
 // the seam, curving back towards the skin at different lengths.
 for(auto edge:rim){
  auto a=hair.samples[edge.a],b=hair.samples[edge.b];
  if(max(a.p.z,b.p.z)<.06f)continue;
  int patches=max(1,int(distance(a.p,b.p)/.00057f));
  auto along=unit(b.p-a.p);if(along.x<0.f)along=-along;
  for(int k=0;k<patches;k++){
   float t=(float(k)+rng.f())/patches;
   auto p=mix(a.p,b.p,t),n=unit(mix(a.n,b.n,t));
   auto out=unit(cross(along,n),-Y);
   if(dot(out,hair.samples[edge.inside].p-p)>0.f)out=-out;
   float front=smoothstep(.095f,.133f,p.z);
   float swing=.74f*sin(p.x*219.f+p.y*91.f)+.237f*cos(p.z*432.f+p.x*133.f);
   float sweep=swing+rng.range(-.51f,.54f);
   float wave=.65f*sin(p.x*173.f+p.y*82.f)+.37f*cos(p.z*189.f+p.y*207.f);
   float h=rng.range(.0024f,.0062f)*(.833f+.18f*front+.38f*wave);
   float side=smoothstep(.047f,.066f,abs(p.x));
   int fibres=2+rng.i(4)+int(1.41f*wave+2.17f*side);
   for(int f=0;f<fibres;f++){
    float inward=rng.range(.0017f,.0047f)+.0053f*side;
    float reach=h*rng.range(.43f,1.34f)*(1.f-.18f*side);
    float shift=rng.range(-.00167f,.00167f);
    auto root=p-out*inward+along*shift+n*.00048f;
    float drift=sweep+rng.range(-.38f,.38f);
    drift=mix(drift,-sign(along.y)*.87f,side*.54f);
    auto d=out*(inward+reach)+along*(drift*(inward+.74f*reach))+n*reach*.294f;
    float curl=rng.range(-.0021f,.0021f)-swing*.00148f;
    auto bend=along*curl+n*rng.range(.00037f,.00189f);
    auto tone=vec3(rng.range(51.f,128.f)+54.f*side);
    wisps.push_back({root,d,bend,tone,rng.range(.000084f,.000204f)*(1.f-.31f*side)});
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
 // Warp the crowd material's 4 mm grooves across the part. At the
 // clipped temples, filter them out entirely and let each wisp carry
 // its own highlight. The depth coordinate is stored in the cloth key.
 for(size_t j=first;j<m.v.size();j++){
  auto&v=m.v[j];
  if((v.color>>24)==Cycle::Locks){
   float x=v.uv.x,y=v.uv.y,z=v.emit-round(v.emit);
   float crest=smoothstep(1.711f,1.744f,y)*(1.f-smoothstep(.04f,.068f,abs(x)));
   float flow=7.6f*x+1.39f*y+.024f*sin(x*137.f+z*85.f)+.019f*sin(y*181.f-x*98.f);
   float side=37.f*x+19.f*(y-1.715f)+1.39f*1.715f;
   v.uv.x=mix(side,flow,crest);
  }
 }
 face.pose(m,first,index);
}
}
#endif
