#pragma once
#include "walkway.hpp"
#include "interchange.hpp"
// A doorway uses the surveyed opening, which may be several metres away from
// the catalogue label point. Its direction is the outward normal of the edge.
// Decide which side faces outside from the floor footprint and the walking
// links that approach the opening from the concourse.
struct Threshold{
 vec3 p{},n{},r{};
 float width=0,run=0,ground=0;
 // When the doorway opens directly over a descending flight, carry
 // its street pavilion back as far as the buried part of the stair.
 float depth=0,shaftWidth=0;
 const Feature* flight=nullptr;
 bool surveyed=false;
 int walkway=0;
 int transfer=-1; // the other station already supplies this passage
 bool anchored=false;
 vector<pair<float,float>> sideOpenings;
 bool linkContains(vec3 q,float margin=0)const{
  return walkway&&along(q)>=-.56f&&along(q)<run+.28f&&
         abs(lateral(q))<width*.5f+.09f-margin&&abs(height(q)-q.y)<.64f;
 }
 static Threshold linkBase(const Feature&f,const vector<const Feature*>&paths){
  Threshold t;
  t.p=f.p[0];t.n=unit(horiz(f.p[2]-t.p));t.r=rightOf(t.n);
  t.walkway=f.sub;t.width=f.a;t.surveyed=true;t.anchored=(f.flags&255)>0;
  t.run=t.along(f.p[1]);t.ground=f.p[1].y+.031f;
  // An unmatched link has no surveyed outer anchor. Keep the entrance
  // and run fixed and turn this inferred vestibule away from a rising
  // stair if its floor would close the headroom over the measured route.
  if(!t.anchored){
   auto conflict=[&](vec3 n){
    ::walkway::Strip deck{t.p+n*.17f,at(t.p+n*t.run,t.ground),t.width*.5f+.12f,0,0,0};
    for(auto way:paths)for(size_t j=1;j<way->p.size();j++){
     auto a=way->p[j-1],b=way->p[j];
     if(abs(a.y-b.y)<.25f||min(a.y,b.y)>t.p.y||max(a.y,b.y)<t.p.y-2.6f)continue;
     float x,y;
     if(deck.interval(a,b,.32f,.11f,-2.41f,-.21f,x,y))return true;
    }
    return false;
   };
   if(conflict(t.n)){
    for(float a:{.21f,-.21f,.42f,-.42f,.63f,-.63f,.94f,-.94f,1.57f,-1.57f}){
     auto n=t.n*cos(a)+t.r*sin(a);
     if(!conflict(n)){t.n=n;t.r=rightOf(n);break;}
    }
   }
  }
  return t;
 }
 static Threshold link(const Feature&f,const vector<const Feature*>&paths){
  Threshold t=linkBase(f,paths);
  // A concourse connector can sit across a branch into the terminal.
  // Keep the side bay open at each measured level crossing.
  for(auto way:paths)for(size_t j=1;j<way->p.size();j++){
   auto a=way->p[j-1],b=way->p[j];
   float u=t.lateral(a),v=t.lateral(b);
   for(float side:{-1.f,1.f}){
    auto jamb=t.p+t.r*(side*(t.width*.5f+.113f))-t.n*.13f;
    if(distance(foot(jamb,a,b),jamb)<.68f)t.sideOpenings.emplace_back(side,-.13f);
    if(abs(u-v)<.14f)continue;
    float z=(side*(t.width*.5f+.068f)-u)/(v-u);
    if(z<0||z>1)continue;
    auto q=mix(a,b,z);float d=t.along(q);
    if(d>-.12f&&d<t.run+.29f&&abs(t.height(q)-q.y)<.48f)
     t.sideOpenings.emplace_back(side,d);
   }
  }
  // The exterior branch may end at a station link, outside the indoor
  // survey. Open only the bays that its width and measured grade reach.
  auto&net=walkway::network();
  for(float side:{-1.f,1.f}){
   auto off=t.r*(side*(t.width*.5f+.068f));
   auto a=t.p+off,b=t.outer()+off;
   for(u32 j:net.near(key((a+b)*.5f))){
    auto&s=net.strips[j];
    if(s.portal()||abs(dot(s.axis(),t.n))>.89f)continue;
    float x,y;
    if(!s.interval(a,b,.12f,.15f,-.5f,.5f,x,y))continue;
    t.sideOpenings.emplace_back(side,x*t.run);
    t.sideOpenings.emplace_back(side,y*t.run);
   }
  }
  return t;
 }
 bool openMouth(float side)const{
  if(transfer>=0)return true;
  for(auto [s,z]:sideOpenings)if(s==side&&z<.48f)return true;
  return false;
 }
 // At the outdoor end a branch can continue through the terminal
 // corner itself. A jamb there would stand on the tactile approach.
 bool openEnd(float side)const{
  if(transfer>=0)return true;
  for(auto [s,z]:sideOpenings)if(s==side&&z>run-.48f)return true;
  return false;
 }
 int bays()const{return clamp(int(round(run/2.27f)),2,12);}
 bool openBay(float side,int j)const{
  if(j<0||j>=bays())return false;
  if(transfer>=0)return true;
  float span=(run+.409f)/bays();
  for(auto [s,z]:sideOpenings)
   if(s==side&&z+.116f>j*span-.63f&&z+.116f<(j+1)*span+.63f)return true;
  return false;
 }
 int steps()const{return !walkway&&abs(ground-p.y)>.205f?int(ceil(abs(ground-p.y)/.16f)):0;}
 // On long, broad station stairs two intermediate grips divide
 // three lanes. Keep the centre line free for the through route.
 float divider()const{
  return width>=9.2f&&run>2.3f&&steps()>=6?(width-.64f)/6.f:0.f;
 }
 bool divided(vec3 from,vec3 to)const{
  float rail=divider();if(rail<=0||abs(height(to)-to.y)>.57f)return false;
  float side=lateral(to)>0?1.f:-1.f;
  auto separation=[&](vec3 q){
   float d=along(q);
   return sq(lateral(q)-rail*side)+sq(d-clamp(d,.073f,run+.14f));
  };
  auto gap=separation(to);
  return gap<sq(.248f)&&separation(from)>gap+.0001f;
 }
 template<class F> void railRuns(float side,F emit)const{
  ::walkway::Gaps gaps;
  for(auto [s,z]:sideOpenings)if(s==side)
   gaps.add((z-.58f)/run,(z+.58f)/run);
  gaps.solid([&](float a,float b){if((b-a)*run>.27f)emit(a,b);});
 }
 bool guarded(vec3 from,vec3 to)const{
  if(transfer>=0)return false;
  if(!walkway&&!steps())return false;
  if(divided(from,to))return true;
  float d=along(to),u=lateral(to);
  if(d<-.17f||d>run+.31f)return false;
  if(!walkway){
   if(to.y>height(to)+1.03f||to.y+1.67f<min(ground,p.y)-.14f)return false;
   float rail=width*.5f+.12f;
   if(abs(abs(u)-rail)>.235f)return false;
   float side=u>0?1.f:-1.f;
   bool blocked=false;
   railRuns(side,[&](float a,float b){
    auto gap=[&](vec3 q){
     float z=along(q);
     return sq(lateral(q)-rail*side)+sq(z-clamp(z,a*run,b*run));
    };
    float dist=gap(to);
    if(dist<sq(.235f)&&gap(from)>dist+.00012f)blocked=true;
   });
   return blocked;
  }
  if(abs(height(to)-to.y)>.57f)return false;
  if(abs(u)<width*.5f-.255f||abs(u)>width*.5f+.33f)return false;
  if(walkway){
   float side=u>0?1.f:-1.f;
   if((d<.51f&&openMouth(side))||(d>run-.51f&&openEnd(side)))return false;
   float t=(d+.116f)*bays()/(run+.409f);int j=int(floor(t));
   if(openBay(side,j)){
    float end=.21f*bays()/(run+.409f);
    if((t-j>end||openBay(side,j-1))&&(t-j<1.f-end||openBay(side,j+1)))return false;
   }
  }
  // Permit walking away from the rail if already within arm's reach.
  float rail=width*.5f+.01f;
  return abs(abs(lateral(from))-rail)>abs(abs(u)-rail)+.0001f;
 }
 string label;
 vec3 outer()const{return at(p+n*run,ground);}
 // At street level the cartographic buffers around the last few
 // metres of a pedestrian path are open forecourt, not a closed room.
 float front()const{return walkway?run+.14f:max(run+1.9f,8.35f);}
 float foreWidth()const{return width*.5f+(walkway?.39f:1.75f);}
 // The wall visibility buffer cannot represent a hole in a wall. A
 // segment crossing the station vestibule has to go through the normal
 // depth test, or it can hide the entire street when seen from inside.
 bool cutsFacade(vec3 a,vec3 b)const{
  float lo=0,hi=1;
  auto clip=[&](float x,float y,float l,float h){
   if(abs(y-x)<.0001f)return x>=l&&x<=h;
   float u=(l-x)/(y-x),v=(h-x)/(y-x);
   lo=max(lo,min(u,v));hi=min(hi,max(u,v));return lo<=hi;
  };
  float half=max(width,shaftWidth)*.5f+.45f;
  return clip(along(a),along(b),-max(3.42f,depth+.3f),run+.47f)&&
         clip(lateral(a),lateral(b),-half,half);
 }
 float lateral(vec3 q)const{return dot(q-p,r);}
 float along(vec3 q)const{return dot(q-p,n);}
 bool includes(vec3 q,float extra=0)const{
  float s=along(q);
  return s>=-.54f-extra&&s<=run+.28f+extra&&abs(lateral(q))<width*.5f+.09f+extra;
 }
 float height(vec3 q)const{
  float t=clamp(along(q)/max(.1f,run),0.f,1.f);
  int n=steps();if(n)t=round(t*n)/n;
  return mix(p.y,ground,t);
 }
};
inline string exitCode(const string&name){
 auto p=name.find("Exit ");
 if(p==string::npos)p=0;else p+=5;
 auto end=p;
 while(end<name.size()&&((name[end]>='A'&&name[end]<='Z')||
   (name[end]>='a'&&name[end]<='z')||(name[end]>='0'&&name[end]<='9')))end++;
 return end>p&&end-p<=5?name.substr(p,end-p):"MTR";
}
inline Threshold measureEntry(const Feature&f,const vector<const Feature*>&floors,
                              const vector<const Feature*>&links,const vector<const Feature*>&ramps){
 Threshold t;
 t.p=f.p.front();t.label=exitCode(f.name);t.surveyed=f.p.size()>=3&&dist(f.p[1],f.p[2])>.63f;
 t.width=t.surveyed?clamp(dist(f.p[1],f.p[2]),1.62f,13.2f):3.1f;
 vec3 approach(0);
 for(auto g:links){
  for(size_t j=1;j<g->p.size();j++){
   vec3 a=g->p[j-1],b=g->p[j];
   if(abs(a.y-t.p.y)>2.f&&abs(b.y-t.p.y)>2.f)continue;
   if(distance(t.p,b)>distance(t.p,a))std::swap(a,b);
   float d=distance(t.p,b);
   if(d<5.5f&&dist(a,b)>.1f)approach+=unit(horiz(b-a))*(1.f/(.36f+d*d));
  }
 }
 float best=1e6f;vec3 stairs(0);
 for(auto g:ramps){
  vec3 a=g->p.front(),b=g->p.back();if(a.y>b.y)std::swap(a,b);
  float d=dist(b,t.p)+abs(b.y-t.p.y)*3.1f;
  if(d<best){best=d;stairs=unit(horiz(b-a));}
 }
 if(best<14)approach+=stairs*(1.71f/(1+best*.16f));
 t.n=t.surveyed?out(unit(horiz(f.p[2]-f.p[1]))):unit(approach,unit(stairs));
 auto cover=[&](vec3 q){
  for(auto g:floors)if(abs(g->p[0].y-t.p.y)<.69f&&contains(*g,q))return true;
  return false;
 };
 float score=clamp(dot(t.n,approach),-1.f,1.f)*1.31f;
 for(float s:{.39f,1.05f,2.1f,3.8f}){
  float w=1.44f/(.84f+s*.4f);
  score+=w*(int(cover(t.p-t.n*s))-int(cover(t.p+t.n*s)));
 }
 if(score<0)t.n=-t.n;
 // An entrance line often represents the inner edge of a street landing.
 // In that case the small landing can occupy the outdoor side of the
 // opening and outweigh the entire descent. Use the descending flight
 // to resolve the direction, provided it heads *below* the pavement.
 float nearest=5.1f;
 for(auto g:ramps){
  auto a=g->p[0],b=g->p[1];
  if(a.y>b.y)std::swap(a,b);
  if(b.y-a.y<1.53f||abs(b.y-t.p.y)>.46f||a.y>db.ground(a)-1.81f)continue;
  if(b.y-a.y<3.12f&&distance(b,t.p)>.76f)continue;
  auto d=unit(horiz(b-a));float align=dot(t.n,d);
  if(abs(align)<.916f||abs(dot(b-t.p,rightOf(t.n)))>max(.61f,t.width*.5f-.44f))continue;
  float error=distance(t.p,b)+abs(b.y-t.p.y)*3;
  if(error<nearest){nearest=error;t.flight=g;}
 }
 if(t.flight){
  auto a=t.flight->p[0],b=t.flight->p[1];
  if(a.y>b.y)std::swap(a,b);
  if(dot(t.n,b-a)<0)t.n=-t.n;
  float behind=dot(t.p-b,t.n);
  if(b.y-a.y>=3.12f&&t.width<6.12f&&behind>-.82f){
   auto q=mix(b,a,clamp(3.48f/(b.y-a.y),0.f,1.f));
   vec3 side=rightOf(t.n);
   auto excess=max(abs(dot(q-t.p,side)),abs(dot(b-t.p,side)));
   t.shaftWidth=max(t.width,t.flight->a+.081f+2*excess);
   t.depth=clamp(dot(t.p-q,t.n)+.48f,3.8f,13.4f);
   if(t.shaftWidth>t.width+1.85f)t.depth=0;
  }
 }
 t.r=rightOf(t.n);
 float rise=abs(db.ground(t.p)-t.p.y);
 t.run=clamp(.85f+rise*2.35f,.86f,6.45f);
 t.ground=db.ground(t.p+t.n*t.run)+.065f;
 // A measured exterior flight ends at a public path that often turns
 // immediately along the frontage. Do not extend the inferred last
 // risers or their handrails over that pavement connection.
 for(auto stair:ramps){
  if(stair->sub!=12||!t.surveyed)continue;
  auto a=stair->p[0],b=stair->p[1];if(a.y>b.y)std::swap(a,b);
  if(b.y-a.y<.56f||b.y-a.y>3.32f||distance(t.p,b)>1.24f||
     abs(t.p.y-b.y)>.16f||abs(t.lateral(a))>t.width*.5f-.19f||
     abs(a.y-db.ground(a))>.42f||dot(t.n,unit(horiz(a-b)))<.94f)continue;
  float run=t.along(a)-.45f;
  if(run>=t.run||run<max(1.42f,rise/.72f))continue;
  t.run=run;t.ground=db.ground(t.p+t.n*run)+.065f;
 }
 // The measured indoor branch may run across one side of the
 // apron, or pass immediately behind a jamb. Reserve only that side.
 auto reserve=[&](vec3 a,vec3 b){
  if(min(a.y,b.y)>t.p.y+1.f||max(a.y,b.y)<t.p.y-1.f||dist(a,b)<.06f)return;
  if(dist(t.p,foot(t.p,a,b))>t.run+t.width*.5f+1.f)return;
  ::walkway::Strip path{a,b,.42f,0,0,0};
  for(float side:{-1.f,1.f}){
   auto off=t.r*(side*(t.width*.5f+.12f));
   auto jamb=t.p+off-t.n*.13f;
   if(distance(foot(jamb,a,b),jamb)<.56f)t.sideOpenings.emplace_back(side,-.13f);
   float u,v;
   if(!t.steps()||!path.interval(t.p+off,t.outer()+off,.06f,.23f,-1.03f,.63f,u,v))continue;
   int count=max(1,int(ceil((v-u)*t.run/.79f)));
   for(int k=0;k<=count;k++)t.sideOpenings.emplace_back(side,mix(u,v,float(k)/count)*t.run);
  }
 };
 // The last indoor node may be offset from the measured edge. Include
 // the short walk between them when fitting the jamb and rail ends.
 float cost=sq(3.4f);
 vec3 nearestPoint=t.p;
 for(auto way:links)for(size_t j=0;j<way->p.size();j++){
  auto p=way->p[j],d=p-t.p;
  float c=dot(d,d)+8*d.y*d.y;
  if(c<cost){cost=c;nearestPoint=p;}
  if(j)reserve(way->p[j-1],p);
 }
 if(abs(nearestPoint.y-t.p.y)<.22f)reserve(t.p,nearestPoint);
 return t;
}
// Some venues have two database records for one opening (an address node
// plus an edge). Keep the edge. Distinct adjacent portals share the sign
// code at several interchanges and must remain distinct.
inline vector<Threshold> publicThresholds(const vector<const Feature*>&entries,
 const vector<const Feature*>&floors,const vector<const Feature*>&links,const vector<const Feature*>&ramps){
 vector<Threshold> result;
 for(bool useEdge:{true,false})for(auto f:entries){
  if((f->p.size()>=3&&dist(f->p[1],f->p[2])>.63f)!=useEdge)continue;
  auto t=measureEntry(*f,floors,links,ramps);
  if(abs(db.ground(t.p)-t.p.y)>=(t.surveyed?3.6f:1.55f)||abs(t.ground-t.p.y)>=3.8f)continue;
  bool duplicate=false;
  for(auto&other:result)if(distance(other.p,t.p)<(useEdge?.6f:2.7f)&&
    (other.label==t.label||distance(other.p,t.p)<1.02f))duplicate=true;
  // Some point labels are several metres down the same concourse as
  // a surveyed door. Do not put an extra stair across a through route
  // when the measured edge for this exit is already available.
  if(!useEdge&&t.steps())for(auto&door:result){
   if(!door.surveyed||door.label!=t.label||abs(door.p.y-t.p.y)>.16f||
      dist(door.p,t.p)>18.f||dot(door.n,t.n)<.78f)continue;
   for(auto way:links)for(size_t i=1;i<way->p.size();i++){
    auto a=way->p[i-1],b=way->p[i];
    if(abs(a.y-t.p.y)>.16f||abs(b.y-t.p.y)>.16f)continue;
    auto q=foot(t.p+t.n*(t.run*.65f),a,b);
    if(t.along(q)>.28f&&t.along(q)<t.run+.25f&&abs(t.lateral(q))<t.width*.5f&&
       abs(dot(t.n,unit(horiz(b-a))))<.78f)duplicate=true;
   }
  }
  if(!duplicate)result.push_back(t);
 }
 return result;
}

