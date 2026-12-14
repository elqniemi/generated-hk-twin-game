#pragma once
#include "roadside.hpp"

namespace streets {
// A sheared mast tips around its lower end, which can skid across the road.
// The bracket, lamps and sign faces all follow the same rigid transform.
struct Fallen {
 Post post;
 vec3 direction,offset{},velocity{};
 float angle=0,omega=0,yaw=0,spin=0,lastLevel=0;
 unsigned changed=0;
 vector<vec3> probes;
 bool asleep=false,grounded=false;
 mat3 rotation(float a)const{
  auto frame=yaw?rotate(mat4(1),yaw,Y):mat4(1);
  return mat3(rotate(frame,a,rightOf(direction)));
 }
 vec3 pivot(float a)const{
  return post.p+offset+Y*(post.radius()*sin(a));
 }
 void draw(Mesh&m,int quality)const{
  auto item=post;item.p=pivot(angle);
  mobility::detail::Span part(m);
  item.build(m,quality,false);
  part.rotate(m,item.p,rotation(angle));
  if(post.kind==Fence){
   auto axis=unit(horiz(post.halfSpan));
   m.box(post.p-post.halfSpan+Y*.036f,axis,.127f,.078f,.143f,dark);
  }else if(post.kind!=Bin){
   auto p=post.p;
   m.tube(p-Y*.055f,p+Y*.077f,post.radius()+.034f,post.radius(),dark,8);
   m.tube(p+Y*.074f,p+Y*.098f,post.radius()*.82f,post.radius()*.7f,chrome,7);
   m.circle(p+Y*.099f,X*post.radius()*.51f,Z*post.radius()*.51f,rubber,7);
  }
 }
 void launch(float speed,vec3 travel){
  bool loose=post.kind==Bin;
  omega=clamp((2.3f+.55f*speed)/post.height(),.7f,6.f);
  velocity=travel*min(loose?13.f:19.f,speed*(loose?.85f:.67f));
  velocity.y=loose?min(3.2f,speed*.26f):min(1.45f,speed*.085f);
  sampleShape();
 }
 void sampleShape(){
  if(post.kind==Fence){
   // The feet support the pivot in step(). Including them again in
   // the angular test can trap the panel upright on a kerb, since the
   // support height changes with the angle. Sample across the rails.
   for(int i=0;i<=10;i++)for(float h:{.249f,.603f,.985f})
    probes.push_back(post.halfSpan*(i*.2f-1)+Y*h+direction*.039f);
   return;
  }
  // Probe the shaft and corners of overhanging fixtures. The closest part
  // of a lamp to the road can be the end of its long bracket.
  if(post.kind==Lamp){
   // The cast bowl and elbow have no box instances. Probe the actual
   // fitted head without retessellating its finish or serial plate.
   Luminaire f{vec3(0),post.face,post.mast,post.type};
   float half=f.postTop()?.21f:f.length()*.5f;
   float width=f.postTop()?.21f:f.width()*.5f;
   float depth=f.postTop()?.345f:f.bowl()?.237f:f.strip()?.201f:.163f;
   for(float i:{-half,half})for(float j:{-width,width})for(float h:{-.015f,-depth})
    probes.push_back(f.centre()+i*f.n+j*f.r+h*Y);
  }else{
   Mesh mesh;
   post.build(mesh,1,false);
   for(auto&b:mesh.boxes)
    for(float i:{-.5f,.5f})for(float j:{-.5f,.5f})for(float k:{-.5f,.5f})
     probes.push_back(b.center-post.p+i*b.r+j*b.u+k*b.n);
  }
  for(float y=.45f;y<post.height();y+=.46f)probes.push_back(Y*y+direction*.075f);
  probes.push_back(Y*post.height()+direction*(post.kind==Bin?.24f:.055f));
 }
 // A second impact acts on the resting body. A kick near one end
 // turns it about its centre while the whole piece slides away.
 void kick(vec3 impulse,vec3 arm){
  asleep=grounded=false;
  velocity=impulse;
  velocity.y=min(1.42f,length(impulse)*.14f);
  omega=-.48f*velocity.y/post.height();
  float span=max(post.height(),2.f*length(post.halfSpan));
  spin=clamp(6.f*dot(rightOf(arm),impulse)/sq(span),-4.8f,4.8f);
  sampleShape();
 }
 template<class Ground,class Contact>
 float step(float dt,Ground ground,Contact contact){
  velocity.y-=9.81f*dt;
  offset+=velocity*dt;
  if(spin!=0){
   auto half=Y*(post.height()*.5f);
   auto before=rotation(angle)*half;
   yaw+=spin*dt;
   offset+=before-rotation(angle)*half;
  }
  // Resolve the freed base against the moving car before testing grade.
  // This lets a glancing strike push it around the nose and front wheel.
  contact(*this);
  // Gravity torque of a uniform rod around one end, I = m L² / 3.
  omega+=(14.715f/post.height()*sin(angle)-.19f*omega)*dt;
  angle+=omega*dt;
  float level=ground(post.p+offset)-post.p.y;
  if(post.kind==Fence){
   // The two feet can be on opposite sides of a kerb while sliding.
   // Use the swept footprint of each rounded foot. A single rotating
   // corner can alternately gain and lose support at the edge of a
   // step, keeping an otherwise stationary panel rocking indefinitely.
   auto r=rotation(0);
   auto axis=unit(horiz(post.halfSpan));
   for(float end:{-1.f,1.f})for(float side:{-1.f,1.f})for(float edge:{-1.f,1.f}){
    auto corner=horiz(post.halfSpan)*end+axis*(side*.033f)+direction*(edge*.045f);
    auto foot=post.p+r*corner;
    level=max(level,ground(foot+offset)-post.p.y-end*post.halfSpan.y*cos(angle));
   }
  }
  // Keep the resting contact on a continuous downhill grade. Treating
  // each lower sample as a new drop would discard most of the friction.
  // A step off a kerb still releases the body into free flight.
  float travel=length(horiz(velocity))*dt;
  bool sliding=offset.y<=level+(grounded?.36f*travel+.001f:0.f);
  float grade=(level-lastLevel)/dt;
  lastLevel=level;
  if(abs(grade)>.36f*length(horiz(velocity))+.12f)grade=0;
  if(sliding){
   offset.y=level;
   // Restitution applies to the approach speed relative to the slope.
   // Using world vertical speed here would keep adding bounce energy
   // to a piece sliding down a hill.
   float rebound=grounded?0.f:(grade-velocity.y)*(post.kind==Bin?.31f:.13f);
   grounded=rebound<.34f;
   velocity.y=grounded?0.f:grade+rebound;
   float friction=post.kind==Bin?6.8f:11.f;
   float speed=length(horiz(velocity));
   velocity-=horiz(velocity)*min(1.f,(friction+.62f*speed)*dt/max(.001f,speed));
   spin-=clamp(spin,-5.7f*dt,5.7f*dt);
  }else grounded=false;
  auto clear=[&](float a){
   auto r=rotation(a);
   for(auto local:probes){
    auto q=pivot(a)+r*local;
    if(q.y<ground(q)+.012f)return false;
   }
   return true;
  };
  if(angle<.55f||clear(angle))return 0;
  // A discontinuity in the road height can obstruct every angle at a
  // given pivot. Do not rewind the fall to a vertical equilibrium.
  float low=.55f,high=angle;
  for(int step=0;step<12;step++){
   float a=(low+high)*.5f;
   if(clear(a))low=a;else high=a;
  }
  angle=low;
  if(low==.55f){
   auto r=rotation(angle);
   for(auto local:probes){
    auto q=pivot(angle)+r*local;
    offset.y+=max(0.f,ground(q)+.013f-q.y);
   }
  }
  float hit=omega*post.height();
  omega=hit>1.f?-.19f*omega:0.f;
  asleep=sliding&&omega==0&&spin==0&&len2(velocity)<.001f;
  if(asleep)vector<vec3>().swap(probes);
  return hit;
 }
};
struct Chip {
 vec3 p,v;
 float life;
 bool spark;
};
struct Damage {
 map<PostKey,Fallen> down;
 vector<Fallen*> moving;
 std::multimap<int,Fallen*> resting;
 vector<Chip> chips;
 unsigned revision=0;
 bool broken(vec3 p,int kind)const{return !down.empty()&&down.count(postKey(p,kind));}
 bool broken(const Post&item)const{return broken(item.p,item.kind);}
 void burst(vec3 p,vec3 direction,float speed,bool sparks){
  RNG rand(hash32(u32(int(p.x*100)))^u32(int(p.z*100)));
  for(int i=0;i<18&&chips.size()<180;i++){
   bool spark=sparks&&i<12;
   auto v=forward(rand.range(0,2*PI))*rand.range(1.5f,5.6f)+direction*rand.range(.2f,min(speed,8.f))+Y*rand.range(1.8f,5.8f);
   chips.push_back({p,v,spark?rand.range(.12f,.46f):rand.range(.54f,1.22f),spark});
  }
 }
 void strike(const Post&post,vec3 direction,float speed,vec3 travel){
  auto [it,first]=down.try_emplace(post.id());
  if(!first)return;
  auto&f=it->second;
  f.post=post;
  // A wide panel tips around its own lower rail, including on a slope.
  f.direction=post.kind==Fence?(dot(direction,post.face)<0?-post.face:post.face):direction;
  f.launch(speed,travel);
  moving.push_back(&f);
  burst(post.p+Y*.28f,direction,speed,post.kind!=Bin);
  f.changed=++revision;
 }
 // Index settled objects by their present location. Scanning every
 // broken lamp in the city on every physics step would scale poorly.
 template<class Test>
 float disturb(vec3 p,float reach,Test contact){
  float sound=0;
  for(auto it=resting.lower_bound(int(floor(p.x-reach)));it!=resting.end()&&it->first<=p.x+reach;){
   auto&f=*it->second;
   auto base=f.pivot(f.angle);
   if(abs(base.z-p.z)>reach){++it;continue;}
   auto r=f.rotation(f.angle);
   auto centre=base+r*(Y*(f.post.height()*.5f));
   auto axis=f.post.kind==Fence?r*f.post.halfSpan:centre-base;
   auto a=centre-axis,b=centre+axis;
   auto point=foot(p,a,b);
   if(abs(p.y-point.y)>1.05f){++it;continue;}
   auto impulse=contact(a,b,f.post.radius());
   if(len2(impulse)<.25f){++it;continue;}
   f.kick(impulse,point-centre);
   moving.push_back(&f);
   it=resting.erase(it);
   f.changed=++revision;
   if(f.post.kind!=Bin){
    float speed=length(impulse);
    if(speed>4)burst(point,impulse/speed,speed,true);
    sound=max(sound,min(.66f,.077f*speed));
   }
  }
  return sound;
 }
 template<class Ground,class Contact>
 float tick(float dt,Ground ground,Contact contact){
  if(dt<=0||(moving.empty()&&chips.empty()))return 0;
  float landing=0;
  for(auto*f:moving){
   float speed=f->step(dt,ground,contact);
   if(speed>4.f&&f->post.kind!=Bin){
    landing=max(landing,min(1.f,speed*.05f));
    auto head=f->pivot(f->angle)+f->rotation(f->angle)*Y*f->post.height();
    burst(head,f->direction,speed,f->post.kind!=NamePlate);
   }
   if(f->asleep){
    f->changed=++revision;
    resting.emplace(int(floor(f->pivot(f->angle).x)),f);
   }
  }
  moving.erase(std::remove_if(moving.begin(),moving.end(),[](auto*f){return f->asleep;}),moving.end());
  for(auto&c:chips){
   c.life-=dt;c.v.y-=9.81f*dt;c.p+=c.v*dt;
   float y=ground(c.p)+.025f;
   if(c.p.y<y){c.p.y=y;c.v*=.54f;c.v.y=abs(c.v.y)*.65f;}
  }
  chips.erase(std::remove_if(chips.begin(),chips.end(),[](auto&c){return c.life<=0;}),chips.end());
  return landing;
 }
 void geometry(Mesh&m,int quality)const{
  for(auto*f:moving)f->draw(m,quality);
  for(auto&c:chips){
   float size=min(c.life*10.f,1.f);
   if(c.spark)m.bar(c.p,c.p-c.v*.046f*size,.026f,.026f,{0xffb33e,PLAIN,2.4f*size});
   else m.box(c.p,unit(horiz(c.v)),.072f*size,.037f*size,.048f*size,chrome);
  }
 }
};

// Keep the immutable street batches intact. Only rebake the small set of
// fixtures on a changed tile, when something first breaks or comes to rest.
struct PostBatch {
 vector<Post> items;
 Groups groups,detail;
 unsigned revision=0;
 bool sync(const Damage&damage,int quality,bool initial=false){
  if(!initial&&revision==damage.revision)return false;
  bool changed=initial;
  if(!initial)for(auto&item:items){
   auto it=damage.down.find(item.id());
   if(it!=damage.down.end()&&it->second.changed>revision){changed=true;break;}
  }
  revision=damage.revision;
  if(!changed)return false;
  groups.parts.clear();detail.parts.clear();
  for(auto&item:items){
   auto it=damage.down.find(item.id());
   if(it==damage.down.end()){
    if(item.kind==Fence)item.grille(groups.get(item.p,18),detail.get(item.p,11),quality,true);
    else if(item.kind==Lamp&&quality>0)item.lamp(groups.get(item.p,32),&detail.get(item.p,11),quality);
    else item.build(groups.get(item.p,32),quality);
   }
   else if(it->second.asleep)it->second.draw(groups.get(item.p,32),quality);
  }
  groups.bake();detail.bake();
  return true;
 }
};
}
