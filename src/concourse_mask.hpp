#pragma once
// Building footprints describe solids. The pedestrian and IMDF layers
// describe voids in those solids, often several storeys above the terrain.
// Rasterize those floor plans in a small, world-locked window. Two height
// intervals per cell cover overlapping platforms and public concourses.
// A mask affects only exterior geometry, never station trim or passengers.
struct ConcourseMask{
 static constexpr int side=384;
 static constexpr float step=.25f;
 struct Span{u8 lo=0,hi=0,lo2=0,hi2=0;};
 vector<Span> map;
 GLuint texture=0;
 vec3 origin=vec3(1e6);
 bool active=false;
 vector<int> last;
 void add(Span&c,int lo,int hi){
  if(!c.hi){c.lo=u8(lo);c.hi=u8(hi);return;}
  if(lo<=c.hi&&hi>=c.lo){c.lo=u8(min(int(c.lo),lo));c.hi=u8(max(int(c.hi),hi));return;}
  if(!c.hi2){c.lo2=u8(lo);c.hi2=u8(hi);return;}
  if(lo<=c.hi2&&hi>=c.lo2){c.lo2=u8(min(int(c.lo2),lo));c.hi2=u8(max(int(c.hi2),hi));return;}
  // Keep the levels closest to the middle of the visible height window.
  auto error=[](int a,int b){return abs(a+b-256);};
  if(error(lo,hi)>=max(error(c.lo,c.hi),error(c.lo2,c.hi2)))return;
  if(error(c.lo,c.hi)>error(c.lo2,c.hi2)){c.lo=u8(lo);c.hi=u8(hi);}
  else{c.lo2=u8(lo);c.hi2=u8(hi);}
 }
 void floor(const Feature&f,const vector<Threshold>&doors){
  float y=f.p[0].y-origin.y;
  if(y<-f.a||y>15.9f)return;
  auto l=vec2(1e7),h=vec2(-1e7);
  for(auto p:f.p){l=min(l,flat(p));h=max(h,flat(p));}
  if(any(lessThan(h,flat(origin)))||any(greaterThan(l,flat(origin)+vec2(side*step))))return;
  int low=clamp(int(glm::round((y+.037f)*16.f)),0,255);
  int high=clamp(int(glm::round((y+f.a-.035f)*16.f)),0,255);
  if(low>=high)return;
  array<vector<float>,side> rows;
  int first=0,begin=side,end=0;
  for(auto stop:f.ends){
   int j=stop-1;
   for(int i=first;i<stop;j=i++){
    auto a=flat(f.p[j]-origin)/step,b=flat(f.p[i]-origin)/step;
    if(a.y>b.y)std::swap(a,b);
    int l=clamp(int(ceil(a.y-.5f)),0,side),h=clamp(int(ceil(b.y-.5f)),0,side);
    if(l>=h)continue;
    begin=min(begin,l);end=max(end,h);
    for(int z=l;z<h;z++)rows[z].push_back(a.x+(b.x-a.x)*((z+.5f-a.y)/(b.y-a.y)));
   }
   first=stop;
  }
  for(int z=begin;z<end;z++){
   auto&row=rows[z];std::sort(row.begin(),row.end());
   for(size_t i=1;i<row.size();i+=2){
    int a=clamp(int(ceil(row[i-1]-.5f)),0,side),b=clamp(int(ceil(row[i]-.5f)),0,side);
    for(int x=a;x<b;x++){
     vec3 p=origin+vec3((x+.5f)*step,y,(z+.5f)*step);
     bool street=false;
     for(auto&t:doors)if(!t.walkway&&abs(t.p.y-p.y)<.58f&&
      t.along(p)>.04f&&t.along(p)<t.front()&&abs(t.lateral(p))<t.foreWidth()){
       street=true;break;
      }
     if(!street){add(map[z*side+x],low,high);active=true;}
    }
   }
  }
 }
 // Survey floor polygons stop at the edge of a stairwell. The outdoor
 // survey often continues straight across that void, especially for an
 // escalator wholly inside a station such as Sai Ying Pun A1. Register
 // the inclined passenger volume independently of the 24 street cuts.
 void flight(const Feature&f){
  if(f.p.size()<2||f.a<=0)return;
  auto a=f.p[0],b=f.p[1];
  if(a.y>b.y)std::swap(a,b);
  if(b.y<origin.y-3.5f||a.y>origin.y+16.25f||b.y-a.y<.34f)return;
  auto delta=flat(b-a);float run=length(delta);
  if(run<.08f)return;
  auto d=delta/run;
  // Half a texel projected along the incline covers the edge of the
  // tread even for a diagonal flight. Keep an overlapping street above
  // the inclined tunnel roof intact.
  float radius=step*.5f*(abs(d.x)+abs(d.y)),half=f.a*.5f+radius+.032f;
  auto start=flat(a-origin),end=flat(b-origin);
  auto low=ivec2(glm::floor((min(start,end)-vec2(half))/step));
  auto high=ivec2(ceil((max(start,end)+vec2(half))/step));
  for(int z=max(low.y,0);z<min(side,high.y);z++)for(int x=max(low.x,0);x<min(side,high.x);x++){
   vec2 p=(vec2(x,z)+.5f)*step-start;
   float at=dot(p,d);
   if(at< -radius||at>run+radius||abs(d.y*p.x-d.x*p.y)>half)continue;
   float y=mix(a.y,b.y,clamp(at/run,0.f,1.f))-origin.y;
   float margin=min(.28f,radius*(b.y-a.y)/run);
   int lo=clamp(int(glm::floor((y-margin-.07f)*16)),0,255);
   int hi=clamp(int(glm::ceil((y+margin+3.19f)*16)),0,255);
   if(hi>lo){add(map[z*side+x],lo,hi);active=true;}
  }
 }
 bool update(vec3 eye,const vector<std::unique_ptr<Metro>>&stations){
  auto o=round(eye/vec3(16,4,16))*vec3(16,4,16)-vec3(48,8,48);
  vector<int> ids;
  for(auto&m:stations)ids.push_back(m->id);
  if(o==origin&&ids==last)return false;
  last=ids;origin=o;active=false;
  if(last.empty())return true;
  map.assign(side*side,{});
  for(auto&m:stations){
   for(auto f:m->floors)floor(*f,m->doorways);
   for(auto f:m->ramps)flight(*f);
  }
  return true;
 }
 void bind(Renderer&r,const vector<std::unique_ptr<Metro>>&stations){
  bool changed=update(r.cam.eye,stations);
  r.world.set("hasStationMask",int(active));
  if(!active)return;
  if(!texture){glGenTextures(1,&texture);changed=true;}
  glActiveTexture(GL_TEXTURE8);glBindTexture(GL_TEXTURE_2D_ARRAY,texture);
  if(changed){
   glTexImage3D(GL_TEXTURE_2D_ARRAY,0,GL_RGBA8,side,side,1,0,GL_RGBA,GL_UNSIGNED_BYTE,map.data());
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
   glTexParameteri(GL_TEXTURE_2D_ARRAY,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
  }
  r.world.set("stationOrigin",origin);
 }
};