#include "entry_links.hpp"
inline void walkway::Network::addPortals(){
 for(int i=0;i<int(db.stations.size());i++){
  auto plan=db.metro.load({i,0});
  vector<const Feature*> entries,floors,ramps,paths;
  for(auto&f:plan){
   if(f.k==7&&!f.sub)floors.push_back(&f);
   if(f.k==9)ramps.push_back(&f);
   if(f.k==10&&f.sub==1)entries.push_back(&f);
   if(f.k==12)paths.push_back(&f);
  }
  auto doors=arrival::openings(i,plan,entries,floors,paths,ramps);
  for(auto&t:doors){
   if(t.transfer>=0)continue;
   add({t.p-t.n*.53f,t.outer()+t.n*.293f,t.width*.5f+.12f,0,u8(t.walkway),u16(stationLink|8|t.walkway)});
  }
 }
}

// A short link from street to concourse can encode the same height
// change as the entrance steps. Keep the route vertices for the walk
// graph and let the apron supply the complete tread/handrail assembly.
inline bool apronLink(const Feature&f,const vector<Threshold>&doors){
 auto a=f.p[0],b=f.p[1];
 if(a.y>b.y)std::swap(a,b);
 if(b.y-a.y>3.32f||f.sub==8)return false;
 for(auto&t:doors){
  if(t.walkway||distance(b,t.p)>max(1.41f,t.width*.61f)||abs(t.p.y-b.y)>1.23f)continue;
  if(dist(a,b)<.61f)return true;
  if(t.along(a)>-.87f&&t.along(b)>-.93f&&
     abs(t.lateral(a))<t.width*.5f+3.26f&&abs(a.y-db.ground(a))<1.52f)return true;
 }
 return false;
}

