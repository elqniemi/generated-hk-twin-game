#pragma once
// At night the daylight texture unit and depth program can serve four
// shielded street lamps. Selection is world locked. Turning on the spot
// changes neither the atlas nor the positions of the penumbrae.
struct LampShadows {
 static constexpr int limit=4;
 static constexpr float nearPlane=.375f,farPlane=24.f,slope=2.4f;
 struct Caster {vec3 lo,hi;const GPU*mesh;};
 vector<Caster> candidates;
 array<Light,limit> lamps{};
 int count=0;
 vec3 centre{};
 static mat4 projection(){
  return perspective(2.f*atan(slope),1.f,nearPlane,farPlane)*lookAt(vec3(0),-Y,-Z);
 }
 void reset(vec3 p){
  candidates.clear();count=0;centre=p;
 }
 void add(vec3 lo,vec3 hi,const GPU&mesh){
  if(len2(centre-clamp(centre,lo,hi))<sq(64.f))candidates.push_back({lo,hi,&mesh});
 }
 // Stable tie breaks are necessary at regular intervals on a straight road.
 void select(const Light&l){
  if(!l.downlight||l.radius<=0||len2(l.p-centre)>sq(43.f))return;
  auto before=[&](const Light&a,const Light&b){
   float d=len2(a.p-centre),e=len2(b.p-centre);
   if(d!=e)return d<e;
   if(a.p.x!=b.p.x)return a.p.x<b.p.x;
   if(a.p.z!=b.p.z)return a.p.z<b.p.z;
   return a.p.y<b.p.y;
  };
  int at=0;
  while(at<count&&before(lamps[at],l))at++;
  if(at==limit||(at<count&&lamps[at].p==l.p))return;
  for(int j=min(count,limit-1);j>at;j--)lamps[j]=lamps[j-1];
  lamps[at]=l;count=min(limit,count+1);
 }
 template<class Camera>void scatter(Shader&post,const Camera&c,vec3 front,bool active)const{
  int n=0;
  array<vec4,limit> centres,power;
  if(active)for(int i=0;i<count;i++){
   auto&lamp=lamps[i];
   vec3 offset=lamp.p-c.eye;
   float fade=1.f-smoothstep(16.f,36.f,length(offset));
   if(fade<=0.f)continue;
   vec3 centre=lamp.p-3.72f*Y;
   if(!c.intersects(centre-vec3(6.41f),centre+vec3(6.41f)))continue;
   centres[n]=vec4(offset,fade);
   power[n++]=vec4(lamp.color,float(i));
  }
  post.set("mistCount",n);
  if(n){
   post.set("mistFront",front);
   glUniform4fv(post.loc("mistCentre"),n,value_ptr(centres[0]));
   glUniform4fv(post.loc("mistPower"),n,value_ptr(power[0]));
  }
 }
 int find(vec3 p)const{
  for(int i=0;i<count;i++)if(p==lamps[i].p)return i;
  return -1;
 }
 static bool contains(const Light&l,vec3 lo,vec3 hi){
  if(lo.y>l.p.y-nearPlane||hi.y<l.p.y-l.radius)return false;
  auto d=l.p-clamp(l.p,lo,hi);
  if(len2(d)>sq(l.radius+.25f))return false;
  return max(abs(d.x),abs(d.z))<(l.p.y-lo.y)*slope+.12f;
 }
 // Only the static, near neighbourhood is traversed, once per cache
 // change. Each quadrant has its own depth projection and light origin.
 void draw(Shader&depth,int inst,int atlasSize){
  int tile=atlasSize/2;
  depth.set("lightVP",projection());
  for(int i=0;i<count;i++){
   auto&lamp=lamps[i];
   glViewport((i%2)*tile,(i/2)*tile,tile,tile);
   depth.set("anchor",lamp.p);
   for(auto&c:candidates)if(contains(lamp,c.lo,c.hi))c.mesh->draw(inst);
  }
  candidates.clear();
 }
};
