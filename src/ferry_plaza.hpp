#pragma once
#include "ferry_quay.hpp"
#include "pavement.hpp"
#include "mesh.hpp"
namespace ferry::pier {
// West of the Central terminal the original ramp ended with a 55 cm
// drop facing the public path. Extend the exposed part to the surveyed
// red paving. Landings either side of the door stay outside the building.
struct Promenade {
 static constexpr int cols=24,rows=4;
 static constexpr float width=35.2f,depth=5.38f;
 vec3 p[rows+1][cols+1];
 Promenade(){
  auto axis=unit(coast[6]-coast[5]),normal=out(axis);
  for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
   float z=depth*j/rows;
   auto q=coast[5]+axis*(width*i/cols)+normal*(rampWidth+z);
   float h=db.ground(q)+streets::top(4)+.019f;
   p[j][i]=at(q,clamp(h,rampHeight-.073f*z,rampHeight+.086f*z));
  }
 }
 float height(float x,float z)const{
  float u=clamp(x*cols/width,0.f,float(cols)),v=clamp(z*rows/depth,0.f,float(rows));
  int i=min(cols-1,int(u)),j=min(rows-1,int(v));u-=i;v-=j;
  float a=p[j][i].y,b=p[j+1][i].y,c=p[j+1][i+1].y,d=p[j][i+1].y;
  return u<=v?a+(b-a)*v+(c-b)*u:a+(d-a)*u+(c-d)*v;
 }
 void draw(Mesh&m)const{
  for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
   auto a=p[j][i],b=p[j+1][i],c=p[j+1][i+1],d=p[j][i+1];
   vec2 scale(depth/rows*.31f,width/cols*.31f);
   m.quad(a,b,c,d,{0xb7ada2,STONE},scale*vec2(j,-i-1),scale*vec2(j+1,-i));
   auto fascia=[&](vec3 x,vec3 y){m.quad(x-Y*.57f,y-Y*.57f,y,x,{0x87827a,CONCRETE});};
   if(i==0)fascia(a,b);
   if(i+1==cols)fascia(c,d);
   if(j+1==rows)fascia(b,c);
  }
 }
};
inline const Promenade& promenade(){static const Promenade area;return area;}
// The landmark's paved apron extends inland from its quay line. Keep its
// public surface available behind the gangway even where terrain cells
// slope down into the harbour. The same datum drives both meshes.
inline float quayApron(vec3 p,float h){
 if(p.x< -600||p.x> -240||p.z<3480||p.z>3645)return h;
 auto location=arcade::local(p);
 for(auto&landing:landings)if(landing.inside(location))h=max(h,quayHeight);
 for(int i=3;i<7;i++){
  auto a=coast[i],span=coast[i+1]-a;
  float t=dot(p-a,span)/len2(span);
  if(t<0||t>1)continue;
  float z=dot(p-a,out(unit(span)));
  bool rises=i>=5;
  if(i==5&&z<0&&z>=-stairDepth){
   float x=t*length(span);
   if(x>=stairLeft&&x<=stairRight)h=max(h,quayHeight);
  }
  if(i==5&&z>rampWidth&&z<=rampWidth+Promenade::depth){
   auto x=t*length(span);
   if(x<=Promenade::width)h=max(h,promenade().height(x,z-rampWidth));
  }
  if(z<0||z>(rises?rampWidth:quayWidth))continue;
  float slope=clamp((z-quayWidth)/(rampWidth-quayWidth),0.f,1.f);
  h=max(h,mix(quayHeight,rimHeight(p),slope));
 }
 return h;
}

