#pragma once
namespace fitout {
// Room outlines were traced on horizontal planes. A wall at the back of
// an escalator well can still cross a rising flight above the landing.
// Subtract a sloping rectangular passage from render triangles only.
// UVs, winding and normals survive each cut. WalkGraph and the original
// surveyed Feature polygons continue to be the sole navigation geometry.
struct Passage {
 vec3 lo,hi,origin;
 array<vec3,6> normals;
 array<float,6> limit;
 const Feature* source;
 vec3 delta;
 Passage(const Feature&f):Passage(f.p[0],f.p[1],&f){}
 bool doorway=false;
 Passage(const Threshold&t,bool apron=false):Passage(t.p-t.n*(apron?-.038f:max(1.05f,t.depth)),t.p+t.n*(apron?t.front():max(2.45f,t.run))){
  doorway=true;
  float half=apron?t.foreWidth():max(t.width,t.shaftWidth)*.5f+.122f;
  limit[2]=limit[3]=half;
  limit[4]=apron?3.92f:3.46f;
  limit[5]=apron?.243f:-.055f;
  if(apron)limit[1]=0;
  auto radius=abs(t.r)*half+abs(t.n)*.16f;
  lo=min(origin,origin+delta)-radius-Y*.26f;
  hi=max(origin,origin+delta)+radius+Y*(limit[4]+.02f);
 }
 Passage(vec3 a,vec3 b,const Feature*flight=nullptr):origin(a),source(flight),delta(b-a){
  auto d=unit(horiz(delta)),r=out(d);
  float run=dist(a,b),half=flight?flight->a*.5f+.049f:.542f;
  auto slope=Y-d*(delta.y/max(.05f,run));
  normals={d,-d,r,-r,slope,-slope};
  float height=flight?3.228f:2.245f,base=flight?-.068f:.048f,over=flight?0.f:.11f;
  limit={run+over,over,half,half,height,-base};
  vec3 size=abs(r)*half+abs(d)*over;
  lo=min(a,b)-size+Y*(base-.012f);hi=max(a,b)+size+Y*(height+.012f);
 }
 // Slab test for the segment traced by the passenger's body. A box can
 // span a full shop front or balustrade so cutting a single post through
 // the centreline must never remove the entire instance.
 bool crosses(const Instance&box,float elevation)const{
  float l=0.f,h=1.f;
  for(vec3 axis:{box.r,box.u,box.n}){
   float p=dot(origin+Y*elevation-box.center,axis);
   float v=dot(delta,axis),w=.5f*dot(axis,axis);
   if(abs(v)<1e-8f){if(abs(p)>w)return false;continue;}
   float a=(-w-p)/v,b=(w-p)/v;
   l=max(l,min(a,b));h=min(h,max(a,b));if(l>h)return false;
  }
  return true;
 }
 // Test for a real obstruction before cutting a horizontal approach
 // through another flight. Skipping adjacent paths keeps shared rails and
 // avoids repeatedly subdividing the foot of the same escalator.
 bool obstructed(const Mesh&m)const{
  for(const auto&b:m.boxes)if(crosses(b,.72f)||crosses(b,1.62f))return true;
  for(size_t i=0;i<m.idx.size();i+=3){
   auto p=m.v[m.idx[i]].pos,q=m.v[m.idx[i+1]].pos,r=m.v[m.idx[i+2]].pos;
   if(!overlaps(min(p,min(q,r)),max(p,max(q,r))))continue;
   vec3 e=q-p,f=r-p,h=cross(delta,f);
   float det=dot(e,h);
   if(abs(det)<1e-8f)continue;
   for(float height:{.72f,1.62f}){
    auto s=origin+Y*height-p;
    float u=dot(s,h)/det;
    if(u<0||u>1)continue;
    auto t=cross(s,e);float v=dot(delta,t)/det;
    if(v<0||u+v>1)continue;
    float a=dot(f,t)/det;
    if(a>=0&&a<=1)return true;
   }
  }
  return false;
 }
 bool overlaps(vec3 l,vec3 h)const{return all(lessThan(l,hi))&&all(greaterThan(h,lo));}
 float side(vec3 p,int j)const{return dot(p-origin,normals[j])-limit[j];}
 // Test all separating planes before any splits. Misses greatly outnumber
 // actual intersections, especially on triangulated concourse slabs.
 bool intersects(const array<Vertex,3>&tri)const{
  for(int j=0;j<6;j++)
   if(side(tri[0].pos,j)>=0&&side(tri[1].pos,j)>=0&&side(tri[2].pos,j)>=0)return false;
  return true;
 }
 using Face=array<Vertex,3>;
 void subtract(const Face&tri,vector<Face>&outside)const{
  // A convex triangle cut by six planes has at most nine vertices.
  array<Vertex,12> inside,keep,discard;
  std::copy(tri.begin(),tri.end(),inside.begin());int count=3;
  for(int j=0;j<6&&count>=3;j++){
   int in=0,outsideCount=0;
   Vertex a=inside[count-1];float sa=side(a.pos,j);
   for(int k=0;k<count;k++){
    Vertex b=inside[k];float sb=side(b.pos,j);
    if((sa<0)!=(sb<0)){
     float t=sa/(sa-sb);auto point=a;
     point.pos=a.pos+(b.pos-a.pos)*t;point.uv=a.uv+(b.uv-a.uv)*t;
     keep[in++]=point;discard[outsideCount++]=point;
    }
    if(sb<0)keep[in++]=b;else discard[outsideCount++]=b;
    a=b;sa=sb;
   }
   for(int k=2;k<outsideCount;k++)outside.push_back({discard[0],discard[k-1],discard[k]});
   count=in;std::copy_n(keep.begin(),in,inside.begin());
  }
 }
};
// A few connecting walks run through an uncut wall in the horizontal
// survey, or underneath another flight. Only open a wall the route crosses.
bool crossesWall(const Passage&path,const vector<const Feature*>&walls){
 for(auto w:walls){
  if(w->sub==1)continue;
  vec3 a=w->p[0],b=w->p[1];
  if(!path.overlaps(min(a,b),max(a,b)+Y*w->a))continue;
  float x=dot(a-path.origin,path.normals[2]),y=dot(b-path.origin,path.normals[2]);
  if(x*y>0||abs(x-y)<.001f)continue;
  auto p=mix(a,b,x/(x-y));
  if(path.side(p,0)<0&&path.side(p,1)<0&&path.side(p,4)<-.22f&&
     path.side(p+Y*w->a,5)<-.22f)return true;
 }
 return false;
}
void expand(Mesh&m,const Instance&b){
 vec3 axes[]={b.r,b.u,b.n};
 Paint mat(vec3(unpackUnorm4x8(b.color)),int(b.color>>24),b.emit);
 for(int j=0;j<3;j++)for(float s:{-1.f,1.f})
  m.rect(b.center+axes[j]*(s*.5f),axes[(j+1)%3]*s,axes[(j+2)%3],mat);
}
// A surveyed return stair can double back over its own lower approach.
// Use a narrow side flight and a lined pedestrian opening under its landing
// instead of cutting an irregular slot through the middle of the steps.
struct ReturnFlight {
 vec3 base,forward,across;
 float run=0,height=0,width=0,sign=1;
 std::unique_ptr<Passage> opening;
 bool prepare(const Feature&flight,const Passage&walk){
  if(opening)return false;
  auto a=flight.p[0],b=flight.p[1];
  if(a.y>b.y)std::swap(a,b);
  float l=dist(a,b),rise=b.y-a.y;
  if(flight.sub==8||flight.a<2.1f||rise<3.12f||abs(a.y-walk.origin.y)>.16f)return false;
  forward=unit(horiz(b-a));across=out(forward);
  if(abs(dot(walk.normals[0],forward))<.89f)return false;
  auto mid=walk.origin+walk.delta*.5f;
  if(dot(mid-a,across)<0)across=-across;
  sign=dot(walk.delta,forward)>0?1.f:-1.f;
  float dh=rise/clamp(int(round(rise/.158f)),1,160);
  height=ceil(2.26f/dh)*dh+.022f;
  run=l*(height-.022f)/rise;
  width=flight.a*.5f+.149f;
  base=a-across*.238f;
  auto q=base+across*(width*.5f);
  opening=std::make_unique<Passage>(q,q+forward*(run+.19f));
  auto&c=*opening;
  c.limit[2]=c.limit[3]=width*.5f;c.limit[4]=height;c.limit[5]=.22f;
  c.hi+=vec3(1);c.lo-=vec3(1);
  return true;
 }
 void finish(Mesh&m)const{
  if(!opening)return;
  auto end=base+forward*run;
  m.quad(base,base+forward*run,end+Y*height,base+Y*.16f,stainless);
  auto p=base+across*(width*.5f)+forward*run;
  m.rect(p+Y*(height-.128f),across*width,Y*.292f,ink);
  m.sign(p-forward*.014f+Y*(height-.127f),out(forward),width*.84f,.251f,
         sign>0?"出口|Way out":"列車|Trains",sign>0?amber:paper,.71f);
  m.rect(p+Y*(height-.292f)+forward*.07f,across*width,forward*.141f,fluoro);
  m.rod(base+Y*.943f,end+Y*(height+.943f),.034f,stainless,8);
  for(float f:{0.f,.5f,1.f}){
   auto v=mix(base,end+Y*height,f);
   m.bar(v,v+Y*.943f,.045f,.043f,edge);
  }
 }
};
void trim(Mesh&m,const vector<Passage>&passages,const Feature*self=nullptr){
 if(m.v.empty()&&m.boxes.empty())return;
 vec3 lo(1e7),hi(-1e7);for(auto&v:m.v){lo=min(v.pos,lo);hi=max(v.pos,hi);}
 for(auto&b:m.boxes){
  auto r=(abs(b.r)+abs(b.u)+abs(b.n))*.5f;
  lo=min(lo,b.center-r);hi=max(hi,b.center+r);
 }
 ReturnFlight stairs;
 vector<const Passage*> nearby;
 for(auto&c:passages){
  if((self&&c.source==self)||!c.overlaps(lo,hi))continue;
  if(self&&!c.source){
   if(!c.obstructed(m))continue;
   if(stairs.prepare(*self,c)){nearby.push_back(stairs.opening.get());continue;}
  }
  nearby.push_back(&c);
 }
 if(nearby.empty())return;
 size_t count=0;
 for(auto&b:m.boxes){
  auto r=(abs(b.r)+abs(b.u)+abs(b.n))*.5f;
  bool split=false;
  if((b.color>>24)!=33)for(auto c:nearby){
   if(!c->overlaps(b.center-r,b.center+r))continue;
   if(c->doorway||c->crosses(b,.72f)||c->crosses(b,1.62f)){split=true;break;}
  }
  if(split)expand(m,b);else m.boxes[count++]=b;
 }
 m.boxes.resize(count);
 vector<u32> result;result.reserve(m.idx.size());
 vector<Passage::Face> pieces,next;
 for(size_t i=0;i<m.idx.size();i+=3){
  Passage::Face tri={m.v[m.idx[i]],m.v[m.idx[i+1]],m.v[m.idx[i+2]]};
  auto material=tri[0].color>>24;
  bool split=false;
  if(material!=33&&material!=32){
   vec3 l=min(tri[0].pos,min(tri[1].pos,tri[2].pos)),h=max(tri[0].pos,max(tri[1].pos,tri[2].pos));
   for(auto c:nearby){
    if(!c->overlaps(l,h)||!c->intersects(tri))continue;
    if(!c->source&&self&&c!=stairs.opening.get()){
     // Preserve the tread nosing where an approach joins a sloping flight.
     if(c->side(tri[0].pos,5)>-.21f&&c->side(tri[1].pos,5)>-.21f&&c->side(tri[2].pos,5)>-.21f)continue;
    }
    if(!split){pieces.clear();pieces.push_back(tri);split=true;}
    next.clear();
    for(auto&part:pieces){
     if(c->intersects(part))c->subtract(part,next);else next.push_back(part);
    }
    pieces.swap(next);if(pieces.empty())break;
   }
  }
  if(!split)result.insert(result.end(),m.idx.begin()+i,m.idx.begin()+i+3);
  else for(auto&piece:pieces){
   auto ab=piece[1].pos-piece[0].pos,ac=piece[2].pos-piece[0].pos;
   if(len2(cross(ab,ac))<1e-12f)continue;
   u32 j=m.v.size();m.v.insert(m.v.end(),piece.begin(),piece.end());result.insert(result.end(),{j,j+1,j+2});
  }
 }
 m.idx.swap(result);stairs.finish(m);
}
}
