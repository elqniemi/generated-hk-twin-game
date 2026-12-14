#pragma once
#include "navigation.hpp"

// First visible manoeuvre on an indoor walk. Derive turns from metre-long
// chords so a set of survey vertices along a curve never becomes a stream
// of instructions. A lift is identified by its real endpoints.
struct WalkingCue{
 enum Kind{Follow,Face,Left,Right,Back,Rise,Descend,LiftUp,LiftDown,Finish};
 Kind kind=Follow;
 float remaining=0,ahead=0,bearing=0;
 vec3 point{};
 static float angle(vec3 a,vec3 b){return atan2(dot(out(a),b),dot(a,b));}
 static WalkingCue find(const Path&path,vec3 p,vec3 look,const Metro*metro){
  WalkingCue cue;
  auto&v=path.points;
  if(v.empty())return cue;
  vec3 prev=p;
  for(vec3 q:v){cue.remaining+=distance(prev,q);prev=q;}
  cue.point=v.back();
  auto before=[&](size_t i){
   auto q=v[i];
   while(i>0)if(dist(q,v[--i])>1.92f)return v[i];
   return p;
  };
  auto after=[&](size_t i){
   auto q=v[i];
   while(++i<v.size())if(dist(q,v[i])>1.92f)return v[i];
   return v.back();
  };
  auto target=v.front();
  for(size_t i=1;i<v.size()&&dist(p,target)<1.32f&&abs(target.y-p.y)<.8f;i++)target=v[i];
  auto wanted=unit(horiz(target-p),look);
  cue.bearing=angle(unit(horiz(look)),wanted);
  float covered=0;
  prev=p;
  for(size_t i=0;i<v.size()&&covered<24.f;i++){
   vec3 q=v[i];float grade=q.y-prev.y;
   float run=dist(prev,q),length=distance(prev,q);
   if(abs(grade)>.46f&&abs(grade)>.21f*run){
    bool lift=false;
    if(metro&&path.lifts)for(auto f:metro->lifts)for(int j:{0,1})
     if(distance(q,f->p[j])<.25f&&distance(prev,f->p[1-j])<(i==0?2.45f:.32f))lift=true;
    cue.kind=lift?(grade>0?LiftUp:LiftDown):(grade>0?Rise:Descend);
    cue.point=prev;cue.ahead=covered;
    break;
   }
   covered+=length;prev=q;
   if(i+1==v.size()||covered<1.12f)continue;
   auto incoming=horiz(q-before(i)),outgoing=horiz(after(i)-q);
   if(dot(incoming,incoming)<.9f||dot(outgoing,outgoing)<.9f)continue;
   float turn=angle(unit(incoming),unit(outgoing));
   if(abs(turn)<.88f)continue;
   cue.ahead=covered;cue.point=q;
   cue.kind=abs(turn)>2.77f?Back:turn>0?Right:Left;
   break;
  }
  if(abs(cue.bearing)>1.08f&&dist(p,target)>1.28f&&
      (cue.ahead>1.95f||cue.kind==Follow)){
   cue.kind=Face;cue.point=target;cue.ahead=0;
  }else if(cue.kind==Follow&&cue.remaining<6.45f)cue.kind=Finish;
  return cue;
 }
 bool lift()const{return kind==LiftUp||kind==LiftDown;}
 string title()const{
  string label;
  switch(kind){
   case Face:return abs(bearing)>2.27f?"Turn around":bearing>0?"Face right":"Face left";
   case Back:label="Double back";break;
   case Right:label="Turn right";break;
   case Left:label="Turn left";break;
   case Rise:label="Go up";break;
   case Descend:label="Go down";break;
   case LiftUp:label=ahead<=2.4f?"E   Take lift up":"Lift up";break;
   case LiftDown:label=ahead<=2.4f?"E   Take lift down":"Lift down";break;
   case Finish:return "Just ahead";
   default:return "Follow the dots";
  }
  if(ahead>2.4f)label+=" in "+to_string(int(ahead+.5f))+" m";
  return label;
 }
};
