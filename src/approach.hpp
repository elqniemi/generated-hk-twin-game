#pragma once
#include "navigation.hpp"
#include "arrival_sight.hpp"
struct Approach{vec3 spawn,target;int door;float cost;};
inline int arrivalMode(const Metro&m,int door){
 if(door<0||!m.doorways[door].walkway)return -1;
 return m.doorways[door].walkway==4?-2:-3;
}
inline Approach approach(City&city,const Metro&m,const Walker&player){
  const Station&s=m.s;
  int found=-1;float best=1e8f;vec3 spawn=city.surfacePoint(s.street),target=spawn;
  const auto&doors=m.doorways;WalkGraph graph(m);
  auto blocked=[&](vec3 q){return player.insideBuilding(city,q,.29f);};
  for(auto&t:doors){
   auto toTrain=graph.departure(m,t.p);
   float pathCost=toTrain.points.empty()?280.f:
     abs(toTrain.points.front().y-t.p.y)>.62f?190.f:distance(toTrain.points.front(),t.p)>4?22.f:0.f;
   if(t.walkway){
    float along=min(t.run-.34f,max(6.39f,1.3f*t.width));
    auto q=mix(t.p,t.outer(),along/t.run);
    float score=pathCost-14.f+1.6f*(!t.anchored);
    if(score>=best)continue;
    int index=int(&t-doors.data());
    Walker test;test.place(q,0,arrivalMode(m,index));
    int steps=int(ceil(dist(q,t.p)/.067f));
    for(int j=1;j<=steps;j++)
     if(!test.move(city,horiz(mix(q,t.p,float(j)/steps)-test.p)))break;
    if(test.mode!=m.id||distance(test.p,t.p)>.17f)continue;
    best=score;spawn=q;target=t.p;found=index;
    continue;
   }
   // Include the whole lintel at a normal field of view, even on a
   // large interchange opening. Narrow shop-lined pavements can force
   // a closer or off-axis approach.
   ArrivalSight sight(city,m,t);
   float ideal=clamp(4.63f+.54f*t.width,5.86f,11.38f);
   for(float h:{ideal,5.8f,7.36f,4.36f,9.3f,3.32f,11.8f,2.4f,14.f}){
    for(float side:{0.f,-.29f,.29f,-.58f,.58f,-.96f,.96f}){
     if(h<t.run+.56f)continue;
     vec3 q=city.surfacePoint(t.p+(t.n+t.r*side)*h);
     float score=pathCost+(t.depth>0?-4.f:0.f)+abs(h-ideal)*.51f+abs(side)*1.97f+abs(t.ground-t.p.y)*1.62f+
                 max(0.f,t.width*.74f+.74f-h)*3.3f+max(0.f,t.run+2.25f-h)*1.17f+
                 dist(s.platform,t.p)*.008f+(t.surveyed?0.f:7.f)-min(6.f,t.width)*.24f;
     if(score>=best)continue;
     if(blocked(q))continue;
     score+=sight.penalty(q);
     if(score>=best+2.21f)continue;
     auto tile=city.tiles.find(key(q));
     if(tile!=city.tiles.end()){
      int surface=tile->second->survey.atPoint(q);
      if(streets::raised(surface))score-=2.2f;
      if(surface==1||surface==2)score+=7.24f;
     }
     for(auto&other:doors){
      if(dist(t.p,other.p)<.8f)continue;
      if(other.includes(q,1.3f))score+=18;
     }
     for(auto&[key,tile]:city.tiles){
      if(tile->lod!=2||dist(center(key),q)>228)continue;
      for(auto&f:tile->roads)if(f.k==2&&f.sub<=6&&!(f.flags&96)){
       for(size_t j=1;j<f.p.size();j++){
        if(dist(q,foot(q,f.p[j-1],f.p[j]))<f.a*.5f+.19f){score+=12.f;break;}
       }
      }
     }
     if(score>=best)continue;
     // Check the lens-to-threshold segment against generated walls, the
     // building solids and all the station's ramp shafts on this level.
     for(int j=1;j<=12;j++){
      vec3 u=mix(q,t.p,j/13.f);float d=t.along(u);
      if(d>t.run+.1f&&blocked(city.surfacePoint(u)))score+=19;
      if(abs(db.ground(u)-u.y)>1.24f&&d>t.run)score+=9;
      for(auto f:m.walls){
       if(abs(f->p.front().y-u.y)>2.13f)continue;
       if(d<t.front()&&abs(t.lateral(u))<t.foreWidth()-.1f)continue;
       if(dist(foot(u,f->p[0],f->p[1]),u)<.54f)score+=19;
      }
      for(auto f:m.ramps){
       if(f==t.flight&&d>.08f)continue;
       auto a=foot(u,f->p[0],f->p[1]);
       if(abs(a.y-u.y)<1.86f&&dist(a,u)<f->a*.59f)score+=12;
      }
      if(score>=best)break;
     }
     if(score>=best)continue;
     // Ray clearance alone misses small steps and entrances sandwiched
     // between two towers. Rehearse the same walking steps the player takes.
     Walker test;
     test.place(q,0);
     int steps=int(ceil(dist(q,t.p)/.067f));
     for(int j=1;j<=steps;j++){
      if(!test.move(city,horiz(mix(q,t.p,float(j)/steps)-test.p)))break;
     }
     if(test.mode!=m.id||distance(test.p,t.p)>.17f)continue;
     best=score;spawn=q;target=t.p;found=int(&t-doors.data());
    }
   }
  }
  if(found<0){
   found=-1;
   // Sites connected exclusively through other interiors can lack an
   // exterior threshold. Land on the nearest unoccupied public walkway.
   float score=1e8f;
   for(auto&[k,t]:city.tiles)if(t->lod==2)for(auto&f:t->paths)if((f.sub==1||f.sub==23)&&!(f.flags&8))
    for(auto p:f.p){
     auto q=city.surfacePoint(p);float d=dist(p,target);
     if(abs(p.y-q.y)>1.32f||d>220.f||abs(d-7)>score||blocked(q))continue;
     score=abs(d-7);spawn=q;
    }
   // At the airport and border terminals an exit can be part of a large
   // podium. Search the real pavement perimeter if no path node is nearby.
   if(score>1e5f||blocked(spawn)){
    for(float distance=4;distance<260&&score>1e5f;distance+=2.f){
     for(int i=0;i<40;i++){
      vec3 q=city.surfacePoint(target+forward(i*(2*PI/40))*distance);
      if(q.y<.85f||blocked(q))continue;
      float here=abs(q.y-target.y);
      if(here<score){score=here;spawn=q;}
     }
    }
   }
  }
  return {spawn,target,found,best};
}
