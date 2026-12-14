#pragma once
#include "walkway.hpp"
#include "subway_shell.hpp"

namespace walkway {
constexpr float roof=3.12f;
const Paint fascia(0xa6b2ac,CONCRETE),frame(0x668782,METAL),rim(0x365a59,METAL);
const Paint soffit(0xdce3da,PLAIN,.118f),paving(0xc5c2b9,STONE,.04f),yellow(0xe8b937,TACTILE,.11f);
struct Barrier{
 vec3 a,b;
 float width,top,base;
 bool blocks(vec3 p,vec3 q,float height)const{
  float radius=width+.19f;
  if(abs(q.x-a.x)>abs(a.x-b.x)+radius||abs(q.z-a.z)>abs(a.z-b.z)+radius)return false;
  auto x=foot(q,a,b);float d=dist(q,x);
  if(d>=radius||q.y>=x.y+top||q.y+height<=x.y+base)return false;
  // Always allow recovery if a streamed tile puts a post over the player.
  return dist(p,foot(p,a,b))>d+.0001f;
 }
};
struct Corner{
 vec3 p,a,b;
 bool tube;
 bool contains(vec3 v)const{
  auto x=a-p,z=b-p;
  float area=dot(out(x),z);if(abs(area)<.0001f)return false;
  float u=dot(out(v-p),z)/area,w=dot(out(x),v-p)/area;
  return u>=0&&w>=0&&u+w<=1;
 }
};

// Reuse the station's sloped volume clipping for the horizontal skins.
// Give overlapping decks a single owner and leave the stair treads visible
// all the way to their landing, even at a tight folded return.
struct Panels{
 vector<fitout::Passage> cuts;
 // Both floor and ceiling are clipped in floor coordinates, before
 // applying any lift. A negative upper bound cuts only a lower roof.
 void exclude(const Strip&t,float below,float above){
  auto&c=cuts.emplace_back(t.a,t.b);
  c.limit={t.run(),0,t.half+t.bias,t.half-t.bias,above,below};
 }
 void quad(Mesh&m,vec3 a,vec3 b,vec3 c,vec3 d,Paint mat,vec2 size,float lift=0)const{
  size_t first=m.v.size(),base=m.idx.size();
  m.quad(a,b,c,d,mat,{0,0},size);
  if(!cuts.empty()){
   using Face=fitout::Passage::Face;
   vector<Face> left,right;
   for(auto&cut:cuts){
    if(left.empty()){
     if(!cut.intersects({m.v[first],m.v[first+1],m.v[first+2]})&&
        !cut.intersects({m.v[first],m.v[first+2],m.v[first+3]}))continue;
     left.push_back({m.v[first],m.v[first+1],m.v[first+2]});
     left.push_back({m.v[first],m.v[first+2],m.v[first+3]});
     m.idx.resize(base);m.v.resize(first);
    }
    right.clear();
    for(auto&f:left){
     if(cut.intersects(f))cut.subtract(f,right);else right.push_back(f);
    }
    left.swap(right);if(left.empty())return;
   }
   for(auto&f:left){
    if(len2(cross(f[1].pos-f[0].pos,f[2].pos-f[0].pos))<1e-11f)continue;
    u32 j=m.v.size();m.v.insert(m.v.end(),f.begin(),f.end());m.idx.insert(m.idx.end(),{j,j+1,j+2});
   }
  }
  if(lift)for(size_t i=first;i<m.v.size();i++)m.v[i].pos.y+=lift;
 }
};

// Where a ramp meets a level subway at an angle the two top faces
// agree on the centreline but their edges meet at different heights.
// Close the visible riser along the boundary of the retained panel.
inline void subwayJoint(Mesh&m,const Strip&floor,const Strip&owner){
 if(floor.flight()||owner.flight()||owner.portal())return;
 auto close=[&](vec3 a,vec3 b){
  float lo,hi;
  if(!floor.interval(a,b,0,0,-.68f,.68f,lo,hi))return;
  auto x=mix(a,b,lo),y=mix(a,b,hi);
  auto p=at(x,foot(x,floor.a,floor.b).y),q=at(y,foot(y,floor.a,floor.b).y);
  if(max(abs(x.y-p.y),abs(y.y-q.y))<.006f)return;
  m.quad(x,y,q,p,fascia);
  auto h=Y*subwayRoof;
  m.quad(x+h,y+h,q+h,p+h,soffit);
 };
 auto u=out(owner.axis())*owner.half;
 close(owner.a-u,owner.a+u);close(owner.b-u,owner.b+u);
 close(owner.a-u,owner.b-u);close(owner.a+u,owner.b+u);
}

inline void treads(Mesh&m,const Strip&s){
 auto a=s.a,b=s.b;if(a.y>b.y)std::swap(a,b);
 auto d=unit(horiz(b-a)),r=out(d);
 int steps=s.count();float run=dist(a,b)/steps,h=(b.y-a.y)/steps;
 bool moving=s.escalator();
 auto u=r*s.half;
 for(int i=0;i<steps;i++){
  vec3 p=mix(a,b,float(i)/steps),q=mix(a,b,float(i+1)/steps),v=at(p,q.y);
  if(moving){
   m.quad(p-u,p+u,v+u,v-u,{0x545e64,PLATE},{0,0},{s.half*1.1f,h});
   m.quad(v-u,v+u,q+u,q-u,{0x919a9b,PLATE},{0,0},{s.half*11.f,run*.38f});
  }else{
   m.quad(p-u,p+u,v+u,v-u,{0x989d99,URBAN_RISER},{0,0},{s.half*2,-h});
   m.quad(v-u,v+u,q+u,q-u,{0xb7bbb8,URBAN_TREAD},{0,run},{s.half*2,0});
  }
  if(s.folded()){
   auto z=Y*s.thickness();
   m.quad(q-u-z,q+u-z,v+u-z,v-u-z,frame);
   // The rest of the riser is already a two-sided face. Join
   // just its lower lip to the tray to avoid coplanar triangles.
   m.quad(p-u,p+u,p+u-z,p-u-z,frame);
  }
  float width=min(run*.29f,.047f);
  auto edge=moving||!i||i+1==steps?Paint(0xf7c236,PLAIN,.18f):Paint(0x394244,PLATE);
  m.rect(v+Y*.006f+d*(width*.52f),r*(s.half*2-.094f),d*width,edge);
  for(float side:{-1.f,1.f}){
   auto w=u*side;
   if(s.folded())m.quad(v+w,q+w,q+w-Y*s.thickness(),v+w-Y*s.thickness(),frame);
   else m.tri(p+w,v+w,q+w,fascia);
   if(moving)m.rect(v+w-r*side*.088f+Y*.006f+d*(run*.62f),r*.025f,d*(run*.74f),edge);
  }
 }
}

// The usable gap is decided before fitting the steelwork. Keep the two
// end posts on the surviving section, with a grip ending over each post.
inline void edge(Mesh&m,Groups&group,const Strip&s,vec3 a,vec3 b,vec3 outward,
                 vector<Barrier>&barriers){
 float l=dist(a,b);if(l<.041f)return;
 bool tube=s.tube(),moving=s.escalator()&&s.flight();
 auto axis=unit(horiz(b-a)),mid=(a+b)*.5f;
 if(tube){
  bool outside=subway::exposed(a,b);
  if(outside){
   subway::shell(m,a,b,outward);
   a-=outward*.052f;b-=outward*.052f;
  }
  m.quad(a-Y*.16f,b-Y*.16f,b+Y*subwayRoof,a+Y*subwayRoof,{0xb7d0cc,MOSAIC},{0,0},{l*.65f,subwayRoof*.65f});
  float inset=outside?.03f:.045f;
  a-=outward*inset;b-=outward*inset;
  if(moving&&outside){
   m.box3((a+b)*.5f+Y*.419f,b-a,Y*1.04f,outward*.047f,chrome);
   m.box3((a+b)*.5f+Y*.213f,b-a,Y*.302f,outward*.055f,rim);
   m.bar(a+Y*.971f,b+Y*.971f,.071f,.079f,rubber);
  }else m.bar(a+Y*.97f,b+Y*.97f,.071f,.073f,chrome);
  m.bar(a+Y*1.93f,b+Y*1.93f,.055f,.19f,0x236881);
  if(l>5.7f&&!s.flight()){
   auto pos=mid-outward*.064f;
   m.image(pos+Y*1.47f,rightOf(-outward)*1.36f,Y*1.68f,POSTER,s.id%9,3,.4f);
  }
  auto centre=outward*(outside?.037f:0.f);
  barriers.push_back({a+centre,b+centre,.055f,subwayRoof,-.15f});
  return;
 }
 float slab=s.thickness();
 if(!moving&&s.half+dot(s.offset(),outward)<.31f&&abs(dot(outward,s.axis()))<.01f){
  m.quad(a-Y*slab,b-Y*slab,b+Y*.13f,a+Y*.13f,frame);
  m.pane(mid+Y*.58f,b-a,Y*1.03f,{0x587e82,47});
  m.bar(a+Y*1.11f,b+Y*1.11f,.039f,.046f,chrome);
  barriers.push_back({a,b,.021f,1.14f,-slab});
  return;
 }
 auto skin=s.flags&steelReturn?frame:fascia;
 m.quad(a-Y*slab,b-Y*slab,b+Y*.092f,a+Y*.092f,skin,{0,0},{l*.42f,.22f});
 m.box3(mid+Y*.063f-outward*.05f,outward*.105f,Y*.128f,b-a,frame);
 m.bar(a-Y*(slab-.064f),b-Y*(slab-.064f),.041f,.058f,rim);
 if(l<.135f)return;
 a-=outward*.044f;b-=outward*.044f;
 barriers.push_back({a,b,.072f,1.14f,-slab});
 if(moving){
  m.pane((a+b)*.5f+Y*.573f,b-a,Y*.74f,{0x587e82,47});
  m.box3((a+b)*.5f+Y*.161f,outward*.136f,Y*.298f,b-a,chrome);
  m.bar(a+Y*.304f,b+Y*.304f,.141f,.027f,{0xffedb5,PLAIN,.59f});
  m.bar(a+Y*.918f,b+Y*.918f,.094f,.087f,frame);
  m.rod(a+Y*.974f,b+Y*.974f,.053f,rubber,7);
  for(auto p:{a,b})m.box(p+Y*.531f,axis,.088f,.921f,.109f,chrome);
 }else{
  float h=1.114f;
  m.rod(a+Y*h,b+Y*h,.041f,chrome,7);
  for(float y:{.235f,.918f})m.bar(a+Y*y,b+Y*y,.042f,.052f,frame);
  if(s.flight()){
   auto grip=Y*.941f-outward*.106f;
   m.rod(a+grip,b+grip,.033f,chrome,7);
   for(auto p:{a,b}){
    auto drop=p+grip-Y*.132f;
    m.rod(p+grip,drop,.034f,chrome,7);
    m.bar(drop,p+Y*.808f,.058f,.049f,chrome);
   }
  }
  int bays=max(1,int(ceil(l/1.82f)));
  for(int j=0;j<=bays;j++){
   auto p=mix(a,b,float(j)/bays);
   m.box(p+Y*.579f,axis,.068f,1.074f,.069f,frame);
   if(l>.4f){
    auto&detail=group.detail(p);
    if(s.flight()&&j&&j<bays)
     detail.bar(p+Y*.877f,p+Y*.937f-outward*.106f,.036f,.029f,chrome);
    detail.box(p+Y*.145f,axis,.111f,.112f,.103f,rim);
    detail.box(p+Y*1.077f,axis,.083f,.054f,.092f,chrome);
   }
   if(!j)continue;
   auto q=mix(a,b,float(j-1)/bays);
   int bars=clamp(int(round(dist(p,q)/.155f)),1,14);
   auto&detail=group.detail((p+q)*.5f);
   for(int k=1;k<bars;k++){
    auto base=mix(p,q,float(k)/bars);
    detail.box(base+Y*.577f,axis,.023f,.688f,.026f,chrome);
   }
  }
 }
 if(!s.covered())return;
 // Folded drip edge and painted steel supports. A post always sits on
 // an exterior edge, never at the centre of a crossing or half way up a tread.
 auto u=a+Y*roof,v=b+Y*roof;
 m.box3((u+v)*.5f,outward*.164f,Y*.216f,v-u,frame);
 m.bar(u-Y*.094f,v-Y*.094f,.182f,.045f,rim);
 m.bar(u+Y*.11f,v+Y*.11f,.175f,.036f,chrome);
 if(l<1.32f)return;
 int bays=max(1,int(round(l/4.44f)));
 for(int j=0;j<bays;j++){
  auto p=mix(a,b,(j+.5f)/bays);
  m.box(p+Y*(roof*.5f),axis,.119f,roof,.121f,frame);
  m.box(p+Y*.277f,axis,.16f,.401f,.159f,rim);
  m.box(p+Y*(roof-.17f),axis,.163f,.225f,.149f,chrome);
  m.bar(p+Y*(roof-.53f),p+Y*(roof-.108f)-outward*min(.52f,s.half*.48f),.085f,.075f,frame);
 }
}
}
