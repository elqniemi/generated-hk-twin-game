#pragma once
#include "mesh.hpp"

// Two photographic podiums face the J3 station exit at arm's length. The
// on-foot mesh follows their surveyed edges. Bay counts, spring lines and
// joint spacing are estimates from the existing facade photographs.
namespace landmark_detail {
struct Court {
 Mesh& m;
 vec3 origin,r,n;
 float length;
 Paint stone{0xd6c2a3,PLAIN,.161f},pale{0xead7b8,PLAIN,.222f};
 Paint bed{0x9c8d79,CONCRETE,.094f},shadow{0x74695c,CONCRETE,.043f};
 Paint bronze{0x443b34,METAL},iron{0x272624,METAL};
 Court(Mesh&mesh,vec3 a,vec3 b):m(mesh),origin(a),r(unit(horiz(b-a))),n(out(r)),length(dist(a,b)){}
 vec3 at(float x,float y,float z)const{return origin+r*x+Y*y+n*z;}
 void beam(float x,float y,float z,float w,float h,float depth,Paint colour){
  m.box(at(x,y,z),r,w,h,depth,colour);
 }
 // The broad shafts and paired volutes project from the rusticated piers.
 void column(float x){
  auto p=at(x,0,-.021f);
  beam(x,.51f,-.08f,1.47f,1.02f,1.25f,bed);
  beam(x,1.083f,-.08f,1.52f,.132f,1.31f,pale);
  m.tube(p+Y*1.14f,p+Y*1.36f,.662f,.576f,stone,10,false);
  m.tube(p+Y*1.36f,p+Y*10.46f,.538f,.447f,pale,12,false);
  m.tube(p+Y*10.44f,p+Y*10.78f,.465f,.621f,stone,10,false);
  beam(x,10.835f,-.035f,1.288f,.214f,1.154f,stone);
  beam(x,11.027f,-.035f,1.424f,.178f,1.262f,pale);
  for(float sign:{-1.f,1.f}){
   auto q=at(x+sign*.49f,10.77f,.557f);
   m.circle(q,r*.183f,Y*.183f,pale,10);
   m.circle(q+n*.008f,r*.122f,Y*.122f,bed,9);
   m.circle(q+n*.017f,r*.064f,Y*.064f,stone,8);
  }
 }
 void arch(float x,float seat,float spring,float radius,float crown,float half,float inset){
  // Separate wedge faces and a real intrados give the passage depth when
  // viewed from the side. The larger keystone stands proud of its neighbours.
  constexpr int pieces=11;
  float edge=radius+.27f;
  auto point=[&](float i,float width,float depth){
   float t=i*PI/pieces;
   return at(x-width*cos(t),spring+width*sin(t),depth);
  };
  for(int j=0;j<pieces;j++){
   auto a=point(j,radius,0),b=point(j+1,radius,0);
   auto c=point(j+1,edge,0),d=point(j,edge,0);
   float lift=j==pieces/2?.101f:.051f;
   m.quad(a,b,c,d,bed);
   m.quad(point(j+.018f,radius,lift),point(j+.982f,radius,lift),
          point(j+.982f,edge,lift),point(j+.018f,edge,lift),j==pieces/2?pale:stone);
   m.quad(a-n*inset,b-n*inset,b+n*lift,a+n*lift,shadow);
   m.quad(d,c,::at(c,origin.y+crown),::at(d,origin.y+crown),stone);
  }
  for(float sign:{-1.f,1.f}){
   float pier=half-radius;
   beam(x+sign*(radius+pier*.5f),(spring+seat)*.5f,-inset*.5f,pier,spring-seat,inset,stone);
   beam(x+sign*(half+edge)*.5f,(spring+crown)*.5f,-.162f,half-edge,crown-spring,.324f,stone);
   beam(x+sign*(radius+pier*.5f),spring-.076f,-.089f,pier+.13f,.152f,.421f,pale);
  }
 }
 void back(float x,float y,float half,float height,float inset,bool window,int bay){
  auto panel=at(x,y+height*.5f,-inset);
  m.rect(panel,r*(2*half),Y*height,shadow,{0,0},{half*.57f,height*.34f});
  float w=window?1.31f:1.88f,h=window?2.95f:3.37f;
  float bottom=y+(window?.57f:.12f);
  vec3 c=at(x,bottom+h*.5f,-inset+.071f);
  m.rect(c,r*(w+.193f),Y*(h+.17f),iron);
  Paint glass=bay%5==1?Paint(0x736047,PLAIN,.182f):Paint(0x344048,METAL,.056f);
  m.rect(c+n*.018f,r*w,Y*h,glass);
  for(float side:{-.36f,0.f,.36f})
   m.rect(c+n*.031f+r*(side*w),r*(side==0?.089f:.049f),Y*h,bronze);
  for(float t:{-.32f,.11f,.36f})m.rect(c+Y*(t*h)+n*.035f,r*w,Y*.049f,bronze);
  if(!window)beam(x,bottom+.254f,-inset+.091f,w,.53f,.04f,iron);
 }
 void balustrade(){
  int bays=length>52.f?15:8;
  float pitch=length/bays;
  m.rect(at(length*.5f,.89f,-.076f),r*length,Y*1.78f,shadow);
  beam(length*.5f,.317f,-.046f,length,.644f,.31f,stone);
  beam(length*.5f,.681f,-.051f,length,.118f,.42f,pale);
  beam(length*.5f,1.563f,-.047f,length,.216f,.321f,stone);
  beam(length*.5f,1.724f,-.036f,length,.116f,.46f,pale);
  for(int j=0;j<=bays;j++){
   float x=clamp(j*pitch,.433f,length-.433f);
   beam(x,1.102f,-.061f,.823f,.91f,.416f,stone);
   if(j==bays)break;
   for(int i=1;i<=8;i++)beam(pitch*(j+i/9.f),1.107f,-.039f,.181f,.763f,.213f,pale);
  }
 }
 void upper(){
  float pitch=length/5;
  for(int j=0;j<5;j++){
   float x=(j+.5f)*pitch;
   back(x,0,pitch*.5f,5.26f,1.11f,true,j);
   arch(x,0,3.575f,.996f,5.26f,pitch*.5f,1.078f);
   for(int i=-2;i<=2;i++)beam(x+.37f*i,.392f,.04f,.134f,.7f,.221f,stone);
   beam(x,.793f,.033f,2.25f,.144f,.332f,pale);
  }
  for(int j=0;j<=5;j++){
   float x=clamp(j*pitch,.46f,length-.46f);
   beam(x,2.442f,.096f,.728f,4.914f,.29f,stone);
   beam(x,4.759f,.124f,.888f,.372f,.382f,pale);
  }
  beam(length*.5f,5.092f,.063f,length,.316f,.397f,pale);
 }
 void build(){
  bool longWall=length>52.f;
  int bays=longWall?15:8;
  float pitch=length/bays,half=pitch*.5f;
  // Splay the recessed end bays inside both intersecting perimeter planes.
  for(int j=0;j<bays;j++){
   float x=(j+.5f)*pitch;
   bool end=j==0||j==bays-1;
   float inset=end?.82f:1.94f;
   back(x,0,half,5.63f,inset,false,j);
   arch(x,0,3.686f,1.361f,5.63f,half,inset-.025f);
   back(x,5.63f,half,5.66f,inset,true,j);
   if(longWall&&abs(j-7)<=2)arch(x,6.35f,9.23f,.86f,11.29f,half,inset-.025f);
   if(end)beam(j?length-.425f:.425f,8.35f,-.39f,.85f,5.62f,.78f,stone);
   // Turned balusters sit behind the forward columns, with a continuous
   // open slot below the rail instead of a photograph of the sky.
   for(int i=1;i<=8;i++)beam(x+pitch*(i/9.f-.5f),6.163f,-.163f,.126f,.731f,.181f,pale);
   if((j+1)%3==0){
    vec3 lamp=at(x,4.267f,-inset*.61f);
    m.bar(lamp,lamp+Y*1.306f,.038f,.038f,iron);
    m.box(lamp,r,.384f,.28f,.33f,{0xffd69a,PLAIN,1.24f});
    m.box(lamp+Y*.172f,r,.491f,.082f,.42f,iron);
   }
   if(j)column(j*pitch);
  }
  auto course=[&](float y,float h,float depth,Paint finish){
   beam(length*.5f,y,min(-.59f,.538f-.5f*depth),length,h,depth,finish);
  };
  course(.028f,.073f,3.32f,bed);
  course(5.47f,.16f,1.31f,bed);
  course(5.672f,.25f,3.15f,stone);
  course(5.841f,.111f,1.23f,pale);
  course(6.56f,.205f,1.28f,pale);
  course(11.255f,.291f,3.16f,stone);
  course(11.67f,.55f,1.51f,stone);
  course(11.977f,.089f,1.69f,bed);
  course(12.134f,.228f,1.79f,pale);
  course(12.433f,.37f,1.61f,stone);
  course(12.655f,.134f,1.93f,pale);
  for(int j=0;j<bays*9;j++)beam(pitch*(j+.5f)/9.f,11.85f,.211f,.298f,.22f,.165f,pale);
 }
};
// Both triangles share the top and bottom datums. Emit the full arcade
// only once, from the triangle containing the surveyed sill.
inline bool courtFace(Mesh&m,vec3 a,vec3 b,vec3 c){
 float low=min(a.y,min(b.y,c.y)),high=max(a.y,max(b.y,c.y));
 float diagonal=max(dist(a,b),max(dist(b,c),dist(c,a)));
 bool arcade=abs(low-4.5f)<.05f&&abs(high-17.22f)<.05f&&diagonal>35.f;
 bool rail=abs(low-17.22f)<.05f&&abs(high-19.f)<.05f&&diagonal>34.f;
 bool crown=abs(low-17.22f)<.05f&&abs(high-22.48f)<.05f&&diagonal>23.f;
 if(!arcade&&!rail&&!crown)return false;
 // The survey has a second set of inner parapet walls. Keep these tucked
 // behind the relief and only reconstruct the outward-facing perimeter.
 vec3 n=unit(cross(b-a,c-a),Y);
 if(dot(n,a-vec3(-434,0,4217))<0)return false;
 auto foot=[&](vec3 u,vec3 v){
  if(abs(u.y-low)>.01f||abs(v.y-low)>.01f)return;
  Court court(m,u,v);
  if(rail)court.balustrade();
  else if(crown)court.upper();
  else court.build();
 };
 foot(a,b);foot(b,c);foot(c,a);
 return true;
}

// The Club's curved stone wall has several window openings and a polished
// plinth. Each short survey facet maps to the same strip of the near atlas.
// Work in its source pixel coordinates to carry joints around corners and
// clip panels at the photographed reveals without another texture.
struct Club {
 Mesh& m;vec3 a,b,r,n;
 float left,right,scale;
 struct Rect{float x,y,u,v;};
 static constexpr Rect slots[]={{508,537,592,553},{637,535,688,558},{552,571,573,594},{578,571,624,594}};
 Club(Mesh&mesh,vec3 p,vec3 q,float x,float u):
   m(mesh),a(p),b(q),r(unit(horiz(q-p))),n(out(r)),left(x),right(u),scale(dist(p,q)/abs(u-x)){}
 vec3 pos(float x,float y,float depth)const{
  return mix(a,b,(x-left)/(right-left))+Y*((668-y)*(14.6f/149.f))+n*depth;
 }
 void panel(Rect cell,Paint colour,float depth,bool bevel){
  float w=(cell.u-cell.x)*scale,h=(cell.v-cell.y)*(14.6f/149.f);
  if(w<.024f||h<.024f)return;
  auto centre=pos((cell.x+cell.u)*.5f,(cell.y+cell.v)*.5f,depth);
  float inset=bevel?.016f:0;
  auto x=r*(w-inset),y=Y*(h-inset);
  m.rect(centre,x,y,colour,{cell.x*.011f,cell.y*.011f},{cell.u*.011f,cell.v*.011f});
  if(!bevel)return;
  // A folded edge catches grazing light without tessellating hidden backs.
  auto p=centre+(y-x)*.5f,q=p+x,lip=n*.015f;
  m.quad(p,q,q-lip+Y*.006f,p-lip+Y*.006f,{colour.c*1.08f,PLAIN});
  m.quad(p-y,p,p-lip-r*.006f,p-y-lip-r*.006f,{colour.c*.71f,PLAIN});
 }
 void limestone(Rect cell,Paint colour,float depth,size_t slot=0){
  if(cell.x>=cell.u||cell.y>=cell.v)return;
  for(size_t j=slot;j<std::size(slots);j++){
   auto hole=slots[j];
   float x=max(cell.x,hole.x),u=min(cell.u,hole.u),y=max(cell.y,hole.y),v=min(cell.v,hole.v);
   if(x>=u||y>=v)continue;
   limestone({cell.x,cell.y,x,cell.v},colour,depth,j+1);
   limestone({u,cell.y,cell.u,cell.v},colour,depth,j+1);
   limestone({x,cell.y,u,y},colour,depth,j+1);
   limestone({x,v,u,cell.v},colour,depth,j+1);
   return;
  }
  panel(cell,colour,depth,true);
 }
 void build(){
  float lo=min(left,right),hi=max(left,right);
  panel({lo,519,hi,668},{0x625e58,PLAIN},.012f,false);
  for(int row=0;row<14;row++){
   float y=519+11*row,v=min(668.f,y+11);
   for(int col=0;col<20;col++){
    float s=502+12*col+(row%2)*6;
    float x=max(lo,s),u=min(hi,s+12);
    if(u<=x)continue;
    RNG rng(u32(row*29+col)+6091);
    Paint face(rgb(0xc9c0b9)*rng.range(.951f,1.04f),CONCRETE);
    float depth=rng.range(.039f,.059f);
    limestone({x,y,u,min(v,642.f)},face,depth);
    if(v>642)limestone({max(x,688.f),max(y,642.f),u,v},face,depth);
   }
  }
  panel({lo,642,min(hi,688.f),668},{0x101419,PLAIN},.019f,false);
  for(float x=508;x<688;x+=15){
   panel({max(x,lo),642,min(x+15,hi),668},{0x34363b,METAL},.041f,true);
  }
  panel({lo,641.76f,min(hi,688.f),642.27f},{0xa39278,METAL},.074f,false);
  for(auto opening:slots){
   float x=max(lo,opening.x),u=min(hi,opening.u);
   if(u<=x)continue;
   panel({x,opening.y,u,opening.v},{0x1d2123,METAL},.027f,false);
   panel({max(x,opening.x+.71f),opening.y+.73f,min(u,opening.u-.71f),opening.v-.73f},
         {0x404c57,METAL,.083f},.036f,false);
   for(float j=opening.x+13.f;j<opening.u-3.f;j+=13.f)
    panel({max(x,j-.31f),opening.y,min(u,j+.31f),opening.v},{0x161b1f,METAL},.049f,false);
   panel({x,opening.v-.72f,u,opening.v},{0x78746b,METAL},.073f,false);
  }
 }
};
inline void clubFoot(Mesh&m,vec3 a,vec3 b,vec2 ta,vec2 tb){
 if(abs(a.y-3.8f)>.04f||abs(b.y-3.8f)>.04f||abs(ta.y*856-668)>1||abs(tb.y*856-668)>1)return;
 float x=ta.x*896,u=tb.x*896;
 if(min(x,u)<508||max(x,u)>720||abs(x-u)<1||out(unit(b-a)).z<.72f)return;
 Club(m,a,b,x,u).build();
}
}
