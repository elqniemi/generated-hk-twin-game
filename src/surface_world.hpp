#pragma once
#include "surface_models.hpp"
#include "surface_clearance.hpp"

namespace surface {
// Use one queryable profile for the visible rails and the fleet. A bridge
// flag alone gives the old rail strip a vertical 5.4 m step at each end.
struct TrackMap {
 struct Edge {vec3 a,b;};
 map<Key,vector<Edge>> profiles;
 struct Island {
  Call call;
  float depth,lo,hi;
  float centre()const{return (lo+hi)*.5f;}
  float width()const{return hi-lo;}
 };
 map<Key,vector<Island>> platforms;
 static Key cell(vec3 p){return {int(floor(p.x/24)),int(floor(p.z/24))};}
 TrackMap(){
  load();
  map<Key,vector<vec3>> rails;
  for(int i=0;i<int(routes.size());i++){
   auto&l=routes[i];if(isBus(l.kind))continue;
   for(auto p:l.path)rails[cell(p)].push_back(p);
   bool light=l.kind==Kind::LightRail;
   float half=light?.895f:.695f;
   for(int j=0;j<int(l.stops.size());j++){
    auto p=l.stops[j].p;
    auto&stops=platforms[key(p)];
    if(std::none_of(stops.begin(),stops.end(),[&](const Island&v){return dist(v.call.platform().p,p)<3.15f;}))
     stops.push_back({{i,j},light?19.f:9.f,-half,half});
   }
   // Include the line at street level as well. At a grade-separated
   // crossing both centre lines can be within a centimetre in plan.
   for(int j=1;j<int(l.path.size());j++){
    auto a=l.path[j-1],b=l.path[j];
    profiles[cell((a+b)*.5f)].push_back({a,b});
   }
  }
  // Fit each island between its own track and any neighbouring track.
  // Check the ends as well as the centre on bends. The 0.85 m allowance
  // covers half a path sample beyond each end of the canopy.
  for(auto&tile:platforms)for(auto&v:tile.second){
   auto&l=v.call.line();auto&stop=v.call.platform();
   auto axis=unit(horiz(l.dir(stop.s))),right=out(axis);
   auto [x,z]=cell(stop.p);
   float clearance=dimensions(l.kind).halfWidth+.105f;
   for(int i=x-1;i<=x+1;i++)for(int j=z-1;j<=z+1;j++){
    auto local=rails.find({i,j});if(local==rails.end())continue;
    for(auto p:local->second){
     auto delta=p-stop.p;
     if(abs(delta.y)>3.5f||abs(dot(axis,delta))>v.depth*.5f+.85f)continue;
     float side=dot(right,delta);
     if(side<0)v.lo=max(v.lo,side+clearance);
     else v.hi=min(v.hi,side-clearance);
    }
   }
  }
 }
 vec3 rail(vec3 p,bool bridge,bool light)const{
  auto [x,z]=cell(p);
  float best=1.65f;
  float ground=db.ground(p),head=light?.21f:.11f,height=ground+head;
  for(int i=x-1;i<=x+1;i++)for(int j=z-1;j<=z+1;j++){
   auto it=profiles.find({i,j});if(it==profiles.end())continue;
   for(auto&e:it->second){
    auto q=foot(p,e.a,e.b);float gap=dist(q,p);
    if((q.y-ground>2.7f)!=bridge)gap+=.05f;
    if(gap<best)best=gap,height=q.y;
   }
  }
  if(best==1.65f&&bridge)height+=5.4f;
  return at(p,max(ground+head-.01f,height));
 }
};
inline const TrackMap& trackMap(){
 static TrackMap table;
 return table;
}
// The rail passes through an open ground level. Clip the soffit beams to
// each footprint, including concave wings, and support it at the backs of
// the platforms so the roadway and both running tracks remain open.
inline void stationSoffit(Mesh&m,const Feature&f,int lod){
 auto roof=f.p;
 for(auto&p:roof)p.y=f.a-.295f;
 m.polygon(roof,{},{0xaaa79f,CONCRETE});
 if(lod<2||roof.size()<3)return;
 auto origin=roof.front();
 vec3 axis=X;float width=0;
 for(size_t i=0;i<roof.size();i++){
  auto edge=roof[(i+1)%roof.size()]-roof[i];
  if(float d=length(edge);d>width){axis=edge/d;width=d;}
 }
 auto normal=out(axis);
 float lo=0,hi=0;
 for(auto p:roof){
  float t=dot(p-origin,normal);
  lo=min(lo,t);hi=max(hi,t);
 }
 vector<float> spans;
 auto intersect=[&](float t){
  spans.clear();
  auto a=roof.back();
  for(auto b:roof){
   float ta=dot(a-origin,normal),tb=dot(b-origin,normal);
   if((ta<t)!=(tb<t))spans.push_back(dot(mix(a,b,(t-ta)/(tb-ta))-origin,axis));
   a=b;
  }
  std::sort(spans.begin(),spans.end());
 };
 Paint support={0xb7b6ac,CONCRETE};
 for(float t=lo+3.8f;t<hi-.32f;t+=7.6f){
  intersect(t);
  for(size_t i=1;i<spans.size();i+=2){
   float run=spans[i]-spans[i-1]-.40f;
   if(run<.8f)continue;
   auto start=origin+normal*t+axis*(spans[i-1]+.2f);
   m.box(start+axis*(run*.5f)-Y*.14f,axis,run,.32f,.46f,support);
   for(float h=3.f;h<run-1.6f;h+=6.f)
    m.box(start+axis*h-Y*.335f,axis,2.77f,.074f,.21f,{0xffedc3,PLAIN,.86f});
  }
 }
 for(const auto&[tile,stops]:trackMap().platforms)for(auto&island:stops){
  auto call=island.call;
  if(call.line().kind!=Kind::LightRail||island.width()<.72f)continue;
  auto&stop=call.platform();
  if(abs(stop.p.x-origin.x)>360||abs(stop.p.z-origin.z)>360)continue;
  auto d=unit(horiz(call.line().dir(stop.s)));
  for(float run:{-6.93f,6.93f}){
   auto p=stop.p+d*run+out(d)*(island.lo+.22f);
   float t=dot(p-origin,normal);
   if(t<lo||t>hi)continue;
   intersect(t);
   if((std::upper_bound(spans.begin(),spans.end(),dot(p-origin,axis))-spans.begin())%2==0)continue;
   auto top=at(p,origin.y);
   m.bar(db.floorPoint(p),top,.39f,.39f,support);
   m.box(top-Y*.26f,d,1.39f,.58f,1.24f,support);
  }
 }
}
inline void tracks(Mesh&m,const Feature&f,int quality){
 const auto&profiles=trackMap();
 bool light=f.sub==2;
 float gauge=light?.7175f:.5335f,phase=f.b;
 const Paint sleeper{0x756957,CONCRETE},web{0x544e49,METAL},wire{0x3f433e,METAL};
 auto anchor=profiles.rail(f.p.front(),f.flags!=0,light);
 for(size_t j=1;j<f.p.size();j++){
  auto from=f.p[j-1],to=f.p[j];
  float len=dist(from,to);int count=max(1,int(ceil(len/3.6f)));
  auto axis=unit(horiz(to-from)),right=out(axis);
  for(int k=1;k<=count;k++){
   auto a=anchor,b=profiles.rail(mix(from,to,float(k)/count),f.flags!=0,light);anchor=b;
   float step=dist(a,b);if(step<.001f)continue;
   float lift=max(a.y-db.ground(a),b.y-db.ground(b));
   if(lift>.25f){
    float width=light?3.03f:2.24f;
    m.bar(a-Y*.38f,b-Y*.38f,width,.60f,{0x96948d,CONCRETE});
    if(lift>2.42f&&fmod(phase,24.f)+step>=24.f){
     auto p=mix(a,b,(24.f-fmod(phase,24.f))/step);
     m.bar(db.floorPoint(p,-.08f),p-Y*.45f,.85f,.85f,{0x96938c,CONCRETE});
    }
   }
   if(light&&quality>0){
    for(float s=.82f-fmod(phase,.82f);s<=step;s+=.82f)
     m.box(mix(a,b,s/step)-Y*.061f,right,2.14f,.082f,.22f,sleeper);
   }
   for(float side:{-gauge,gauge}){
    auto lateral=right*side;
    m.bar(a+lateral-Y*.026f,b+lateral-Y*.026f,.107f,.065f,web);
    m.bar(a+lateral,b+lateral,.073f,.022f,chrome);
   }
   if(quality>0){
    m.bar(a+Y*5.62f,b+Y*5.62f,.029f,.029f,wire);
    if(fmod(phase,31.f)+step>=31.f){
     auto p=mix(a,b,(31.f-fmod(phase,31.f))/step);
     auto contact=p+Y*5.62f;
     if(light){
      auto mast=p+right*1.72f;
      m.bar(mast,mast+Y*6.28f,.118f,.118f,wire);
      m.bar(mast+Y*5.97f,contact+Y*.35f-right*.56f,.063f,.063f,wire);
      m.bar(contact,contact+Y*.36f,.04f,.04f,wire);
     }else{
      // Tram wires are normally suspended across the carriageway.
      m.bar(contact-right*7.f+Y*.36f,contact+right*7.f+Y*.36f,.023f,.023f,wire);
      m.bar(contact,contact+Y*.36f,.04f,.04f,wire);
     }
    }
   }
   phase+=step;
  }
 }
}
inline void stops(Groups&groups,Key k,int quality){
 auto&table=trackMap().platforms;
 auto it=table.find(k);if(it==table.end())return;
 for(auto&island:it->second){
  if(island.width()<.72f)continue;
  auto&l=island.call.line();auto&stop=island.call.platform();
  auto d=unit(horiz(l.dir(stop.s))),r=out(d),p=stop.p+r*island.centre();
  bool light=l.kind==Kind::LightRail;
  float depth=island.depth,width=island.width();
  auto&m=groups.get(p,22.f);
  // Preserve the kerb-side pedestrian access. The centre of the platform
  // is kept free for boarding, including at the short Island tram islands.
  Paint trim{light?0x823449u:0x15564bu,METAL},yellow{0xf6c346,PLAIN};
  float base=db.ground(p);
  if(light&&p.y-base>.4f){
   m.box(p-Y*.29f,d,depth,.67f,width-.11f,{0xadaaa1,CONCRETE});
  }else{
   float rise=light?.25f:.185f;
   p=db.floorPoint(p,rise);
   m.box(p-Y*(rise*.5f),d,depth,rise,width-.11f,{0xb7b6ac,CONCRETE});
  }
  float offset=width*.5f-.20f;
  m.box(p+r*offset+Y*(light&&p.y-base>.4f?.058f:.014f),d,depth,.021f,.146f,yellow);
  vec3 side=p-r*offset;
  for(float sign:{-1.f,1.f}){
   auto pillar=side+d*(sign*(depth*.5f-.85f));
   m.bar(pillar,pillar+Y*2.83f,.088f,.10f,trim);
   auto board=pillar+Y*2.31f;
   m.box(board,d,2.41f,.59f,.104f,trim);
   if(quality)for(float face:{-1.f,1.f}){
    auto q=board+r*(face*.057f),across=d*face;
    m.text(q+Y*.118f,across,Y,.206f,stop.zh,{0xf9eed6,LABEL,.18f},2.22f);
    m.text(q-Y*.122f,across,Y,.166f,stop.name,{0xffffff,LABEL,.28f},2.22f);
   }
  }
  if(light||quality>=2){
   m.box(p+Y*2.85f,d,depth,.104f,width,trim);
   m.box(p+Y*2.783f,d,depth*.77f,.022f,.089f,{0xffedc3,PLAIN,.65f});
  }
 }
}

// Test the ends as well as an interior crossing of the two axes. The
// latter matters when two long vehicles meet in the middle of a junction.
inline bool overlap(vec3 a,vec3 b,vec3 c,vec3 d,float clearance){
 auto u=b-a,v=d-c;
 float det=dot(out(u),v);
 if(abs(det)>.0001f){
  float s=dot(out(c-a),v)/det,t=dot(out(c-a),u)/det;
  if(s>0&&s<1&&t>0&&t<1&&abs(mix(a.y,b.y,s)-mix(c.y,d.y,t))<clearance)return true;
 }
 return distance(a,foot(a,c,d))<clearance||distance(b,foot(b,c,d))<clearance||
        distance(c,foot(c,a,b))<clearance||distance(d,foot(d,a,b))<clearance;
}
// The driver is drawn by SurfaceDriver. The passenger rides a particular
// scheduled run, which also exists when viewed from the pavement.
struct Fleet {
 int aboard=-1,driver=-1;
 float start=0;
 vec3 driverP{},driverDir{};
 Call pickup;
 template<class Body>void draw(Mesh&m,Camera&cam,float time,int quality,vector<Body>&cars)const{
  auto keep=[&](Kind kind,vec3 p,vec3 d,bool reserve){
   auto size=dimensions(kind);auto axis=d*(size.halfLength-size.halfWidth);
   Body item{p-axis,p+axis,size.halfWidth*2.f};
   if(!reserve)for(auto&other:cars)
    if(overlap(item.a,item.b,other.a,other.b,.5f*(item.width+other.width)+.14f))return false;
   cars.push_back(item);return true;
  };
  if(driver>=0)keep(routes[driver].kind,driverP,driverDir,true);
  auto add=[&](int i,State st,vec3 p,bool ridden){
   auto&line=routes[i];
   float range=distance(p,cam.eye);
   if(!ridden&&(range>169.f||!cam.intersects(p-vec3(11,2,11),p+vec3(11,6,11))))return;
   if(driver==i&&distance(driverP,p)<28.f)return;
   auto dir=line.dir(st.s);
   if(!keep(line.kind,p,dir,ridden))return;
   float steer=isBus(line.kind)?dot(out(dir),line.dir(st.s+4.4f))*.71f:0;
   vehicle(m,line,p,dir,st.s,ridden?0:range,quality,st.doors,st.braking,false,steer);
  };
  auto priority=[&](int i,float trip,bool ridden){
   auto st=routes[i].state(time-trip);add(i,st,routes[i].pos(st.s),ridden);
  };
  if(aboard>=0)priority(aboard,start,true);
  // A requested trip has priority over background services sharing a
  // platform. Never offer an invisible vehicle when two services coincide.
  float due=0;
  if(pickup.valid()){
   auto&route=pickup.line();due=route.tripAt(pickup.stop,time);
   if(due<=time)priority(pickup.route,due,false);
  }
  nearbyRuns(cam.eye,time,172.f,[&](int i,float trip,State st,vec3 p){
   if(i==aboard&&abs(trip-start)<.1f)return;
   if(i==pickup.route&&abs(trip-due)<.1f)return;
   add(i,st,p,false);
  });
 }
};
}
