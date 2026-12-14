#pragma once
#include "road_tunnel_data.hpp"

// Shared cross sections for the collision surface, lamps, lining and cameras.
// Distances run in traffic order including the open cuts at either end.
namespace road_tunnels {
constexpr float clearance=5.28f;
struct Section {
 vec3 p,across;
 float s,blend=0,flare=0;
 vec3 rim(float x,float h=0)const{return point(x<0?x-flare:x,h);}
 vec3 point(float offset,float height=0)const{
  vec3 q=p+offset*across;
  if(blend>0)q.y=mix(q.y,db.ground(q)+.064f,blend);
  return q+Y*height;
 }
};
struct Bore {
 int id,lanes;
 float half,entry,exit,length;
 vector<Section> sections;
 float depth(float s)const{return min(s-entry,exit-s);}
 float parapet(float s)const{return 1.04f+2.9f*smoothstep(-22.f,0.f,depth(s));}
 float endDistance(float s)const{return min(s,length-s);}
 void init(int i){
  id=i;lanes=i/2==1?3:2;
  half=lanes*1.72f+.32f;
  auto&line=routes[i];
  float travel=0;
  auto axis=[&](int j){return unit(horiz(line.path[j+1]-line.path[j]));};
  for(int j=0;j<line.count;j++){
   if(j)travel+=dist(line.path[j-1],line.path[j]);
   vec3 a=axis(max(j-1,0)),b=axis(min(j,line.count-2));
   vec3 r=out(unit(a+b));
   sections.push_back({line.path[j]+.064f*Y,r/dot(out(a),r),travel});
  }
  entry=sections[line.entry].s;exit=sections[line.exit].s;length=travel;
  if(i==2){
   size_t start=sections.size()-std::size(kowloonFork);
   for(size_t j=0;j<std::size(kowloonFork);j++)
    sections[start+j].flare=max(0.f,kowloonFork[j]-1.72f);
  }
  // Ease the camber out of the surveyed road over the first two spans.
  for(auto&q:sections)q.blend=1.f-smoothstep(0.f,14.f,endDistance(q.s));
 }
 Section sample(float s)const{
  auto it=std::upper_bound(sections.begin()+1,sections.end()-1,s,[](float s,auto&q){return s<q.s;});
  auto&a=it[-1];auto&b=*it;
  float t=clamp((s-a.s)/(b.s-a.s),0.f,1.f);
  return {mix(a.p,b.p,t),mix(a.across,b.across,t),s,mix(a.blend,b.blend,t),mix(a.flare,b.flare,t)};
 }
 vec3 direction(float s)const{return unit(horiz(sample(s+3.f).p-sample(s-3.f).p));}
};
struct Position {
 const Bore*bore=nullptr;
 vec3 p{},dir{};
 float s=0,offset=0,flare=0;
 explicit operator bool()const{return bore!=nullptr;}
 float depth()const{return bore?bore->depth(s):-1e6f;}
 float edge()const{return bore->half-abs(offset)+(offset<0?flare:0.f);}
 bool level(vec3 q,float limit=.46f)const{return bore&&abs(q.y-p.y)<limit;}
};
struct Segment {
 const Bore*bore;
 int j;
 const Section&a()const{return bore->sections[j];}
 const Section&b()const{return bore->sections[j+1];}
};
struct Network {
 array<Bore,std::size(routes)> bores;
 map<Key,vector<Segment>> cells;
 vec3 lower{1e6f},upper{-1e6f};
 Network(){
  for(int i=0;i<int(bores.size());i++){
   auto&b=bores[i];b.init(i);
   for(int j=0;j+1<int(b.sections.size());j++){
    auto p=b.sections[j].p,q=b.sections[j+1].p;
    // The street shader samples local terrain openings out to 53 m.
    // Index their full reach even when the approach crosses a tile edge.
    bool cut=min(b.depth(b.sections[j].s),b.depth(b.sections[j+1].s))<=178.f;
    vec3 pad((cut?53.f:19.f)+max(b.sections[j].flare,b.sections[j+1].flare));
    lower=min(lower,min(p,q)-pad);upper=max(upper,max(p,q)+pad);
    auto lo=key(min(p,q)-pad),hi=key(max(p,q)+pad);
    for(int x=lo.first;x<=hi.first;x++)for(int z=lo.second;z<=hi.second;z++)
     cells[{x,z}].push_back({&b,j});
   }
  }
 }
 const vector<Segment>& nearby(vec3 q)const{
  static const vector<Segment> empty;
  if(q.x<lower.x||q.x>upper.x||q.z<lower.z||q.z>upper.z)return empty;
  auto it=cells.find(key(q));return it==cells.end()?empty:it->second;
 }
 Position locate(vec3 q,float margin=0)const{
  Position best;
  for(auto&seg:nearby(q)){
   auto&a=seg.a();auto&b=seg.b();
   vec3 d=horiz(b.p-a.p)/(b.s-a.s);
   float x=dot(q-a.p,out(d));
   if(x>seg.bore->half+margin||-x>seg.bore->half+margin+max(a.flare,b.flare))continue;
   // At bends the lateral edges run to the common miter, so their
   // along-road parameters differ slightly from the centre line's.
   float left=dot(a.across,d)*x,right=b.s-a.s+dot(b.across,d)*x;
   float u=dot(q-a.p,d);
   if(u<left-.001f||u>right+.001f)continue;
   float t=clamp((u-left)/(right-left),0.f,1.f);
   float flare=mix(a.flare,b.flare,t);
   if(-x>seg.bore->half+margin+flare||(best&&abs(x)>=abs(best.offset)))continue;
   vec3 p=mix(a.p,b.p,t);
   if(a.blend>0||b.blend>0)p.y=mix(a.point(x).y,b.point(x).y,t);
   best={seg.bore,p,d,mix(a.s,b.s,t),x,flare};
  }
  return best;
 }
};
inline const Network& network(){static const Network n;return n;}
inline Position locate(vec3 q,float margin=0){return network().locate(q,margin);}
inline Position cameraPosition(vec3 eye){
 auto p=locate(eye,.45f);
 if(!p||eye.y<p.p.y-.06f||eye.y>p.p.y+clearance+.02f)return {};
 return p;
}
} // namespace road_tunnels
