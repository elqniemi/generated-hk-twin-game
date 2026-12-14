#pragma once
#include "surface_platforms.hpp"
#include "guidance.hpp"

namespace surface {
// A city-map suggestion is one service plus two actual walking routes.
// The ordinary walk / MTR preview stays intact until guidance is started.
struct Access {
 float metres=0,seconds=0;
 vector<vec3> points;
};
struct Connection {
 int route=-1,from=0,to=0;
 Access approach,onward;
 Destination goal;
 bool matches(int id,int a,int b)const{return route==id&&from==a&&to==b;}
 explicit operator bool()const{return route>=0;}
};

inline Access walk(wayfinding::Network&network,vec3 p,vec3 q){
 float distance=dist(p,q);
 if(distance<=12.f)return {distance,distance/1.35f,{p,q}};
 auto path=network.plan(p,q);
 if(!path)return {};
 float first=dist(p,path.points.front().p),last=dist(q,path.points.back().p);
 if(max(first,last)>56.f)return {};
 Access result{path.total+first+last,path.time+(first+last)/1.35f,{p}};
 for(auto&step:path.points)result.points.push_back(step.p);
 result.points.push_back(q);
 return result;
}
inline Connection suggest(wayfinding::Network&network,vec3 here,const Destination&goal,float time){
 float span=dist(here,goal.at);
 if(!goal||span<480.f||goal.airborne())return {};
 // Screen candidates by direction and proximity, then verify both pedestrian
 // legs against the surveyed network. A nearby stop across a fence, a waterway
 // or a grade-separated road can still cost more than walking all the way.
 struct Choice {int route,from,to;float score;};
 vector<Choice> choices;
 float radius=min(span*.38f,665.f);
 forPickups(here,radius,-1,[&](Call start,float access){
  auto&line=start.line();
  float departure=start.platform().departure;
  for(int j=start.stop+1;j<int(line.stops.size());j++){
   auto&end=line.stops[j];
   float onward=dist(end.p,goal.at);
   if(onward>radius||onward+access>span*.61f||end.s-start.platform().s>2.65f*span)continue;
   float ride=end.arrival-departure;
   float cost=(access+onward)/1.35f+ride+line.interval*.32f;
   choices.push_back({start.route,start.stop,j,cost});
  }
 });
 std::stable_sort(choices.begin(),choices.end(),[](auto&a,auto&b){return a.score<b.score;});
 Connection best;
 float score=1.e8f;
 map<pair<int,int>,Access> first,last;
 for(size_t i=0;i<min(size_t(10),choices.size());i++){
  auto&leg=choices[i];auto&l=routes[leg.route];
  auto&board=l.stops[leg.from];auto&exit=l.stops[leg.to];
  auto check=[](auto&saved,vec3 site,auto compute)->const Access&{
   auto key=std::make_pair(int(round(site.x)),int(round(site.z)));
   auto [it,inserted]=saved.try_emplace(key);
   if(inserted)it->second=compute();
   return it->second;
  };
  auto&a=check(first,board.p,[&]{return walk(network,here,streetAccess(l,board,here));});
  if(a.points.empty()||a.metres>860.f)continue;
  auto&b=check(last,exit.p,[&]{return walk(network,streetAccess(l,exit,goal.at),goal.at);});
  if(b.points.empty()||b.metres>860.f||a.metres+b.metres>span*.76f)continue;
  float ready=time+a.seconds;
  float wait=max(0.f,l.tripAt(leg.from,ready)+board.departure-ready);
  float seconds=a.seconds+wait+exit.arrival-board.departure+b.seconds;
  if(seconds<score){
   score=seconds;best={leg.route,leg.from,leg.to,a,b,goal};
  }
 }
 return best;
}
}
