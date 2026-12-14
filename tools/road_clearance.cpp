#include "pavement.hpp"
#include "highways.hpp"
#include <iostream>
// Audit final packed trajectories, including the smoothing and simplification
// steps. Work tile by tile with the pedestrian collision map. Classify the
// largest suitable body from samples at the axles, bumpers and road centre.
struct Count{
 int rows=0, measured=0, conflict[4]={};
};
struct Probe {vec3 p;u32 id;int row,kind;};
// Ambient circuits were fitted to ground pavement. A flyover over a
// circuit must clear the full body, including the corners on a bend.
// Group by each tile physically spanned, not by the fragment owner.
struct Span{
 vec3 a,b,d;
 float length,half,flare;
 bool blocks(vec3 q,int body)const{
  float s=dot(q-a,d);
  if(s<0||s>length||abs(dot(q-a,out(d)))>half+flare*s/length)return false;
  float rise=mix(a.y,b.y,s/length)-db.ground(q);
  const float height[]={1.63f,1.63f,2.95f,4.52f};
  return rise>.42f&&rise<height[body]+.85f;
 }
};
map<Key,vector<Span>> overpasses(){
 map<Key,vector<Span>> result;
 for(auto&entry:db.streets.index)for(auto&f:highways::load(entry.first)){
  if(f.k!=2||f.sub>6||(f.flags&96)!=32)continue;
  auto plan=highways::plan(f);
  for(size_t j=1;j<f.p.size();j++){
   vec3 a=f.p[j-1],b=f.p[j];float l=dist(a,b);if(l<.05f)continue;
   if(!(f.flags&2048)){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
   float start=.5f*(f.a+(plan?abs(plan->gain(j-1)):0.f));
   float end=.5f*(f.a+(plan?abs(plan->gain(j)):0.f));
   float r=max(start,end);
   auto lo=key(min(a,b)-vec3(r)),hi=key(max(a,b)+vec3(r));
   for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
    result[{x,z}].push_back({a,b,horiz(b-a)/l,l,start,end-start});
  }
 }
 return result;
}
int main(int argc,char**argv){
 db.init();
 map<u32,Count> totals;
 map<Key,vector<Probe>> cells;
 for(auto&entry:db.traffic.index)for(auto&f:db.traffic.load(entry.first)){
  if(totals.count(f.id))continue;
  auto&c=totals[f.id];
  vector<float> s{0};
  for(size_t j=1;j<f.p.size();j++)s.push_back(s.back()+dist(f.p[j-1],f.p[j]));
  if(abs(s.back()-f.a)>.05f||dist(f.p.front(),f.p.back())>.01f)return 2;
  auto at=[&](float x){
   x=fmod(x+s.back(),s.back());
   int j=std::upper_bound(s.begin(),s.end(),x)-s.begin();
   if(j==int(s.size()))return f.p.front();
   return mix(f.p[j-1],f.p[j],(x-s[j-1])/(s[j]-s[j-1]));
  };
  c.rows=std::ceil(f.a/1.65f);
  for(int row=0;row<c.rows;row++){
   float x=row*f.a/c.rows;
   vec3 p=at(x),d=unit(horiz(at(x+2.6f)-at(x-2.6f))),r=out(d);
   auto add=[&](vec3 q,int body){cells[key(q)].push_back({q,f.id,row,body});};
   add(p,0);
   for(float side:{-1.f,1.f})for(float end:{-1.f,1.f}){
    add(p+d*(2.18f*end)+r*(side*.89f),1);
    add(p+d*(3.28f*end)+r*(side*1.10f),2);
    add(p+d*(5.22f*end)+r*(side*1.25f),3);
   }
  }
 }
 std::map<u32,vector<u8>> flags;
 for(auto&[id,c]:totals)flags[id].resize(c.rows);
 auto spans=overpasses();
 for(auto&[k,rows]:cells){
  auto&above=spans[k];
  streets::Map map;map.load(k);
  for(auto&probe:rows){
   int type=map.atPoint(probe.p);
   if(type&&probe.kind==0)totals[probe.id].measured++;
   if(streets::raised(type)||std::any_of(above.begin(),above.end(),[&](const Span&s){return s.blocks(probe.p,probe.kind);}))
    flags[probe.id][probe.row]|=1<<probe.kind;
  }
 }
 std::ofstream out;
 bool verify=argc==1;
 if(!verify){
  out.open(argv[1],std::ios::binary);
  if(!out)throw std::runtime_error("Cannot write clearance table");
 }
 string table;if(verify)table=slurp("data/vehicles.hk");
 int classes[4]={},used[4]={},all=0,known=0,clipped[4]={};
 for(auto&[id,c]:totals){
  for(u8 mask:flags[id])for(int j=0;j<4;j++)c.conflict[j]+=bool(mask&(1<<j));
  int kind=3;
  while(kind>=1&&(c.conflict[0]||c.conflict[1]||(kind>=2&&c.conflict[2])||c.conflict[kind]||(kind>1&&c.measured<c.rows*.72f)))--kind;
  if(id==0||id>totals.size())return 3;
  if(verify){
   if(table.size()!=totals.size()||u8(table.at(id-1))!=kind)return 4;
  }else out.put(char(kind));
  classes[kind]++;all+=c.rows;known+=c.measured;
  for(int i=0;i<4;i++){clipped[i]+=c.conflict[i];if(kind>=i&&kind>0)used[i]+=c.conflict[i];}
  if(id==777)std::cout<<"Mong Kok "<<kind<<" "<<c.rows<<" checks, "<<c.conflict[0]<<" centre, "
    <<c.conflict[1]<<" saloon, "<<c.conflict[2]<<" minibus, "<<c.conflict[3]<<" decker\n";
 }
 std::cout<<totals.size()<<" circuits, "<<all<<" samples, "<<known<<" on measured pavement\n";
 for(int i=0;i<4;i++)std::cout<<i<<" "<<classes[i]<<" circuits, "<<clipped[i]<<" overlaps, "
   <<used[i]<<" on eligible roads\n";
}
