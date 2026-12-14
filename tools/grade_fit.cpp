// Final road-bed fit. Use the actual packed grade, carriageways and
// operating surfaces, including approaches which were split onto a bridge.
// No source GIS layers, renderer or window are needed.
#include "highways.hpp"
#include "estates_data.hpp"
#include "surface_transit.hpp"
#include "road_tunnel_data.hpp"
#include <cstdio>

extern "C" unsigned char* stbi_zlib_compress(unsigned char*,int,int*,int);
namespace {
struct Node {
 float base=0,level=0,weight=0,delta=0,extent=0;
 bool pinned=false;
};
using Sheet=array<Node,1024>;
map<Key,Sheet> sheets;
Node& node(int x,int z){
 return sheets[{x>>5,z>>5}][(x&31)+(z&31)*32];
}
// Keep all four corners of a protected cell. The second pass subdivides
// these cells exactly on the original planes, including the diagonal.
void pin(int i,int j){
 for(int x=i;x<=i+1;x++)for(int z=j;z<=j+1;z++)node(x,z).pinned=true;
}
void pin(vec3 p){
 pin(int(floor(p.x/5)),int(floor(p.z/5)));
}
void ties(){
 // The street level at a measured entrance is also a landing or the
 // top of a subway shaft. Both the threshold and its approach matter.
 for(auto&line:split(slurp("data/exits.txt"),'\n')){
  auto a=split(line,' ');if(a.size()<6)throw std::runtime_error("Incomplete exit");
  for(int n:{6,3})pin({stof(a[a.size()-n]),0,stof(a[a.size()-n+2])});
 }
 for(int id=0;id<int(db.stations.size());id++)
  for(auto&f:db.metro.load({id,0}))if(f.k==10&&f.sub==1)for(auto p:f.p)pin(p);
 for(auto&[k,_]:db.structures.index)for(auto&f:db.structures.load(k)){
  if(f.p.empty())continue;
  if(f.flags&16)pin(f.p.front());
  if(f.flags&32)pin(f.p.back());
 }
 // The yard generator has matched these approaches to specific house
 // thresholds. A shallow eave on a hillside may have very little spare
 // headroom. Keep the measured frontage datum on those exact edges.
 for(auto&[k,_]:estates::survey().index)for(auto&f:db.blocks.load(k)){
  int match=estates::doorway(f).entry;
  if(match<0)continue;
  size_t edge=size_t(match/2);
  pin((f.p.at(edge)+f.p.at((edge+1)%f.p.size()))*.5f);
 }
 Pack banks;banks.open("quays");
 for(auto&[k,_]:banks.index)for(auto&f:banks.load(k))if(f.k==85)
  pin(k.first*32+int(f.id/32),k.second*32+int(f.id%32));
 for(auto&line:road_tunnels::routes)for(int j=0;j<line.count;j++)
  if(j<=line.entry||j>=line.exit)pin(line.path[j]);
 // The matrix of route heights has already been checked against light
 // rail clearance, vehicle bodywork, stops and wheelchair platforms.
 surface::load();
 for(auto&line:surface::routes){
  for(auto p:line.path)pin(p);
  for(auto&s:line.stops)pin(s.p);
 }
 for(auto&[ref,track]:surface::railProfiles().tracks){
  for(size_t j=1;j<track.path.size();j++){
   auto a=track.path[j-1],b=track.path[j];int n=max(1,int(ceil(dist(a,b)/1.5f)));
   for(int i=0;i<=n;i++)pin(mix(a,b,float(i)/n));
  }
 }
}

// Prefer a small crossfall instead of continuing the side of a hill
// across every lane. The original street supplies the longitudinal grade.
// Several overlapping strips vote at junctions. A short approach should
// not pull a through lane to the grade of its own uphill continuation.
void corridor(const Feature&f,int j){
 auto a=f.p[j-1],b=f.p[j];float span=dist(a,b);if(span<.05f)return;
 vec3 axis=horiz(b-a)/span,across=out(axis);
 bool deck=f.flags&32;
 float half=f.a*.5f;
 if(deck)if(auto p=highways::plan(f))half+=.5f*max(abs(p->gain(j-1)),abs(p->gain(j)));
 float reach=half+(deck?7.3f:10.5f);
 ivec2 lo=floor((min(flat(a),flat(b))-reach)/5.f),hi=ceil((max(flat(a),flat(b))+reach)/5.f);
 for(int z=lo.y;z<=hi.y;z++)for(int x=lo.x;x<=hi.x;x++){
  vec3 p(5*x,0,5*z);
  float t=dot(p-a,axis),s=dot(p-a,across),end=max(0.f,max(-t,t-span));
  float d=sqrt(s*s+end*end);
  if(d>=reach)continue;
  auto&v=node(x,z);
  if(deck){
   // Include the complete original triangle under an abutment or
   // low overpass, not just the centre point of the upper road.
   float height=mix(a.y,b.y,clamp(t/span,0.f,1.f));
   if(height-db.grid(x,z)<7.1f)v.pinned=true;
   continue;
  }
  float influence=1.f-smoothstep(half+1.f,reach,d);
  v.extent=max(v.extent,influence);
  if(end>3.5f||abs(s)>half+5.25f)continue;
  float w=(1-smoothstep(half,half+5.25f,abs(s)))*(1-smoothstep(0.f,3.5f,end));
  w*=min(1.f,span*.36f)*(f.sub==6?.6f:1.f);
  float h=db.measured(a+axis*t),own=db.grid(x,z);
  if(h<.9f||own<.9f||abs(h-own)>1.65f+.2f*abs(s))continue;
  float allowance=.026f*abs(s);
  v.weight+=w;
  v.delta+=w*clamp(h-own+clamp(own-h,-allowance,allowance),-1.f,1.f);
 }
}
void roads(){
 for(auto&[k,_]:db.streets.index)for(auto&f:highways::load(k)){
  if(f.k!=2||f.sub>6||(f.flags&64))continue;
  for(size_t j=1;j<f.p.size();j++)corridor(f,int(j));
 }
}
void relax(){
 // Sparse red-black relaxation. Preserve planar ramps. Use a stronger
 // correction in the travelled lanes and feather it across the shoulder.
 // Never steepen a neighbour beyond the old grade or 17% on either axis.
 struct Stencil{
  Node* v;
  array<Node*,4> near;
  float target,slack;
 };
 array<vector<Stencil>,2> work;
 auto address=[](Key k,int j){
  return Key(k.first*32+(j&31),k.second*32+(j>>5));
 };
 for(auto&[k,s]:sheets)for(int j=0;j<1024;j++){
  auto&v=s[j];if(v.extent==0||v.pinned)continue;
  auto [x,z]=address(k,j);
  auto a=db.grid(x,z);
  if(a<.9f)continue;
  float shift=v.weight>0?v.delta/v.weight:0.f;
  work[(x+z)&1].push_back({&v,{&node(x-1,z),&node(x+1,z),&node(x,z-1),&node(x,z+1)},
   a+shift*.9f*min(1.f,v.weight),v.extent*(.27f+.59f*abs(shift))});
 }
 for(auto&[k,s]:sheets)for(int j=0;j<1024;j++){
  auto [x,z]=address(k,j);
  s[j].level=s[j].base=db.grid(x,z);
 }
 for(int n=0;n<18;n++)for(auto&parity:work)for(auto&w:parity){
  auto&v=*w.v;
  float sum=0,lo=v.base-w.slack,hi=v.base+w.slack;
  for(auto q:w.near){
   float step=max(.85f,abs(v.base-q->base));
   lo=max(lo,q->level-step);hi=min(hi,q->level+step);
   sum+=clamp(q->level-v.level,-1.15f,1.15f);
  }
  float estimate=mix(w.target,v.level+.25f*sum,.7f*v.extent);
  v.level=clamp(estimate,lo,hi);
 }
}
void save(const string&name){
 vector<Pack::Dir> directory;
 string data;
 int fixed=0,moved=0;
 for(auto&[k,s]:sheets){
  array<int8_t,1024> row{};
  bool used=false;
  for(size_t j=0;j<s.size();j++){
   auto&v=s[j];
   if(v.pinned){row[j]=-128;fixed++;}
   else{
    // Sub-centimetre changes are below the source resolution.
    // Soft thresholding leaves the fade into an untouched hillside smooth.
    float change=v.level-v.base;
    row[j]=int8_t(round((change-clamp(change,-.025f,.025f))*50));
    moved+=row[j]!=0;
   }
   used|=row[j]!=0;
  }
  if(!used)continue;
  int size;
  auto bytes=stbi_zlib_compress(reinterpret_cast<u8*>(row.data()),int(row.size()),&size,7);
  if(!bytes)throw std::runtime_error("Grade compression failed");
  directory.push_back({int16_t(k.first),int16_t(k.second),u32(data.size()),u32(size),u32(row.size())});
  data.append(reinterpret_cast<char*>(bytes),size);free(bytes);
 }
 u32 count=directory.size(),start=sizeof(count)+count*sizeof(Pack::Dir);
 for(auto&d:directory)d.pos+=start;
 auto tmp=name+".tmp";
 std::ofstream out(tmp,std::ios::binary);
 out.write(reinterpret_cast<char*>(&count),sizeof(count));
 out.write(reinterpret_cast<char*>(directory.data()),directory.size()*sizeof(Pack::Dir));
 out.write(data.data(),data.size());out.close();
 if(!out||std::rename(tmp.c_str(),name.c_str()))throw std::runtime_error("Cannot write "+name);
 std::cout<<fixed<<" tied corners, "<<moved<<" fitted levels, "<<count<<" tiles, "<<start+data.size()<<" bytes\n";
}
}
int main(int argc,char**argv){
 if(argc!=2)throw std::runtime_error("Usage: harbour_grade_fit data/grade.hk");
 db.init(false);
 ties();roads();relax();save(argv[1]);
}
