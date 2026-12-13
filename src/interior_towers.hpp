#pragma once
#include "interior_plan.hpp"

namespace indoor {
// Some LandsD blocks have a street podium and entirely separate tower
// parts. The facade at walking height selects the podium. A player has to
// be able to reach the rooms above it without flying up to a tower edge.
struct Towers{
 struct Part{
  Feature building;
  Survey survey;
  vec3 center;
  bool same;
 };
 vector<Part> parts;
 int primary=-1,current=-1;
 static string canonical(string s){
  s=english(s);
  for(auto&c:s)if(c>='a'&&c<='z')c-='a'-'A';
  return s;
 }
 static bool sameName(const string&a,const string&b){
  if(a.empty()||b.empty())return false;
  if(canonical(a)==canonical(b))return true;
  auto i=a.find('|'),j=b.find('|');
  return i>0&&i!=string::npos&&i==j&&a.compare(0,i,b,0,j)==0;
 }
 static bool supported(const Feature&base,const Feature&top,vec3 center){
  // Test actual overlap at the common slab. A nearby building, bridge or
  // distant wing sharing a name cannot become a lift destination by name.
  if(!insidePoly(base.p,center))return false;
  int hits=0;
  for(vec3 q:top.p)if(insidePoly(base.p,mix(q,center,.146f)))hits++;
  return size_t(hits)*4>=top.p.size()*3;
 }
 void read(const City&city,const Pack&data,const Feature&base,Survey&survey){
  *this={};
  if(base.b-base.a<2.31f||base.p.size()<3||area(base.p)<39.f)return;
  vec3 lo=base.p[0],hi=lo;
  for(vec3 q:base.p){lo=min(q,lo);hi=max(q,hi);}
  int first=clamp(base.flags?int(base.flags):int(round((base.b-base.a)/survey.pitch(base))),1,140);
  if(first>=140)return;
  for(auto&[key,tile]:city.tiles)for(auto&f:tile->buildings){
   if(f.id==base.id||f.p.size()<3||abs(f.a-base.b)>.62f||f.b-f.a<5.53f)continue;
   if(f.name.empty()&&!f.flags&&f.b-f.a<9.5f)continue;
   vec3 c=mean(f.p);
   if(c.x<lo.x||c.x>hi.x||c.z<lo.z||c.z>hi.z||!supported(base,f,c)||area(f.p)<33)continue;
   bool same=sameName(base.name,f.name);
   // Shopping surveys can already span a named upper part. join() owns
   // these floors, including their original global level labels.
   if(same&&survey.use==Mall)continue;
   Survey s;s.read(data,key,f);
   int count=f.flags?int(f.flags):max(1,int(round((f.b-f.a)/s.pitch(f))));
   if(!s.observations.empty())count=max(count,s.observations.rbegin()->first+1);
   s.storey=clamp((f.b-f.a)/count,2.77f,5.25f);
   s.first=first;
   s.high=clamp(max(first+count-1,s.high),first,140);
   parts.push_back({f,std::move(s),c,same});
  }
  if(parts.empty())return;
  std::sort(parts.begin(),parts.end(),[](auto&a,auto&b){
   if(a.same!=b.same)return a.same;
   if(a.building.b!=b.building.b)return a.building.b>b.building.b;
   return a.building.id<b.building.id;
  });
  // Continue the normal lift into a matching tower. A distinct named
  // tower above another venue needs an explicitly labelled public stop.
  bool extension=parts.front().same||(parts.size()==1&&base.name.empty()&&survey.use!=Mall);
  if(extension&&(survey.observations.empty()||survey.observations.rbegin()->first<first)){
   primary=0;
   survey.storey=clamp((base.b-base.a)/first,2.77f,5.25f);
   survey.high=max(survey.high,parts[0].survey.high);
   parts[0].survey.high=survey.high;
  }
 }
 int wing(int level,int requested=-1)const{
  int index=requested>=0?requested:current>=0?current:primary;
  return index>=0&&level>=parts[index].survey.first?index:-1;
 }
 void links(Plan&p)const{
  if(p.level||parts.size()<=size_t(primary>=0)||!p.exit.valid)return;
  Plan::Grid nav(p);
  int region=nav.component(p.exit.spawn());if(!region)return;
  p.towerNames.resize(parts.size());
  for(int i=0;i<int(parts.size());i++)if(i!=primary){
   auto&part=parts[i];auto&label=p.towerNames[i];
   label=part.building.name.empty()?useName(part.survey.use)+" "+to_string(i+1):part.survey.name;
   vec3 target=part.center;
   // At the nearest open point in the public aisle suspend a directional
   // sign. It occupies no floor area and must not mask another action.
   int found=0;float best=1e9f;
   for(int j=0;j<int(nav.cells.size());j++)if(nav.cells[j]==region){
    vec3 q=nav.pos(j);
    float d=dist(q,target);if(d>=best||dist(q,p.exit.p)<3.08f)continue;
    bool near=false;
    for(auto&g:p.landings)if(dist(q,g.p)<3.14f){near=true;break;}
    if(near||!p.free(q,.671f)||p.inRoom(q))continue;
    best=d;found=j;
   }
   if(!found)continue;
   vec3 q=nav.pos(found);
   vec3 dir=dot(p.exit.spawn()-q,p.r)>0?p.r:-p.r;
   p.landings.push_back({q,dir,true,false,false,0,i});
  }
 }
};
} // namespace indoor