// A common floor under the clock arcade. The source terminals have
// stairs at different levels. Keep their landings as control points,
// drape the perimeter into the street and span the seam in the old quay.
struct Plaza {
 static constexpr int cols=92,rows=24;
 static constexpr float step=1.5f,left=-69.f,front=-22.f;
 float level[rows+1][cols+1]{};
 static vec2 grid(vec3 p){return (arcade::local(p)-vec2(left,front))/step;}
 static bool contains(vec2 v){return v.x>=0&&v.x<=cols&&v.y>=0&&v.y<=rows;}
 static vec3 site(int i,int j){return arcade::point(left+i*step,0,front+j*step);}
 Plaza(){
  for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
   auto p=site(i,j);float x=left+i*step,z=front+j*step;
   float street=streets::top(streets::Map::coverage(p));
   auto h=quayApron(p,db.ground(p)+street);
   float pad=min(float(min(i,cols-i)),float(min(j,rows-j)));
   // Fit the lower paths from the 5.82 m western stair to the
   // 4.94 m crossing under the arch and the 5.16 m eastern stair.
   float west=clamp(-x/52.f,0.f,1.f);
   float base=mix(4.959f+.861f*west,4.754f+.593f*west,smoothstep(3.f,8.35f,-z));
   base+=.042f*clamp(z+3.1f,0.f,5.f)*(1.f-west);
   base=max(base,5.82f-.06f*length(vec2(x+54.15f,z+2.69f)));
   base=mix(h+.032f,base,smoothstep(-19.1f,-8.6f,z));
   float low=max(h+.041f,db.ground(p)+.226f);
   float blend=smoothstep(0.f,3.8f,pad);
   level[j][i]=mix(h+.014f,max(low,base),blend);
  }
  // Limit local crossfall without pushing a hard step out to the free edge.
  for(int pass=0;pass<4;pass++)for(int j=1;j<rows;j++)for(int i=1;i<cols;i++){
   auto&v=level[j][i];
   auto top=max(max(level[j-1][i],level[j+1][i]),max(level[j][i-1],level[j][i+1]));
   v=max(v,top-.098f*step);
  }
 }
 float sample(vec2 v)const{
  int i=min(cols-1,int(v.x)),j=min(rows-1,int(v.y));
  float u=v.x-i,w=v.y-j;
  float a=level[j][i],b=level[j+1][i],c=level[j+1][i+1],d=level[j][i+1];
  return u<w?a+(b-a)*w+(c-b)*u:a+(d-a)*u+(c-d)*w;
 }
 // The paving catches the two rows of strip lights and the canopy
 // spill. Evaluate once at the shared grid nodes for continuous pools.
 static float illumination(vec3 p){
  auto q=arcade::local(p);
  float x=q.x,z=abs(q.y);
  float dx=x-8.37f*round(x/8.37f);
  float lamps=exp(-.094f*(dx*dx+sq(z-4.97f)));
  float entrance=exp(-.123f*sq(z-10.426f))*(1.f-smoothstep(12.f,19.f,abs(x)));
  return (.063f+.31f*lamps+.341f*entrance)*(1.f-smoothstep(10.f,14.f,z))*
         (1.f-smoothstep(41.8f,56.f,abs(x)));
 }
 void draw(Mesh&m,bool close)const{
  int stride=close?1:2;
  for(int j=0;j<rows;j+=stride)for(int i=0;i<cols;i+=stride){
   auto p=[&](int a,int b){int x=i+a*stride,z=j+b*stride;return at(site(x,z),level[z][x]);};
   auto a=p(0,0),b=p(0,1),c=p(1,1),d=p(1,0);
   auto uv=vec2(j,-i-stride)*(step*.36f);
   m.quad(a,b,c,d,{0xc4b9ab,STONE},uv,uv+vec2(step*.36f*stride));
   for(size_t k=m.v.size()-4;k<m.v.size();k++)m.v[k].emit=illumination(m.v[k].pos);
   auto wall=[&](vec3 p,vec3 q){m.quad(p-Y*.61f,q-Y*.61f,q,p,{0x8c867c,CONCRETE});};
   if(!j)wall(d,a);
   if(j+stride==rows)wall(b,c);
   if(!i)wall(a,b);
   if(i+stride==cols)wall(c,d);
  }
 }
};
inline const Plaza& plaza(){static const Plaza deck;return deck;}
inline float apron(vec3 p,float h){
 auto base=quayApron(p,h);
 if(arcade::nearby(p)){
  auto v=Plaza::grid(p);
  if(Plaza::contains(v))base=max(base,plaza().sample(v));
 }
 return base;
}
}
