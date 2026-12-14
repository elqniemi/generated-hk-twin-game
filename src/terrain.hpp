#pragma once
#include "facade.hpp"
#include "pavement.hpp"
#include "highways.hpp"
#include "quays.hpp"
#include "drape.hpp"
#include "path_finish.hpp"
#include "bearing_mesh.hpp"
struct Surface{
 // Paint, gutters, crossing bars and pavement use the same subcells
 // as pedestrian feet, tyres and the ground mesh.
 static void groundPoly(Mesh&m,const vector<vec3>&p,Paint c,float lift,float scale,float bridge=0){
  if(p.size()<3)return;
  if(bridge!=0){
   vector<vec3> q;for(auto v:p)q.push_back(db.floorPoint(v,lift+bridge));
   m.polygon(q,{},c,0,scale);return;
  }
  if(p.size()>12){
   for(size_t j=2;j<p.size();j++)groundPoly(m,{p.front(),p[j-1],p[j]},c,lift,scale);
   return;
  }
  Drape{m,c.pack(),c.e,lift,scale}.project(p);
 }
 static void strip(Mesh&m,vec3 p,vec3 q,vec3 r,float w,float lift,Paint c,float bridge=0){
  vec3 u=r*w*.5f;
  groundPoly(m,{p-u,p+u,q+u,q-u},c,lift,.235f,bridge);
 }
 static void terrain(Mesh&m,Key k,bool city,int lod=2,const quays::Strip* bank=nullptr){
  bool changed=bank&&(!bank->lookup.empty()||!bank->decks.empty());
  const int left=k.first*64,top=k.second*64;
  array<u32,65*65> index{};
  auto sample=[&](int i,int j){
   auto&slot=index[i+65*j];
   if(!slot){
    vec3 p{(left+i)*Ground::step,db.level(left+i,top+j),(top+j)*Ground::step};
    bool green=!city||p.y>120;
    m.vertex(p,db.groundNormal(p),flat(p)*.28f,green?Paint(0x739449,GRASS):Paint(0xaca7a0,GROUND));
    slot=u32(m.v.size());
   }
   return slot-1;
  };
  auto quad=[&](int i,int j,int size){
   auto a=sample(i,j),b=sample(i,j+size),c=sample(i+size,j),d=sample(i+size,j+size);
   m.idx.insert(m.idx.end(),{a,b,c,c,b,d});
  };
  if(lod==0&&!changed){
   // A ten-metre interior with the full-resolution perimeter. Matching
   // every adjacent height avoids opening a slit against a finer tile.
   for(int i=0;i<64;i+=4)for(int j=0;j<64;j+=4){
    if(i>0&&j>0&&i<60&&j<60){quad(i,j,4);continue;}
    u32 mid=sample(i+2,j+2),prev=sample(i,j);
    auto run=[&](int x,int z,int dx,int dz,bool edge){
     for(int t=edge?1:4;t<=4;t+=edge?1:4){
      auto next=sample(x+dx*t,z+dz*t);
      m.idx.insert(m.idx.end(),{mid,prev,next});prev=next;
     }
    };
    run(i,j,0,1,i==0);run(i,j+4,1,0,j==60);
    run(i+4,j+4,0,-1,i==60);run(i+4,j,-1,0,j==0);
   }
  }else for(int i=0;i<64;i+=2)for(int j=0;j<64;j+=2){
   if(changed&&bank->replaced(i/2,j/2))continue;
   auto&patch=db.patch(left+i,top+j);
   if(patch.refine[(i/2&7)+8*(j/2&7)]){
    for(int u=0;u<=1;u++)for(int v=0;v<=1;v++)quad(i+u,j+v,1);
   }else quad(i,j,2);
  }
  if(changed)bank->detail(m,lod);
 }
 // A single diagonal across a wide, tapering mitre can pull the centre
 // of a bend off grade by more than ten centimetres. Share a centre edge
 // along the surveyed profile on both faces. This is also the bearing
 // contact line. Use the same normal on either side of a grade change.
 static void deck(Mesh&m,vec3 p,vec3 q,vec3 u,vec3 v,vec3 start,vec3 end,float lift,float slab,Paint paint){
  for(bool top:{false,true}){
   auto base=u32(m.v.size());
   auto surface=top?paint:Paint(0x626963,CONCRETE);
   float height=top?lift:-slab;
   auto face=[&](vec3 at,vec3 normal){
    m.vertex(at+Y*height,top?normal:-normal,flat(at)*.22f,surface);
   };
   for(float side:{-1.f,0.f,1.f}){
    face(p+u*side,start);face(q+v*side,end);
   }
   for(u32 j=base;j<base+4;j+=2){
    if(top)m.idx.insert(m.idx.end(),{j,j+2,j+3,j,j+3,j+1});
    else m.idx.insert(m.idx.end(),{j,j+3,j+2,j,j+1,j+3});
   }
  }
 }
 static void road(Mesh&m,const Feature&f,int lod,const streets::Map* survey=nullptr){
  if(f.flags&64)return;
  int lanes=f.flags&15,cls=f.sub;
  bool bridge=f.flags&32,profile=f.flags&2048;
  bool drive=cls<=6;
  float width=f.a,phase=f.b;
  if(lod==0&&!bridge&&cls>=6)return;
  auto plan=highways::plan(f);
  int path=(!drive&&!bridge&&(cls==7||cls==8))?
      nature::pathFinish(nature::habitat().finish(f.id),PAVING):PAVING;
  if(bridge)bearings::survey().each({f.id,f.b,bearings::Road},[&](const bearings::Pier&p){
   bearings::draw(m,p,lod>0);
  });
  float lift=drive?(cls==6?.053f:.064f):.031f;
  for(int i=1;i<int(f.p.size());i++){
   auto a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.05f)continue;
   if(bridge&&!profile){a=db.floorPoint(a,5.4f);b=db.floorPoint(b,5.4f);}
   float startPhase=phase;phase+=l;
   bool quiet=f.flags&256;
   if(survey&&!bridge){
    // A road fragment is owned by its first vertex, not every survey
    // polygon it crosses. Keep base asphalt through gaps, but do not
    // superimpose estimated paint or kerbs on the measured carriageway.
    int n=max(3,int(ceil(l/3.f))),covered=0;
    for(int j=0;j<n;j++)covered+=survey->atWorld(mix(a,b,(j+.5f)/n))!=0;
    if(covered==n)continue;
    if(covered)quiet=true;
   }
   vec3 d=unit(horiz(b-a)),r=out(d),gradient=(b-a)/l;
   auto cuts=highways::axes(f,plan,i,r);
   vec3 left=cuts.first,right=cuts.second;
   float startGain=plan?plan->gain(i-1):0,endGain=plan?plan->gain(i):0;
   auto startAxis=left,endAxis=right;
   if(startGain)left*=1+abs(startGain)/width;
   if(endGain)right*=1+abs(endGain)/width;
   float w=width*.5f;
   // At-grade road arms may butt against another arm at an acute angle.
   // Extend the asphalt at an open junction. Paint uses unextended points.
   float apron=bridge?.09f:quiet?min(1.46f,w*.34f):.15f;
   auto p=a-gradient*(i==1?apron:.007f),q=b+gradient*(i+1==int(f.p.size())?apron:.007f);
   auto band=[&](float x,float y,float off,Paint color,bool coating=false){
    vec3 u=coating?a:p,v=coating?b:q;
    vector<vec3> ring={u+left*x,u+left*y,v+right*y,v+right*x};
    if(bridge)m.polygon(ring,{},color,off,.22f);
    else groundPoly(m,ring,color,off,.22f);
   };
   Paint finish=drive?Paint(0x949cab,cls==6?WORN:ASPHALT):Paint(cls==9?0x723a38:0xbab5b0,PAVING);
   if(bridge){
    float slab=drive?.71f:.31f;
    auto normal=unit(cross(r,gradient),Y),start=normal,end=normal;
    auto joint=[&](vec3 from,vec3 to){
     if(!profile){from=db.floorPoint(from);to=db.floorPoint(to);}
     auto delta=to-from;
     return unit(normal+unit(cross(out(unit(horiz(delta))),delta),normal),normal);
    };
    if(i>1)start=joint(f.p[i-2],f.p[i-1]);
    if(i+1<int(f.p.size()))end=joint(f.p[i],f.p[i+1]);
    deck(m,p,q,left*w,right*w,start,end,lift,slab,finish);
    for(float side:{-w,w}){
     if(!drive&&surface::openCrossing(f,i))continue;
     // Keep the side of the slab closed even at a break in the
     // railing, especially on the last span before a ground landing.
     vec3 u=p+left*side,v=q+right*side;
     m.quad(u-Y*slab,v-Y*slab,v+Y*lift,u+Y*lift,{0xa3a5a2,CONCRETE},{0,0},{l*.21f,.21f});
     highways::edgeRuns(plan,i,side,[&](float lo,float hi){
      vec3 x=mix(u,v,lo),y=mix(u,v,hi);
      if(dist(x,y)<.045f)return;
      m.quad(x+Y*lift,y+Y*lift,y+Y*.42f,x+Y*.42f,{0xa3a5a2,CONCRETE},{0,.21f},{l*(hi-lo)*.21f,.31f});
      m.bar(x+Y*.73f,y+Y*.73f,.11f,.095f,chrome);
      if(lod>0){
       m.bar(x+Y*.51f,y+Y*.51f,.067f,.077f,chrome);
       for(float t=2.4f-fmod(startPhase,2.4f);t<=l*hi;t+=2.4f)if(t>=l*lo){
        vec3 z=mix(u,v,t/l);
        m.box(z+Y*.556f,d,.072f,.38f,.085f,chrome);
       }
      }
      if(lod>0&&drive&&!quiet&&cls<5){
       float inner=side-sign(side)*.262f,outer=side-sign(side)*.16f;
       vec3 c=a+left*inner,e=a+left*outer,g=b+right*inner,h=b+right*outer;
       m.polygon({mix(e,h,lo),mix(c,g,lo),mix(c,g,hi),mix(e,h,hi)},{},0xecc34d,lift+.014f);
      }
     });
    }
   }
   if(drive&&!bridge&&cls<=5)band(-w-1.42f,w+1.42f,.024f,{0xb7b2aa,PAVING});
   if(path!=PAVING){
    size_t start=m.v.size();
    band(-w,w,lift,{0xb9b9b4,path,-w});
    nature::pathCoords(m,start,p,q,left*w,right*w,d,w,startPhase,l);
   }else if(!bridge)band(-w,w,lift,finish);
   if(!drive||lod<1||quiet)continue;
   if(cls<=5&&l>.28f){
    for(float s:{-1.f,1.f}){
     if(!bridge){
      band(s*(w+.006f),s*(w+.19f),lift+.044f,{0xc4c5bd,CONCRETE},true);
      vec3 u=a+left*(w*s),v=b+right*(w*s);
      // A real vertical reveal at the gutter follows the triangular surface.
      int count=1+int(l/3.f);
      auto prev=db.floorPoint(u,lift-.014f);
      for(int n=1;n<=count;n++){
       vec3 next=db.floorPoint(mix(u,v,n/float(count)),lift-.014f);
       m.quad(prev,next,next+Y*.058f,prev+Y*.058f,{0x7d7e76,CONCRETE},{0,0},{l/(3.f*count),.08f});
       prev=next;
      }
     }
     if(!bridge&&cls<5){
      band(s*(w-.16f),s*(w-.262f),lift+.014f,0xecc34d,true);
      if(cls>1)band(s*(w-.345f),s*(w-.447f),lift+.014f,0xe3b842,true);
     }
    }
   }
   if(l<.2f)continue;
   // A slip lane takes shape against one edge. Keep existing lane widths
   // fixed and let the new dash line emerge from the shoulder.
   int first=startGain<0||endGain<0?0:1;
   int last=startGain>0||endGain>0?lanes:lanes-1;
   for(int j=first;j<=last;j++){
    float x=width*(float(j)/lanes-.5f);
    if(!(f.flags&16)&&lanes%2==0&&j==lanes/2&&cls<=3){
     band(x-.11f,x-.013f,lift+.018f,0xe5e3d2,true);band(x+.013f,x+.11f,lift+.018f,0xe5e3d2,true);continue;
    }
    auto from=a+startAxis*(x-.5f*startGain),to=b+endAxis*(x-.5f*endGain);
    for(float t=-fmod(startPhase,5.8f);t<l;t+=5.8f){
     float t0=max(0.f,t),t1=min(t+2.32f,l);if(t1-t0<.03f)continue;
     if((j==0||j==lanes)&&abs(mix(startGain,endGain,(t0+t1)*.5f/l))<.8f)continue;
     auto u=mix(from,to,t0/l),v=mix(from,to,t1/l);
     if(bridge)m.polygon({u-r*.064f,u+r*.064f,v+r*.064f,v-r*.064f},{},0xdfded1,lift+.014f);
     else strip(m,u,v,r,.128f,lift+.014f,0xdfded1);
    }
   }
   if(!bridge&&cls<5){
    RNG rng(f.id+381);
    float t0=rng.range(.25f,16.75f)-fmod(startPhase,22.f);
    if(t0<.6f)t0+=22.f;
    for(float t=t0;t<l-.6f;t+=22.f){
     vec3 c=db.floorPoint(a+d*t+r*w*.47f,lift+.015f);
     // A shallow metal frame and a grating, tangent to the road surface.
     auto tangent=[&](vec3 v){return .5f*(db.floorPoint(c+v)-db.floorPoint(c-v));};
     vec3 u=tangent(r),v=tangent(d);
     m.circle(c,u*.324f,v*.324f,{0x747673,METAL});
     m.circle(c+Y*.004f,u*.283f,v*.283f,{0x444749,METAL});
     for(int q=-2;q<3;q++)m.rect(c+u*(q*.091f)+Y*.008f,v*(.47f-.044f*abs(q)),u*.027f,rubber);
    }
   }
  }
 }
 static void park(Mesh&m,const Feature&f){
  vector<vector<array<float,2>>>poly(1);
  for(auto p:f.p)poly[0].push_back({p.x,p.z});
  auto idx=mapbox::earcut<u32>(poly);
  Paint c(0xb9c795,GRASS);
  if(f.sub==2)c=Paint(0x448895,SEA);
  if(f.sub==3)c=Paint(0xe4c597,SLAB);
  if(f.sub==4)c=Paint(0x649c83,SLAB);
  for(size_t i=0;i<idx.size();i+=3)groundPoly(m,{f.p[idx[i]],f.p[idx[i+1]],f.p[idx[i+2]]},c,.019f,.23f);
 }
};
#include "nature.hpp"
void crossing(Mesh&m,vec3 p,vec3 d,float width,int type){
 bool signals=type!=1,paint=type!=2;
 vec3 r=out(d);int count=clamp(int(width/.79f),4,30);
 if(paint)for(int j=0;j<count;j++){
  vec3 c=p+r*width*((j+.5f)/count-.5f);
  Surface::strip(m,c-d*1.52f,c+d*1.52f,r,.38f,.093f,{signals?0xefd141u:0xe9e9d8u,PLAIN,.067f});
 }
 for(float side:{-1.f,1.f}){
  vec3 q=db.floorPoint(p+r*(width*.5f+.45f)*side+d*side*1.93f);
  if(paint){
   Surface::strip(m,q-d*side*1.87f-d*1.5f,q-d*side*1.87f+d*1.5f,r,.5f,.069f,{0xe7be38,TACTILE});
   if(signals){
    // Left-hand traffic. Set the stop bar back from the yellow crossing.
    auto z=p+d*(side*2.59f);
    Surface::strip(m,z+r*side*.043f,z+r*side*(width*.5f-.21f),d,.207f,.091f,0xe5e4d7);
    for(float t=-width*.49f;t<width*.5f;t+=.61f){
     auto peg=p+r*t+d*(side*1.73f);
     Surface::strip(m,peg-d*.057f,peg+d*.057f,r,.112f,.09f,0xb7bbb4);
    }
   }
  }
 }
}
void streetlight(Mesh&m,vec3 p,vec3 n,bool on,float height=6.3f){
 vec3 r=rightOf(n);
 m.tube(p,p+Y*height,.093f,.043f,chrome,7);
 m.tube(p,p+Y*.67f,.14f,.133f,dark,7);
 auto a=p+Y*(height-.04f)+n*1.64f;
 m.bar(p+Y*(height-.48f),a,.065f,.069f,chrome);
 m.box(a,r,.34f,.16f,.92f,chrome);
 m.box(a-Y*.098f,r,.266f,.052f,.79f,on?Paint(0xffe6ad,PLAIN,1.55f):chrome);
 if(on)m.streetLamp(a-Y*.28f,vec3(2.1,1.55,.93),15.5f,n);
}
void roadSign(Mesh&m,vec3 p,vec3 r,const string&name){
 if(name.empty())return;
 auto n=out(r);
 auto words=split(name,'|');
 if(words.empty())return;
 bool both=words.size()>1;
 // Local street plates have an English top line and a larger Chinese
 // bottom line. Length follows the actual glyph advances in the atlas.
 float w=clamp(.24f+max(width(words[0])*(both?.239f:.218f),both?width(words[1])*.184f:0.f),1.3f,2.52f);
 float h=both?.506f:.354f;
 m.rod(p,p+Y*2.83f,.042f,chrome,7);
 m.tube(p,p+Y*.23f,.087f,.081f,0x6a6d68,7);
 p+=Y*2.55f;
 m.box(p,r,w,h,.102f,{0x6d7271,METAL});
 for(float s:{-1.f,1.f}){
  auto q=p+n*.056f*s,dir=r*s,outward=n*s;
  m.rect(q,dir*(w-.018f),Y*(h-.012f),0x212726);
  m.rect(q+outward*.005f,dir*(w-.055f),Y*(h-.048f),{0xf6f5f0,PLAIN,.16f});
  q+=outward*.014f;
  Paint ink(0x111618,LABEL,.06f);
  if(both){
   m.text(q+Y*.107f,dir,Y,.196f,words[1],ink,w-.163f);
   m.text(q-Y*.086f,dir,Y,.259f,words[0],ink,w-.163f);
  }else m.text(q,dir,Y,.262f,words[0],ink,w-.165f);
  for(float t:{-1.f,1.f})m.circle(q+dir*(t*(w*.5f-.063f)),dir*.014f,Y*.014f,chrome,6);
 }
}
void bench(Mesh&m,vec3 p,vec3 r){
 auto n=out(r);
 for(int j=0;j<5;j++)m.box(p+Y*.445f+n*((j-2)*.103f),r,1.84f,.064f,.09f,0x8c5c37);
 for(int j=0;j<4;j++)m.box(p+Y*(.61f+j*.106f)-n*.27f,r,1.84f,.095f,.06f,0x966746);
 for(float s:{-.71f,.71f}){
  auto a=p+r*s;m.box(a+Y*.19f,r,.09f,.39f,.39f,dark);
  m.box(a+Y*.52f-n*.32f,r,.08f,.94f,.065f,dark);
 }
}
#include "bus_stop.hpp"
// A 20 m heightfield follows the viewer. At each ring boundary the odd
// samples are interpolated on the coarser triangle edge so there are no cracks.
void horizon(Mesh&m,vec3 p,int quality){
 int cx=int(round((35000+p.x)/160))*8,cz=int(round((28000+p.z)/160))*8;
 auto ht=[](int x,int z){return x<0||x>=3188||z<0||z>=2401?0.f:.1f*db.horizon[z*3188+x];};
 int b=quality==0?24:quality==1?48:64;
 int inner=0;
 for(int step=1;step<=16;step*=2){
  int extent=step==16?sight::outerRing(quality):step==8?sight::middleRing(quality):b*step;
  int row=extent*2/step+1;
  for(int i=-extent;i<=extent;i+=step)for(int j=-extent;j<=extent;j+=step){
   int x=cx+i,z=cz+j;
   float y=ht(x,z);
   if(abs(i)==extent && j%(step*2))y=.5f*(ht(x,z-step)+ht(x,z+step));
   if(abs(j)==extent && i%(step*2))y=.5f*(ht(x-step,z)+ht(x+step,z));
   vec3 pos(x*20-35000,y,z*20-28000);
   // Lower the far mesh under the true 5m surface. Never lower the coast by
   // metres at a distance, which would submerge the waterfront at high tide.
   float radius=quality==0?300:quality==1?430:580;
   float weight=1-smoothstep(radius-145,radius,dist(pos,p));
   pos.y-=.14f+weight*max(8.f,y*.35f);
   auto n=unit(vec3(ht(x-step,z)-ht(x+step,z),40*step,ht(x,z-step)-ht(x,z+step)));
   m.vertex(pos,n,flat(pos)*.004f,{0xffffff,46});
   if(i==-extent||j==-extent|| (i>-inner&&i<=inner&&j>-inner&&j<=inner))continue;
   u32 q=m.v.size()-1;
   m.idx.insert(m.idx.end(),{q-row-1,q-row,q-1,q-1,q-row,q});
  }
  inner=extent;
 }

}
