#pragma once
#include "facade.hpp"
struct Surface{
 // Clip each road polygon to the DTM's two triangles per 5 m cell. A constant
 // centimetre offset then works even on steep slopes and at junctions.
 static void groundPoly(Mesh&m,const vector<vec3>&p,Paint c,float lift,float scale,float bridge=0){
  if(p.size()<3)return;
  vec3 low=p[0],high=p[0];
  for(auto q:p){low=min(low,q);high=max(high,q);}
  if(bridge!=0){
   vector<vec3> q;for(auto v:p)q.push_back(db.floorPoint(v,lift+bridge));
   m.polygon(q,{},c,0,scale);return;
  }
  for(int x=int(floor(low.x*.2f));x<=int(floor(high.x*.2f));x++)
  for(int z=int(floor(low.z*.2f));z<=int(floor(high.z*.2f));z++)
  for(int flip=0;flip<2;flip++){
   vec3 u=vec3(x*5,0,z*5);
   vec3 a[16],b[16];int n=p.size();if(n>10)return;
   for(int i=0;i<n;i++)a[i]=p[i]-u;
   for(int edge=0;edge<3&&n>2;edge++){
    int count=0;
    auto d=[&](vec3 q){return edge==0?(flip?5-q.x:q.x):edge==1?(flip?5-q.z:q.z):(flip?q.x+q.z-5:5-q.x-q.z);};
    for(int i=0,j=n-1;i<n;j=i++){
     float s=d(a[j]),t=d(a[i]);
     if((s<0)!=(t<0))b[count++]=mix(a[j],a[i],s/(s-t));
     if(t>=0)b[count++]=a[i];
    }
    n=count;std::copy(b,b+n,a);
   }
   if(n<3)continue;
   u32 j=m.v.size();
   for(int i=0;i<n;i++){vec3 q=u+a[i];m.vertex(db.floorPoint(q,lift),Y,flat(q)*scale,c);}
   for(int i=2;i<n;i++)m.idx.insert(m.idx.end(),{j,j+i-1,j+i});
  }
 }
 static void strip(Mesh&m,vec3 p,vec3 q,vec3 r,float w,float lift,Paint c,float bridge=0){
  vec3 u=r*w*.5f;
  groundPoly(m,{p-u,p+u,q+u,q-u},c,lift,.235f,bridge);
 }
 static void terrain(Mesh&m,Key k,bool city,int lod=2){
  vec3 o=corner(k);
  u32 start=m.v.size();
  const int step=lod==0?2:1,span=32/step+1;
  for(int i=0;i<=32;i+=step)for(int j=0;j<=32;j+=step){
   vec3 p=o+vec3(i*5,0,j*5);p.y=db.grid(k.first*32+i,k.second*32+j);
   float sx=db.grid(k.first*32+i-1,k.second*32+j)-db.grid(k.first*32+i+1,k.second*32+j);
   float sz=db.grid(k.first*32+i,k.second*32+j-1)-db.grid(k.first*32+i,k.second*32+j+1);
   bool green=!city||p.y>120;
   m.vertex(p,unit(vec3(sx,10,sz)),flat(p)*.28f,green?Paint(0x739449,GRASS):Paint(0xaca7a0,GROUND));
   if(i&&j){
    u32 q=start+(i/step)*span+j/step;
    m.idx.insert(m.idx.end(),{q-span-1,q-span,q-1,q-1,q-span,q});
   }
  }
 }
 static void road(Mesh&m,const Feature&f,int lod){
  if(f.flags&64)return;
  int lanes=f.flags&15,cls=f.sub;
  bool bridge=f.flags&32;
  bool drive=cls<=6;
  float width=f.a,dy=bridge?5.4f:0;
  if(lod==0&&(cls>=6||bridge))return;
  float lift=drive?.064f:.031f;
  for(int i=1;i<int(f.p.size());i++){
   auto a=f.p[i-1],b=f.p[i];float l=dist(a,b);if(l<.05f)continue;
   vec3 d=unit(b-a),r=out(d);
   auto normal=[&](vec3 v){auto t=unit(r+out(unit(v)),r);return t/min(1.f,max(.6f,dot(t,r)));};
   auto left=i<2?r:normal(a-f.p[i-2]);
   auto right=i+1==int(f.p.size())?r:normal(f.p[i+1]-b);
   float w=width*.5f;vec3 p=a-d*(i==1?min(1.35f,w*.35f):.008f),q=b+d*(i+1==int(f.p.size())?min(1.35f,w*.35f):.008f);
   auto band=[&](float x,float y,float off,Paint color){
    groundPoly(m,{p+left*x,p+left*y,q+right*y,q+right*x},color,off,.22f,dy);
   };
   if(bridge){
    auto start=db.floorPoint(p,dy),end=db.floorPoint(q,dy);
    for(float side:{-w,w}){
     vec3 x=start+left*side,y=end+right*side;
     m.quad(x-Y*.78f,y-Y*.78f,y+Y*.38f,x+Y*.38f,{0xa3a5a2,CONCRETE},{0,0},{l*.21f,.3f});
     m.bar(x+Y*.55f,y+Y*.55f,.13f,.13f,chrome);
    }
    m.quad(start-left*w-Y*.76f,start+left*w-Y*.76f,end+right*w-Y*.76f,end-right*w-Y*.76f,{0x626963,CONCRETE});
    if(l>13)for(float t=8;t<l;t+=24){
     vec3 pt=db.floorPoint(a+d*t);m.block(pt+Y*2.35f,1.51f,4.7f,1.53f,{0x8c9395,CONCRETE});
    }
   }
   if(drive&&!bridge&&cls<=5)band(-w-1.42f,w+1.42f,.024f,{0xb7b2aa,PAVING});
   band(-w,w,lift,drive?Paint(0x949cab,cls==6?WORN:ASPHALT):Paint(cls==9?0x723a38:0xbab5b0,PAVING));
   if(!drive||lod<1)continue;
   if(cls<=5&&l>1){
    for(float s:{-1.f,1.f}){
     band(s*(w+.025f),s*(w+.21f),lift+.009f,{0xc4c5bd,CONCRETE});
     if(l>6&&cls<5){
      band(s*(w-.16f),s*(w-.262f),lift+.014f,0xecc34d);
      band(s*(w-.345f),s*(w-.447f),lift+.014f,0xe3b842);
     }
    }
   }
   if(l<3.2f)continue;
   for(int j=1;j<lanes;j++){
    float x=width*(float(j)/lanes-.5f);
    if(!(f.flags&16)&&lanes%2==0&&j==lanes/2&&cls<=3){
     band(x-.11f,x-.013f,lift+.018f,0xe5e3d2);band(x+.013f,x+.11f,lift+.018f,0xe5e3d2);continue;
    }
    for(float t=1.1f;t<l-1;t+=5.8f)strip(m,a+r*x+d*t,a+r*x+d*min(t+2.32f,l-.52f),r,.128f,lift+.014f,0xdfded1,dy);
   }
   if(l>17&&cls<5){
    RNG rng(f.id+i*381);
    for(float t=rng.range(4,17);t<l;t+=18){
     vec3 c=db.floorPoint(a+d*t+r*w*.47f,lift+dy+.011f);
     m.circle(c,r*.32f,d*.32f,{0x4d5254,METAL});
     for(int q=-2;q<3;q++)m.rect(c+r*(q*.091f)+Y*.004f,d*.39f,r*.028f,rubber);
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
void crossing(Mesh&m,vec3 p,vec3 d,float width,bool signals){
 vec3 r=out(d);int count=clamp(int(width/.79f),4,30);
 for(int j=0;j<count;j++){
  vec3 c=p+r*width*((j+.5f)/count-.5f);
  Surface::strip(m,c-d*1.52f,c+d*1.52f,r,.38f,.093f,{0xfad441,PLAIN,.18f});
 }
 for(float side:{-1.f,1.f}){
  vec3 q=db.floorPoint(p+r*(width*.5f+.45f)*side+d*side*1.93f);
  m.tube(q,q+Y*3.36f,.063f,.059f,0x444a4a,8);
  m.tube(q+Y*.05f,q+Y*.52f,.116f,.116f,0x57595a);
  if(signals){
   auto n=d*side;
   auto c=q+Y*2.85f+n*.154f;
   m.box(c,r,.39f,1.14f,.28f,rubber);
   for(int i=0;i<3;i++){
    auto l=c+n*.15f+Y*(.345f-i*.345f);
    m.circle(l,r*.137f,Y*.137f,i==0?Paint(0xff2917,PLAIN,1.6f):Paint(i==1?0x4c3522:0x124539));
    m.box(l+Y*.159f+n*.058f,r,.32f,.026f,.21f,rubber);
   }
   m.box(q+Y*1.13f,r,.22f,.33f,.2f,0xf5c62a);
   m.light(c+n*.2f,vec3(.55,.025,.02),4.f);
  }
  m.rect(q+Y*.058f-d*side*1.87f,r*.46f,d*2.96f,{0xe7be38,TACTILE},{0,0},{.5f,3});
 }
}
void streetlight(Mesh&m,vec3 p,vec3 n,bool on){
 vec3 r=rightOf(n);
 m.tube(p,p+Y*6.3f,.093f,.043f,chrome,7);
 m.tube(p,p+Y*.67f,.14f,.133f,dark,7);
 auto a=p+Y*6.26f+n*1.64f;
 m.bar(p+Y*5.82f,a,.065f,.069f,chrome);
 m.box(a,r,.34f,.16f,.92f,chrome);
 m.box(a-Y*.098f,r,.266f,.052f,.79f,on?Paint(0xffe6ad,PLAIN,1.55f):chrome);
 if(on)m.light(a-Y*.28f,vec3(2.1,1.55,.93),12);
}
void roadSign(Mesh&m,vec3 p,vec3 r,const string&name){
 if(name.empty())return;
 auto n=out(r);
 m.bar(p,p+Y*2.96f,.057f,.057f,chrome);
 p+=Y*2.59f;
 m.box(p,r,1.89f,.55f,.08f,0xdbe0d9);
 for(float s:{-1.f,1.f}){
  auto q=p+n*.05f*s;
  m.rect(q,r*s*1.835f,Y*.498f,0x263336);
  m.rect(q+n*s*.006f,r*s*1.805f,Y*.462f,{0xf2f5ee,PLAIN,.35f});
  m.sign(q+n*s*.013f,r*s,1.72f,.429f,name,0x161b22,.12f);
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
void busStop(Mesh&m,vec3 p,vec3 r,string name){
 vec3 n=out(r);
 for(float side:{-1.6f,1.6f})m.box(p+r*side+Y*1.3f,r,.085f,2.6f,.095f,chrome);
 m.box(p+Y*2.54f+n*.42f,r,3.98f,.15f,1.27f,0xc73132);
 m.box(p+Y*2.39f+n*.86f,r,3.74f,.25f,.09f,0xbb151b);
 m.sign(p+Y*2.39f+n*.915f,r,3.56f,.24f,name.empty()?"巴士站|Bus stop":name);
 m.box(p+r*1.02f+Y*1.3f,r,1.03f,1.8f,.14f,dark);
 m.image(p+r*1.02f+Y*1.3f+n*.081f,r*.958f,Y*1.73f,POSTER,2,3,.65f);
 bench(m,p-r*.56f+n*.17f,r);
}
// A 20 m heightfield follows the viewer. At each ring boundary the odd
// samples are interpolated on the coarser triangle edge so there are no cracks.
void horizon(Mesh&m,vec3 p,int quality){
 int cx=int(round((35000+p.x)/160))*8,cz=int(round((28000+p.z)/160))*8;
 auto ht=[](int x,int z){return x<0||x>=3188||z<0||z>=2401?0.f:.1f*db.horizon[z*3188+x];};
 int b=quality==0?24:quality==1?48:64;
 int inner=0;
 for(int step=1;step<=8;step*=2){
  int extent=step==8?(quality==0?208:328):b*step;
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
 m.rect(at(p,.69f),X*13600.f,Z*13600.f,{0x527588,SEA});
}
