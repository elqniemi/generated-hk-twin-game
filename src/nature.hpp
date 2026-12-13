#pragma once
// Included immediately after Surface in terrain.hpp. Use only map identities
// and discrete slots as random stream keys, independent of tile build order.
namespace nature {
constexpr int foliage=34, bark=35, trail=36, granite=37, soil=38;
constexpr u32 lugardViaduct=776756376u;
struct Habitat{
 Pack pack;
 unordered_map<u32,u8> ways;
 vector<u32> clearings,transport,woodlands;
 static bool inGrid(const vector<u32>&grid,vec3 p,float cellSize){
  u32 cell=(u32(int(floor(p.x/cellSize)))<<16)|u16(int(floor(p.z/cellSize)));
  return std::binary_search(grid.begin(),grid.end(),cell);
 }
 bool low(vec3 p)const{return inGrid(clearings,p,4.f);}
 bool paved(vec3 p)const{return inGrid(transport,p,5.f);}
 Habitat(){
  pack.open("nature");
  auto data=pack.decode({-32768,-32768});Reader r(data);
  auto grid=[&](int z,vector<u32>&out){
   auto raw=pack.decode({-32768,z});
   if(raw.empty()||raw.size()%4)throw std::runtime_error("Invalid nature grid");
   out.resize(raw.size()/4);memcpy(out.data(),raw.data(),raw.size());
  };
  grid(-32767,clearings);grid(-32766,transport);grid(-32765,woodlands);
  ways.reserve(data.size()/5);
  while(r.more()){
   u32 id=r.get<u32>();ways[id]=r.get<u8>();
  }
 }
};
inline const Habitat& habitat(){static const Habitat data;return data;}
inline Mesh& nearby(Groups&g,vec3 p){return g.get(horiz(p),32.f);}
inline u32 slot(vec3 p){
 return hash32(u32(int(round(p.x*10)))*0x9e3779b9u^u32(int(round(p.z*10)))*0x85ebca6bu);
}

// The stem sits at the centre of the bottom UV edge. Torsion across the
// growing tip and smoothly varying radial normals break up grazing views.
// Larger limbs have a central ridge, with two wings on either side.
inline void spray(Mesh&m,vec3 base,vec3 w,vec3 h,int cell,vec3 tint,float twist,float bow){
 if(cell==7)cell=5;
 vec2 uv=vec2(cell%4,cell/4)*.25f;
 vec3 side=unit(w),lean=unit(horiz(h),out(side));
 vec3 axis=unit(cross(side,h),out(side));
 if(axis.y<0)axis=-axis;
 vec3 n=lean*.49f+Y*.09f;
 float trim=cell==3||cell==10?.35f:cell<3?.2f:.09f;
 int sections=bow!=0?2:1;
 for(int k=0;k<=sections;k++){
  float u=float(k)/sections,t=u*2.f-1.f;
  float root=t*(1.f-trim);
  vec3 b=base+w*(root*.5f);
  vec3 q=base+w*(t*.5f)+h+axis*(bow*(1-t*t)+twist*t);
  vec3 normal=n+side*(t*.72f);
  m.vertex(b,normal,uv+vec2(.125f+root*.122f,.247f),{tint*.51f,foliage});
  m.vertex(q,normal+Y*.66f,uv+vec2(.003f+u*.244f,.003f),{tint,foliage});
  if(k){
   u32 j=m.v.size()-4;
   m.idx.insert(m.idx.end(),{j,j+2,j+3,j,j+3,j+1});
  }
 }
}
inline void shoot(Mesh&m,vec3 base,vec3 w,vec3 h,int cell,vec3 tint){
 spray(m,base,w,h,cell,tint,length(w)*.084f,0);
}
// The fern rachis bends through a shoulder. Each compound frond carries a
// separate azimuth and droop, and a distinct pair of swept pinna normals.
inline void fern(Mesh&m,vec3 p,u32 id,float h,vec3 facing,int count){
 RNG rng(id+9861);
 float turn=yawOf(facing);
 for(int j=0;j<count;j++){
  float a=turn+(j-(count-1)*.5f)*1.04f+rng.range(-.32f,.32f);
  vec3 d=forward(a),s=out(d);
  float l=h*rng.range(.74f,1.13f);
  float bend=rng.range(.41f,.84f)+.53f*(j%2),angle=rng.range(-.22f,.22f);
  vec3 tint=mix(vec3(.69f,.84f,.77f),vec3(.98f,.94f,.65f),rng.f());
  for(int k=0;k<=2;k++){
   float t=k*.5f;
   vec3 mid=p-Y*.031f+l*((d+s*angle)*(.48f*t+.42f*t*t)+Y*(1.39f*t-bend*t*t));
   vec3 n=unit(Y*(.48f+.84f*t)-d*(1.39f-2*bend*t));
   for(float sign:{-1.f,1.f}){
    vec3 q=mid+(s+Y*angle)*l*sign*.158f;
    m.vertex(q,unit(n+s*sign*.47f),{.125f+sign*.122f,.747f-.244f*t},
             {tint*(.48f+.51f*t),foliage});
   }
   if(k){
    u32 v=m.v.size()-2;
    m.idx.insert(m.idx.end(),{v-2,v-1,v,v,v-1,v+1});
   }
  }
 }
}
inline void shrub(Mesh&m,vec3 p,u32 id,float h,int cell,int count=3){
 RNG rng(id);float angle=rng.f()*2*PI;
 vec3 tint=mix(vec3(.64f,.78f,.84f),vec3(1,.92f,.65f),rng.f());
 tint*=rng.range(.78f,1.04f);
 if(cell==8&&count>1){
  fern(m,p,id,h,forward(angle),count+1);return;
 }
 bool low=cell==8||cell==10;
 for(int i=0;i<count;i++){
  vec3 r=forward(angle+i*2.4f);
  float w=rng.range(.99f,1.43f),rise=rng.range(.78f,1.14f),lean=rng.range(.18f,.73f);
  // Taller shrubs form a whorl of different sprays. Ground-hugging grass
  // and ferns spread down the slope from a narrow, buried base.
  int variant=cell;
  if(cell==9&&i)variant=4+int(hash32(id+i)%3);
  spray(m,p-Y*h*(low?.11f:.036f),r*h*w,(Y*rise+out(r)*lean)*h,
        variant,tint,(i%2?.13f:-.11f)*h,0);
 }
}

// A rosette of broad, outward-bending leaves. Each blade has a separate
// direction, curvature and normal field, so it remains solid from above.
inline void rosette(Mesh&m,vec3 p,u32 id,float h){
 for(int i=0;i<5;i++){
  RNG rng(id+u32(i)*397u);
  float angle=i*2.4f+rng.range(-.31f,.31f);
  vec3 d=forward(angle),r=out(d);
  float length=h*rng.range(.55f,.81f),width=length*rng.range(.23f,.34f);
  float arch=rng.range(.9f,1.8f);
  vec3 tint=mix(vec3(.43f,.68f,.71f),vec3(.88f,.95f,.71f),rng.f());
  for(int j=0;j<=3;j++){
   float t=j/3.f;
   vec3 mid=p+length*(d*(.43f*t+.49f*t*t)+Y*(1.64f*t-arch*t*t*.68f));
   vec3 n=unit(Y*(.43f+.98f*t)-d*(1.64f-1.36f*arch*t));
   for(float side:{-1.f,1.f}){
    float roll=.21f*sin(2.4f*i+3.1f*t);
    vec3 q=mid+(r+Y*roll)*width*side*.5f;
    m.vertex(q,unit(n+r*.42f*side),{.875f+side*.122f,.749f-.248f*t},
             {tint*(.42f+.66f*t),foliage});
   }
   if(j){
    u32 k=m.v.size()-2;
    m.idx.insert(m.idx.end(),{k-2,k-1,k,k,k-1,k+1});
   }
  }
 }
}

// Transport a single bark seam around a tapered, curved axis. Shared rings
// eliminate the gaps and overlapping cylinders at the old branch joints.
struct Ring{vec3 p;float radius;};
template<size_t N>
inline void sweep(Mesh&m,const array<Ring,N>&path,int sides,vec3 wood){
 vec3 d=unit(path[1].p-path[0].p,Y),r=unit(cross(Y,d),X);
 float along=0,repeat=max(.17f,2*PI*path[0].radius*.81f);
 for(size_t k=0;k<N;k++){
  auto ring=path[k];
  if(k)along+=length(ring.p-path[k-1].p);
  vec3 prev=k?unit(ring.p-path[k-1].p,Y):d;
  vec3 next=k+1<N?unit(path[k+1].p-ring.p,Y):prev;
  d=unit(prev+next,Y);
  r=unit(r-d*dot(d,r),unit(cross(Y,d),X));
  vec3 s=cross(d,r);
  float light=k==0?.64f:k+1==N?.77f:.91f;
  for(int j=0;j<=sides;j++){
   float t=float(j)/sides,a=t*2*PI;
   vec3 n=r*cos(a)+s*sin(a);
   float flute=1+.088f*cos(a*3)+.05f*sin(a*5);
   m.vertex(ring.p+n*(flute*ring.radius),n,{t*repeat,-along*.61f},{wood*light,bark});
   if(k&&j){
    u32 q=m.v.size()-1,f=q-sides-1;
    m.idx.insert(m.idx.end(),{f-1,f,q,q,q-1,f-1});
   }
  }
 }
}
inline void limb(Mesh&m,vec3 a,vec3 b,float ra,float rb,int sides,vec3 tint){
 sweep<2>(m,{{{a,ra},{b,rb}}},sides,tint);
}
struct Tree{
 vec3 p,fork,tint,opening{0};
 float h,width,turn,radius;
 u32 id;
 Tree(vec3 pos,u32 seedId,float height):p(pos),h(height),id(seedId){
  RNG r(id);turn=r.f()*2*PI;
  width=h*r.range(.75f,1.147f);
  radius=h*r.range(.013f,.024f);
  float rise=r.range(.246f,.389f),lean=r.range(-.125f,.125f);
  fork=p+(Y*rise+forward(turn)*lean)*h;
  tint=mix(vec3(.6f,.735f,.82f),vec3(.99f,.94f,.66f),r.f());
  tint*=r.range(.78f,1.06f);
 }
 // Narrow survey crowns start higher up the stem. Keep measured height
 // and width while avoiding vertically stretched foliage on slender trees.
 vec3 branchPoint()const{
  float slender=1.f-smoothstep(.28f,.72f,width/max(h,.01f));
  return at(fork,max(fork.y,p.y+h*.54f*slender));
 }
 void crown(Mesh&m,int lod)const{canopy(m,lod,3);}
 void canopy(Mesh&m,int lod,int count)const{
  RNG rng(id+51);
  if(lod==0){
   // A folded ridge silhouette below the resolution of individual branches.
   spray(m,p,forward(turn)*width*1.41f,Y*h,rng.i(4),tint,width*.19f,0);
   return;
  }
  vec3 top=branchPoint();
  float rise=h+p.y-top.y;
  // The leader reaches survey height. Broad specimens spread out
  // lower lateral branches to form an irregular, rounded crown.
  float spread=smoothstep(.57f,1.36f,width/max(h,.01f));
  float narrow=1-smoothstep(.46f,.81f,width/max(h,.01f));
  for(int j=0;j<count;j++){
   float a=turn+j*(count==2?1.82f:2.0944f)+rng.range(-.28f,.28f);
   vec3 d=forward(a),s=out(d);
   float w=width*rng.range(.73f,.9f)*(1+narrow*.21f+spread*.075f);
   float reach=width*(j?rng.range(.24f,.39f):.12f);
   float up=rise*(j?rng.range(.61f,.85f)+narrow*.13f-spread*.09f:1.f);
   float roll=rng.range(-.12f,.12f);
   vec3 span=(s+Y*roll)*w;
   float twist=w*(j%2?.082f:-.077f);
   int cell=rng.i(4);
   float bend=lod==3?w*(j?.144f:.183f):0;
   spray(m,top-Y*.072f,span,Y*up+d*reach,cell,tint,twist,bend);
  }
  if(lod<=2){
   // Turn the top section relative to the foot so the far support
   // remains visible even when the lower edge is seen end-on.
   vec3 r=forward(turn)*radius*.96f,s=forward(turn+1.23f)*radius*.65f;
   m.quad(p-r-Y*.24f,p+r-Y*.24f,top+s+Y*.05f,top-s+Y*.05f,
          {0x827869,bark},{0,0},{.53f,rise*.55f});
  }
 }
 void detail(Mesh&m,bool close)const{
  RNG rng(id+174);
  vec3 wood=mix(vec3(.64f,.68f,.65f),vec3(1,.95f,.84f),rng.f());
  vec3 bend=forward(turn+1.4f)*radius*rng.range(.44f,1.03f);
  vec3 top=branchPoint();
  vec3 elbow=mix(p,top,.47f)+bend;
  float rise=h+p.y-top.y;
  vec3 lead=top+forward(turn)*width*.054f+Y*rise*.244f;
  if(close){
   sweep<6>(m,{{{p-Y*.29f,radius*1.53f},{p+Y*radius*1.6f,radius*1.21f},
                {elbow,radius},{mix(elbow,top,.61f)-bend*.24f,radius*.9f},
                {top,radius*.76f},{lead,radius*.21f}}},6,wood);
   for(int i=0;i<4;i++){
    vec3 d=forward(turn+1.571f*i);
    vec3 end=db.floorPoint(p+d*radius*rng.range(3.1f,6.f),-.056f);
    if(abs(end.y-p.y)<.53f)
     limb(m,p+Y*radius*2.5f,end,radius*.69f,radius*.16f,4,wood);
   }
  }else sweep<4>(m,{{{p-Y*.31f,radius*1.36f},{elbow,radius*1.11f},
                     {top,radius*.79f},{lead,radius*.21f}}},3,wood);
  int count=close?3:2;
  for(int i=0;i<count;i++){
   RNG b(id+u32(i)*31337u+623);
   vec3 d=forward(turn+2.4f*i+b.range(-.3f,.3f)),r=out(d);
   // Mature edge trees reach for light over the downhill opening. Keep
   // both the limb and its lower sprays well above the walking surface.
   bool over=i==0&&h>8.1f&&len2(opening)>.5f;
   if(over){d=opening;r=out(d);}
   vec3 a=mix(elbow,top,over?.14f:b.range(.66f,.99f));
   float reach=width*(over?.372f:b.range(.151f,.284f));
   float up=rise*(over?.153f:b.range(.27f,.52f));
   if(over)up=max(up,db.ground(a+d*reach)+3.36f-a.y);
   float kink=b.range(-.042f,.042f);
   vec3 mid=a+d*(reach*.38f)+r*width*kink+Y*up*(over?.83f:b.range(.52f,.73f));
   vec3 end=a+d*reach+Y*up;
   float base=radius*b.range(.42f,.68f);
   if(close||over){
    vec3 heel=mix(a,mid,.39f)-d*reach*.064f;
    sweep<4>(m,{{{a,base},{heel,base*.83f},{mid,base*.57f},{end,.023f}}},close?4:3,wood);
   }else sweep<3>(m,{{{a,base},{mid,base*.57f},{end,.023f}}},3,wood);
   float size=min(width*.53f,rise*.87f)*b.range(.86f,1.03f);
   int cell=size>2.42f?b.i(4):4+b.i(3);
   // The leaf mass straddles the last fork. A second, differently rolled
   // spray hides neither fork behind a paper-thin edge when viewed uphill.
   vec3 axis=(end-mid)+(d*.37f+Y*.38f+r*kink)*size;
   spray(m,mid,r*size,axis,cell,tint*.91f,size*.113f,close?size*.162f:0);
   vec3 crossSpan=(d-r*.29f+Y*.17f)*(.85f*size);
   vec3 outward=(r*(i%2?.34f:-.34f)+d*.16f+Y*.42f)*size;
   spray(m,end,crossSpan,outward,size>2.42f?b.i(4):4+b.i(3),tint*.99f,
         .084f*size,(over||close)?.116f*size:0);
   if(over){
    vec3 twig=mid+(r*.31f+d*.17f+Y*.08f)*size;
    limb(m,mid,twig,base*.46f,.012f,3,wood);
    spray(m,twig,d*size*.63f,(r*.34f-Y*.116f)*size,size>2.63f?1:5,
          tint*.78f,-.059f*size,.117f*size);
    shoot(m,end,r*size*.54f,(d*.29f-Y*.12f)*size,size>2.73f?3:4,tint*.88f);
   }
   if(close){
    // Offset daughter fork with a second layer of smaller terminal leaves.
    float side=i%2?1.f:-1.f;
    vec3 twig=mid+(d*.17f+r*side*.33f+Y*.21f)*size;
    limb(m,mid,twig,base*.44f,.012f,3,wood);
    shoot(m,twig,d*size*.68f,(Y*.35f+r*side*.36f)*size,4+b.i(3),tint*.86f);
    shoot(m,mid,r*size*.7f,(Y*.52f+d*.37f)*size,b.i(4),tint*.78f);
   }
  }
 }
};

inline void rock(Mesh&m,vec3 p,u32 id,float size,float aspect=1.f){
 RNG rng(id);
 vec3 r=forward(rng.f()*PI),d=out(r);
 float w=size*rng.range(.55f,1.09f),h=size*aspect*rng.range(.48f,1.17f);
 vec3 top=p+(Y*h+r*size*.16f)*.74f;
 vec3 tint=mix(vec3(.64f,.65f,.62f),vec3(1,.95f,.89f),rng.f());
 int count=size>=.79f?8:size>.34f?6:size>.22f?5:4;
 // The loose, tumbled stones in a verge share vertices across their
 // rounded shoulders. Larger granite outcrops retain fracture planes.
 if(size<.79f){
  bool shoulder=size>.23f;
  auto point=[&](vec3 q,vec3 n,float value){
   vec3 v=q-p;
   vec2 st(dot(r,v)+v.y*.57f,dot(d,v)-v.y*.38f);
   m.vertex(q,n,st*.51f,{value*tint,granite});
  };
  u32 bottom=m.v.size(),cap=bottom+1;
  point(p-Y*size*1.14f,-Y,.56f);
  point(p+(top-p)*.89f,Y,1.f);
  u32 rim=bottom+2,span=shoulder?2:1;
  float tilt=rng.range(-.16f,.16f);
  for(int i=0;i<count;i++){
   float t=(i+rng.range(-.15f,.15f))*2*PI/count;
   vec3 radial=(r*cos(t)*w+d*sin(t)*size)*rng.range(.76f,1.08f);
   vec3 normal=unit(r*cos(t)*size+d*sin(t)*w);
   float lift=rng.range(.037f,.24f)+tilt*cos(t);
   point(p+radial+Y*h*lift,unit(normal+Y*(.14f+lift)),.79f);
   if(shoulder){
    float slope=rng.range(.49f,.81f);
    vec3 q=p+radial*slope+r*size*.063f+Y*h*(.45f+lift*.48f);
    point(q,unit(normal*slope+Y*.73f),.95f);
   }
   u32 j=rim+i*span,k=rim+((i+1)%count)*span;
   m.idx.insert(m.idx.end(),{j,bottom,k});
   if(shoulder)m.idx.insert(m.idx.end(),{j,k,j+1,j+1,k,k+1,j+1,k+1,cap});
   else m.idx.insert(m.idx.end(),{j,k,cap});
  }
  return;
 }
 auto face=[&](vec3 a,vec3 b,vec3 c,float value){
  vec3 n=unit(cross(b-a,c-a),Y);
  if(dot(n,a-p)<0)n=-n;
  u32 start=m.v.size();
  for(vec3 q:{a,b,c}){
   vec3 v=q-p;
   vec2 st=abs(n.y)>.58f?vec2(dot(r,v),dot(d,v)):
             abs(dot(n,r))>.68f?vec2(dot(d,v),v.y):vec2(dot(r,v),v.y);
   vec3 normal=unit(n+unit(v,Y)*.91f,Y);
   m.vertex(q,normal,st*.51f,{value*tint,granite});
  }
  m.idx.insert(m.idx.end(),{start,start+1,start+2});
 };
 vec3 lower[8],upper[8],shoulder[8];
 for(int i=0;i<count;i++){
  float t=(i+rng.range(-.18f,.18f))*2*PI/count;
  vec3 radial=(r*cos(t)*w+d*sin(t)*size)*rng.range(.78f,1.13f);
  lower[i]=p+radial-Y*size*.61f;
  lower[i].y=min(lower[i].y,db.ground(lower[i])-.057f);
  float taper=rng.range(.58f,1.03f),rise=rng.range(.27f,.61f);
  upper[i]=p+radial*taper+Y*h*rise;
  shoulder[i]=mix(upper[i],top,.32f)+Y*h*(.085f+.042f*sin(t*3.f));
 }
 for(int i=0;i<count;i++){
  int j=(i+1)%count;
  face(lower[i],upper[i],lower[j],.73f);
  face(lower[j],upper[i],upper[j],.83f);
  face(upper[i],shoulder[i],upper[j],.91f);
  face(upper[j],shoulder[i],shoulder[j],.94f);
  face(shoulder[i],top,shoulder[j],1);
 }
}
} // namespace nature
inline void tree(Mesh&m,vec3 p,u32 id,float h,bool close){
 // Keep the synthetic park-edge planting from crossing the direction
 // boards at the start of Lugard Road. Mapped individual trees take priority.
 if(!close&&dist(p,{-1559.86f,0,5279.16f})<2.1f)return;
 nature::Tree t(p,id,h);t.crown(m,3);t.detail(m,close);
}
namespace nature {
// A low drainage channel at the uphill edge of the paved contour walk.
inline void channel(Mesh&m,vec3 a,vec3 b,vec3 left,vec3 right,u32 id){
 int count=max(1,int(ceil(dist(a,b)/2.75f)));
 auto edge=[&](int i,float factor){
  return db.floorPoint(mix(a+left*factor,b+right*factor,float(i)/count),.063f);
 };
 for(int i=0;i<count;i++){
  vec3 p=edge(i,.91f),q=edge(i+1,.91f),v=edge(i+1,1.02f),u=edge(i,1.02f);
  m.quad(p,q,v,u,{0x615e52,CONCRETE},{0,0},{dist(p,q)*.4f,.12f});
  m.bar(p+Y*.006f,q+Y*.006f,.061f,.037f,{0x9b9587,SLAB});
  m.bar(u+Y*.064f,v+Y*.064f,.115f,.165f,{0xb9b59e,CONCRETE});
  if(dist(p,q)>.82f&&hash32(id+i)%5==0){
   vec3 d=unit(q-p);
   vec3 c=(p+q+v+u)*.25f+Y*.031f;
   vec3 side=unit(out(d));
   m.box3(c,d*.43f,Y*.031f,side*.138f,0x231f19);
   for(int j=-4;j<=4;j++)m.box3(c+d*(j*.041f)+Y*.026f,d*.022f,Y*.019f,side*.143f,0x746e5f);
  }
 }
}

inline void parapet(Mesh&m,vec3 a,vec3 b,vec3 sideA,vec3 sideB,bool stone){
 float length=dist(a,b);int count=max(1,int(ceil(length/2.36f)));
 vec3 d=unit(b-a);
 auto point=[&](int i){
  float t=float(i)/count;
  return db.floorPoint(mix(a+sideA,b+sideB,t),.045f);
 };
 vec3 p=point(0);
 Paint rail(stone?0xc7c5b6:0x564633,stone?CONCRETE:bark);
 for(int i=1;i<=count;i++){
  vec3 q=point(i);
  if(stone){
   m.box(p+Y*.42f,d,.158f,1.27f,.16f,{0xb7b6ac,CONCRETE});
   m.box(p+Y*1.065f,d,.181f,.064f,.185f,{0xd8d7ce,SLAB});
   m.bar(p+Y*.073f,q+Y*.073f,.21f,.27f,{0x8c877f,CONCRETE});
   for(float h:{.39f,.68f,.962f})m.bar(p+Y*h,q+Y*h,.079f,.081f,rail);
  }else{
   m.box(p+Y*.37f,d,.105f,1.31f,.108f,rail);
   for(float h:{.48f,.94f})m.bar(p+Y*h,q+Y*h,.102f,.087f,rail);
  }
  p=q;
 }
}
// Terraces and ledges use the original 5 m DTM. Interpolate the same
// rounded normals used by Surface::terrain on both sides of the trail.
inline u32 groundNormal(vec3 p){
 float x=p.x*.2f,z=p.z*.2f;
 int i=int(floor(x)),j=int(floor(z));x-=i;z-=j;
 auto sample=[](int a,int b){
  return unit(vec3(db.grid(a-1,b)-db.grid(a+1,b),10,db.grid(a,b-1)-db.grid(a,b+1)));
 };
 vec3 side=sample(i+1,j),end=sample(i,j+1);
 vec3 n=x+z<1?sample(i,j)*(1-x-z)+side*x+end*z:
              sample(i+1,j+1)*(x+z-1)+side*(1-z)+end*(1-x);
 return packSnorm4x8(vec4(n,0));
}

// Small pendent sprays grow out of the bank instead of passing through
// it. Their bases follow individual terrain triangles even across a fold.
inline void bank(Groups&groups,vec3 c,vec3 side,float half,u32 id){
 RNG rng(id^0xab391u);
 vec3 edge=c+side*half;
 vec3 p=db.floorPoint(edge+side*rng.range(.44f,1.31f));
 float rise=p.y-db.ground(edge);
 if(rise<.23f)return;
 vec3 along=out(side);
 Mesh&m=groups.detail(horiz(p));
 float size=rng.range(.37f,.83f);
 if(rng.yes(.39f)){
  rock(m,p-Y*size*.18f,id+53,size*.87f,.67f);
  vec3 toe=db.floorPoint(p-side*size*.48f+along*size*.57f);
  rock(m,toe-Y*.05f,id+54,size*.37f,.73f);
 }
 fern(m,p,id,size,-side,5);
 float u=rng.range(-.46f,.46f),v=rng.range(-.21f,.54f);
 vec3 q=db.floorPoint(p+along*u+side*v);
 shrub(m,q,id+199,size*1.04f,id%2?10:5,2);
}
// Low, wind-clipped growth on the outer face of the lookout. The rail
// and the harbour horizon stay visible above the clumps.
inline void lookoutBank(Mesh&m,vec3 c,vec3 side,u32 id){
 RNG rng(id+1184);
 for(int j=0;j<4;j++){
  float along=rng.range(-.64f,.64f);
  vec3 p=db.floorPoint(c+side*(2.61f+j*.97f)+out(side)*along);
  float h=min(rng.range(.61f,1.3f),db.ground(c)+.61f-p.y);
  if(h<.23f)continue;
  shrub(m,p,id+j,h,j%2?9:5,3);
  if(j==0)shrub(m,p,id+33,h*.65f,10,2);
 }
}
inline void verge(Groups&groups,vec3 a,vec3 b,float half,u32 id,bool walk){
 vec3 d=unit(b-a),r=out(d);float l=dist(a,b);
 int slots=int(ceil(l/1.36f));
 for(int i=0;i<slots;i++){
  RNG rng(id+u32(i)*4051u);
  if(!rng.yes(l/(slots*1.36f)))continue;
  vec3 c=a+d*(l*(i+rng.range(.16f,.84f))/slots);
  if(habitat().paved(c))continue;
  bool junction=habitat().low(c);
  if(dist(c,{3338,0,4066})>24&&(i+id)%3){
   bank(groups,c,r,half,id+i*77u);
   bank(groups,c,-r,half,id+i*77u+1);
  }
  float sign=rng.yes(.5f)?1.f:-1.f;
  for(float side:{sign,-sign}){
   if(side!=sign&&!rng.yes(.6f))continue;
   vec3 s=side*r;
   vec3 p=db.floorPoint(c+s*(half+rng.range(.08f,.51f)));
   Mesh&m=nearby(groups,p);
   bool ledge=junction||dist(p,{3338,0,4066})<21||dist(p,{3532,0,4427})<8||
               (dist(p,{-1830,0,4521})<19&&p.y<db.ground(c)+.12f);
   float h=rng.range(.22f,ledge?.43f:.82f);
   u32 motif=rng.next();
   Mesh&close=groups.detail(horiz(p));
   shrub(close,p,motif,h,rng.yes(.67f)||ledge?10:8,2);
   if(!ledge){
    vec3 q=db.floorPoint(c+s*(half+rng.range(.79f,1.64f)));
    float middle=rng.range(.52f,1.47f);
    if(motif%13==0)rosette(close,q,motif+1,middle);
    else if(rng.yes(.76f))shrub(m,q,motif+1,middle,9,2);
    else shrub(close,q,motif+1,middle,8,2);
    vec3 high=db.floorPoint(c+s*(half+rng.range(1.84f,3.22f)));
    if(rng.yes(.78f)){
     float tall=rng.range(1.13f,2.47f);
     shrub(m,high,motif+2,tall,rng.yes(.77f)?9:4,2);
    }
    if(rng.yes(.24f))rock(m,q,motif+3,rng.range(.35f,.86f));
   }
   // Tufts follow the worn margin, with a separate random stream so
   // nearby rocks and understorey are stable when the tufts change.
   if(!walk&&!ledge&&motif%4!=0){
    RNG small(motif^0x4912acfu);
    float along=small.range(-.57f,.57f),inset=small.range(-.19f,.12f);
    vec3 toe=db.floorPoint(c+d*along+s*(half+inset));
    shrub(close,toe,motif+35,small.range(.109f,.31f),10,2);
    if(motif%5==1){
     vec3 stone=db.floorPoint(toe+d*.154f-s*.11f);
     rock(close,stone,motif+36,small.range(.068f,.157f),.61f);
    }
   }
   if(!walk&&!junction&&rng.yes(.44f)){
    vec3 q=db.floorPoint(c+s*(half+rng.range(-.11f,.18f)));
    rock(close,q,motif+4,rng.range(.09f,.41f));
   }
  }
 }
}
inline void steps(Mesh&terrain,Groups&groups,const Feature&f,int lod){
 for(size_t i=1;i<f.p.size();i++){
  vec3 a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.07f)continue;
  vec3 d=unit(b-a),r=out(d);
  Surface::strip(terrain,a-d*.07f,b+d*.07f,r,f.a,.044f,{0xa99c82,SLAB});
  if(lod<2)continue;
  // The mapped flight starts in the carriageway where Mount Austin Road
  // and Lugard Road share a node. Keep the tread overlay off the road.
  if(f.id==99294548u&&i==1)continue;
  Mesh&m=nearby(groups,(a+b)*.5f);
  float rise=abs(db.ground(b)-db.ground(a));
  int count=clamp(int(ceil(max(rise/.157f,l/.54f))),1,min(250,1+int(l/.205f)));
  for(int j=0;j<count;j++){
   vec3 p=mix(a,b,float(j)/count),q=mix(a,b,float(j+1)/count);
   vec3 w=r*f.a*.5f;
   auto lip=[&](vec3 v){return max(db.ground(p+v),db.ground(q+v))+.088f;};
   float left=lip(-w),right=lip(w);
   vec3 x=at(p-w,left),y=at(p+w,right),z=at(q+w,right),t=at(q-w,left);
   Paint stone(hash32(f.id+u32(j))%3?0xc0b29d:0xaca38f,SLAB);
   m.quad(x,y,z,t,stone,{0,0},{f.a*.55f,dist(p,q)*.54f});
   for(auto edge:{pair{x,y},pair{z,t},pair{y,z},pair{t,x}}){
    auto s=edge.first,e=edge.second;
    vec3 drop=Y*max(.18f,abs(db.ground(p)-db.ground(q))+.08f);
    m.quad(s-drop,e-drop,e,s,{0x887866,CONCRETE});
   }
  }
  if(f.b>0)parapet(m,a,b,r*f.a*.5f,r*f.a*.5f,false);
  if(f.id!=99294548u)verge(groups,a,b,f.a*.5f,f.id^slot(a),false);
 }
}
inline void furniture(Mesh&m,const Feature&f){
 vec3 p=db.floorPoint(f.p.front());
 if(f.sub==2){
  // Black and white cylindrical trig pillar and bronze station disc.
  m.block(p-Y*.045f,.84f,.34f,.84f,{0xbbb5a9,CONCRETE});
  m.tube(p,p+Y*.98f,.244f,.233f,{0xe6e1d3,PLASTER},12);
  m.tube(p+Y*.978f,p+Y*1.35f,.239f,.232f,0x20201f,12);
  m.tube(p+Y*1.35f,p+Y*1.38f,.085f,.085f,{0xb9965d,METAL});
  if(!f.name.empty())m.sign(p-Z*.247f+Y*.7f,-X,.24f,.105f,f.name,0x262420,.04f);
 }else if(f.sub==3){
  rock(m,p,f.id,1.91f);
 }else{
  vec3 r=unit(vec3(f.a,0,f.b)),n=out(r);
  if(f.sub==4){
   r=out(r);n=out(r);
   m.box(p+Y*.36f,r,.226f,1.08f,.185f,{0xc8beac,CONCRETE});
   m.box(p+Y*.9f,r,.235f,.033f,.19f,0xb7aa95);
   for(float s:{-1.f,1.f}){
    auto q=p+n*.098f*s+Y*.74f;
    m.rect(q,r*.214f*s,Y*.242f,0xf2eed5);
    m.rect(q+n*s*.003f+Y*.075f,r*.205f*s,Y*.072f,0xc45c27);
    m.sign(q+n*s*.007f-Y*.033f,r*s,.195f,.105f,f.name,0x1e231e,.02f);
   }
  }else{
   if(f.name.find("Sir Cecil")!=string::npos){r=unit(r+n*1.7f);n=out(r);}
   m.box(p+Y*1.015f,r,.123f,2.52f,.119f,{0x805a36,bark});
   vec3 q=p+Y*1.985f;
   m.box(q,r,1.58f,.392f,.162f,{0xb19869,bark});
   // A few OSM names use characters absent from the bundled glyph table.
   // Keep the readable line instead of rendering a row of missing glyphs.
   string label;
   for(const auto&line:split(f.name,'|')){
    bool usable=true;
    for(u32 ch:utf8(line))if(!db.glyphs.count(ch))usable=false;
    if(usable){if(!label.empty())label+='|';label+=line;}
   }
   for(float s:{-1.f,1.f}){
    vec3 face=q+n*.088f*s;
    m.rect(face,r*1.53f*s,Y*.348f,0x27483a);
    m.sign(face+n*s*.005f,r*s,1.42f,.285f,label,0xfff1c8,.11f);
   }
  }
 }
}
inline void cover(Mesh&terrain,Groups&details,Key k,int lod,const u8*mask){
 vec3 o=corner(k);
 // Tint only the existing DTM. Never write into a road, façade or water
 // material, or draw another coplanar forest floor. Include the coarse
 // grid to avoid a band of bright grass appearing on the distant ridge.
 for(auto&v:terrain.v){
  int mat=v.color>>24;if(mat!=GRASS&&mat!=GROUND)continue;
  vec3 q=(v.pos-o)*.2f;
  int i=clamp(int(q.x),0,32),j=clamp(int(q.z),0,32);
  int land=mask[j*33+i]&7;if(!land)continue;
  vec3 tint=rgb(land==1?0xd0d5cc:land==2?0xd4e7de:land==3?0x7e8d55:0xe9e0b5);
  float variation=.927f+(hash32(slot(v.pos))%501)*.00029f;
  v.color=Paint(tint*variation,land==3?mat:soil).pack();
 }
 for(int z=0;z<32;z++)for(int x=0;x<32;x++){
  int sample=mask[z*33+x],land=sample&7;if(!land||(sample&8))continue;
  vec3 anchor=o+vec3(x*5+2.5f,0,z*5+2.5f);
  u32 id=slot(anchor);
  RNG rng(id);
  float rank=rng.f();
  if(lod==0&&rank>.104f)continue;
  if(lod==1&&rank>.175f)continue;
  float xoff=rng.range(-1.54f,1.54f),zoff=rng.range(-1.54f,1.54f);
  vec3 p=db.floorPoint(anchor+vec3(xoff,0,zoff));
  if(p.y<1.6f||(p.x>-1440&&p.x<-1405&&p.z>5312&&p.z<5328))continue;
  if(sample&16){
   if(lod>=2&&rank<.47f){
    Mesh&m=nearby(details,p);
    shrub(m,p,id,rng.range(.19f,.58f),10,2);
    if(rank<.13f)rock(m,p,id+99,rng.range(.21f,.54f));
   }
   continue;
  }
  if(land==1&&rank<.59f){
   float h=rng.range(5.15f,11.56f);
   Tree t(p,id,h);
   // Only the sparse ridge tier persists to the horizon. The denser
   // branch geometry is limited to route edges and a few exposed trees.
   bool edge=false;
   if(lod>=2){
    int i=z*33+x;
    edge=((mask[i+1]|mask[i+33]|mask[i+34]|mask[i-(x?1:0)]|
           mask[i-(z?33:0)])&8)!=0;
    if(edge&&h>8.1f){
     vec3 gap=vec3(0);
     if(mask[i+1]&8)gap+=X;
     if(mask[i+33]&8)gap+=Z;
     if(x&&(mask[i-1]&8))gap-=X;
     if(z&&(mask[i-33]&8))gap-=Z;
     if(len2(gap)>.1f){
      vec3 d=unit(gap);
      if(db.ground(p+d*4.f)<p.y-.65f)t.opening=d;
     }
    }
   }
   if(rank<.175f)t.canopy(terrain,lod?1:0,2);
   else if(lod>=2)t.canopy(nearby(details,p),edge?3:1,edge?3:2);
   if(lod>=2){
    Mesh&m=nearby(details,p);
    if(edge||rank<.011f)t.detail(m,edge&&rank<.042f);
    if(rng.yes(.61f))shrub(m,db.floorPoint(p+forward(t.turn)*1.12f),id+5,rng.range(.8f,2.82f),9,2);
    if(edge&&rng.yes(.59f))shrub(m,db.floorPoint(p-forward(t.turn)*1.29f),id+8,rng.range(1.37f,3.98f),4+int(id%3),2);
   }
  }else if(land==2){
   shrub(rank<.19f?terrain:nearby(details,p),p,id,rng.range(1.25f,3.54f),9,2);
  }else if(land==4){
   if(lod>=2&&rank<.37f)rock(nearby(details,p),p,id,rng.range(.58f,2.13f));
  }
  if(lod>=2&&land!=4&&rng.yes(.47f)){
   vec3 q=db.floorPoint(p+forward(rng.f()*2*PI)*1.16f);
   float h=rng.range(.43f,1.37f);
   shrub(nearby(details,q),q,id+6,h,land==3?10:rng.yes(.46f)?6:9,2);
  }
 }
}
} // namespace nature

