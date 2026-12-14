#pragma once
// The stored samples and the fit share a lattice. Reconstruct only 40 m
// patches near actual queries. Fixed-size caches replace the old unbounded
// map of every height tile visited since startup.
struct Ground {
 static constexpr float step=2.5f;
 static constexpr int side=16,stride=side+1,recoveryOffset=2000,detailOffset=4000;
 // A 160 m survey tile contains four patches across. Keep one shared
 // row of halo samples on all four sides for the slope calculation.
 static constexpr int benchOffset=6000,benchSize=side*4+3;
 static int benchCentimetres(int level){
  int a=abs(level);
  int cm=a+max(0,a-32)+2*max(0,a-80)+4*max(0,a-112);
  return level<0?-cm:cm;
 }
 using Infill=array<u16,1024>;
 struct Source {
  Key id{1<<28,1<<28};
  array<int16_t,1024> height;
  array<int8_t,1024> shift;
  string bench;
  std::unique_ptr<Infill> recovered;
  const Infill* infill=nullptr;
 };
 struct Patch {
  Key id{1<<28,1<<28};
  array<float,stride*stride> h;
  array<vec3,81> n;
  array<bool,64> refine;
  vec3 normal(int i,int j,float x,float z)const{
   int k=i+9*j;
   return x+z<1?n[k]*(1-x-z)+n[k+1]*x+n[k+9]*z:
                n[k+10]*(x+z-1)+n[k+1]*(1-z)+n[k+9]*(1-x);
  }
  float sample(int i,int j,float x,float z)const{
   const float*a=&h[i+j*stride];
   if(x+z<1)return a[0]+(a[1]-a[0])*x+(a[stride]-a[0])*z;
   return a[stride+1]+(a[stride]-a[stride+1])*(1-x)+(a[1]-a[stride+1])*(1-z);
  }
 };
 Pack terrain,grade;
 map<Key,Infill> infill;
 vector<Source> sources{512};
 vector<Patch> patches{1024};
 void initGround(bool fit=true){
  terrain.open("terrain");
  if(fit)grade.open("grade");else grade={};
  resetFit();
 }
 // At a deep cut the original 20 m samples can still be higher than
 // the fine surface even after depressing the nearby horizon ring.
 // Reuse every fourth control, preserving the raw survey on disk.
 void fitHorizon(vector<int16_t>&samples)const{
  auto it=grade.lower({recoveryOffset-350,-32768});
  for(;it!=grade.index.end()&&it->first.first<recoveryOffset+350;++it){
   auto tile=it->first;
   auto data=grade.decode(tile);Reader r(data);
   while(r.more()){
    int index=r.get<u16>(),level=r.get<u16>();
    if(index>=1024)throw std::runtime_error("Invalid restored contour");
    int x=(tile.first-recoveryOffset)*32+(index&31)+7000;
    int z=tile.second*32+index/32+5600;
    if((x|z)&3)continue;
    samples.at((z/4)*3188+x/4)=int16_t((level+5)/10);
   }
  }
 }
 void resetFit(){
  infill.clear();
  auto repaired=grade.decode({1000,1});Reader r(repaired);
  while(r.more()){
   int x=r.get<int16_t>(),z=r.get<int16_t>();
   auto&tile=infill[{x>>5,z>>5}];tile[address(x,z)]=r.get<u16>();
  }
  sources.clear();sources.resize(512);
  patches.clear();patches.resize(1024);
 }
 // Each tile is decoded independently. The older layout held a complete
 // row of horizontal differences. D pages also predict each difference
 // from the previous row and separate the mostly zero upper bytes.
 static void decodeTerrain(const string&base,array<int16_t,1024>&height){
  if(base.empty()){height.fill(0);return;}
  if(base.size()==2048)memcpy(height.data(),base.data(),base.size());
  else if(base.size()==2049&&base[0]=='D'){
   const auto*lo=reinterpret_cast<const u8*>(base.data()+1);
   const auto*hi=lo+1024;
   for(int i=0;i<1024;i++){
    int q=lo[i]+256*hi[i];
    int residual=(q>>1)^-(q&1);
    height[i]=int16_t(residual+(i<32?0:height[i-32]));
   }
  }else throw std::runtime_error("Invalid terrain tile");
  for(int z=0;z<1024;z+=32)
   for(int x=z+1;x<z+32;x++)height[x]=int16_t(height[x]+height[x-1]);
 }
 Source& raw(int x,int z){
  Key k{x>>5,z>>5};
  auto&page=sources[(k.first&31)+32*(k.second&15)];
  if(page.id!=k){
   auto base=terrain.decode(k),delta=grade.decode(k);
   decodeTerrain(base,page.height);
   if(delta.empty())page.shift.fill(0);
   else{
    if(delta.size()!=1024)throw std::runtime_error("Invalid street fit");
    memcpy(page.shift.data(),delta.data(),delta.size());
   }
   auto filled=infill.find(k);
   page.infill=filled==infill.end()?nullptr:&filled->second;
   // The rural correction shares the 5 m source lattice but lives in
   // sparse tiles. Only a resident affected tile needs a dense array.
   auto levels=grade.decode({k.first+recoveryOffset,k.second});
   if(levels.empty())page.recovered.reset();
   else{
    page.recovered=std::make_unique<Infill>();
    if(page.infill)*page.recovered=*page.infill;
    Reader r(levels);
    while(r.more()){
     auto pos=r.get<u16>();
     page.recovered->at(pos)=r.get<u16>();
    }
    page.infill=page.recovered.get();
   }
   page.bench=grade.decode({k.first+benchOffset,k.second});
   if(!page.bench.empty()&&page.bench.size()<4)
    throw std::runtime_error("Invalid trail bench");
   page.id=k;
  }
  return page;
 }
 static int address(int x,int z){return (x&31)+(z&31)*32;}
 float grid(int x,int z){return raw(x,z).height[address(x,z)]*.1f;}
 float measured(vec3 p){
  float x=p.x*.2f,z=p.z*.2f;int i=int(floor(x)),j=int(floor(z));x-=i;z-=j;
  float a=grid(i,j),b=grid(i+1,j),c=grid(i,j+1),d=grid(i+1,j+1);
  return x+z<1?a+(b-a)*x+(c-a)*z:d+(c-d)*(1-x)+(b-d)*(1-z);
 }
 // Only cells with a local bench carry this layer. One spare sample
 // on each side keeps the normal across a loaded patch boundary exact.
 void detail(Patch&q,Key k){
  auto file=grade.decode({k.first+detailOffset,k.second});
  const auto&bench=raw(k.first*8,k.second*8).bench;
  int x=k.first&3,z=k.second&3;
  bool marked=!bench.empty()&&(u8(bench[z/2])&(1<<(x+4*(z&1))));
  if(file.empty()&&!marked)return;
  constexpr int size=stride+2;
  array<float,size*size> correction{};
  Reader r(file);
  while(r.more()){
   auto index=r.get<u16>();
   correction.at(index)=r.get<int16_t>()*.01f;
  }
  if(marked){
   // Keep the sparse runs in the cache. Expand only those intersecting
   // this 40 m patch, including its one-sample normal halo.
   Reader runs(bench);runs.get<u16>();
   int start=0;
   while(runs.more()){
    int header=runs.get<u8>(),gap=header>>4,n=1+(header&15);
    if(gap==15){
     gap=runs.get<u8>();
     if(gap>=128)gap=(gap&127)+(runs.get<u8>()<<7);
    }else if(gap>=5)gap+=benchSize-15;
    start+=gap;
    int row=start/benchSize,col=start%benchSize;
    if(row>=benchSize||col+n>benchSize||runs.end-runs.cur<n)
     throw std::runtime_error("Invalid trail span");
    int j=row-side*z,i=col-side*x;
    if(j>=size)break;
    if(j>=0){
     auto data=reinterpret_cast<const int8_t*>(runs.cur);
     for(int t=max(0,-i);t<min(n,size-i);t++)
      correction[i+t+j*size]=benchCentimetres(data[t])*.01f;
    }
    start+=n;runs.cur+=n;
   }
  }
  for(int j=0;j<stride;j++)for(int i=0;i<stride;i++){
   auto v=correction.data()+i+1+(j+1)*size;
   q.h[i+j*stride]+=*v;
   if((i|j)&1)continue;
   auto&n=q.n[(i>>1)+(j>>1)*9];
   float east=v[-1]-v[1],south=v[-size]-v[size];
   if(east||south)n=unit(n*(2.f*step/n.y)+vec3(east,0,south));
  }
 }
 void build(Patch&q,Key k){
  int x0=k.first*8,z0=k.second*8;
  // Loop subdivision on the regular NE/SW triangle lattice. A halo
  // supplies the same six neighbours on both sides of each tile seam.
  struct Point{float h;bool fixed;};
  Point data[121];
  for(int z=-1;z<=9;z++)for(int x=-1;x<=9;x++){
   auto&tile=raw(x+x0,z+z0);
   int pos=address(x+x0,z+z0);
   auto move=tile.shift[pos];
   if(tile.infill&&(*tile.infill)[pos]){
    data[12+x+11*z]={(*tile.infill)[pos]*.01f,tile.recovered&&move==-128};continue;
   }
   bool fixed=move==-128||tile.height[pos]<9;
   data[12+x+11*z]={tile.height[pos]*.1f+(fixed?0.f:.02f*move),fixed};
  }
  for(int j=0;j<=8;j++)for(int i=0;i<=8;i++){
   auto p=data+12+i+11*j;
   float h=p->h;
   float ew=p[1].h+p[-1].h,ns=p[11].h+p[-11].h,se=p[10].h+p[-10].h;
   if(!p->fixed)h+=clamp((ew+ns+se-6*h)*.0625f,-.21f,.21f);
   q.h[2*(i+j*stride)]=h;
   q.n[i+9*j]=unit(vec3(p[-1].h-p[1].h,10,p[-11].h-p[11].h));
  }
  // An edge uses only its two endpoints and the two opposite vertices.
  // Elide sub-centimetre bends exactly by making the midpoint collinear.
  auto edge=[&](Point a,Point b,Point c,Point d,float linear){
   if(a.fixed&&b.fixed)return linear;
   float mid=.375f*(a.h+b.h)+.125f*(c.h+d.h);
   float lift=clamp(mid-linear,-.09375f,.09375f);
   return abs(lift)<.011f?linear:linear+lift;
  };
  for(int j=0;j<=8;j++)for(int i=0;i<=8;i++){
   auto a=data+12+i+11*j;
   auto v=&q.h[2*(i+j*stride)];
   if(i<8)v[1]=edge(*a,a[1],a[-10],a[11],.5f*(v[0]+v[2]));
   if(j<8)v[stride]=edge(*a,a[11],a[1],a[10],.5f*(v[0]+v[2*stride]));
   if(i<8&&j<8)v[1+stride]=edge(a[1],a[11],*a,a[12],.5f*(v[2]+v[2*stride]));
  }
  detail(q,k);
  for(int j=0;j<8;j++)for(int i=0;i<8;i++){
   auto v=&q.h[2*(i+j*stride)];
   auto split=[](const float*a,int s){return a[s]!=(a[0]+a[2*s])*.5f;};
   q.refine[i+8*j]=split(v,1)||split(v,stride)||split(v+2,stride)||split(v+stride*2,1)||split(v+2,stride-1);
  }
  q.id=k;
 }
 Patch& patch(int x,int z){
  Key k{x>>4,z>>4};
  auto&q=patches[(k.first&31)+32*(k.second&31)];
  if(q.id!=k)build(q,k);
  return q;
 }
 float level(int x,int z){return patch(x,z).h[(x&15)+(z&15)*stride];}
 float ground(vec3 p){
  int i=int(floor(p.x/step)),j=int(floor(p.z/step));
  return patch(i,j).sample(i&15,j&15,(p.x-i*step)/step,(p.z-j*step)/step);
 }
 vec3 groundNormal(vec3 p){
  int x=int(floor(p.x/5)),z=int(floor(p.z/5));
  return patch(x*2,z*2).normal(x&7,z&7,(p.x-x*5)*.2f,(p.z-z*5)*.2f);
 }
};
