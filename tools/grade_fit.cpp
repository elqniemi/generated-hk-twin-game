// Final road-bed fit. Use the actual packed grade, carriageways and
// operating surfaces, including approaches which were split onto a bridge.
// No source GIS layers, renderer or window are needed.
#include "highways.hpp"
#include "estates_data.hpp"
#include "surface_transit.hpp"
#include "road_tunnel_data.hpp"
#include "bearing_fit.hpp"
#include "grade_detail.hpp"
#include "trail_fit.hpp"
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
  if(line.kind==surface::Kind::Ferry)continue;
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
// An at-grade road can be inside the footprint of a sports centre,
// mall or bus interchange. Even a small lift can close the lower
// storey. Protect the original contact triangles under low ceilings.
void coveredRoads(){
 int count=0;
 for(auto&[tile,_]:db.blocks.index)for(auto&f:highways::streetBlocks(tile)){
  if(f.p.size()<3)continue;
  auto lo=flat(f.p.front()),hi=lo;
  for(auto p:f.p){lo=min(lo,flat(p));hi=max(hi,flat(p));}
  auto start=ivec2(floor(lo/5.f)),end=ivec2(ceil(hi/5.f));
  for(int z=start.y;z<end.y;z++)for(int x=start.x;x<end.x;x++){
   auto found=sheets.find({x>>5,z>>5});
   if(found==sheets.end()||found->second[Ground::address(x,z)].extent<.5f)continue;
   vec3 p(x*5+2.5f,0,z*5+2.5f);
   float clearance=f.a-db.measured(p);
   if(clearance<.82f||clearance>5.28f)continue;
   auto a=f.p.back();bool inside=false;
   for(auto b:f.p){
    if((a.z>p.z)!=(b.z>p.z)&&p.x<(b.x-a.x)*(p.z-a.z)/(b.z-a.z)+a.x)inside=!inside;
    a=b;
   }
   if(inside){pin(x,z);count++;}
  }
 }
 std::cout<<count<<" covered road cells\n";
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
// The bare-earth mesh contains a zero-height cutout under Queensway
// Plaza. The earlier grade limit spread that missing floor into the
// approaches and even submerged the Drake Street bus terminus. Use the
// independently measured outdoor footways at this address, rejecting
// upper floors and stair flights. Never treat a generic zero as dry land.
string terminal(){
 string result;
 for(auto&building:db.blocks.load({-1,27}))if(building.id==surface::queenswayPlaza){
  vector<vec3> paths,traffic;
  auto lo=building.p.front(),hi=lo;
  for(auto p:building.p){lo=min(lo,p);hi=max(hi,p);}
  // The valid, sloping approach to Queensway carries both directions
  // of 5B. A low kerb beside the roof is still valid measured ground.
  // Keep the vertices supporting those tyres and fade the repair into
  // them across the next three cells.
  for(auto&line:surface::routes)if(surface::isBus(line.kind))for(auto p:line.path){
   if(p.x<lo.x-70||p.z<lo.z-70||p.x>hi.x+70||p.z>hi.z+70)continue;
   if(abs(p.y-db.measured(p)-streets::roadway)<.18f)traffic.push_back(p);
  }
  auto a=key(lo-90.f),b=key(hi+90.f);
  for(int x=a.first;x<=b.first;x++)for(int z=a.second;z<=b.second;z++)
   for(auto&f:db.paths.load({x,z})){
    if((f.flags&15)!=1||(f.sub!=1&&f.sub!=23))continue;
    for(auto p:f.p)if(abs(p.y-building.a)<.86f)paths.push_back(p);
   }
  for(int x=int(floor(lo.x/5))-9;x<=int(ceil(hi.x/5))+9;x++)
   for(int z=int(floor(lo.z/5))-9;z<=int(ceil(hi.z/5))+9;z++){
    vec3 p(x*5,0,z*5);float gap=1e6f;
    auto u=building.p.back();
    for(auto v:building.p){gap=min(gap,dist(p,foot(p,u,v)));u=v;}
    if(gap>44.f)continue;
    float h=db.grid(x,z),sum=0,weight=0;
    if(h>building.a+.5f)continue;
    for(auto q:paths){
     float d=len2(horiz(q-p));if(d>=sq(64.f))continue;
     float w=sq(1.f-d/sq(64.f))/(64.f+d);
     sum+=(q.y-.12f)*w;weight+=w;
    }
    if(weight<.0005f)continue;
    float target=sum/weight;
    if(h>4.f){
     float distance=1e6f;
     for(auto q:traffic)distance=min(distance,dist(q,p));
     target=mix(h,target,smoothstep(7.5f,22.5f,distance));
    }
    if(target-h<=.08f)continue;
    target-=.08f*(1.f-smoothstep(.08f,.52f,target-h));
    array<int16_t,3> record={int16_t(x),int16_t(z),int16_t(round(100*target))};
    result.append(reinterpret_cast<const char*>(record.data()),sizeof(record));
   }
 }
 std::cout<<result.size()/6<<" recovered levels under Queensway Plaza\n";
 return result;
}
// These sparse absolute observations deliberately correct the source
// before trail crossfall is solved. Reject an obsolete control if a new
// terrain release or a changed road survey reaches any affected vertex.
template<class Append>void rural(Append append){
 auto controls=slurp("tools/hill_recovery.bin");
 Reader r(controls);map<Key,string> ranges;
 std::set<Key> landings;
 for(auto&[tile,_]:db.structures.index)for(auto&f:db.structures.load(tile))
  if(shekOSpan(f.id))for(auto p:{f.p.front(),f.p.back()}){
   int i=int(floor(p.x/5)),j=int(floor(p.z/5));
   for(int x=i;x<=i+1;x++)for(int z=j;z<=j+1;z++)landings.emplace(x,z);
  }
 int anchored=0;
 while(r.more()){
  int x=r.get<int16_t>(),z=r.get<int16_t>();
  u16 h=r.get<u16>(),expected=r.get<u16>();
  auto&v=node(x,z);
  bool landing=landings.count({x,z})!=0;
  if(!h||abs(db.grid(x,z)*10-expected)>.01f||v.pinned!=landing||v.extent>0)
   throw std::runtime_error("Stale hillside survey at "+to_string(x*5)+", "+to_string(z*5));
  anchored+=landing;
  array<u16,2> pair{u16(Ground::address(x,z)),h};
  auto&out=ranges[{(x>>5)+Ground::recoveryOffset,z>>5}];
  out.append(reinterpret_cast<const char*>(pair.data()),sizeof(pair));
 }
 if(anchored!=12)throw std::runtime_error("Incomplete hillside bridge seats");
 for(auto&[tile,raw]:ranges)append(tile,raw.data(),int(raw.size()));
 std::cout<<controls.size()/8<<" recovered rural levels in "<<ranges.size()<<" tiles\n";
}
void save(const string&name){
 vector<Pack::Dir> directory;
 string data;
 auto append=[&](Key k,void*raw,int count){
  int size;
  auto bytes=stbi_zlib_compress(reinterpret_cast<u8*>(raw),count,&size,7);
  if(!bytes)throw std::runtime_error("Grade compression failed");
  directory.push_back({int16_t(k.first),int16_t(k.second),u32(data.size()),u32(size),u32(count)});
  data.append(reinterpret_cast<char*>(bytes),size);free(bytes);
 };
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
  append(k,row.data(),int(row.size()));
 }
 auto floor=terminal();if(!floor.empty())append({1000,1},floor.data(),int(floor.size()));
 rural(append);
 // Plan the bearing seats on the *packed* surface. The source survey
 // remains untouched and we never depend on an earlier run of the tool.
 sheets.clear();
 auto load=[&]{
  db.grade.file.assign(data);
  db.grade.index.clear();
  for(auto&entry:directory)db.grade.index.emplace_back(Key{entry.x,entry.z},entry);
  Pack::order(db.grade.index);
  db.resetFit();
 };
 load();
 grade_detail::Detail detail;
 detail.terminal();
 detail.save(append);
 trail_fit::Solver{}.save(append);
 load();
 auto supports=bearing_fit::Solver{}.build();
 append({1000,0},supports.data(),int(supports.size()));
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
 ties();roads();coveredRoads();relax();save(argv[1]);
}
