#pragma once
#include "pavement.hpp"
#include "terrain.hpp"
#include "walkway_mesh.hpp"

// Road markings follow the layer and RM symbol in the Traffic Aids Drawings.
// Labels and arrows stay geometric in world coordinates and follow the grade.
// 52 is road paint, 53–57 are the five additional measured-surface materials.
namespace streets {
const Paint white(0xe4e3d8,52,.062f),yellow(0xfdc635,52,.045f);
inline Paint material(int type){
 switch(type){
  case 1:return {0x9ca5b0,ASPHALT};
  case 2:return {0x999fa3,57};
  case 3:return {0xc6c7c7,SLAB};
  case 4:return {0xefa78f,53};
  case 5:return {0xadaeac,54};
  case 6:return {0xdad7ce,55};
  case 7:return {0xb2b1ab,54};
  case 8:return {0xa25346,56};
  case 9:return {0xb9b7ac,SLAB};
  default:return {0xa5a5a2,WORN};
 }
}
struct Build{
 Map& map;
 Groups& roads;
 Groups& fixtures;
 Groups& close;
 int quality;
 // The kerbstone sits on the footway side of an edge. Test the two sides
 // separately to avoid generating kerbs around every pavement material seam.
 void kerb(const Shape&f){
  int start=0;float level=top(f.type);
  for(int end:f.ends){
   int j=end-1;
   for(int i=start;i<end;j=i++){
    vec3 a=f.p[j],b=f.p[i];float l=dist(a,b);if(l<.065f)continue;
    vec3 u=a-map.origin,v=b-map.origin;
    if((u.x==v.x&&(u.x<.012f||u.x>T-.012f))||(u.z==v.z&&(u.z<.012f||u.z>T-.012f)))continue;
    vec3 axis=unit(b-a),r=out(axis);
    int parts=max(1,int(ceil(l/1.76f)));
    vec3 p=a;
    for(int k=1;k<=parts;k++){
     vec3 q=mix(a,b,float(k)/parts),mid=(q+p)*.5f;
     int side=map.atPoint(mid-r*.372f);
     bool edge=side==1||side==2||side==10;
     auto&g=roads.get(mid,22);
     auto y=db.floorPoint(p,level),z=db.floorPoint(q,level);
     g.quad(y-Y*(level+.015f),z-Y*(level+.015f),z,y,{0x88847b,CONCRETE},{0,0},{l/parts*.52f,.138f});
     if(edge){
      // A chipped granite nosing, joint gap and soiled drainage edge.
      auto c=p+axis*.006f,d=q-axis*.006f;
      if(dist(c,d)>.043f){
       Surface::groundPoly(g,{c,c+r*.143f,d+r*.143f,d},Paint(0xc3bfb4,SLAB),level+.004f,.52f);
       Surface::groundPoly(g,{p,p-r*.178f,q-r*.178f,q},{0x737572,SLAB},roadway+.006f,.47f);
      }
     }
     p=q;
    }
   }
   start=end;
  }
 }
 void patch(const Shape&f){
  if(f.p.size()<3||f.ends.empty())return;
  vector<vector<array<float,2>>> rings;
  int start=0;
  for(int end:f.ends){
   auto&ring=rings.emplace_back();ring.reserve(end-start);
   for(int j=start;j<end;j++)ring.push_back({f.p[j].x,f.p[j].z});
   start=end;
  }
  auto idx=mapbox::earcut<u32>(rings);
  Paint color=material(f.type);
  float level=top(f.type);
  float scale=f.type==4?.252f:f.type==5?.252f:f.type==3?.314f:.22f;
  if(f.layer==Crossing){color=yellow;level=.091f;}
  if(f.layer==Guidance){color={0xdbad4f,TACTILE};level=.194f;scale=.44f;}
  for(size_t i=0;i<idx.size();i+=3){
   auto a=f.p[idx[i]],b=f.p[idx[i+1]],c=f.p[idx[i+2]];
   auto&g=roads.get((a+b+c)/3.f,22);
   Surface::groundPoly(g,{a,b,c},color,level,scale);
  }
  if(f.layer==Land&&raised(f.type))kerb(f);
 }
 void line(const Shape&f){
  int code=f.type;
  bool amber=code==40||code==41||code==43||f.layer==YellowBox;
  Paint color=amber?yellow:white;
  float width=.11f,ink=0,gap=0;
  bool dual=(code==1||code==12||code==14||code==40);
  if(code==11||code==12||code==13||code==14||code==15)width=.205f;
  if(code>=35&&code<=37)width=.22f;
  if(code==13||code==15){ink=.60f;gap=.3f;dual=true;}
  if(code==101){ink=2;gap=4;}
  if(code==102){ink=3;gap=6;}
  if(code==103){ink=4;gap=8;}
  if(code==104){ink=4;gap=2;}
  if(code==105){ink=6;gap=3;}
  if(code==106||code==107||code==7||code==48){ink=1;gap=1;}
  if(code==108){ink=1;gap=3.5f;}
  if(code==178){width=.08f;ink=.72f;gap=.64f;}
  if(code==54||code==55||code==58||code==161){ink=.53f;gap=.51f;}
  float phase=f.phase;
  for(size_t j=1;j<f.p.size();j++){
   vec3 a=f.p[j-1],b=f.p[j],axis=unit(b-a),r=out(axis);float l=dist(a,b);
   if(l<.014f)continue;
   auto segment=[&](vec3 p,vec3 q,float off){
    auto&m=roads.get((p+q)*.5f,22);
    Surface::strip(m,p+r*off,q+r*off,r,width,amber?.083f:.086f,color);
   };
   auto stroke=[&](vec3 p,vec3 q){
    if(dual){segment(p,q,width*.91f);segment(p,q,-width*.91f);}
    else if(code==2||code==3)segment(p,q,width*.92f*(code==2?1.f:-1.f));
    else segment(p,q,0.f);
   };
   if(ink==0)stroke(a,b);
   else for(float x=-fmod(phase,ink+gap);x<l;x+=ink+gap){
    float t0=max(0.f,x),t1=min(x+ink,l);
    if(t1>t0+.012f)stroke(a+axis*t0,a+axis*t1);
   }
   if(code==2||code==3)for(float t=-fmod(phase,6.f);t<l;t+=6.f){
    float t0=max(0.f,t),t1=min(t+4.f,l);
    if(t1>t0+.012f)segment(a+axis*t0,a+axis*t1,width*.92f*(code==2?-1.f:1.f));
   }
   phase+=l;
  }
 }
 void symbol(const Mark&f){
  auto p=f.p,d=vec3(cos(f.angle),0,sin(f.angle)),r=out(d);
  int code=f.type;
  auto&m=roads.get(p,22);constexpr float h=.096f;
  auto strip=[&](vec3 a,vec3 b,float w){
   Surface::strip(m,p+a,p+b,out(unit(b-a)),w,h,white);
  };
  auto tri=[&](vec3 a,vec3 b,vec3 c){Surface::groundPoly(m,{p+a,p+b,p+c},white,h,.34f);};
  if(code>=17&&code<=30){
   int kind=(code-17)/2;
   bool straight=kind==0||kind==3||kind==4||kind==6;
   bool left=kind==1||kind==3||kind>=5;
   bool right=kind==2||kind==4||kind>=5;
   float z=code%2?1.f:1.5f;
   strip(-d*(1.9f*z),d*((straight?1.19f:.3f)*z),.204f);
   if(straight)tri(d*(2.1f*z),d*(.74f*z)+r*.277f,d*(.74f*z)-r*.277f);
   for(float side:{-1.f,1.f}){
    if(side<0?!left:!right)continue;
    vec3 sideways=r*side;
    auto q=d*((straight?-.36f:.25f)*z);
    auto corner=q+sideways*.53f+d*(.44f*z);
    strip(q,corner,.218f);
    tri(corner+sideways*.51f,corner-sideways*.163f+d*.42f,corner-sideways*.163f-d*.42f);
   }
   return;
  }
  if(code==115){
   vec3 a=d*1.33f-r*.746f,b=d*1.33f+r*.746f,c=-d*1.58f;
   strip(a,b,.137f);strip(b,c,.146f);strip(c,a,.146f);
   return;
  }
  auto stencil=[&](vec3 pos,string label,float size,float width,float length){
   size_t start=m.v.size();
   m.text(p+pos,r,d*length,size,label,{0xe4e2d6,LABEL,.056f},width);
   for(size_t j=start;j<m.v.size();j++){auto&v=m.v[j];v.pos=db.floorPoint(v.pos,h+.004f);}
  };
  if(code==135||code==136){
   bool right=code==135;
   stencil(-d*.078f,right?"望右 LOOK RIGHT →":"← LOOK LEFT 望左",.25f,2.52f,1.32f);
  }else if(code==33||code==34){
   stencil(d*1.4f,code==33?"BUS":"TRAM",.78f,2.15f,1.9f);
   stencil(d*.25f,"LANE",.78f,2.15f,1.9f);
   stencil(-d*1.32f,code==33?"巴士綫":"電車綫",.91f,2.28f,1.5f);
  }else if(code==47){
   stencil(d*.63f,"BUS STOP",.69f,2.76f,2.f);stencil(-d*.69f,"巴士站",.83f,2.4f,1.61f);
  }
 }
 vec3 seat(vec3 p)const{return db.floorPoint(p,top(map.atPoint(p)));}
 vec3 towardRoad(vec3 p,const vector<Feature>&ways)const{
  float best=1e6f;
  vec3 n=Z;
  for(auto&f:ways)if(f.k==2&&f.sub<=6&&!(f.flags&96)){
   for(size_t j=1;j<f.p.size();j++){
    auto q=foot(p,f.p[j-1],f.p[j]);float d=dist(q,p);
    float score=d-.32f*f.a;
    if(score<best){best=score;n=unit(horiz(q-p));}
   }
  }
  return n;
 }
 // The street survey is two dimensional. Reserve only the parts of a
 // stair or ramp that reach head height here. Keep a turning space at
 // the foot and include the actual station aprons.
 vector<walkway::Strip> approaches;
 void reserveApproaches(){
  auto k=key(map.origin);auto&net=walkway::network();
  for(auto j:net.near(k)){
   auto&s=net.strips[j];
   if(!s.portal()&&!s.flight()&&s.type!=11&&!(s.flags&48))continue;
   float a=s.a.y-db.ground(s.a),b=s.b.y-db.ground(s.b);
   if(min(a,b)>2.55f||max(a,b)<-1.6f)continue;
   approaches.push_back(s);
   // A narrow circulation lane beyond the last step lets a person
   // turn onto the pavement when the surveyed fence crosses a station
   // forecourt. Do not remove the whole fence along a wide frontage.
   if(s.portal()&&s.type==0){
    auto lane=s;
    lane.a=s.b;lane.b=db.floorPoint(s.b+s.axis()*2.57f,.137f);
    if(abs(lane.b.y-lane.a.y)>.83f)continue;
    lane.half=min(1.34f,s.half);
    approaches.push_back(lane);
   }
  }
 }
 bool inApproach(vec3 p,float margin)const{
  for(auto&s:approaches){
   float a,b;
   if(s.interval(p,p,margin,.82f,-2.36f,1.71f,a,b))return true;
  }
  return false;
 }
 void panel(vec3 p,vec3 q,vec3 axis,const Shape&f,bool last){
  auto r=out(axis);
  auto center=(p+q)*.5f;
  auto&m=fixtures.get(center,18);
  if(f.layer==Planter){
   m.bar(p+Y*.24f,q+Y*.24f,.28f,.71f,{0x909286,CONCRETE});
   m.bar(p+Y*.607f,q+Y*.607f,.32f,.074f,{0xb7b5a2,SLAB});
   nature::shrub(m,center+Y*.56f,hash32(int((center.x+36000)*12)),.61f,6,2);
   return;
  }
  Paint finish(0x999d99,METAL);
  m.box(p+Y*.405f,axis,.066f,1.08f,.082f,finish);
  if(last)m.box(q+Y*.405f,axis,.066f,1.08f,.082f,finish);
  if(f.type==2){
   for(float y:{.48f,.64f})m.bar(p+Y*y,q+Y*y,.114f,.172f,finish);
   m.bar(p+Y*.58f,q+Y*.58f,.149f,.077f,chrome);
  }else{
   m.bar(p+Y*.956f,q+Y*.956f,.068f,.067f,finish);
   m.bar(p+Y*.249f,q+Y*.249f,.041f,.047f,finish);
   auto&detail=close.get(center,11);
   int bars=clamp(int(round(dist(p,q)/.14f)),1,20);
   for(int k=1;k<bars;k++){
    auto base=mix(p,q,float(k)/bars);
    detail.box(base+Y*.603f,axis,.023f,.707f,.027f,finish);
   }
   if(quality>0){
    detail.box(p+Y*.069f,axis,.119f,.235f,.127f,{0x595d5a,METAL});
    detail.box(p+Y*.884f,axis,.091f,.092f,.102f,chrome);
    for(float s:{-1.f,1.f})
     detail.box(p+Y*.87f+r*.053f*s,axis,.036f,.06f,.007f,{0xe9ddd2,PLAIN,.18f});
   }
  }
 }
 void rail(const Shape&f){
  for(size_t i=1;i<f.p.size();i++){
   auto a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.09f)continue;
   vec3 axis=unit(b-a);int n=max(1,int(round(l/2.01f)));
   for(int j=0;j<n;j++){
    auto p=seat(mix(a,b,float(j)/n)),q=seat(mix(a,b,float(j+1)/n));
    walkway::Gaps gaps;
    for(auto&s:approaches){
     float lo,hi;
     if(s.interval(p,q,f.layer==Planter?.38f:.17f,1.13f,-1.47f,1.71f,lo,hi))
      gaps.add(lo,hi);
    }
    gaps.solid([&](float lo,float hi){
     auto start=mix(p,q,lo),end=mix(p,q,hi);
     if(dist(start,end)<.115f)return;
     // Both cut ends need a post, including an opening that begins
     // at the exact boundary between two panels.
     panel(start,end,axis,f,j==n-1||hi<1||inApproach(end,.22f));
    });
   }
  }
 }
 void grating(const Mark&obs,const vector<Feature>&ways){
  auto p=seat(obs.p);
  float level=p.y-db.ground(p);
  auto&m=close.get(p,13);
  if(obs.type==1){
   float size=.346f;
   p.y+=.035f;
   vec3 x=(db.floorPoint(p+X*size)-db.floorPoint(p-X*size))*.5f;
   vec3 z=(db.floorPoint(p+Z*size)-db.floorPoint(p-Z*size))*.5f;
   m.circle(p,x,z,{0x292d2e,METAL},18);
   m.circle(p+Y*.003f,x*.94f,z*.94f,{0x656969,PLATE},18);
   for(float k:{-.48f,.48f})m.rect(p+x*k+Y*.008f,x*.21f,z*.066f,rubber);
   return;
  }
  vec3 n=towardRoad(p,ways),r=out(n);
  auto cap=[&](float a,float b,float w,float h,float lift,Paint c){
   auto v=p+r*a+n*b;
   Surface::groundPoly(m,{v-r*w-n*h,v+r*w-n*h,v+r*w+n*h,v-r*w+n*h},c,level+lift,.84f);
  };
  cap(0,0,.323f,.25f,.028f,{0x555351,METAL});
  cap(0,0,.296f,.214f,.031f,{0x141819,PLAIN});
  for(int j=-4;j<=4;j++)cap(.061f*j,0,.011f,.21f,.035f,{0x656764,METAL});
  cap(0,0,.292f,.015f,.038f,{0x555758,METAL});
 }
 void signal(const Mark&obs){
  auto p=seat(obs.p);auto&m=fixtures.get(p,16);
  vec3 n(cos(obs.angle),0,sin(obs.angle)),r=rightOf(n);
  bool pedestrian=obs.type==2;
  float height=pedestrian?2.36f:3.34f;
  m.tube(p-Y*.22f,p+Y*(height+.42f),.078f,.058f,chrome,7);
  m.tube(p-Y*.067f,p+Y*.53f,.122f,.113f,dark,7);
  vec3 center=p+n*.205f+Y*height;
  int count=pedestrian?2:3;
  float w=pedestrian?.272f:.37f,step=w*.91f;
  m.box(center,r,w+.088f,count*step+.097f,.236f,rubber);
  m.box(center+n*.125f,r,w,count*step+.042f,.052f,dark);
  bool crossStreet=abs(n.x)>abs(n.z);
  for(int j=0;j<count;j++){
   auto c=center+Y*((.5f*(count-1)-j)*step)+n*.16f;
   m.circle(c,r*w*.364f,Y*w*.364f,{0x040807,PLAIN},12);
   u32 tint=j==0?0xff2b10:j+1==count?0x25ff9c:0xff9f14;
   // The scalar specifies the lamp aspect and axis, the game clock drives
   // the cycle in the shader. Signal timing is illustrative.
   float phase=(crossStreet!=pedestrian?4.f:0.f)+float(j==0?0:j+1==count?2:1);
   m.circle(c+n*.006f,r*w*.313f,Y*w*.313f,{tint,58,phase},14);
   m.box(c+Y*(w*.373f)+n*.084f,r,w*.79f,.018f,.207f,rubber);
   if(quality>0)for(float s:{-1.f,1.f})
    m.box(c+r*(w*.377f*s)+n*.079f+Y*.054f,r,.019f,w*.442f,.193f,rubber);
  }
  if(pedestrian){
   auto c=p+Y*1.092f+n*.131f;
   m.box(c,r,.205f,.313f,.124f,{0xf2bc2d,PLAIN});
   m.box(c+n*.067f,r,.18f,.224f,.024f,0x15181b);
   m.circle(c+n*.085f,r*.049f,Y*.049f,{0xe7be58,METAL},12);
  }
 }
 void planting(const Mark&f){
  auto p=seat(f.p);
  auto&m=fixtures.get(p,22);
  float height=clamp(f.type*.25f,1.72f,28.f);
  nature::Tree t(p,f.id,height);
  t.radius=clamp(f.radius,.041f,.66f);
  t.width=clamp(f.spread*1.05f,.97f,height*1.47f);
  if(f.species==4)t.width=min(height*.59f,t.width);
  if(f.species==2)t.fork=p+Y*(height*.64f);
  if(f.species==1)t.tint*=vec3(.85f,.94f,.87f);
  t.crown(m,2);
  if(quality>0)t.detail(close.get(p,15),quality>1&&map.counts[Tree]<108);
  if(raised(map.atPoint(p))){
   auto&grill=close.get(p,11);float w=clamp(t.radius+.37f,.54f,.85f);
   auto x=forward(t.turn)*w,z=out(x);
   m.circle(p+Y*.018f,x,z,{0x393935,SLAB},10);
   for(int k=0;k<8;k++){
    vec3 n=forward(k*PI*.25f+t.turn);
    grill.bar(p+n*t.radius+Y*.032f,p+n*w+Y*.032f,.037f,.024f,{0x666762,METAL});
   }
  }
 }
 // The road mesh is already in its tile group. Cut only the raised
 // end of a pedestrian spur, including the paired parapet instances.
 // The replacement starts at the same section and finishes on grade.
 void landFootways(const vector<Feature>&ways){
  for(auto&f:ways){
   if(f.k!=2||f.sub!=8||(f.flags&2080)!=2080)continue;
   for(int end:{0,1}){
    walkway::FootwayEnd spur;if(!spur.fit(f,end))continue;
    auto&s=spur.ramp;
    auto d=s.axis(),r=out(d),u=r*s.half;
    float half=s.half+.14f;
    fitout::Passage cut(s.b,spur.tip);
    cut.limit={dist(s.b,spur.tip)+.18f,0,half,half,1.f,.336f};
    auto extent=abs(r)*half+abs(d)*.18f;
    cut.lo=min(s.b,spur.tip)-extent-Y*.34f;
    cut.hi=max(s.b,spur.tip)+extent+Y;
    cut.doorway=true;
    vector<fitout::Passage> cuts{cut};
    for(auto&part:roads.parts)fitout::trim(part.second.m,cuts);
    auto&m=roads.get(s.mid(),38.f);
    if(s.flight())walkway::treads(m,s);
    else m.quad(s.a-u,s.a+u,s.b+u,s.b-u,walkway::paving,{0,0},{f.a,s.run()});
    auto a=s.a-Y*.31f,b=s.b-Y*.31f;
    m.quad(a+u,a-u,b-u,b+u,walkway::fascia);
    m.quad(a-u,a+u,s.a+u,s.a-u,walkway::fascia);
    for(float side:{-1.f,1.f}){
     auto z=u*side;
     m.quad(a+z,b+z,s.b+z,s.a+z,walkway::fascia);
     auto p=s.a+z,q=s.b+z;
     m.bar(p+Y*.099f,q+Y*.099f,.102f,.185f,walkway::frame);
     m.bar(p+Y*.948f,q+Y*.73f,.079f,.076f,chrome);
     m.bar(p+Y*.574f,q+Y*.51f,.049f,.052f,chrome);
     int n=max(1,int(ceil(s.run()/1.48f)));
     for(int i=0;i<=n;i++){
      float t=float(i)/n,h=mix(.948f,.73f,t);
      m.box(mix(p,q,t)+Y*(h*.5f),d,.069f,h,.067f,walkway::frame);
     }
    }
   }
  }
 }
 void create(const vector<Feature>&ways){
  landFootways(ways);
  reserveApproaches();
  for(auto&f:map.paths){
   if(f.layer<=3)patch(f);
   else if(f.layer==PaintLine||f.layer==YellowBox)line(f);
   else if(f.layer==Fence||f.layer==Planter)rail(f);
  }
  for(auto&f:map.marks){
   auto p=seat(f.p);
   if((f.layer==Lamp||f.layer==Signal||f.layer==NamePlate||f.layer==Tree)&&
      inApproach(p,f.layer==Tree?f.radius+.28f:.16f))continue;
   switch(f.layer){
    case Arrow:symbol(f);break;
    case Signal:signal(f);break;
    case Lamp:streetlight(fixtures.get(p,24),p,towardRoad(p,ways),true);break;
    case NamePlate:roadSign(fixtures.get(p,20),p,vec3(cos(f.angle),0,sin(f.angle)),f.name);break;
    case Drain:grating(f,ways);break;
    case Tree:planting(f);break;
   }
  }
 }
};
}
