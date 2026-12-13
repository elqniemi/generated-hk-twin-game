#pragma once
#include <set>

// Keep only the local sweep of the coaches, not references into a Railway.
// Stations stream in after the service pack is loaded and can outlive a run.
namespace rail_platform {
struct Chord{
 vec3 a,b,normal,portal;
 bool center;
};
inline vector<vector<Chord>> sweeps;

inline bool crosses(vec3 a,vec3 b,const Chord&car,float radius){
 if(abs(a.y-car.a.y)>.4f)return false;
 auto c=car.a,d=car.b;
 auto close=[&](vec3 p,vec3 s,vec3 t){return dist(p,foot(p,s,t))<radius;};
 if(close(a,c,d)||close(b,c,d)||close(c,a,b)||close(d,a,b))return true;
 vec3 u=out(b-a),v=out(d-c);
 return dot(c-a,u)*dot(d-a,u)<0&&dot(a-c,v)*dot(b-c,v)<0;
}

inline void fitScreens(vector<Feature>&data,const vector<Chord>&cars){
 // Small offsets only where a corner intrudes into the moving stock. Keep
 // vertices shared by adjoining screen facets together. A long panel can
 // have one end on a bend and the central door on the straight stretch.
 auto clear=[&](vec3 p){
  float worst=0;
  vec3 q=p;
  for(auto&car:cars){
   if(abs(car.a.y-p.y)>.2f)continue;
   if(car.center&&len2(p-car.portal)<sq(2.41f)&&abs(dot(p-car.portal,car.normal))<.035f)return p;
   vec3 delta=p-foot(p,car.a,car.b);
   if(len2(delta)>=sq(1.663f))continue;
   // A terminus can have a second screen on the far side (Lo Wu).
   vec3 n=dot(delta,car.normal)<-.25f?-car.normal:car.normal;
   float shift=1.663f-dot(delta,n);
   if(shift>worst){q=p+n*shift;worst=shift;}
  }
  return q;
 };
 vector<Feature> extra;
 std::set<const Feature*> omit;
 for(auto&f:data)if(f.k==8&&(f.sub==1||f.flags)){
  auto a=f.p[0],b=f.p[1],u=unit(b-a),c=clear(a),d=clear(b);
  // Two transverse wall segments on the west approach to Causeway Bay
  // straddle the full track. Cut an opening only for a true crossing.
  // Keep the public floor, route and the wall on either side of the bore.
  if(f.sub!=1){
   for(auto&car:cars){
    float slope=abs(dot(u,car.normal));
    if(slope<.7f||!crosses(a,b,car,0.f))continue;
    float left=(abs(dot(a-car.a,car.normal))-2.78f)/slope;
    float right=(abs(dot(b-car.a,car.normal))-2.78f)/slope;
    if(left>.15f){extra.push_back(f);extra.back().p={c,a+u*left};}
    if(right>.15f){extra.push_back(f);extra.back().p={b-u*right,d};}
    omit.insert(&f);break;
   }
   if(omit.count(&f))continue;
  }
  float w=dist(a,b);
  vector<float> cuts;
  auto cut=[&](float t){if(t>.96f&&t<w-.96f)cuts.push_back(t);};
  if(w>12.f){
   if(dist(a,c)>.01f)cut(6.f);
   if(dist(b,d)>.01f)cut(w-6.f);
  }
  for(auto&car:cars){
   if(abs(car.a.y-a.y)>.2f)continue;
   for(auto corner:{car.a,car.b}){
    float t=dot(corner-a,u);
    if(len2(corner-a-u*t)<sq(1.66f))cut(t);
   }
   if(car.center&&dist(foot(car.portal,a,b),car.portal)<.04f){
    float t=dot(car.portal-a,u);
    cut(t-2.2f);cut(t+2.2f);
   }
  }
  if(cuts.empty()&&c==a&&d==b)continue;
  std::sort(cuts.begin(),cuts.end());
  vector<vec3> edge{c};
  float prev=0;
  for(float t:cuts)if(t-prev>.93f){
   edge.push_back(clear(a+u*t));prev=t;
  }
  edge.push_back(d);
  // Simplify against all the original samples, not just immediate
  // neighbours. Local errors otherwise accumulate along a 300 m panel.
  vector<vec3> run{c};
  auto simplify=[&](auto&&self,int start,int finish)->void{
   float worst=.008f;
   int split=-1;
   for(int j=start+1;j<finish;j++){
    float error=dist(edge[j],foot(edge[j],edge[start],edge[finish]));
    if(error>worst){worst=error;split=j;}
   }
   if(split<0){run.push_back(edge[finish]);return;}
   self(self,start,split);self(self,split,finish);
  };
  simplify(simplify,0,int(edge.size())-1);
  edge.swap(run);
  f.p={edge[0],edge[1]};
  for(size_t j=2;j<edge.size();j++){
   extra.push_back(f);extra.back().p={edge[j-1],edge[j]};
  }
 }
 if(!omit.empty())data.erase(std::remove_if(data.begin(),data.end(),[&](auto&f){return omit.count(&f);}),data.end());
 for(auto&f:extra)data.push_back(std::move(f));
 // b is unused on packed wall records. A negative value suppresses only
 // the decorative recess across the tracks, never the platform glass.
 for(auto&f:data)if(f.k==8&&f.sub==1){
  auto a=f.p[0],b=f.p[1],u=unit(b-a),offset=out(u)*4.56f;
  for(auto&car:cars)if(crosses(a+offset-u*.14f,b+offset+u*.14f,car,1.79f)){
   f.b=-1;break;
  }
 }
}
}
// Nam Cheong's platform 4 amenity adjoins an aisle. The original screen
// classifier picked its inner boundary, behind the platform. Use the outer
// parallel wall facing the track, keeping all floor and walk vertices intact.
// tools/rail.py applies the same test before fitting the track.
inline void namCheongScreens(vector<Feature>&data){
 for(auto&point:data)if(point.k==10&&point.sub==8&&point.name.find("4號月台")!=string::npos){
  vec3 axis=unit(vec3(.746f,0,.666f)),normal=out(axis);
  for(auto&wall:data)if(wall.k==8&&abs(wall.p[0].y-point.p[0].y)<.1f){
   auto a=wall.p[0]-point.p[0],b=wall.p[1]-point.p[0];
   if(abs(dot((a+b)*.5f,axis))>100||abs(dot((a+b)*.5f,normal))>4)continue;
   if(wall.sub==1){wall.sub=0;wall.name.clear();}
   if(dot(b-a,axis)>.5f&&min(dot(a,normal),dot(b,normal))>.65f&&max(dot(a,normal),dot(b,normal))<3.f){
    wall.sub=1;wall.name=point.name;
   }
  }
  break;
 }
}
inline void alignRailScreens(const Station&station,vector<Feature>&data){
 if(station.code=="NAC")namCheongScreens(data);
 // At some platform amenities the buffered floor polygon has a small
 // rounded lobe. Following each facet with a solid wall puts a pillar
 // straight through the centre door (for example at Lai King). Bridge
 // only short outward bulges between two matching long screen panels.
 // This runs before Metro indexes any feature pointers. Floor polygons,
 // height anchors, station entrances and public walk lines stay intact.
 vector<Feature*> faces;
 std::set<const Feature*> omit;
 for(auto&f:data)if(f.k==8&&f.sub==1)faces.push_back(&f);
 for(auto first:faces){
  if(dist(first->p[0],first->p[1])<4.f)continue;
  auto a=first->p[1],axis=unit(a-first->p[0]),normal=out(axis);
  vec3 b=a;
  vector<Feature*> facets;
  float height=0;
  for(int j=0;j<10;j++){
   Feature*next=nullptr;
   for(auto f:faces)if(distance(f->p[0],b)<.012f&&!omit.count(f)){next=f;break;}
   if(!next)break;
   vec3 chord=next->p[1]-b;
   if(length(chord)>3.95f){
    if(facets.size()<2||height<.1f||dot(axis,unit(chord))<.995f||
       dot(b-a,axis)<.89f||abs(dot(b-a,normal))>.118f)break;
    omit.insert(facets.begin(),facets.end());
    // Keep the original meeting points at both ends of a curved join.
    // On a straight run, extend the first panel for continuous markings.
    if(abs(dot(b-a,normal))<.022f)first->p[1]=b;
    else{omit.erase(facets.front());facets.front()->p[1]=b;}
    break;
   }
   if(dot(chord,axis)<-.05f||length(chord)>2.7f)break;
   b=next->p[1];
   float h=dot(b-a,normal);
   if(dot(b-a,axis)>6.f||h<-.13f||h>1.3f)break;
   height=max(height,h);
   facets.push_back(next);
  }
 }
 if(!omit.empty())data.erase(std::remove_if(data.begin(),data.end(),[&](auto&f){return omit.count(&f);}),data.end());
 if(!rail_platform::sweeps.empty())
  rail_platform::fitScreens(data,rail_platform::sweeps.at(db.ids.at(station.code)));
}