#include "entry_house.hpp"
#include "linkway.hpp"
inline void thresholdMesh(Mesh&m,const Threshold&t,const Station&s){
 entryHouse(m,t,s);
 vec3 p=t.p,r=t.r,n=t.n;
 float w=t.width+.47f,half=w*.5f;
 Paint enamel(0x101b2c,PLAIN,.044f),anodized(0x9ca5a6,METAL),stone(0xc5c5b7,STONE);
 const Paint ceramic(mosaic(s),MOSAIC);
 // Floor follows the displacement in the two surveys, with a cast stone
 // lip, closed risers and tread nosings. At a nearly flush landing use a
 // single continuous sloping slab, the same plane used for collision.
 vec3 a=p-n*.14f,b=t.outer()+n*.12f;
 float rise=b.y-a.y;
 if(t.walkway)linkwayMesh(m,t,s);
 else if(t.steps()){
  // Place the boundary between two treads half a pitch from either
  // centre. The entrance and street each retain their own level landing.
  int steps=t.steps();
  for(int j=0;j<=steps;j++){
   float from=j?(j-.5f)*t.run/steps:-.14f;
   float to=j<steps?(j+.5f)*t.run/steps:t.run+.12f;
   vec3 c=p+n*((from+to)*.5f)+Y*(rise*j/steps+.026f);
   float full=c.y-min(a.y,b.y)+.169f;
   m.box(c-Y*(full*.5f),rise>0?-r:r,w-.04f,full,to-from,{stone.c,URBAN_TREAD});
   if((j&&rise>0)||(j<steps&&rise<0)){
    float nose=min(.057f,(to-from)*.42f);
    auto edge=c+n*((rise>0?-1.f:1.f)*(to-from-nose)*.5f)+Y*.005f;
    bool end=rise>0?(j==1||j==steps):(j==0||j==steps-1);
    m.rect(edge,r*(w-.24f),n*nose,end?Paint(0xecc64b):Paint(0x455158,PLATE));
   }
  }
  for(float side:{-1.f,1.f}){
   if(float split=t.divider()){
    auto off=r*side*split;
    auto first=t.p+off+n*.073f,last=t.outer()+off+n*.14f;
    handrail(m,first,last,.974f);
    m.bar(first+Y*.578f,last+Y*.578f,.043f,.043f,chrome);
    for(auto end:{first,last}){
     m.box(end+Y*.049f,r,.141f,.127f,.123f,anodized);
     m.rod(end+Y*.971f,end+Y*.734f,.031f,chrome,7);
    }
   }
   auto off=r*side*(half-.115f);
   t.railRuns(side,[&](float lo,float hi){
    auto railA=mix(t.p,t.outer(),lo)+off,railB=mix(t.p,t.outer(),hi)+off;
    handrail(m,railA,railB);
    for(auto end:{railA,railB}){
     m.box(end+Y*.068f,r,.11f,.137f,.121f,anodized);
     m.rod(end+Y*.92f,end+Y*.92f+n*(end==railB?.104f:-.104f),.03f,chrome,7);
    }
    m.bar(railA+Y*.57f,railB+Y*.57f,.039f,.037f,chrome);
    auto edge=r*side*.044f;
    m.box3((railA+railB)*.5f+edge+Y*.05f,r*.13f,Y*.255f,railB-railA,anodized);
   });
  }
 }else{
  m.box3((a+b)*.5f-Y*.04f,r*(w-.02f),Y*.14f,b-a,stone);
  for(float offset:{-.048f,.048f})m.box(p+n*offset+Y*.038f,r,w-.38f,.016f,.035f,anodized);
 }
 // Gutters, canopy, fluorescent tubes and individual roof seams.
 vec3 ceiling=p-n*.43f+Y*3.345f;
 m.box(ceiling,r,w+.2f,.142f,2.25f,anodized);
 m.box(ceiling+n*1.109f+Y*.038f,r,w+.24f,.174f,.086f,dark);
 m.box(ceiling-Y*.065f+n*1.082f,r,w+.207f,.096f,.078f,chrome);
 int ribs=max(3,int(w/.61f));
 for(int i=0;i<=ribs;i++){
  vec3 c=ceiling+r*((i/float(ribs)-.5f)*w);
  m.box(c+Y*.079f,r,.029f,.024f,2.15f,chrome);
 }
 // Portal reveals. Keep the clear width of the survey edge between jambs.
 for(float side:{-1.f,1.f}){
  vec3 off=r*(half-.122f)*side,c=p+off;
  if(t.openMouth(side)){
   // Hang the lintel from the roof where the jamb crosses a walkway.
   m.box(c+Y*2.79f-n*.13f,r,.245f,.846f,.77f,ceramic);
   m.box(c+Y*2.366f-n*.13f,r,.271f,.052f,.793f,anodized);
   continue;
  }
  m.box(c+Y*1.59f-n*.13f,r,.245f,3.246f,.77f,ceramic);
  m.box(c+Y*.165f-n*.125f,r,.264f,.355f,.791f,anodized);
  for(float k:{-1.f,1.f})m.box(c+Y*1.32f+n*.252f+r*k*.115f,r,.022f,2.26f,.034f,chrome);
  m.box(c+Y*2.345f+n*.258f,r,.225f,.08f,.041f,anodized);
  m.box(ceiling+off-Y*.38f-n*.43f,r,.118f,.77f,.12f,anodized);
  m.bar(c+Y*2.54f-n*.31f,c+Y*3.24f-n*1.27f,.096f,.078f,anodized);
 }
 // The route plate stays readable even when the opening is very narrow.
 float signWidth=t.walkway?max(w-.72f,2.58f):max(w+.072f,2.52f);
 vec3 panel=p+n*.138f+Y*2.855f;
 m.box(panel,r,signWidth,.824f,.493f,enamel);
 m.box(panel-Y*.416f,r,signWidth+.018f,.035f,.522f,chrome);
 m.box(panel-Y*.45f-n*.052f,r,signWidth-.41f,.045f,.22f,fluoro);
 for(float side:{-1.f,1.f}){
  vec3 axis=r*side;float hw=signWidth*.5f;
  vec3 c=panel+n*side*.253f;
  mtrDisc(m,c-axis*(hw-.397f),axis,.308f);
  m.sign(c,axis,min(5.2f,signWidth-1.566f),.707f,s.zh+"站|"+s.en,0xf5faff,.73f);
  vec3 exit=c+axis*(hw-.39f);
  m.rect(exit,axis*.601f,Y*.593f,{0xedb52b,PLAIN,.36f});
  m.text(exit+n*side*.012f,axis,Y,.455f,t.label,{0x13181f,LABEL,.04f},.518f);
 }
 m.light(p+Y*2.28f,vec3(.69f,.8f,.86f),5.4f);
}
