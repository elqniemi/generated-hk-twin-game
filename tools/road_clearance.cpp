#include "pavement.hpp"
#include <iostream>
// Audit final packed trajectories, including the smoothing and simplification
// steps. Work tile by tile with the pedestrian collision map. Classify the
// largest suitable body from samples at the axles, bumpers and road centre.
struct Count{
 int rows=0, measured=0, conflict[4]={};
};
struct Probe {vec3 p;u32 id;int row,kind;};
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
 for(auto&[k,rows]:cells){
  streets::Map map;map.load(k);
  for(auto&probe:rows){
   int type=map.atPoint(probe.p);
   if(type&&probe.kind==0)totals[probe.id].measured++;
   if(streets::raised(type))flags[probe.id][probe.row]|=1<<probe.kind;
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