// Only skip the plain lawn if the source polygon is covered by the habitat.
inline bool naturePark(const Feature&f){
 if(f.sub!=1)return false;
 const auto&ids=nature::habitat().woodlands;
 return std::binary_search(ids.begin(),ids.end(),f.id);
}

// Only tagged mountain segments replace the generic paved path. This includes
// Lugard Road's contour viaducts, where a constant elevated road offset would
// leave an inaccessible 5.4 m step at each end.
inline bool natureRoad(Mesh&terrain,Groups&details,const Feature&f,int lod){
 if(f.sub<7||f.sub>8||(f.flags&64))return false;
 // This viaduct hugs the surveyed hillside. Its generic bridge profile
 // would put a second deck above the lookout and its approach.
 if((f.flags&32)&&f.id!=nature::lugardViaduct)return false;
 const auto&ways=nature::habitat().ways;
 auto it=ways.find(f.id);if(it==ways.end())return false;
 bool walk=it->second==3,earth=it->second==1;
 float half=walk?1.69f:clamp(f.a*.5f,.39f,2.5f);
 auto width=[&](vec3 p){
  if(!earth)return half;
  return half*(.82f+.22f*(hash32(nature::slot(p))%1024)/1024.f);
 };
 for(size_t i=1;i<f.p.size();i++){
  vec3 a=horiz(f.p[i-1]),b=horiz(f.p[i]);float l=dist(a,b);if(l<.045f)continue;
  vec3 d=unit(b-a),r=out(d);
  auto miter=[&](vec3 tangent){
   vec3 n=unit(r+out(unit(tangent)),r);
   return n/max(.64f,dot(n,r));
  };
  vec3 left=i>1?miter(a-horiz(f.p[i-2])):r;
  vec3 right=i+1<f.p.size()?miter(horiz(f.p[i+1])-b):r;
  vec3 p=a-d*(i==1?.18f:.012f),q=b+d*(i+1==f.p.size()?.18f:.012f);
  vec3 w=left*width(a),v=right*width(b);
  if(earth){
   w*=1.43f;v*=1.43f;
   size_t start=terrain.v.size();
   // A shallow crown lets the worn centre of either path cover the
   // neighbouring verge at a fork. Keep the extra split local to the
   // mapped junctions and avoid a second material or depth pass.
   bool junction=nature::habitat().low(a)||nature::habitat().low(b);
   float lift=.019f+.00067f*(hash32(f.id)%5);
   Paint path(0xfaf5eb,nature::trail);
   if(junction){
    Surface::groundPoly(terrain,{p-w,p,q,q-v},path,lift,.37f);
    Surface::groundPoly(terrain,{p,p+w,q+v,q},path,lift,.37f);
   }else Surface::groundPoly(terrain,{p-w,p+w,q+v,q-v},path,lift,.37f);
   float span=dist(p,q);
   // Normalise the cross-section after the DTM clip. Averaging the two
   // endpoint widths preserves a continuous edge at most bends.
   for(size_t j=start;j<terrain.v.size();j++){
    auto&vert=terrain.v[j];vert.normal=nature::groundNormal(vert.pos);
    float t=clamp(dot(vert.pos-p,d)/span,0.f,1.f);
    vert.uv.x=dot(vert.pos-p,r)/max(.1f,dot(mix(w,v,t),r));
    if(junction)vert.pos.y+=.024f*max(0.f,1.f-abs(vert.uv.x));
    // Warm grey marks the ledge around trig 144. The B/G ratio encodes
    // exposure, keeping a usable neutral tint in simplified renderers.
    float earthWeight=smoothstep(9.f,17.f,dist(vert.pos,{3337.85f,0,4066.03f}));
    vert.color=Paint(vec3(.91f,.89f,.89f*(.81f+.15f*earthWeight)),nature::trail).pack();
   }
  }else{
   Paint finish=walk?Paint(0xb7b3a5,WORN):Paint(0xbcb2a2,SLAB);
   Surface::groundPoly(terrain,{p-w,p+w,q+v,q-v},finish,.047f,.37f);
  }
  if(lod<2)continue;
  if(walk){
   float side=dot(r,a-vec3(-1980,0,4820))<0?-1.f:1.f;
   if(f.id==nature::lugardViaduct&&dist(a,{-1833,0,4522})<23)
    nature::lookoutBank(nature::nearby(details,a),(a+b)*.5f,r*side,f.id^nature::slot(a));
   bool surveyed=(f.flags&32)&&!std::getenv("HARBOUR_NO_SURVEY");
   if(!surveyed&&db.ground(a-r*side*3.f)>db.ground(a)+.21f)
    nature::channel(nature::nearby(details,a),a,b,-w*side,-v*side,f.id^nature::slot(a));
   // The survey layer already supplies both viaduct rails and posts.
   if(!surveyed&&db.ground(a+r*side*3.f)<db.ground(a)-.61f){
    Mesh&m=nature::nearby(details,a);
    nature::parapet(m,a,b,w*side,v*side,true);
   }
  }
  nature::verge(details,a,b,half,f.id^nature::slot(a),walk);
 }
 return true;
}
// The live tile also owns the walker's road records. Once the contour
// path replaces the generic deck, retire its elevated walking profile.
// Keep the original bridge tag and the source geometry for map consumers.
inline bool natureRoad(Mesh&terrain,Groups&details,Feature&f,int lod){
 bool handled=natureRoad(terrain,details,static_cast<const Feature&>(f),lod);
 if(handled&&f.id==nature::lugardViaduct&&(f.flags&32))f.flags&=~2048u;
 return handled;
}
#include "nature_peak.hpp"
#include "nature_trails.hpp"
// Replace the otherwise solid pavilion shell to keep the terrace passable.
inline bool natureOpenBay(const Feature&f){return f.id==1103118632u;}
inline void natureTile(Mesh&terrain,Groups&details,Key k,int lod){
 if(k==Key{-10,33})nature::peakBase(terrain,lod);
 if(lod>=2){
  if(k==Key{-10,32})nature::junction(nature::nearby(details,{-1560,0,5279}),{-1559.86f,0,5279.16f},true);
  if(k==Key{21,25})nature::junction(nature::nearby(details,{3395,0,4148}),{3394.8f,0,4148.1f},false);
  if(k==Key{20,25})nature::lookout(nature::nearby(details,{3335,0,4065}));
 }
 if(k==Key{-9,33})nature::lions(terrain,lod);
 auto raw=nature::habitat().pack.decode(k);
 if(raw.empty())return;
 Reader reader(raw);array<u8,1089> mask;reader.bytes(mask.data(),mask.size());
 nature::cover(terrain,details,k,lod,mask.data());
 if(!lod)return;
 while(reader.more()){
  Feature f(reader);
  if(f.sub==1)nature::steps(terrain,details,f,lod);
  else if(lod>=2)nature::furniture(nature::nearby(details,f.p.front()),f);
 }
}

