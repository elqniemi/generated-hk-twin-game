#pragma once
#include "navigation.hpp"
#include "arrival_sight.hpp"
struct Approach{vec3 spawn,target;int door;float cost;};

// The line to an entrance often crosses a level landing and a short,
// steep flight. Project it onto the actual surfaces once as guidance
// starts, so the route dots stay above the steps and below the ceiling.
inline vector<vec3> entranceWalk(City&city,vec3 from,int layer,vec3 to){
 vector<vec3> trail;
 if(dist(from,to)<.22f||dist(from,to)>36.f)return {to};
 Walker probe;probe.place(from,0,layer);
 int n=max(1,int(ceil(dist(from,to)/.067f)));
 vec3 last=from;
 for(int j=1;j<=n;j++){
  auto target=mix(from,to,float(j)/n);
  if(!probe.move(city,horiz(target-probe.p)))return {to};
  if(j<n&&dist(probe.p,to)>.39f&&(dist(last,probe.p)>1.51f||abs(probe.p.y-last.y)>.58f)){
   trail.push_back(probe.p);last=probe.p;
  }
 }
 if(distance(probe.p,to)>.51f)return {to};
 trail.push_back(to);
 return trail;
}
inline void guideFromStreet(City&city,const Walker&player,vec3 at,Path&path){
 auto steps=entranceWalk(city,player.p,player.mode,at);
 path.points.insert(path.points.begin(),steps.begin(),steps.end());
}
inline void guideThroughDoor(City&city,int station,vec3 at,vec3 spawn,Path&path){
 if(path.points.empty()||distance(path.points.back(),at)>.01f)path.points.push_back(at);
 auto steps=entranceWalk(city,at,station,spawn);
 path.points.insert(path.points.end(),steps.begin(),steps.end());
}
inline int arrivalMode(const Metro&m,int door){
 if(door<0||!m.doorways[door].walkway)return -1;
 return m.doorways[door].walkway==4?-2:-3;
}
inline Approach approach(City&city,const Metro&m,const Walker&player,const string&label={},int door=-1){
  const Station&s=m.s;
  int found=-1;float best=1e8f;vec3 spawn=city.surfacePoint(s.street),target=spawn;
  const auto&doors=m.doorways;WalkGraph graph(m);
  auto blocked=[&](vec3 q){return player.insideBuilding(city,q,.29f);};
  for(auto&t:doors){
   if((!label.empty()&&!m.matchesExit(t,label))||(door>=0&&door!=int(&t-doors.data())))continue;
   auto toTrain=graph.departure(m,t.p);
   float pathCost=toTrain.points.empty()?280.f:
     abs(toTrain.points.front().y-t.p.y)>.62f?190.f:distance(toTrain.points.front(),t.p)>4?22.f:0.f;
   if(t.walkway){
    float along=t.run-.32f;
    auto q=mix(t.p,t.outer(),along/t.run);
    if((s.code=="HUH"&&(t.label=="A3"||t.label=="D2"))||(s.code=="SIH"&&t.label=="C1"))
      q+=t.r*min(t.width*.32f,t.run*.081f);
    float score=pathCost-14.f+1.6f*(!t.anchored)+
     (size_t(&t-doors.data())>=m.preferredCount?18.f:0.f);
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
   // Aim through the centre of the first descending flight. Looking
   // squarely at the sign can put a straight walk into a handrail when
   // the surveyed stair is on a slight angle to the entrance line.
   float aim=0,runout=0;
   if(t.flight){
    auto a=t.flight->p[0],b=t.flight->p[1];
    if(b.y<a.y)std::swap(a,b);
    if(t.along(a)<-2.f&&distance(t.p,b)<2.1f){
     aim=clamp(t.lateral(a)/t.along(a),-.44f,.44f);
     runout=min(-t.along(a),9.f);
    }
   }
   vector<float> angles{0,-.29f,.29f,-.58f,.58f,-.96f,.96f};
   if(abs(aim)>.005f)angles.insert(angles.begin(),aim);
   // Estimated road widths include the pavement at A1 on Queen's Road
   // West and the tactile strip in front of J3 on Chater Road. Prefer
   // the clear centre of each approach, then run all collision checks.
   float atKerb=s.code=="SYP"&&t.label=="A1"?4.91f:
                s.code=="CEN"&&t.label=="J3"?5.86f:0.f;
   for(float h:{ideal,atKerb,5.8f,7.36f,4.36f,9.3f,3.32f,11.8f,2.4f,14.f}){
    for(float side:angles){
     if(h<t.run+.56f)continue;
     vec3 q=city.surfacePoint(t.p+(t.n+t.r*side)*h);
     float score=pathCost+(t.depth>0?-4.f:0.f)+abs(h-ideal)*.51f+abs(side)*1.97f+abs(t.ground-t.p.y)*1.62f+
                 max(0.f,t.width*.74f+.74f-h)*3.3f+max(0.f,t.run+2.25f-h)*1.17f+
                 dist(s.platform,t.p)*.008f+(t.surveyed?0.f:7.f)-min(6.f,t.width)*.24f;
     // Leave room for both the station roundel and the exit badge.
     // A short setback can otherwise crop both ends of a wide lintel.
     if(t.width>4.f&&h-.43f<t.width*.69f&&h!=atKerb)score+=28.f;
     if(h==atKerb&&side==0)score-=12.f;
     if(runout>0.f){
      float drift=abs(side-aim)*runout;
      float margin=max(.33f,t.flight->a*.5f-.44f);
      score+=min(32.f,max(0.f,drift-margin)*22.f)+min(1.7f,drift)*.8f;
     }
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
        auto u=f.p[j-1],v=f.p[j];
        if(dist(q,foot(q,u,v))<f.a*.5f+.19f){score+=12.f;break;}
        // A forecourt on the other side of a divided road can have a
        // good view, but a crash barrier in the middle of the approach.
        auto n=out(horiz(v-u));
        float sideA=dot(q-u,n),sideB=dot(t.p-u,n);
        if(sideA*sideB<0){
         auto cross=mix(q,t.p,sideA/(sideA-sideB));
         if(dist(cross,foot(cross,u,v))<.32f){score+=32;break;}
        }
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
     for(int j=1;j<=steps;j++)
      if(!test.move(city,horiz(mix(t.p,q,float(j)/steps)-test.p)))break;
     if(test.mode>=0||distance(test.p,q)>.46f)score+=45;
     if(score>=best)continue;
     best=score;spawn=q;target=t.p;found=int(&t-doors.data());
    }
   }
  }
  // Some entrances sit well inside a podium or at the end of a narrow
  // pedestrian alley. Its level landing is still an accessible place to
  // start, even if a long camera setback on the street isn't possible.
  if(found<0&&(!label.empty()||door>=0)){
   for(int i=0;i<int(doors.size());i++){
    const auto&t=doors[i];
    if((!label.empty()&&!m.matchesExit(t,label))||(door>=0&&door!=i))continue;
    float d=t.run-.035f;auto q=mix(t.p,t.outer(),d/t.run);
    Walker test;test.place(q,0,arrivalMode(m,i));
    int n=int(ceil(d/.067f));
    for(int j=1;j<=n;j++)
     if(!test.move(city,horiz(mix(q,t.p,float(j)/n)-test.p)))break;
    if(test.mode==m.id&&distance(test.p,t.p)<.17f)
     return {q,t.p,i,400};
   }
  }
  if(found<0&&label.empty()&&door<0){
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
