#pragma once
#include "ferry_terminal.hpp"
#include "ferry_cover.hpp"
namespace ferry::pier {
// Build the gate and the footway from the same mitred walk used for
// collision. The door itself belongs to the vessel and retracts with it.
struct Concourse {
 Mesh&m;
 const Approach&walk;
 int lod;
 Paint trim,stripe;
 const Paint inox{0xa5aaa7,METAL},iron{0x434948,METAL},rubber{0x212625};
 const Paint concrete{0x827f74,CONCRETE},edge{0xafa99a,STONE},porcelain{0xdcd9c9,SLAB};
 const Paint gold{0xd9a437,TACTILE,.061f},lamp{0xffedc1,PLAIN,2.1f};
 Concourse(Mesh&mesh,const Approach&way,int detail):m(mesh),walk(way),lod(detail),
     trim(way.crossing==0?0x274664:way.crossing==1?0x134d60:0x225342,METAL),
     stripe(way.crossing==0?0xe9942c:way.crossing==1?0x9eb64c:0xe9dbb9,PLAIN,.095f){}

 void rail(vec3 a,vec3 b,vec3 n,bool cap=false){
  auto axis=unit(horiz(b-a));float run=dist(a,b);
  if(run<.08f)return;
  m.bar(a+Y*.035f,b+Y*.035f,.128f,.131f,edge);
  if(!lod)return;
  m.bar(a+Y*1.056f,b+Y*1.056f,.083f,.076f,trim);
  if(lod==2){
   m.rod(a+Y*1.111f,b+Y*1.111f,.027f,inox,7);
   for(float h:{.27f,.87f})m.bar(a+Y*h,b+Y*h,.048f,.046f,inox);
  }
  int bays=max(1,int(ceil(run/(lod==2?1.88f:3.74f))));
  for(int j=0;j<=bays;j++){
   auto p=mix(a,b,float(j)/bays);
   m.box(p+Y*.563f,axis,.073f,1.05f,.093f,trim);
   if(lod<2)continue;
   m.box(p+Y*.137f,axis,.165f,.118f,.144f,inox);
   if(j==bays)continue;
   auto q=mix(a,b,float(j+1)/bays);
   int bars=max(2,int(round(dist(p,q)/.173f)));
   for(int k=1;k<bars;k++){
    auto u=mix(p,q,float(k)/bars);
    m.box(u+Y*.571f,axis,.025f,.584f,.024f,inox);
   }
   if((j+1)%3==0&&!cap){
    auto side=n*.061f;
    m.bar(p+side+Y*.345f,q+side+Y*.345f,.017f,.044f,stripe);
   }
  }
 }

