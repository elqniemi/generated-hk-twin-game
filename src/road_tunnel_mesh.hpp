#pragma once
#include "road_tunnel_path.hpp"
#include "mesh.hpp"

namespace road_tunnels {
struct Finish {
 u32 band,trim;
 const char* name;
 const char* number;
};
inline constexpr Finish finish[]={
 {0x267d79,0xffb653,"海底隧道|Cross-Harbour Tunnel","1"},
 {0x265d90,0x68d0cf,"西區海底隧道|Western Harbour Crossing","3"},
 {0xb65233,0xffbb60,"東區海底隧道|Eastern Harbour Crossing","2"}
};
inline constexpr const char* destinations[]={
 "紅磡|Hung Hom","灣仔|Wan Chai","西九龍|West Kowloon",
 "香港|Hong Kong","藍田|Lam Tin","鰂魚涌|Quarry Bay"
};

struct Builder {
 const Bore&b;
 const Finish&f;
 float w;
 Mesh& m;
 bool detail;
 Builder(const Bore&b,Mesh&m,bool detail):b(b),f(finish[b.id/2]),w(b.half),m(m),detail(detail){}

 // Each ribbon follows the same mitered edges around the bends, including
 // the grade break between the open cut and the covered carriageway.
 void lining(const Section&a,const Section&z,bool closed){
  float span=z.s-a.s;
  auto strip=[&](float x,float h,float y,float k,Paint color,bool rim=false){
   constexpr float repeat=.24f;
   float width=length(vec2(x-y,h-k));
   auto p=[&](const Section&q,float offset,float level){return rim?q.rim(offset,level):q.point(offset,level);};
   float u=color.m==ASPHALT?x*repeat:0.f;
   m.quad(p(a,x,h),p(a,y,k),p(z,y,k),p(z,x,h),color,{u,z.s*repeat},{u+width*repeat,a.s*repeat});
  };
  auto wall=[&](float side,float x,float h,float k,Paint c){
   if(side>0)strip(side*x,h,side*x,k,c,true);
   else strip(side*x,k,side*x,h,c,true);
  };
  float lane=3.44f;
  // Divide along the tyre tracks at the street joins to interpolate
  // survey crossfall. Away from the join the full slab is planar.
  int cuts=a.blend>0||z.blend>0?8:1;
  for(int j=0;j<cuts;j++)strip(w*(2.f*j/cuts-1),0,w*(2.f*(j+1)/cuts-1),0,{0x9b9b9a,ASPHALT});
  Paint line(0xfff9df,PLAIN,.076f);
  if(a.flare>0||z.flare>0){
   // Fan out the slab to the mapped Kowloon branch. Continue its
   // centre paint once it separates from the left through lane.
   int n=1+int(max(a.flare,z.flare));
   for(int i=0;i<n;i++){
    auto p=[&](const Section&q,int j){return q.point(-w-q.flare*j/n);};
    float extent=.5f*(a.flare+z.flare)/n;
    m.quad(p(a,i+1),p(a,i),p(z,i),p(z,i+1),{0x9b9b9a,ASPHALT},
      {(-w-extent*(i+1))*.24f,z.s*.24f},{(-w-extent*i)*.24f,a.s*.24f});
   }
   if(a.flare>3.f)strip(-1.79f,.014f,-1.65f,.014f,line,true);
   // Hatched wedge between the two branches. Both edges begin at
   // the same point, once two full exit lanes fit alongside the road.
   constexpr float split=6.9f;
   if(z.flare>split){
    auto start=a.flare>=split?a:b.sample(mix(a.s,z.s,(split-a.flare)/(z.flare-a.flare)));
    auto mark=[&](const Section&q,float side,float x){
     return q.point(-5.18f-side*(q.flare-split)+x,.019f);
    };
    for(float side:{0.f,1.f})
     m.quad(mark(start,side,-.07f),mark(start,side,.07f),mark(z,side,.07f),mark(z,side,-.07f),line);
    for(float s=ceil(start.s*.5f)*2.f;s<z.s&&s+1.48f<b.length;s+=2.f)
     m.bar(mark(b.sample(s),1,0),mark(b.sample(s+1.48f),0,0),.24f,.017f,line);
   }
  }
  for(int i=1;i<b.lanes;i++){
   float x=lane*(i-.5f*b.lanes);
   // Continuous white lines in the tube. Break on the open merge.
   if(closed)strip(x-.069f,.013f,x+.069f,.013f,line);
   else for(float s=6.f*floor(a.s/6.f);s<z.s;s+=6.f){
    float begin=max(a.s,s),end=min(z.s,s+3.f);
    if(end<=begin)continue;
    auto p=b.sample(begin),q=b.sample(end);
    m.quad(p.point(x-.075f,.014f),p.point(x+.075f,.014f),q.point(x+.075f,.014f),q.point(x-.075f,.014f),line);
   }
  }
  for(float side:{-1.f,1.f}){
   float edge=side*(w-.29f);
   strip(edge-.062f,.013f,edge+.062f,.013f,line,true);
   wall(side,w,0,.26f,{0xa6a7a4,CONCRETE});
   float outer=w+.49f;
   strip(side*w,.26f,side*outer,.26f,{0x767877,SLAB},true);
   if(!closed){
    // Retaining walls keep the carriageway separated from the submerged
    // terrain and seal the sides where a surveyed approach dips below sea.
    float p=b.parapet(a.s),q=b.parapet(z.s);
    for(float x:{outer,outer+.21f}){
     float low=x==outer?.26f:-5.5f;
     m.quad(a.rim(side*x,low),z.rim(side*x,low),z.rim(side*x,q),a.rim(side*x,p),
       {0xbab9af,CONCRETE},{0,0},{span*.2f,1});
    }
    m.quad(a.rim(side*outer,p),a.rim(side*(outer+.21f),p),
      z.rim(side*(outer+.21f),q),z.rim(side*outer,q),0xe2dfd5);
    m.bar(a.rim(side*(outer-.065f),p-.09f),z.rim(side*(outer-.065f),q-.09f),.10f,.12f,{0x9ea5a4,METAL});
    // The global water sheet extends under reclaimed land. Cover only
    // the below-water verge, ending at the near bank of the open cut.
    float slab=.798f+.026f*(b.id&1);
    auto verge=[&](const Section&end){
     float extent=outer+.24f;
     while(extent<outer+19.f&&db.ground(end.rim(side*extent))<.96f)extent+=.7f;
     return at(end.rim(side*extent),slab);
    };
    vec3 u=at(a.rim(side*outer),slab),v=at(z.rim(side*outer),slab);
    vec3 x=verge(a),y=verge(z);
    if(dist(x,u)>.3f||dist(y,v)>.3f)
     m.quad(u,x,y,v,{0x938e7f,CONCRETE},{0,0},{.21f*dist(x,u),.21f*span});
    if(detail){
     m.bar(a.rim(side*(outer-.018f),.26f),a.rim(side*(outer-.018f),p-.14f),.028f,.023f,0x626664);
     m.bar(a.rim(side*(outer-.063f),.42f),z.rim(side*(outer-.063f),.42f),.073f,.082f,{0x777e81,METAL});
    }
    continue;
   }
   wall(side,outer,.26f,.89f,{0x66696a,CONCRETE});
   wall(side,outer,.89f,1.37f,{f.band,MOSAIC});
   wall(side,outer,1.37f,1.45f,{f.trim,PLAIN,.12f});
   wall(side,outer,1.45f,1.64f,{0xcac9b9,MOSAIC});
   wall(side,outer,1.64f,3.62f,{0xe0dfd0,MOSAIC});
   wall(side,outer,3.62f,3.83f,{0xcbcec0,MOSAIC});
   wall(side,outer,3.83f,4.14f,{0x828580,CONCRETE});
   strip(side*outer,4.14f,side*(w-.68f),clearance,{0x777a76,CONCRETE});
   if(detail){
    for(float y:{.54f,.72f,3.96f}){
     auto r=y>3?.084f:.058f;
     m.bar(a.point(side*(outer-.082f),y),z.point(side*(outer-.082f),y),r,r,
        {y>.7f?0x43494bu:0xa73927u,METAL});
    }
    for(float x:{.88f,1.24f})m.bar(a.point(side*x,5.19f),z.point(side*x,5.19f),.089f,.095f,{0x353839,METAL});
    m.bar(a.point(side*(w-.31f),4.8f),z.point(side*(w-.31f),4.8f),.21f,.14f,0x35393b);
   }
  }
  if(closed)strip(w-.68f,clearance,.68f-w,clearance,{0x494b49,CONCRETE});
 }
 void arrow(vec3 p,vec3 r,float size,Paint color){
  m.bar(p+Y*(size*.34f),p-Y*(size*.32f),size*.145f,.034f,color);
  for(float sign:{-1.f,1.f})
   m.bar(p+sign*r*(size*.31f),p-Y*(size*.33f),size*.116f,.035f,color);
 }
 void signals(const Section&q,vec3 d,vec3 r,bool board){
  float size=board?1.14f:.77f;
  vec3 p=q.p+Y*4.68f;
  m.box(p+d*.08f,r,w*2-.42f,.17f,.17f,{0x404547,METAL});
  for(int i=0;i<b.lanes;i++){
   vec3 c=p+r*(3.44f*(i-.5f*(b.lanes-1)));
   m.box(c+Y*.42f+d*.055f,r,.11f,.39f,.08f,{0x333e40,METAL});
   m.box(c,r,size,size*.84f,.18f,0x202429);
   m.rect(c-d*.102f,r*(size*.91f),Y*(size*.76f),0x060c0d);
   arrow(c-d*.14f,r,size*.86f,{0x52ff95,PLAIN,2.1f});
  }
 }
 void portal(float s,bool inbound){
  auto q=b.sample(s);
  vec3 d=b.direction(s)*(inbound?1.f:-1.f),r=out(d);
  auto at=[&](float x,float h,float along=0.f){return q.p+r*x+Y*h+d*along;};
  for(float side:{-1.f,1.f}){
   m.box(at(side*(w+.87f),3.22f,.33f),r,.81f,6.52f,1.67f,{0xc7c5b9,CONCRETE});
   m.box(at(side*(w+.87f),2.88f,-.53f),r,.55f,5.42f,.14f,{0x888d89,SLAB});
   for(int j=0;j<6;j++){
    vec3 base=at(side*(w+.87f),.43f+.41f*j,-.615f);
    m.rect(base,r*.54f,Y*.41f,0x292925);
    m.quad(base-r*.27f-Y*.17f-d*.007f,base+r*.27f+Y*.018f-d*.007f,
           base+r*.27f+Y*.19f-d*.007f,base-r*.27f-d*.007f,{0xffc448,PLAIN,.13f});
   }
   m.box(at(side*(w+.87f),4.01f,-.63f),r,.26f,1.36f,.12f,{0xffe6a3,PLAIN,1.6f});
  }
  m.box(at(0,6.27f,.43f),r,w*2+2.56f,2.02f,2.f,{0xabaea8,CONCRETE});
  m.box(at(0,7.36f,.31f),r,w*2+2.7f,.17f,2.34f,{0x6a7475,METAL});
  m.box(at(0,5.39f,-.68f),r,w*2+1.14f,.22f,.35f,{0x353f41,METAL});
  float span=2*w+.42f;
  vec3 p=at(0,6.39f,-.61f);
  m.box(p,r,span,1.52f,.16f,0xe4e9e3);
  m.rect(p-d*.095f,r*(span-.1f),Y*1.41f,{inbound?0x124b70u:0x762a22u,PLAIN,.19f});
  if(inbound){
   m.sign(p-d*.111f+r*.49f,r,span-1.42f,1.23f,f.name,0xffffff,.93f);
   vec3 number=p-r*(span*.5f-.71f)-d*.12f;
   m.circle(number,r*.46f,Y*.46f,0xffcc37);
   m.text(number-d*.015f,r,Y,.72f,f.number,{0x1e2226,LABEL,.19f});
   signals(q,d,r,true);
  }else{
   m.box(at(0,4.91f,-.175f),r,w*2-.5f,.13f,.15f,0x454947);
   m.sign(p-d*.11f,r,span-1,1.24f,"不許駛入|NO ENTRY",0xffffff,.88f);
   for(float side:{-1.f,1.f}){
    vec3 c=at(side*1.77f,4.72f,-.23f);
    m.box(c+Y*.42f,r,.12f,.4f,.12f,0x353c3d);
    m.box(c,r,.99f,.79f,.24f,0x181b1c);
    for(float sign:{-1.f,1.f})
     m.bar(c-d*.15f-r*.25f-Y*(sign*.24f),c-d*.15f+r*.25f+Y*(sign*.24f),.092f,.052f,{0xff3821,PLAIN,1.94f});
   }
  }
  // A transverse slotted drain at the threshold separates exposed
  // asphalt from the sheltered wearing course.
  auto drain=at(0,.012f,-.07f);
  m.box(drain,r,2*w,.015f,.29f,0x393e3f);
  for(float x=-w+.06f;x<w;x+=.105f)m.box(drain+r*x+Y*.011f,r,.038f,.009f,.26f,{0x777c7d,METAL});
  for(int i=-3;i<=3;i++)m.box(at(i*w*.28f,5.24f,-.63f),r,.67f,.065f,.16f,{0xffedc4,PLAIN,1.52f});
 }
 void cabinet(const Section&q,vec3 d,vec3 r){
  vec3 c=q.p-r*(w+.31f)+Y*1.32f;
  m.box(c,d,1.18f,1.87f,.27f,{0x42494c,METAL});
  m.box(c+r*.15f,d,1.09f,1.78f,.08f,{0xbb321f,PLAIN,.10f});
  m.rect(c+r*.201f+Y*.52f,d*.86f,Y*.53f,0x8c2016);
  m.sign(c+r*.213f+Y*.52f,d,.76f,.41f,"緊急電話|SOS",0xfffaeb,.8f);
  for(float x:{-.24f,.24f})m.box(c+r*.215f+d*x-Y*.22f,d,.066f,.22f,.06f,{0xc6ceca,METAL});
  m.box(c+Y*1.04f,d,.82f,.13f,.26f,{0xff7139,PLAIN,1.36f});
  c+=Y*1.46f+r*.24f;
  m.box(c,r,.76f,.52f,.10f,0xab1b15);
  m.text(c-d*.061f,r,Y,.41f,"SOS",{0xffffff,LABEL,1.f},.65f);
 }
 void fan(const Section&q,vec3 d,vec3 r){
  for(float side:{-1.f,1.f}){
   vec3 c=q.p+Y*4.78f+r*(.9f*side),l=d*1.68f;
   m.tube(c-l,c+l,.36f,.36f,{0x727978,METAL},12,false);
   for(float sign:{-1.f,1.f}){
    vec3 a=c+sign*l;
    m.tube(a-sign*d*.13f,a+sign*d*.11f,.393f,.40f,{0xadb5b1,METAL},12);
    m.circle(a+sign*d*.12f,r*.354f,Y*.354f,0x14191c,12);
    for(int j=-2;j<=2;j++){
     float y=j*.096f;
     m.rect(a+sign*d*.135f+Y*y,r*(2.f*sqrt(.115f-y*y)),Y*.028f,{0x646e70,METAL});
    }
    m.box(c+sign*d*1.26f+Y*.43f,r,.11f,.26f,.16f,{0x252d31,METAL});
   }
  }
 }
 void directionSign(const Section&q,vec3 d,vec3 r){
  vec3 c=q.p+Y*4.69f;
  m.box(c,r,4.83f,1.05f,.14f,0xe2e6df);
  for(float side:{-1.f,1.f})m.box(c+r*(side*1.72f)+Y*.54f,r,.094f,.19f,.09f,0x343b3c);
  m.rect(c-d*.084f,r*4.73f,Y*.96f,{0x096048,PLAIN,.27f});
  m.sign(c-d*.095f-r*.62f,r,3.09f,.89f,destinations[b.id],0xf7fff4,.76f);
  int left=int(round((b.exit-q.s)/50.f))*50;
  m.text(c-d*.097f+r*1.59f,r,Y,.39f,to_string(left)+" m",{0xfafff7,LABEL,.79f},1.24f);
 }
 void roadArrow(float s){
  Paint white(0xe4e1cf,52);
  for(int i=0;i<b.lanes;i++){
   float x=3.44f*(i-.5f*(b.lanes-1));
   auto p=[&](float across,float along){return b.sample(s+along).point(x+across,.019f);};
   m.quad(p(-.14f,-2.61f),p(.14f,-2.61f),p(.14f,.57f),p(-.14f,.57f),white);
   m.tri(p(-.68f,.47f),p(.68f,.47f),p(0,2.52f),white);
  }
 }
 void furniture(float first,float last,bool closed){
  float start=closed?b.entry:0.f;
  if(!closed)for(float s:{b.entry-19.f,b.entry-61.f,b.exit+38.f})
   if(first<=s&&s<last)roadArrow(s);
  // Use global arclength phases so tile boundaries cannot double the
  // lighting cadence or shift a row of lane control signals.
  for(int i=int(ceil((first-start)/8.f));;i++){
   float s=start+8.f*i;if(s>=last)break;
   auto q=b.sample(s);
   vec3 d=b.direction(s),r=out(d);
   for(float side:{-1.f,1.f}){
    if(detail){
     vec3 stud=q.rim(side*(w-.11f),.048f);
     m.box(stud,r,.11f,.057f,.18f,{0xffd782,PLAIN,.68f});
     m.box(q.rim(side*(w+.45f),.64f),r,.13f,.51f,.073f,{0x333a3c,METAL});
     if(!closed)m.box(q.rim(side*(w+.374f),.79f),r,.041f,.12f,.22f,{0xffc257,PLAIN,.62f});
    }
    if(!closed)continue;
    vec3 c=q.point(side*(w-.46f),4.69f);
    m.box(c,r,.32f,.11f,3.22f,{0x646c69,METAL});
    m.box(c-Y*.069f,r,.243f,.047f,3.06f,{0xffefcf,PLAIN,2.21f});
    if(detail){
     m.bar(q.point(side*(w+.477f),.26f),q.point(side*(w+.477f),4.13f),.039f,.043f,0x515755);
     m.box(q.point(side*(w+.395f),.77f),r,.078f,.143f,.37f,{0xffcc65,PLAIN,.77f});
     if(i%5==1){
      vec3 back=q.point(side*(w+.459f),2.52f);
      m.box(back,d,1.15f,.46f,.055f,{0x174a47,PLAIN,.11f});
      int remain=int(round((b.exit-s)/10.f))*10;
      m.text(back-r*side*.042f,-side*d,Y,.32f,to_string(remain)+" m",{0xd7fff7,LABEL,.64f},1.f);
     }
     for(float j:{-.8f,.8f})m.box(c+d*j-Y*.084f,r,.26f,.04f,.045f,0x706f68);
    }
    m.light(c-Y*.23f,vec3(3.38f,2.92f,2.27f),9.3f);
   }
   if(!closed||i==0||b.exit-s<10.f)continue;
   if(i%18==8)signals(q,d,r,false);
   if(i%48==20&&b.exit-s>50.f)directionSign(q,d,r);
   if(detail&&i%13==4)cabinet(q,d,r);
   if(detail&&i%24==14&&i%18!=8)fan(q,d,r);
   if(detail&&i%4==0)m.box(q.p+Y*5.22f,r,w*2-1.33f,.097f,.145f,{0x35383b,METAL});
  }
 }
 void build(float first,float last,bool closed){
  Section a=b.sample(first);
  for(auto&z:b.sections)if(z.s>first&&z.s<last){lining(a,z,closed);a=z;}
  lining(a,b.sample(last),closed);
  furniture(first,last,closed);
  if(!closed){
   if(last==b.entry)portal(last,true);
   if(first==b.exit)portal(first,false);
  }
 }
};
} // namespace road_tunnels
