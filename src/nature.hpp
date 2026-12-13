#pragma once
// Included immediately after Surface in terrain.hpp. Use only map identities
// and discrete slots as random stream keys, independent of tile build order.
namespace nature {
constexpr int foliage=34, bark=35, trail=36, granite=37, soil=38;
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

// Atlas cards grow from the stem at 'base'. Vertex pigments and normals provide
// depth through the cutout rather than lighting the whole plane identically.
inline void shoot(Mesh&m,vec3 base,vec3 w,vec3 h,int cell,vec3 tint){
 vec2 uv=vec2(cell%4,cell/4)*.25f;
 vec3 side=unit(w),lean=unit(horiz(h),out(side));
 vec3 n=lean*.38f+Y*.23f;
 vec3 a=base-w*.5f,b=a+w;
 u32 j=m.v.size();
 m.vertex(a,n-side*.54f,uv+vec2(.003f,.247f),{tint*.56f,foliage});
 m.vertex(b,n+side*.54f,uv+vec2(.247f),{tint*.56f,foliage});
 m.vertex(b+h,n+side*.51f+Y*.42f,uv+vec2(.247f,.003f),{tint,foliage});
 m.vertex(a+h,n-side*.51f+Y*.42f,uv+vec2(.003f),{tint,foliage});
 m.idx.insert(m.idx.end(),{j,j+1,j+2,j,j+2,j+3});
}
inline void shrub(Mesh&m,vec3 p,u32 id,float h,int cell,int count=3){
 RNG rng(id);float angle=rng.f()*PI;
 vec3 tint=mix(vec3(.64f,.82f,.81f),vec3(.99f,.94f,.7f),rng.f());
 tint*=rng.range(.76f,1.08f);
 for(int i=0;i<count;i++){
  vec3 r=forward(angle+i*PI/count);
  float w=rng.range(.96f,1.61f),rise=rng.range(.81f,1.14f),lean=rng.range(-.48f,.48f);
  shoot(m,p-Y*h*.085f,r*h*w,(Y*rise+out(r)*lean)*h,cell,tint);
 }
}

// A rosette of broad, outward-bending leaves. Each blade has a separate
// direction, curvature and normal field, so it remains solid from above.
inline void rosette(Mesh&m,vec3 p,u32 id,float h){
 for(int i=0;i<6;i++){
  RNG rng(id+u32(i)*397u);
  float angle=i*2.4f+rng.range(-.31f,.31f);
  vec3 d=forward(angle),r=out(d);
  float length=h*rng.range(.71f,1.12f),width=length*rng.range(.24f,.41f);
  float arch=rng.range(.9f,1.8f);
  vec3 tint=mix(vec3(.43f,.68f,.71f),vec3(.88f,.95f,.71f),rng.f());
  for(int j=0;j<=4;j++){
   float t=j*.25f;
   vec3 mid=p+length*(d*(.43f*t+.49f*t*t)+Y*(1.64f*t-arch*t*t*.68f));
   vec3 n=unit(Y*(.43f+.98f*t)-d*(1.64f-1.36f*arch*t));
   for(float side:{-1.f,1.f}){
    vec3 q=mid+r*width*side*.5f;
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

// Smooth, tapering bark with world-scale grain. The shared seam is duplicated
// for texture wrapping. End rings run inside the trunk or the ground.
inline void limb(Mesh&m,vec3 a,vec3 b,float ra,float rb,int sides,vec3 tint){
 vec3 d=unit(b-a,Y),r=unit(cross(Y,d),X),z=cross(d,r);
 float len=length(b-a),repeat=max(.19f,(ra+rb)*PI*.98f);
 u32 j=m.v.size();
 for(int i=0;i<=sides;i++){
  float t=float(i)/sides;
  vec3 n=r*cos(t*2*PI)+z*sin(t*2*PI);
  float flute=1+.088f*cos(t*6*PI)+.05f*sin(t*10*PI);
  m.vertex(a+n*(ra*flute),n,{t*repeat,len*.64f},{tint*.78f,bark});
  m.vertex(b+n*(rb*flute),n,{t*repeat,0},{tint,bark});
  if(i){
   u32 k=j+i*2;m.idx.insert(m.idx.end(),{k-2,k,k+1,k-2,k+1,k-1});
  }
 }
}
struct Tree{
 vec3 p,fork,tint;
 float h,width,turn,radius;
 u32 id;
 Tree(vec3 pos,u32 seedId,float height):p(pos),h(height),id(seedId){
  RNG r(id);turn=r.f()*PI;
  width=h*r.range(.68f,1.07f);
  radius=h*r.range(.014f,.024f);
  float rise=r.range(.216f,.39f),lean=r.range(-.087f,.087f);
  fork=p+(Y*rise+forward(turn)*lean)*h;
  tint=mix(vec3(.53f,.78f,.77f),vec3(.98f,.97f,.78f),r.f());
  tint*=r.range(.78f,1.13f);
 }
 void crown(Mesh&m,int lod)const{
  RNG rng(id+51);
  if(lod==0){
   // A single irregular silhouette per stand on distant ridges.
   shoot(m,p,forward(turn)*width*1.6f,Y*h,rng.i(4),tint);
   return;
  }
  float rise=h+p.y-fork.y;
  for(int j=0;j<2;j++){
   vec3 d=forward(turn+j*1.571f);
   float w=width*rng.range(.91f,1.16f);
   vec3 dir=Y*rise+out(d)*rng.range(-.16f,.16f)*h;
   shoot(m,fork-Y*.08f,d*w,dir,rng.i(4),tint);
  }
  if(lod<=2){
   // A narrow trunk silhouette outside the bark detail groups.
   vec3 d=forward(turn)*radius;
   m.quad(p-d-Y*.22f,p+d-Y*.22f,fork+d*.57f,fork-d*.57f,{0xa29483,bark},{0,0},{.53f,rise*.55f});
  }
 }
 void detail(Mesh&m,bool close)const{
  RNG rng(id+174);
  vec3 wood=mix(vec3(.66f,.69f,.67f),vec3(.99f,.96f,.86f),rng.f());
  vec3 elbow=mix(p,fork,.27f)+forward(turn+1.4f)*radius*.43f;
  if(close){
   limb(m,p-Y*.36f,elbow+Y*.04f,radius*1.47f,radius,9,wood);
   limb(m,elbow-Y*.055f,fork+Y*.23f,radius*1.05f,radius*.81f,9,wood);
   for(int i=0;i<5;i++){
    vec3 d=forward(turn+1.255f*i);
    vec3 end=db.floorPoint(p+d*radius*rng.range(3.1f,6.f),-.056f);
    if(abs(end.y-p.y)<.53f)
     limb(m,p+Y*radius*2.7f,end,radius*.67f,radius*.17f,5,wood);
   }
  }else limb(m,p-Y*.29f,fork+Y*.12f,radius*1.16f,radius*.71f,5,wood);
  int count=close?7:3;
  for(int i=0;i<count;i++){
   RNG b(id+u32(i)*31337u+623);
   vec3 d=forward(turn+2.4f*i),r=out(d);
   vec3 a=fork-Y*b.range(.02f,.21f);
   float reach=b.range(.085f,.19f),rise=b.range(.09f,.21f);
   vec3 mid=a+d*width*reach+Y*h*rise;
   reach=b.range(.075f,.19f);rise=b.range(.08f,.18f);
   vec3 end=mid+d*width*reach+Y*h*rise;
   if(close){
    limb(m,a,mid,radius*.57f,radius*.32f,5,wood);
    limb(m,mid,end,radius*.35f,.012f,4,wood);
   }else limb(m,a,end,radius*.47f,.014f,3,wood);
   float size=width*b.range(.32f,.57f);
   shoot(m,mid,r*size,(end-mid)*1.54f+Y*size*.34f,4+b.i(3),tint);
   if(close){
    float twist=b.range(-.74f,.74f);
    shoot(m,end,d*size*.88f,(Y*.51f+r*twist)*size,4+b.i(3),tint);
    shoot(m,mid,r*size*.81f,(Y*.22f+d*.85f)*size,4+b.i(3),tint*.86f);
    if(b.yes(.32f))shoot(m,end-Y*size*.45f,r*size*.62f,Y*size*.73f,7,tint*.74f);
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
 int count=size>.6f?8:size>.31f?5:4;
 auto face=[&](vec3 a,vec3 b,vec3 c,float value){
  vec3 n=unit(cross(b-a,c-a),Y);
  if(dot(n,a-p)<0)n=-n;
  u32 start=m.v.size();
  for(vec3 q:{a,b,c}){
   vec3 v=q-p;
   vec2 st=abs(n.y)>.58f?vec2(dot(r,v),dot(d,v)):
             abs(dot(n,r))>.68f?vec2(dot(d,v),v.y):vec2(dot(r,v),v.y);
   vec3 normal=unit(n+unit(v,Y)*.52f,Y);
   m.vertex(q,normal,st*.51f,{value*tint,granite});
  }
  m.idx.insert(m.idx.end(),{start,start+1,start+2});
 };
 vec3 lower[8],upper[8];
 for(int i=0;i<count;i++){
  float t=(i+rng.range(-.18f,.18f))*2*PI/count;
  vec3 radial=(r*cos(t)*w+d*sin(t)*size)*rng.range(.78f,1.13f);
  lower[i]=p+radial-Y*size*.74f;
  float taper=rng.range(.58f,1.03f),rise=rng.range(.27f,.61f);
  upper[i]=p+radial*taper+Y*h*rise;
 }
 for(int i=0;i<count;i++){
  int j=(i+1)%count;
  if(size>.31f){
   face(lower[i],upper[i],lower[j],.73f);
   face(lower[j],upper[i],upper[j],.83f);
  }else face(upper[i],p-Y*size,upper[j],.78f);
  face(upper[i],top,upper[j],1);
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
inline void verge(Groups&groups,vec3 a,vec3 b,float half,u32 id,bool walk){
 vec3 d=unit(b-a),r=out(d);float l=dist(a,b);
 int slots=int(ceil(l/1.36f));
 for(int i=0;i<slots;i++){
  RNG rng(id+u32(i)*4051u);
  if(!rng.yes(l/(slots*1.36f)))continue;
  vec3 c=a+d*(l*(i+rng.range(.16f,.84f))/slots);
  if(habitat().paved(c))continue;
  bool junction=habitat().low(c);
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
   shrub(m,p,motif,h,rng.yes(.55f)?10:8,2);
   if(!ledge){
    vec3 q=db.floorPoint(c+s*(half+rng.range(.79f,1.64f)));
    float middle=rng.range(.52f,1.47f);
    if(motif%9==0)rosette(m,q,motif+1,middle);
    else shrub(m,q,motif+1,middle,rng.yes(.42f)?9:8,2);
    vec3 high=db.floorPoint(c+s*(half+rng.range(1.84f,3.22f)));
    if(rng.yes(.78f)){
     float tall=rng.range(1.13f,2.47f);
     shrub(m,high,motif+2,tall,rng.yes(.77f)?9:4,2);
    }
    if(rng.yes(.3f))rock(m,q,motif+3,rng.range(.35f,.86f));
   }
   if(!walk&&!junction&&rng.yes(.53f)){
    vec3 q=db.floorPoint(c+s*(half+rng.range(-.11f,.18f)));
    rock(m,q,motif+4,rng.range(.09f,.41f));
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
  float variation=.8f+(hash32(slot(v.pos))%501)*.0008f;
  v.color=Paint(tint*variation,land==3?mat:soil).pack();
 }
 for(int z=0;z<32;z++)for(int x=0;x<32;x++){
  int sample=mask[z*33+x],land=sample&7;if(!land||(sample&8))continue;
  vec3 anchor=o+vec3(x*5+2.5f,0,z*5+2.5f);
  u32 id=slot(anchor);
  RNG rng(id);
  float rank=rng.f();
  if(lod==0&&rank>.104f)continue;
  if(lod==1&&rank>.19f)continue;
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
  if(land==1&&rank<.65f){
   float h=rng.range(5.15f,11.56f);
   Tree t(p,id,h);
   // Ground batches persist to the horizon. Only the sparse ridge layer
   // belongs there. Cull the other canopies with the local fixtures.
   if(rank<.19f)t.crown(terrain,lod?1:0);
   else if(lod>=2)t.crown(nearby(details,p),2);
   if(lod>=2){
    Mesh&m=nearby(details,p);
    // Spend geometry on trees near a route, not on the hidden forest interior.
    int i=z*33+x;
    bool edge=((mask[i+1]|mask[i+33]|mask[i+34]|mask[i-(x?1:0)]|
               mask[i-(z?33:0)])&8)!=0;
    if(edge||rank<.026f)t.detail(m,edge&&rank<.075f);
    if(rng.yes(.85f))shrub(m,db.floorPoint(p+forward(t.turn)*1.12f),id+5,rng.range(.8f,2.82f),9,2);
    if(edge&&rng.yes(.59f))shrub(m,db.floorPoint(p-forward(t.turn)*1.29f),id+8,rng.range(1.37f,3.98f),4+int(id%3),2);
   }
  }else if(land==2){
   shrub(rank<.19f?terrain:nearby(details,p),p,id,rng.range(1.25f,3.54f),9,2);
  }else if(land==4){
   if(lod>=2&&rank<.37f)rock(nearby(details,p),p,id,rng.range(.58f,2.13f));
  }
  if(lod>=2&&land!=4&&rng.yes(.72f)){
   vec3 q=db.floorPoint(p+forward(rng.f()*2*PI)*1.16f);
   float h=rng.range(.43f,1.37f);
   shrub(nearby(details,q),q,id+6,h,land==3?10:rng.yes(.47f)?8:9,2);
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
 const auto&ways=nature::habitat().ways;
 auto it=ways.find(f.id);if(it==ways.end())return false;
 bool walk=it->second==3,earth=it->second==1;
 float half=walk?1.69f:clamp(f.a*.5f,.39f,2.5f);
 auto width=[&](vec3 p){
  if(!earth)return half;
  return half*(.82f+.22f*(hash32(nature::slot(p))%1024)/1024.f);
 };
 for(size_t i=1;i<f.p.size();i++){
  vec3 a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.045f)continue;
  vec3 d=unit(b-a),r=out(d);
  auto miter=[&](vec3 tangent){
   vec3 n=unit(r+out(unit(tangent)),r);
   return n/max(.64f,dot(n,r));
  };
  vec3 left=i>1?miter(a-f.p[i-2]):r;
  vec3 right=i+1<f.p.size()?miter(f.p[i+1]-b):r;
  vec3 p=a-d*(i==1?.18f:.012f),q=b+d*(i+1==f.p.size()?.18f:.012f);
  vec3 w=left*width(a),v=right*width(b);
  if(earth){
   w*=1.43f;v*=1.43f;
   size_t start=terrain.v.size();
   Surface::groundPoly(terrain,{p-w,p+w,q+v,q-v},{0xfaf5eb,nature::trail},.047f,.37f);
   float span=dist(p,q);
   // Normalise the cross-section after the DTM clip. Averaging the two
   // endpoint widths preserves a continuous edge at most bends.
   for(size_t j=start;j<terrain.v.size();j++){
    auto&vert=terrain.v[j];
    float t=clamp(dot(vert.pos-p,d)/span,0.f,1.f);
    vert.uv.x=dot(vert.pos-p,r)/max(.1f,dot(mix(w,v,t),r));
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
   if((f.flags&32)||db.ground(a-r*side*3.f)>db.ground(a)+.21f)
    nature::channel(nature::nearby(details,a),a,b,-w*side,-v*side,f.id^nature::slot(a));
   if((f.flags&32)||db.ground(a+r*side*3.f)<db.ground(a)-.61f){
    Mesh&m=nature::nearby(details,a);
    nature::parapet(m,a,b,w*side,v*side,true);
   }
  }
  nature::verge(details,a,b,half,f.id^nature::slot(a),walk);
 }
 return true;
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