 void walkway(size_t i){
  vec3 a=walk.line[i-1],b=walk.line[i],u=walk.rim[i-1],v=walk.rim[i];
  auto d=unit(horiz(b-a)),n=out(d);
  bool covered=walk.stop.building==kowloon&&i==3;
  float run=dist(a,b);
  auto material=i==1?Paint(0x909897,PLATE):covered?Paint(0xd2cabb,TERRAZZO):Paint(0xbab9b1,HILL_SLAB,-half);
  auto flr=[&](float x,float z,float y=0.f){return mix(a+u*x,b+v*x,z)+Y*y;};
  auto strip=[&](float x,float w,float y,Paint c){
   m.quad(flr(x-w,0,y),flr(x+w,0,y),flr(x+w,1,y),flr(x-w,1,y),c,{0,0},{2*w*half,run});
  };
  if(i==1||covered)m.quad(a-u,a+u,b+v,b-v,material,{0,0},{1.63f,run*.486f});
  else m.quad(a-u,a+u,b+v,b-v,material,{-1,run},{1,0});
  m.quad(a-u-Y*.316f,b-v-Y*.316f,b+v-Y*.316f,a+u-Y*.316f,concrete);
  if(i==1){
   m.quad(a+u-Y*.316f,a-u-Y*.316f,a-u,a+u,concrete);
   rail(a-u,a+u,-d,true);
  }
  if(i+1==walk.line.size())m.quad(b-v-Y*.316f,b+v-Y*.316f,b+v,b-v,concrete);
  if(lod){
   strip(0,.097f,.007f,gold);
   if(lod==2){
    for(float side:{-1.f,1.f})strip(.832f*side,.016f,.007f,0xe3d5ac);
    if(i>1)m.bar(a-u*.97f+Y*.004f,a+u*.97f+Y*.004f,.044f,.017f,inox);
   }
  }
  for(float side:{-1.f,1.f}){
   auto p=a+u*side,q=b+v*side;
   auto lateral=n*side;
   m.quad(p-Y*.316f,q-Y*.316f,q,p,concrete);
   m.bar(p-Y*.267f,q-Y*.267f,.119f,.241f,trim);
   if(covered)continue;
   bool gate=i==1&&dot(lateral,out(walk.stop.axis))*walk.stop.side<0;
   if(gate){
    float size=(gateHalf+.08f)/run;
    rail(p,mix(p,q,.5f-size),lateral);
    rail(mix(p,q,.5f+size),q,lateral);
    auto centre=mix(p,q,.5f);
    m.box(centre-Y*.114f,d,2.19f,.194f,.098f,rubber);
    if(lod){
     auto r=d*gateHalf;
     m.quad(centre-r+Y*.013f,centre+r+Y*.013f,centre+r-lateral*1.69f+Y*.013f,
            centre-r-lateral*1.69f+Y*.013f,gold,{0,0},{2*gateHalf,1.69f});
     m.box(centre-lateral*.108f+Y*.021f,d,2.07f,.015f,.143f,0xeecf47);
     for(int j=-7;j<=7;j++)
      m.box(centre-lateral*.108f+d*(.132f*j)+Y*.03f,unit(d-lateral*.405f),.061f,.009f,.129f,iron);
    }
   }else rail(p,q,lateral);
  }
  if(covered)return;
  // Paired piles, a transom and splash-zone collars. Omit buried
  // lengths over the solid quay, including the dry end of each ramp.
  int piers=max(1,int(ceil(run/6.16f)));
  for(int j=0;j<piers;j++){
   float t=(j+.25f)/piers;
   auto p=mix(a,b,t);
   if(db.ground(p)>p.y-.62f)continue;
   m.box(p-Y*.496f,n,3.43f,.318f,.45f,concrete);
   for(float s:{-1.f,1.f}){
    auto q=p+n*(s*1.23f);
    m.tube(at(q,-.74f),q-Y*.516f,.234f,.207f,concrete,lod?9:5,false);
    if(!lod)continue;
    m.tube(at(q,.46f),at(q,.954f),.248f,.242f,0x354241,9);
    m.box(q-Y*.583f,d,.588f,.266f,.559f,iron);
    if(i==1)m.box(q+n*(s*.506f)-Y*.77f,d,.254f,1.414f,.201f,rubber);
   }
  }
 }

 void threshold(){
  auto&pad=walk.landing;
  auto side=[&](vec3 a,vec3 b){
   m.quad(a-Y*.273f,b-Y*.273f,b,a,concrete);
  };
  float phase=0;
  for(size_t j=1;j<pad.size();j++){
   auto&a=pad[j-1];auto&b=pad[j];
   float length=dist(a[2],b[2]),next=phase+length*.327f;
   for(int i=1;i<5;i++){
    m.quad(a[i-1],a[i],b[i],b[i-1],{0xbeb9ad,STONE},
           {float(i-1)*.28f,next},{float(i)*.28f,phase});
    if(j+1==pad.size())side(b[i],b[i-1]);
   }
   side(a[0],b[0]);side(b[4],a[4]);
   if(lod){
    auto u=unit(a[3]-a[1])*.16f,v=unit(b[3]-b[1])*.16f;
    auto p=a[2]+Y*.009f,q=b[2]+Y*.009f;
    m.quad(p-u,p+u,q+v,q-v,gold,{0,length},{.32f,0});
    if(j+1==pad.size()){
     m.quad(p-u*3.f,p-u,q-v,q-v*3.f,gold,{0,length},{.32f,0});
     m.quad(p+u,p+u*3.f,q+v*3.f,q+v,gold,{0,length},{.32f,0});
    }
    for(int k:{0,4}){
     auto p0=a[k]+Y*.006f,p1=b[k]+Y*.006f;
     auto q0=mix(p0,a[2]+Y*.006f,.079f),q1=mix(p1,b[2]+Y*.006f,.079f);
     if(k==0)m.quad(p0,q0,q1,p1,trim);
     else m.quad(q0,p0,p1,q1,trim);
    }
   }
   phase=next;
  }
 }

