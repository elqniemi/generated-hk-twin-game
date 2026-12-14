#pragma once
#include "base.hpp"

// Each indoor survey owns its side of a passage. The graph vertex at
// the join is identical in all three coordinates. Nearby parallel paths,
// stacked platforms and streets above a concourse do not qualify.
namespace interchange {
constexpr float radius=522.f;
struct Join{
 int other;
 vec3 p,axis; // outward from this station
 bool stairs;
 float half()const{return stairs?1.31f:1.75f;}
 float along(vec3 q)const{return dot(q-p,axis);}
 float lateral(vec3 q)const{return dot(q-p,out(axis));}
};
inline const vector<Join>& joins(int station){
 static const auto network=[]{
  int count=int(db.stations.size());
  vector<vector<Join>> result(count);
  struct End{int station;vec3 next;};
  map<array<float,3>,End> seen;
  for(int id=0;id<count;id++){
   // Both stations need to be streamable from a departure platform.
   auto center=db.stations[id].platform;
   bool near=false;
   for(int j=0;j<count;j++)if(id!=j&&dist(center,db.stations[j].platform)<radius){near=true;break;}
   if(!near)continue;
   for(auto&f:db.metro.load({id,0})){
    if(f.k!=12||f.sub==10||f.p.size()<2)continue;
    for(int e:{0,1}){
     auto p=e?f.p.back():f.p.front(),next=e?f.p[f.p.size()-2]:f.p[1];
     if(dist(p,next)<.04f||dist(p,center)>=radius-5.f)continue;
     auto [it,first]=seen.emplace(array<float,3>{p.x,p.y,p.z},End{id,next});
     if(first)continue;
     auto&peer=it->second;
     if(peer.station==id){
      if(abs(next.y-p.y)<abs(peer.next.y-p.y))peer.next=next;
      continue;
     }
     if(dist(center,db.stations[peer.station].platform)>=radius||
        std::any_of(result[id].begin(),result[id].end(),[&](auto&j){return j.p==p;}))continue;
     vec3 away=unit(horiz(p-next)),onward=unit(horiz(peer.next-p));
     bool up=abs(p.y-next.y)>.26f,down=abs(p.y-peer.next.y)>.26f;
     if((up&&down)||(!up&&!down&&dot(away,onward)<.5f))continue;
     auto axis=up?onward:down?away:unit(away+onward);
     result[id].push_back({peer.station,p,axis,up||down});
     result[peer.station].push_back({id,p,-axis,up||down});
    }
   }
  }
  return result;
 }();
 static const vector<Join> empty;
 return station>=0&&station<int(network.size())?network[station]:empty;
}
inline bool linked(int a,int b){
 for(auto&join:joins(a))if(join.other==b)return true;
 return false;
}

// Sometimes several parallel lower aisles end directly under the one
// upper survey point. Building a separate diagonal stair to each makes a
// fan of intersecting handrails and leaves the middle stair near vertical.
// Set back their ends along the measured aisles, join them on the lower
// level, and fit one shared flight in the central lane.
inline void fitLanding(const Join&join,vector<Feature>&plan){
 if(!join.stairs)return;
 struct Arm{vec3 low,dir,foot;Feature*stair;Feature*link;};
 vector<Arm> arms;
 for(auto&f:plan)if(f.k==9&&f.sub==1&&f.p[1]==join.p&&join.p.y-f.p[0].y>2.4f){
  auto low=f.p[0];
  Feature*line=nullptr;
  vec3 axis{};float longest=0;
  for(auto&path:plan)if(path.k==12&&path.p.size()>=2){
   auto a=path.p.front(),b=path.p.back();
   if(b==low)std::swap(a,b);
   if(a!=low)continue;
   if(b==join.p){line=&path;continue;}
   auto q=path.p.front()==low?path.p[1]:path.p[path.p.size()-2];
   auto d=unit(horiz(q-low));float l=dist(low,q);
   if(abs(q.y-low.y)<.06f&&dot(d,join.axis)<-.89f&&l>longest)longest=l,axis=d;
  }
  float length=2.f*(join.p.y-low.y)+1.62f;
  if(!line||longest<length+1.f)return;
  arms.push_back({low,axis,low+axis*length,&f,line});
 }
 if(arms.size()<2)return;
 auto&middle=*std::min_element(arms.begin(),arms.end(),[&](auto&a,auto&b){
  return dist(join.p,a.low)<dist(join.p,b.low);
 });
 if(dist(join.p,middle.low)>.75f*(join.p.y-middle.low.y))return;
 for(auto&arm:arms)if(abs(arm.low.y-middle.low.y)>.08f)return;
 for(auto&f:plan)if(f.k==12)for(auto&p:f.p)for(auto&arm:arms)if(p==arm.low)p=arm.foot;
 // The original lower shell has an opening at each former flight.
 // Close the dead ends behind the new return aisle, under the stair.
 float left=0,right=0;
 for(auto&arm:arms){
  float x=join.lateral(arm.low),half=arm.stair->a*.5f+.24f;
  left=min(left,x-half);right=max(right,x+half);
 }
 auto back=at(join.p,middle.low.y)-join.axis*1.34f;
 bool closed=false;
 for(auto&arm:arms){
  if(&arm==&middle){
   auto base=arm.foot-arm.dir*1.62f;
   arm.stair->p={base,join.p};arm.stair->a=2*join.half();arm.stair->sub=12;
   arm.link->p={join.p,base,arm.foot};arm.link->sub=12;
  }else{
   arm.stair->k=0;
   if(!closed){
    auto&wall=*arm.stair;
    wall.k=8;wall.sub=0;wall.flags=0;wall.a=3.25f;
    wall.p={back+out(join.axis)*left,back+out(join.axis)*right};
    closed=true;
   }
   arm.link->p={arm.foot,middle.foot};
  }
 }
}
}
