#pragma once
#include "driving_motion.hpp"
#include "driving_car.hpp"

// Discovery is owned by Explore. This object only owns the summoned car,
// its small contact neighbourhood and its local-space drawing resources.
struct Driving : driving_detail::CarState {
 driving_detail::Streets streets;
 driving_detail::Model model;

 void clear(){
  static_cast<CarState&>(*this)=CarState{};
  streets={};model.release();
 }
 void camera(Camera&c)const{
  if(!active)return;
  lens(c,streets);
  if(deck){
   float depth=road_tunnels::cameraPosition(c.eye).depth();
   c.interior=.96f*smoothstep(0.f,12.f,depth)+.04f*smoothstep(250.f,340.f,depth);
  }
 }
 void draw(Renderer&r){if(active||parked)model.draw(r,*this,streets,nullptr);}
 void draw(Renderer&r,const City&city){if(active||parked)model.draw(r,*this,streets,&city);}
 // Optional replacement for the outdoor Walker::tick call. Resolve only
 // the normal component so the player can walk around either end of the car.
 void walk(City&city,Walker&w,Controls in,float dt)const{
  vec3 before=w.p;int layer=w.mode;
  w.tick(city,in,dt);
  if(!city.damage.moving.empty()||!city.damage.chips.empty()){
   int count=max(1,int(ceil(dt*120.f)));
   for(int i=0;i<count;i++)objects(city,dt/count);
  }
  if(!parked||w.flying||w.p.y>p.y+1.06f||w.p.y<p.y-1.55f||dist(w.p,p)>2.85f)return;
  for(int i=0;i<3;i++){
   auto hit=driving_detail::footprint(p,forward(yaw),w.p,w.p,.23f);
   if(hit.depth<=0)return;
   w.v-=hit.normal*max(0.f,dot(w.v,hit.normal));
   if(!w.move(city,-hit.normal*(hit.depth+.003f)))break;
  }
  // Never push the pedestrian across a wall or off a bridge to make space.
  w.p=before;w.mode=layer;
 }
 bool start(City&city,Walker&w,float time=0){
  streets.damage=&city.damage;
  if(active)return true;
  if(near(w.p)){
   streets.collect(p);streets.traffic(p,time);
   if(streets.contact(p,forward(yaw),0,true,deck).depth<=0&&!atEntrance(city,p,forward(yaw))){
    auto angles=rotation;
    activate(w,p,yaw,deck,time);rotation=angles;return true;
   }
  }
  return summon(city,w,w.p,time);
 }
 // Map itineraries start on the open approach with the correct camber
 // and facing. Explore owns discovery, the scene transition and guidance.
 void startRoute(Walker&w,const road_tunnels::Bore&b,float at,float time){
  auto q=b.sample(at).point(b.lanes==3?0.f:-1.72f);
  activate(w,q,yawOf(b.direction(at)),true,time);
 }
 bool reset(City&city,Walker&w,float time=0){
  streets.damage=&city.damage;
  if(!active)return false;
  auto t=road_tunnels::locate(p);
  if(deck&&t.level(p)){
   // Recover within the same bore, never on a surface road overhead.
   vec3 dir=t.bore->direction(t.s);
   float side=t.bore->lanes==2?(t.offset>0?1.72f:-1.72f):0.f;
   bool fork=t.flare>3.f&&t.offset< -t.bore->half;
   if(fork)side=t.offset< -1.72f-t.flare?-3.44f:0.f;
   auto lane=[&](float s){
    auto section=t.bore->sample(s);
    return section.point(side-(fork?section.flare:0.f));
   };
   vec3 q=lane(t.s);
   if(fork)dir=unit(horiz(lane(t.s+3.f)-lane(t.s-3.f)));
   auto floor=road_tunnels::locate(q);
   if(floor.bore!=t.bore)return false;
   q.y=floor.p.y;
   if(streets.contact(q,dir,.12f,true,true).depth>0)return false;
   activate(w,q,yawOf(dir),true,time);return true;
  }
  return summon(city,w,p,time);
 }
 bool exit(City&city,Walker&w){
  if(!active||abs(speed)>.85f||abs(lateral)>.65f)return false;
  if(deck&&road_tunnels::locate(p).level(p))return false;
  vec3 d=forward(yaw),r=out(d);
  float best=1e6f;vec3 chosen{};
  // Prefer a nearby footway on the kerb side. Do not step through a
  // fence, across a change of level or onto a passing vehicle.
  for(float side:{-1.f,1.f})for(float along:{0.f,-1.f,1.f}){
   for(int i=1;i<=16;i++){
    float width=i*.25f;
    vec3 q=p+r*(side*width)+d*along;
    float height=streets.ground(q);
    if(deck){
     auto surface=streets.support(q,d,true);
     if(!surface.valid||!surface.deck)break;
     height=surface.height;
    }
    if(abs(height-p.y)>.65f||height<.92f)break;
    q.y=height;
    bool blocked=false;
    for(auto*a:streets.walls)
     if(!streets.removed(*a)&&a->low<q.y+1.65f&&a->high>q.y+.25f&&dist(q,foot(q,a->a,a->b))<a->radius+.26f)blocked=true;
    for(auto&c:streets.cars)
     if(abs(c.a.y-q.y)<1.76f&&dist(q,foot(q,c.a,c.b))<c.radius+.48f)blocked=true;
    if(blocked||atEntrance(city,q))break;
    if(width<1.5f||streets.occupied(q,1.65f)||w.insideBuilding(city,q,.29f))continue;
    bool sidewalk=!deck&&streets::raised(streets.material(q));
    float score=abs(width-2.25f)+abs(along)*.41f+(side>0?.48f:0.f)+(sidewalk?0.f:3.f);
    if(score<best){best=score;chosen=q;}
   }
  }
  if(best>=1e6f)return false;
  active=false;parked=true;rpm=0;
  speed=lateral=throttle=brake=slip=impact=yawRate=0;
  w.place(chosen,yawOf(p-chosen),deck?-4:-1);w.pitch=-.31f;
  return true;
 }
 void tick(City&city,Walker&w,Controls in,float dt,float time=-1,float rain=0){
  if(!active||!(dt>0))return;
  streets.damage=&city.damage;
  dt=min(dt,.25f);
  clock=time<0?clock+dt:time;
  int steps=max(1,int(ceil(dt*120.f-.00001f)));
  float h=dt/steps;
  for(int j=0;j<steps;j++){
   streets.collect(p);
   float now=clock-h*(steps-j-1);
   if(abs(now-trafficTime)>.024f){
    streets.traffic(p,now);trafficTime=now;
   }
   impact*=exp(-h*7.4f);
   float prior=yaw;
   auto tube=road_tunnels::locate(p);
   tunnelCover=deck&&tube.level(p)?smoothstep(-2.f,18.f,tube.depth()):0.f;
   dynamics(in,h,clamp(rain,0.f,1.f)*(1.f-tunnelCover));
   advance(city,prior,h);
   clatter=max(clatter*exp(-h*8.f),objects(city,h));
   suspensionAt(streets,h);chase(h);
   auto dir=forward(yaw);
   skids.tick(p-dir*rear,dir,h,deck||rough>.5f?0.f:slip*(1.f-.78f*clamp(rain,0.f,1.f)));
  }
  sync(w);
 }

private:
 // A station pavilion can occupy an opening in the terrain without
 // appearing in the buildings pack. Include the car's projected overhang
 // on each axis. A pedestrian stepping out needs a smaller clear radius.
 static bool atEntrance(const City&city,vec3 p,vec3 d=vec3(0)){
  float radius=len2(d)>.5f?.96f:.25f;
  for(auto&m:city.stations)for(auto&t:m->doorways){
   if(t.walkway||p.y<min(t.ground,t.p.y)-.9f||p.y>max(t.ground,t.p.y)+2.82f)continue;
   float z=t.along(p),depth=radius+1.36f*abs(dot(d,t.n));
   if(z< -max(1.3f,t.depth)-depth||z>t.run+.13f+depth)continue;
   float half=max(t.width,t.shaftWidth)*.5f+.16f;
   if(abs(t.lateral(p))<half+radius+1.36f*abs(dot(d,t.r)))return true;
  }
  return false;
 }
 void activate(Walker&w,vec3 q,float angle,bool onDeck,float time){
  int selected=view;
  static_cast<CarState&>(*this)=CarState{};
  active=true;p=q;trail=yaw=angle;deck=onDeck;view=selected;clock=trafficTime=time;
  streets.collect(p);streets.traffic(p,time);
  if(deck)tunnelCover=smoothstep(-2.f,18.f,road_tunnels::locate(p).depth());
  suspensionAt(streets,0,true);trailPitch=pitch;
  w.place(p,yaw,deck?-4:-1);sync(w);
 }
 bool summon(const City&city,Walker&w,vec3 origin,float time){
  struct Choice{vec3 point,dir;float cost;bool deck;};
  for(float radius:{46.f,132.f,202.f}){
   streets.collect(origin,radius+42.f);streets.traffic(origin,time,radius+37.f);
   // Check both a standing start and a normal pull-away. Sampling the
   // same timed traffic loops as the renderer catches a bus approaching
   // from behind and crossing vehicles that have not yet reached the lane.
   struct Forecast{float travel;driving_detail::Traffic car;};
   vector<Forecast> forecast;
   auto now=streets.cars;
   for(float t:{.33f,.67f,1.f,1.34f,1.67f,2.f}){
    streets.traffic(origin,time+t,radius+24.f);
    for(auto car:streets.cars)forecast.push_back({4.76f*sq(t-.1f),car});
   }
   streets.cars=std::move(now);
   vector<Choice> choices;
   for(auto*r:streets.roads){
    if(r->half<1.37f||r->span<1.4f||dist(origin,foot(origin,r->a,r->b))>radius)continue;
    const int lanes=max(1,r->flags&15);
    const bool oneWay=(r->flags&16)!=0;
    for(float sense:{1.f,-1.f}){
     if(oneWay&&sense<0)continue;
     vec3 d=r->d*sense;
     // Keep a single marked lane centred, even if the surveyed asphalt
     // continues beyond its yellow edge lines or parking shoulder.
     float offset=min(max(0.f,r->half-1.42f),r->half*(1.f-1.f/lanes));
     float closest=clamp(dot(origin-r->a,r->d),0.f,r->span);
     for(float j:{0.f,-6.f,6.f,-14.f,14.f,-26.f,26.f}){
      float t=clamp(closest+j,.64f,r->span-.64f);
      if(j&&abs(t-closest)<1.5f)continue;
      vec3 q=mix(r->a,r->b,t/r->span)-out(d)*offset;
      q.y=r->deck()?q.y+r->lift():streets.ground(q);
      if(dist(q,origin)>radius||q.y<.92f||(!deck&&r->deck()&&abs(q.y-origin.y)>2.35f))continue;
      float cost=dist(q,origin)+1.2f*abs(q.y-origin.y)+(r->kind>=6?15.f:0.f)
                +((r->flags&256)?3.5f:0.f)+(r->deck()!=deck?12.f:0.f);
      if(active)cost+=7.f*(1.f-dot(forward(yaw),d));
      choices.push_back({q,d,cost,r->deck()});
     }
    }
   }
   std::stable_sort(choices.begin(),choices.end(),[](auto&a,auto&b){return a.cost<b.cost;});
   float best=1e6f;Choice pick{};
   for(auto c:choices){
    if(c.cost>=best)break;
    auto q=c.point;
    if(!c.deck&&streets::raised(streets.material(q)))continue;
    if(streets.contact(q,c.dir,.27f,true,c.deck).depth>0)continue;
    auto surface=streets.support(q,c.dir,c.deck);
    if(!surface.valid||surface.deck!=c.deck||streets.occupied(q,1.65f)||atEntrance(city,q,c.dir))continue;
    bool busy=false;
    for(auto&f:forecast){
     auto&v=f.car;
     if(abs(v.a.y-q.y)>1.21f)continue;
     for(float offset:{0.f,f.travel}){
      vec3 a=q+c.dir*(offset-1.42f),b=q+c.dir*(offset+1.42f);
      float safe=v.radius+1.48f;
      if(dist(a,foot(a,v.a,v.b))<safe||dist(b,foot(b,v.a,v.b))<safe||
         dist(v.a,foot(v.a,a,b))<safe||dist(v.b,foot(v.b,a,b))<safe){busy=true;break;}
     }
     if(busy)break;
    }
    if(busy)continue;
    float open=0;
    for(float t=1.5f;t<=36.f;t+=1.5f){
     q+=c.dir*1.5f;surface=streets.support(q,c.dir,surface.deck);
     // Keep the pull-away on the carriageway, even where an alignment
     // just off the shoulder would leave a longer unobstructed line.
     if(!surface.valid||surface.rough>.36f||abs(surface.height-q.y)>.36f)break;
     q.y=surface.height;
     if(streets.occupied(q)||streets.contact(q,c.dir,.09f,t<12.f,surface.deck).depth>0||atEntrance(city,q,c.dir))break;
     open=t;
    }
    if(open<(radius<50.f?18.f:6.f))continue;
    float cost=c.cost+(36.f-open)*.69f+max(0.f,19.5f-open)*2.f;
    if(cost<best){best=cost;pick=c;}
   }
   if(best<1e6f){activate(w,pick.point,yawOf(pick.dir),pick.deck,time);return true;}
  }
  if(active){streets.collect(p);streets.traffic(p,time);}
  return false;
 }
 float objects(City&city,float dt)const{
  return streets.objects(city.damage,dt,p,forward(yaw),velocity());
 }
 void advance(City&city,float prior,float dt){
  vec3 v=velocity(),dir=forward(yaw);
  // Preserve displacement below one float ULP at the edge of the city.
  vec3 delta=v*dt+residual,q=p+delta;
  residual=delta-(q-p);
  auto floor=streets.support(q,dir,deck);
  auto valid=[&](vec3 x,const driving_detail::SurfaceHit&g){
   if(!g.valid||streets.occupied(at(x,g.height))||atEntrance(city,x,dir))return false;
   if(g.deck){
    for(float t:{-rear,front}){
     auto axle=streets.support(at(x,g.height)+dir*t,dir,true,.76f);
     if(!axle.valid)return false;
    }
   }else{
    // Reject a cliff even when the centre moves slowly enough that its
    // per-tick height change would fit within the kerb tolerance.
    for(float t:{-rear,front}){
     auto q=at(x,g.height)+dir*t;
     float height=streets.terrain(q);
     if(height>.76f&&abs(height-g.height)<.42f*abs(t)+.21f)continue;
     auto axle=streets.support(q,dir,false,.76f);
     if(!axle.valid||!axle.deck)return false;
    }
   }
   return true;
  };
  if(!valid(q,floor)){
   // A valid uphill surface can run out of headroom under a podium.
   // The inward normal belongs to the nearest road edge. It cannot
   // describe a roof strike in the middle of a lane.
   bool overhead=floor.valid&&streets.occupied(at(q,floor.height));
   vec3 n=overhead?unit(-v,-dir):floor.normal;
   if(dot(v,n)>-.05f)n=unit(-v,-dir);
   float strike=min(0.f,dot(v,n));
   v-=strike*n;
   impact=max(impact,min(1.f,-strike/13.f));
   q=p+v*dt;floor=streets.support(q,dir,deck);
   residual={};
   if(!valid(q,floor)){speed=lateral=yawRate=0;yaw=prior;return;}
  }
  q.y=floor.height;
  for(int i=0,broken=0;i<3;){
   auto hit=streets.contact(q,dir,0,true,floor.deck);
   if(hit.depth<=0)break;
   vec3 n=hit.normal;
   float strike=min(0.f,dot(v-hit.velocity,n));
   impact=max(impact,min(1.f,-strike/13.f));
   if(hit.post&&-strike>=hit.post->threshold()&&broken<6){
    auto&item=*hit.post;
    driving_detail::breakPost(city.damage,item,q,v,n,-strike);
    clatter=max(clatter,min(1.f,.26f-strike*.05f));
    // A breakaway mounting absorbs only part of the closing impulse.
    // The remaining speed carries the car through the cleared footprint.
    float loss=item.kind==streets::Bin?.045f:item.kind==streets::Fence?.127f:item.kind==streets::NamePlate?.093f:.19f;
    vec3 impulse=n*(-strike*loss);
    v+=impulse;
    yawRate+=clamp(dot(out(horiz(item.p-q)),impulse)*.075f,-.35f,.35f);
    impact=max(impact,min(1.f,.23f-strike*.055f));
    ++broken;
    continue;
   }
   float bounce=strike<-3.f?.11f:0.f;
   v-=n*strike*(1.f+bounce);
   v*=max(.72f,1.f+.014f*strike);
   q+=n*(min(hit.depth,.53f)+.003f);
   residual={};
   floor=streets.support(q,dir,deck);
   if(!valid(q,floor)||++i==3){
    speed=lateral=yawRate=0;yaw=prior;return;
   }
   q.y=floor.height;
  }
  p=q;rough=floor.rough;deck=floor.deck;
  speed=dot(v,dir);lateral=dot(v,out(dir));
 }
};
