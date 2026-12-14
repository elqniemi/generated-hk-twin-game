#pragma once
// Installed after walkway::Network has welded all junctions and fitted
// headroom. The grade pack indexes the source strips, so leave the
// original array in place and retire just its spatial references.
namespace hillside {
inline void install(walkway::Network&net){
 for(int x=-10;x<=-6;x++)for(int z=23;z<=28;z++){
  auto it=net.tiles.find({x,z});if(it==net.tiles.end())continue;
  auto&slots=it->second;
  slots.erase(std::remove_if(slots.begin(),slots.end(),[&](u32 i){
   auto&s=net.strips[i];if(!replaces(s.id))return false;
   if(key(s.mid())==it->first)net.driveBearings.push_back(i);
   return true;
  }),slots.end());
 }
 // On Cochrane Street the measured stair is a parallel walking
 // line. The default 2.24 m stair mesh extends through the travelator
 // glass. Retain the outer edge and inset only the edge by the drive.
 for(auto&m:line().machines){
  u32 stairs=m.number==5?250012830:m.number==6?250011710:m.number==7?250011948:m.number==18?250010123:0;
  if(stairs)for(auto&s:net.strips){
   if(s.id!=stairs)continue;
   float alignment=dot(s.axis(),m.d);
   if(abs(alignment)<.94f)continue;
   float gap=min(m.side(s.a),m.side(s.b))-.847f;
   float n=sign(alignment),edge=s.half-s.bias*n;
   float cut=max(0.f,edge-max(.291f,gap));
   s.half-=.5f*cut;s.bias+=.5f*cut*n;
  }
  net.add({m.a,m.b,.842f,m.id(),8,10|conveyor});
 }
 // Keep the existing public bridges, stairs and street exits. The 3D
 // survey omits ground-level landings from the structures pack. A short
 // level metal plate at each comb closes the two offset walking lines.
 auto link=[&](vec3 a,vec3 b,float half,u32 id,u16 flags=10){
  net.add({a,b,half,id,11,u16(landing|flags)});
 };
 for(auto&m:line().machines){
  for(int end:{0,1}){
   auto p=end?m.b:m.a,v=end?m.d:-m.d;
   float apron=m.hollywood()?.44f:.54f;
   link(p,p+v*apron,.845f,m.id(),2);
  }
 }
 // Wellington Street has a separate strip for the adjacent stationary
 // stair. Complete the outer half of the same concourse.
 link(machine(5).b,machine(6).a,1.08f,250012519);
 for(int n:{10,12,16,17,20,22}){
  link(machine(n).b,machine(n+1).a,1.056f,machine(n).id());
 }
 // The outer feet of these machines meet a real public pavement.
 // Leave Staunton, Elgin and Mosque Street open to cross traffic.
 auto street=[&](int n,bool end,float length){
  auto&m=machine(n);
  auto [a,b]=streetRamp(m,end,length);
  link(a,b,.966f,m.id(),2|32|walkway::openLanding);
 };
 street(8,true,1.47f);street(9,true,1.47f);street(10,false,1.58f);
 street(11,true,1.48f);street(12,false,1.64f);street(13,true,1.63f);
 street(14,false,1.68f);street(18,true,1.85f);street(19,false,1.43f);
 street(23,true,conduitRamp);
}
}