 void board(vec3 p,vec3 normal,float width,float height,const string&text,const string&back={}){
  m.box(p,rightOf(normal),width+.088f,height+.075f,.125f,iron);
  if(!lod)return;
  auto face=[&](vec3 n,const string&label){
   auto r=rightOf(n);
   m.rect(p+n*.071f,r*width,Y*height,trim);
   m.rect(p+n*.078f-Y*(height*.448f),r*width,Y*.039f,stripe);
   if(lod==2&&!db.glyphs.empty())m.sign(p+n*.085f+Y*.018f,r,width-.14f,height*.864f,label,0xfffcf4,.948f);
  };
  face(normal,text);
  if(!back.empty())face(-normal,back);
 }
 void canopy(){
  auto p=walk.stop.gate,d=walk.stop.axis,n=out(d)*walk.stop.side;
  auto front=unit(horiz(walk.line[1]-p));
  const auto&dest=walk.destination;
  // A shallow pitched canopy over the waiting bay. Keep the two
  // ship-side uprights beyond the moving boarding bridge.
  for(float s:{-1.f,1.f}){
   for(float t:{-1.f,1.f}){
    auto root=p+d*(s*3.93f)+n*(t*1.492f);
    m.box(root+Y*1.59f,d,.123f,3.18f,.144f,trim);
    if(!lod)continue;
    m.box(root+Y*.15f,d,.221f,.293f,.214f,iron);
    m.bar(root+Y*2.39f,root+Y*3.07f-n*(t*.573f),.092f,.074f,trim);
    m.box(root+Y*.993f,d,.141f,.077f,.163f,stripe);
   }
   auto q=p+Y*3.195f+n*(s*.974f);
   auto v=n*1.967f-Y*(s*.195f);
   m.box3(q,d*9.06f,Y*.127f,v,porcelain);
   auto e=p+Y*3.11f+n*(s*1.967f);
   m.box(e,d,9.12f,.278f,.136f,trim);
   if(!lod)continue;
   m.box(e-Y*.081f,d,9.14f,.041f,.142f,stripe);
   m.box(p+Y*3.067f+d*(s*3.928f),n,3.77f,.157f,.172f,iron);
   for(int j=-8;j<=8;j++)m.bar(q-v*.5f+d*(.508f*j)+Y*.077f,q+v*.5f+d*(.508f*j)+Y*.077f,.049f,.052f,inox);
   m.box(q-Y*.145f,d,6.11f,.119f,.19f,iron);
   for(float t:{-1.f,1.f})m.box(q+d*(t*1.536f)-Y*.212f,d,2.844f,.043f,.114f,lamp);
  }
  m.box(p+Y*3.335f,d,9.19f,.144f,.177f,inox);
  board(p+front*3.82f+Y*2.675f,front,2.845f,.687f,dest.zh+"|"+dest.name,
        "出口|Exit   "+walk.stop.name);
  board(p+n*1.385f+Y*2.65f,-n,3.375f,.602f,walk.stop.zh+"|"+walk.stop.name);
  if(lod==2){
   m.light(p+Y*2.922f,rgb(0xffe6be)*.48f,5.15f);
   // Ring buoy with reflector tape, cabinet and grab line, mounted
   // inside the back guard. The passenger aisle stays unobstructed.
   auto c=p+n*1.506f+Y*1.41f-d*2.54f;
   m.box(c,d,.862f,.922f,.125f,{0xe9e5d7,METAL});
   auto point=[&](int i){float angle=i*(PI/12);return c-n*.128f+.312f*(d*cos(angle)+Y*sin(angle));};
   for(int i=0;i<24;i++)m.rod(point(i),point(i+1),.068f,i%6?Paint(0xda4c21):porcelain,7);
   m.box(p+n*1.511f+d*2.4f+Y*1.454f,d,1.117f,.862f,.125f,trim);
   board(p+n*1.428f+d*2.4f+Y*1.454f,-n,1.f,.62f,"出口|Exit");
  }
 }
 void passage(){
  if(walk.stop.building!=kowloon)return;
  auto d=walk.stop.axis,r=out(d);
  auto p=at(walk.stop.gate,hallFloor)+d*((hallStart+hallEnd)*.5f);
  float run=hallEnd-hallStart;
  m.box(p+Y*(hallHeight+.063f),d,run+.27f,.18f,2*half+.48f,porcelain);
  for(float side:{-1.f,1.f}){
   auto w=p+r*(side*(half+.071f));
   m.box(w+Y*(hallHeight*.5f),d,run+.19f,hallHeight+.18f,.234f,{0xe3dacc,MOSAIC,.092f});
   m.box(w+Y*.47f-r*(side*.118f),d,run,.94f,.065f,trim);
   m.box(w+Y*.964f-r*(side*.124f),d,run,.064f,.067f,stripe);
   if(lod){
    m.bar(w-d*7.923f+Y*.887f-r*(side*.219f),w+d*7.923f+Y*.887f-r*(side*.219f),.065f,.071f,inox);
    for(int i=-4;i<=4;i++)m.box(w+d*(i*1.975f)+Y*1.4f-r*(side*.128f),d,.081f,2.81f,.071f,edge);
    // Both signs are face-on to the passage. Their arrows always point
    // to the physical destination, even along the opposite wall.
    for(float sense:{-1.f,1.f}){
     auto arrow=d*sense;
     auto c=w-arrow*3.91f+Y*1.871f-r*(side*.212f);
     board(c,-r*side,3.346f,.823f,sense>0?"出口|Salisbury Road":"中環|Central");
     auto tip=c+arrow*1.437f-r*(side*.091f);
     m.rect(tip-arrow*.218f,arrow*.294f,Y*.072f,stripe);
     m.tri(tip,tip-arrow*.181f+Y*.174f,tip-arrow*.181f-Y*.174f,stripe);
    }
   }
   auto end=p+d*(side*run*.5f);
   // Hang the double-sided board under the lintel. An outward-only
   // offset buries the upper line when viewed from inside the hall.
   m.box(end+Y*2.855f,r,3.929f,.186f,.39f,trim);
   board(end+Y*2.502f,d*side,2.99f,.469f,
         side>0?"中環|Central":"出口|Salisbury Road",
         side>0?"出口|Salisbury Road":"中環|Central");
  }
  if(!lod)return;
  for(int i=-2;i<=2;i++){
   auto q=p+d*(i*3.04f)+Y*2.74f;
   m.box(q,r,2.216f,.093f,.305f,iron);
   m.box(q-Y*.058f,r,2.027f,.036f,.178f,lamp);
   if(lod==2)m.light(q-Y*.105f,rgb(0xffefcc)*.37f,3.45f);
  }
 }
 void build(){
  for(size_t i=1;i<walk.line.size();i++)walkway(i);
  threshold();canopy();passage();
  walk.ticket.hardware(m,lod,trim,stripe);
  Shelter{m,walk,lod,trim,stripe}.build();
  if(lod)switch(walk.stop.building){
   case kowloon:terminal::kowloon(m,lod==2);break;
   case 1109182693:terminal::cheungChau(m,lod==2);break;
   case 1103046964:terminal::pengChau(m,lod==2);break;
  }
 }
};
}
namespace ferry {
inline void pierMesh(Mesh&m,Key k,int lod){
 for(const auto&walk:pier::approaches())
  if(key((walk.stop.gate+walk.stop.shore)*.5f)==k)pier::Concourse(m,walk,lod).build();
}
}
