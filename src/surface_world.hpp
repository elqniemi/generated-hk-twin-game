#pragma once
#include "surface_models.hpp"
#include "surface_platforms.hpp"
#include "metro.hpp"
#include "bearing_mesh.hpp"
#include "drape.hpp"

namespace surface {
// The rail passes through an open ground level. Clip the soffit beams to
// each footprint, including concave wings, and support it at the backs of
// the platforms so the roadway and both running tracks remain open.
inline void stationSoffit(Mesh&m,const Feature&f,int lod){
 auto roof=f.p;
 for(auto&p:roof)p.y=f.a-.295f;
 bool terminal=f.id==queenswayPlaza;
 bearings::survey().each({f.id,0,bearings::Station},[&](const bearings::Pier&p){
  bearings::draw(m,p,lod>=2,true);
 });
 auto firstFace=m.idx.size();
 m.polygon(roof,{},{0xaaa79f,CONCRETE});
 if(lod<2||roof.size()<3)return;
 if(terminal){
  // The park above the covered bus interchange is mapped to the same
  // footprint. Fill unsurveyed ground under the slab with paving, below
  // all measured street surfaces. Reuse the concave roof triangulation.
  auto end=m.idx.size();Paint finish(0xbbb5ac,SLAB);
  for(auto j=firstFace;j<end;j+=3)
   Drape{m,finish.pack(),0,.033f,.29f}.project({m.v[m.idx[j]].pos,m.v[m.idx[j+1]].pos,m.v[m.idx[j+2]].pos});
 }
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
   // The Drake Street first floor is just above a double-decker.
   // Recess both the luminaires and the structure into the slab.
   bool recess=terminal;
   for(float h=0;!recess&&h<run+.7f;h+=.7f){
    auto p=start+axis*min(h,run);
    // Include roadway finish, headroom and the bottom of the fixture.
    recess=p.y-db.ground(p)<5.16f;
   }
   if(!recess)m.box(start+axis*(run*.5f)-Y*.14f,axis,run,.32f,.46f,support);
   for(float h=3.f;h<run-1.6f;h+=6.f){
    auto lamp=start+axis*h;
    if(recess){
     m.rect(lamp-Y*.009f,axis*2.83f,normal*.28f,{0x505153,METAL});
     m.rect(lamp-Y*.016f,axis*2.71f,normal*.19f,{0xffeddb,PLAIN,1.08f});
     if(h<4.f||h>run-8.f)m.light(lamp-Y*.26f,vec3(1.05f,.91f,.76f),6.74f);
    }else m.box(lamp-Y*.335f,axis,2.77f,.074f,.21f,{0xffedc3,PLAIN,.86f});
   }
  }
 }
 if(terminal){
  // Cut the sloping public stairs through the soffit, including the
  // escalators beside C1. A route on the upper floor needs no hole.
  vector<fitout::Passage> stairs;
  const auto&net=walkway::network();
  auto l=origin,h=origin;
  for(auto p:roof){l=min(l,p);h=max(h,p);}
  auto first=key(l-8.f),last=key(h+8.f);
  for(int x=first.first;x<=last.first;x++)for(int z=first.second;z<=last.second;z++)for(u32 i:net.near({x,z})){
   auto&s=net.strips[i];
   if(key(s.mid())!=Key{x,z}||s.tube()||s.portal()||(s.flags&walkway::duplicateApron))continue;
   if(min(s.a.y,s.b.y)>origin.y||max(s.a.y,s.b.y)+2.5f<origin.y)continue;
   if(!walkway::within(roof,s.a)&&!walkway::within(roof,s.b)&&!walkway::within(roof,s.mid()))continue;
   auto deck=s.footprint();
   auto&cut=stairs.emplace_back(deck.a,deck.b);
   cut.limit[2]=cut.limit[3]=s.half+.11f;cut.limit[4]=2.5f;
   cut.lo-=vec3(s.half);cut.hi+=vec3(s.half);
  }
  fitout::trim(m,stairs);
 }
}
inline void tracks(Mesh&m,const Feature&f,int quality){
 const auto&track=railProfiles().tracks.at({f.id,f.b});
 bool light=f.sub==2;
 float gauge=light?.7175f:.5335f,phase=f.b;
 const Paint sleeper{0x756957,CONCRETE},web{0x544e49,METAL},wire{0x3f433e,METAL};
 bearings::survey().each({f.id,f.b,bearings::LightRail},[&](const bearings::Pier&p){
  bearings::draw(m,p,quality>0);
 });
 float start=0;
 for(size_t j=1;j<track.path.size();j++){
  auto a=track.path[j-1],b=track.path[j];
  float step=dist(a,b);if(step<.001f)continue;
  auto right=out(unit(horiz(b-a)));
  float lift=max(a.y-db.ground(a),b.y-db.ground(b));
  if(lift>.25f){
   float width=light?3.03f:2.24f;
   m.bar(a-Y*.38f,b-Y*.38f,width,.60f,{0x96948d,CONCRETE});
  }
  if(light&&quality>0&&!(track.flags[j-1]&1)){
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
   for(float s:track.masts)if(abs(s)>start&&abs(s)<=start+step){
    auto p=mix(a,b,(abs(s)-start)/step),contact=p+Y*5.62f;
    auto arm=s<0?-right:right,mast=p+arm*1.72f;
    auto table=trackMap().nearby.find(key(mast));
    if(table!=trackMap().nearby.end()&&std::any_of(table->second.begin(),table->second.end(),
         [&](auto v){return v->floor(mast)>mast.y-.7f;}))continue;
    if(lift>.25f)m.bar(p-Y*.20f,mast-Y*.20f,.2f,.19f,web);
    m.bar(lift>.25f?mast-Y*.24f:db.floorPoint(mast),mast+Y*6.28f,.118f,.118f,wire);
    m.bar(mast+Y*5.97f,contact+Y*.35f-arm*.56f,.063f,.063f,wire);
    m.bar(contact,contact+Y*.36f,.04f,.04f,wire);
   }
   if(!light&&fmod(phase,31.f)+step>=31.f){
    // Tram wires are normally suspended across the carriageway.
    auto contact=mix(a,b,(31.f-fmod(phase,31.f))/step)+Y*5.62f;
    m.bar(contact-right*7.f+Y*.36f,contact+right*7.f+Y*.36f,.023f,.023f,wire);
    m.bar(contact,contact+Y*.36f,.04f,.04f,wire);
   }
  }
  phase+=step;start+=step;
 }
}
inline void stops(Groups&groups,Key k,int quality){
 auto&table=trackMap().platforms;
 auto it=table.find(k);if(it==table.end())return;
 for(auto&island:it->second){
  if(island.width()<.72f)continue;
  auto&l=island.call.line();auto&stop=island.call.platform();
  auto d=island.axis,r=out(d),p=island.p;
  bool light=l.kind==Kind::LightRail;
  float depth=island.depth,width=island.width();
  auto&m=groups.get(p,22.f);
  // Preserve the kerb-side pedestrian access. The centre of the platform
  // is kept free for boarding, including at the short Island tram islands.
  Paint trim{light?0x823449u:0x15564bu,METAL},yellow{0xf6c346,PLAIN};
  float thick=island.thickness();
  m.box(p-Y*(thick*.5f),d,depth,thick,width-.11f,{0xb7b6ac,CONCRETE});
  float offset=width*.5f-.20f;
  m.box(p+r*offset+Y*.014f,d,depth,.021f,.146f,yellow);
  if(light){
   m.bar(p-r*offset-d*depth*.5f+Y*.96f,p-r*offset+d*depth*.5f+Y*.96f,.065f,.068f,trim);
   for(int i:{0,1}){
    auto&end=island.ends[i];auto dir=i?d:-d;
    auto start=p+dir*(depth*.5f);
    if(!end.steps){
     m.bar(start-r*offset+Y*.96f,start+r*offset+Y*.96f,.065f,.068f,trim);
     m.bar(start+r*offset,start+r*offset+Y*.96f,.069f,.069f,trim);
     continue;
    }
    float tread=end.run/end.steps;
    auto foot=at(start+dir*end.run,end.toe);
    m.bar(start-Y*.31f,foot-Y*.18f,width-.17f,.19f,{0x98968d,CONCRETE});
    for(int j=0;j<end.steps;j++){
     float run=(j+.5f)*tread;
     auto centre=at(start+dir*run,island.height((i?1.f:-1.f)*(depth*.5f+run)));
     m.box(centre-Y*.15f,d,tread+.008f,.30f,width-.11f,{0xa9a89f,CONCRETE});
     if(quality)m.box(centre+Y*.006f+dir*(tread*.5f-.035f),d,.055f,.012f,width-.14f,yellow);
    }
    for(float side:{-1.f,1.f}){
     auto a=start+r*(side*(width*.5f-.10f)),b=at(a+dir*end.run,end.toe);
     m.bar(a+Y*.89f,b+Y*.89f,.055f,.055f,chrome);
     if(end.run>2.f)m.bar(a+Y*.49f,b+Y*.49f,.043f,.043f,trim);
     int parts=max(1,int(ceil(end.run/1.6f)));
     for(int j=0;j<=parts;j++){
      auto q=mix(a,b,float(j)/parts);
      m.bar(q-Y*.13f,q+Y*.89f,.057f,.057f,trim);
     }
    }
   }
  }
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
   if(line.kind==Kind::Ferry)return;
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
