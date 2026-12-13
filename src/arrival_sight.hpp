#pragma once
// The floor taken from the terrain and the bottom of a facade can differ
// by several metres on sloping streets. Reconstruct the visible plane of
// each local wall and project rays to both the sign and the open doorway.
struct ArrivalSight{
 struct Plane{vec3 a,b;float lo,hi;bool station;};
 vector<Plane> planes;
 const Threshold&t;
 ArrivalSight(const City&city,const Metro&m,const Threshold&door):t(door){
  auto add=[&](vec3 a,vec3 b,float lo,float hi,bool station){
   if(lo>t.p.y+5||hi<t.p.y-4||dist(a,b)<.026f)return;
   if(dist(foot(t.p,a,b),t.p)>21.4f)return;
   planes.push_back({a,b,lo,hi,station});
  };
  for(auto&[index,tile]:city.tiles){
   if(dist(t.p,center(index))>320)continue;
   for(auto&f:tile->buildings){
    if(f.a>t.p.y+8||f.b<t.p.y-4)continue;
    int j=0;
    for(auto a:f.p){
     auto b=f.p[(j+1)%f.p.size()];
     if(dist(foot(t.p,a,b),t.p)<21.4f){
      Edge e(f,j,Architecture(f));
      float low=f.a>e.g+4.5f?f.a-.3f:min(f.a-.26f,min(db.ground(a),db.ground(b))-.72f);
      if(e.clipped)low=e.podium;
      add(a,b,low,f.b,false);
      if(e.shop){
       add(a+e.n*.28f,b+e.n*.28f,low,e.podium,false);
       add(a+e.n*.91f,b+e.n*.91f,max(e.podium-1.6f,e.g+2.28f),e.podium,false);
      }
     }
     j++;
    }
   }
  }
  for(auto f:m.walls){
   auto p=f->p[0];add(p,f->p[1],p.y,p.y+f->a,true);
  }
  // Another station entrance or stair enclosure can sit immediately
  // alongside this one at an interchange.
  for(auto&u:m.doorways)if(&u!=&t&&dist(u.p,t.p)<30){
   auto off=u.r*(u.width*.5f+.185f);
   auto back=u.p-u.n*max(.6f,u.depth);
   add(u.p+off,u.p-off,u.p.y+2.43f,u.p.y+3.46f,false);
   for(float h:{-1.f,1.f})add(u.p+h*off,back+h*off,u.p.y,u.p.y+3.36f,false);
  }
 }
 bool crosses(vec3 a,vec3 b)const{
  vec3 ray=b-a;
  vec3 n=out(ray);
  for(auto&w:planes){
   float d=dot(w.b-w.a,n);
   if(abs(d)<1e-5f)continue;
   float u=dot(a-w.a,n)/d;
   if(u<0||u>1)continue;
   auto p=mix(w.a,w.b,u);
   float l=dot(p-a,horiz(ray))/max(.001f,len2(horiz(ray)));
   if(l<.001f||l>.9999f)continue;
   p.y=a.y+ray.y*l;
   if(p.y<w.lo-.014f||p.y>w.hi+.017f)continue;
   if(w.station&&t.along(p)<t.front()+.04f&&abs(t.lateral(p))<t.foreWidth()-.04f)continue;
   if(!w.station&&t.along(p)<t.run-.06f&&abs(t.lateral(p))<t.width*.5f+.09f)continue;
   return true;
  }
  return false;
 }
 float penalty(vec3 q)const{
  auto eye=q+Y*1.66f;
  float cost=0;
  auto lintel=t.p+t.n*.405f+Y*2.85f;
  for(float side:{-.47f,0.f,.47f})
   if(crosses(eye,lintel+t.r*side*t.width))cost+=side==0?57.f:22.f;
  if(crosses(eye,t.p+t.n*.34f+Y*1.68f))cost+=61;
  return cost;
 }
};
