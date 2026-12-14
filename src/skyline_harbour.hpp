#pragma once

// Short lengths of quay are owned by the adjacent survey part. This keeps
// the apron in view without pinning a mesh for the entire length of Central.
namespace landmark_detail {
struct Harbour {
 static vector<vec3> edge(int layer){
  // Simplified in travel order from OSM 1118341924, 276452994 and 1114868225.
  if(layer==10)return {{997.06f,0,3799.97f},{932.75f,0,3799.98f},{917.55f,0,3791.13f},
   {906.89f,0,3786.74f},{898.56f,0,3784.14f},{888.77f,0,3781.98f},{876.91f,0,3780.31f},
   {864.94f,0,3779.83f},{856.81f,0,3780.05f},{845.96f,0,3780.87f},{833.93f,0,3783.42f},
   {824.21f,0,3786.25f},{813.1f,0,3790.92f},{795.57f,0,3800.86f},{779.66f,0,3813.48f},
   {768.85f,0,3824.74f},{765.16f,0,3833.46f},{767.7f,0,3839.53f},{772.08f,0,3842.41f}};
  if(layer==64)return {{-870.37f,0,3420.17f},{-877.83f,0,3408.02f},{-957.16f,0,3387.19f}};
  if(layer<56||layer>62)return {};
  return ferry::pier::edge(layer);
 }
 static vec3 edgeNormal(const vector<vec3>&coast,size_t i){
  auto p=coast[i];
  auto a=out(unit(i?p-coast[i-1]:coast[1]-p));
  auto b=out(unit(i+1<coast.size()?coast[i+1]-p:p-coast[i-1]));
  return (a+b)/max(.84f,1.f+dot(a,b));
 }
 static void quay(Mesh&m,int layer,bool close){
  auto coast=edge(layer);if(coast.empty())return;
  if(layer==61){
   using namespace ferry::pier;
   ferry::pier::promenade().draw(m);
   auto d=unit(coast[0]-coast[1]),n=out(d);
   auto a=at(coast[1]+d*stairLeft,quayHeight),b=at(coast[1]+d*stairRight,quayHeight);
   auto c=b-n*stairDepth,f=a-n*stairDepth;
   m.quad(a,b,c,f,{0xbab5a8,STONE},{0,0},{2.13f,.68f});
   auto wall=[&](vec3 p,vec3 q){
    m.quad(at(p,.58f),at(q,.58f),q,p,{0x817e78,CONCRETE},{0,0},{dist(p,q)*.34f,1.3f});
   };
   wall(a,f);wall(f,c);wall(c,b);
  }
  if(layer==61||layer==62){
   using namespace ferry::pier;
   for(auto&landing:landings)if((landing.x<0)==(layer==61)){
    float l=landing.x-landing.half,r=landing.x+landing.half;
    auto corner=[&](float x,float z){return ferry::arcade::point(x,quayHeight,z);};
    auto a=corner(l,landing.shore(l)),b=corner(r,landing.shore(r));
    auto c=corner(r,landing.front),d=corner(l,landing.front);
    m.quad(a,b,c,d,{0xbab5a8,STONE},{0,0},{.62f*landing.half,dist(a,d)*.31f});
    auto wall=[&](vec3 p,vec3 q){
     m.quad(at(p,.54f),at(q,.54f),q,p,{0x817e78,CONCRETE},{0,0},{dist(p,q)*.34f,1.3f});
    };
    wall(a,d);wall(d,c);wall(c,b);
   }
  }
  float y=layer==10?4.65f:ferry::pier::quayHeight;
  auto a=at(coast.front(),y),u=edgeNormal(coast,0);
  for(size_t j=1;j<coast.size();j++){
   auto b=at(coast[j],y),v=edgeNormal(coast,j),r=unit(b-a);
   float w=dist(a,b);
   auto l=at(a+u*.88f,y-.5f),h=at(b+v*.88f,y-.5f);
   auto endA=at(a+u*6.66f,-.87f),endB=at(b+v*6.66f,-.87f);
   m.quad(endA,endB,h,l,{0x595852,ROCK},{0,0},{w*.24f,1.81f});
   m.quad(l,h,b,a,{0x857669,CONCRETE},{0,0},{w*.21f,.14f});
   bool passenger=layer>=59&&layer<=62;
   auto finish=passenger?Paint(0xbab5a8,STONE):Paint(0xb7afa4,SLAB);
   m.quad(a,b,b-v*ferry::pier::quayWidth,a-u*ferry::pier::quayWidth,finish,{0,0},
          passenger?vec2(w*.308f,2.6f):vec2(w*.23f,1.81f));
   auto p=a-u*ferry::pier::quayWidth,q=b-v*ferry::pier::quayWidth;
   // The ferry forecourt rises to the terminal. Its granite ramp joins
   // the surveyed entrance rather than following the DTM down to sea level.
   if(layer==62||layer==61){
    auto highA=a-u*ferry::pier::rampWidth,highB=b-v*ferry::pier::rampWidth;
    auto top=[&](float t){auto h=mix(highA,highB,t);return at(h,ferry::pier::rimHeight(h));};
    int pieces=int(ceil(w/(close?2.54f:6.f)));
    for(int k=0;k<pieces;k++){
     float s=float(k)/pieces,t=float(k+1)/pieces;
     auto topA=top(s),topB=top(t);
     m.quad(mix(p,q,s),mix(p,q,t),topB,topA,{0xb7ada2,STONE},{s*w*.274f,0},{t*w*.274f,3.8f});
     m.quad(topA,topB,at(topB,3.f),at(topA,3.f),{0x81786e,SLAB});
    }
   }
   m.quad(at(q,1),at(p,1),p,q,{0x87827a,CONCRETE},{0,0},{w*.29f,.92f});
   if(close){
    int n=max(1,int(round(w/2.83f)));
    for(int k=0;k<n;k++){
     // Keep the approaches to the ferry landings clear.
     if(layer!=10&&layer!=62&&abs((k+.5f)/n-.5f)<.19f)continue;
     auto c=mix(a-u*.14f,b-v*.14f,(k+.5f)/n);
     if(layer==61||layer==62){
      float x=ferry::arcade::local(c).x;
      bool opening=false;
      for(auto&landing:ferry::pier::landings)
       if(abs(x-landing.x)<landing.half+.5f*w/n)opening=true;
      if(opening)continue;
     }
     for(float d:{.47f,.99f})m.rect(c+Y*d,r*(w/n+.015f),Y*.081f,{0x808982,METAL});
     m.rect(c+Y*.5f-r*(w/n*.5f),r*.12f,Y*1.07f,{0x525351,METAL});
    }
   }
   a=b;u=v;
  }
 }

 // Forever Blooming Bauhinia. The footprint is OSM way 184761786.
 // Cupped petals curve around a fluted stem above the red granite plinth.
 static void flower(Mesh&m,bool close){
  auto p=db.floorPoint({946.41f,0,3843.94f});
  auto r=unit(vec3(.996f,0,-.091f)),n=out(r);
  Paint granite(0x925344,STONE,.086f),edge(0x673429,SLAB,.08f),gold(0xe4a436,METAL,.32f);
  m.box(p-Y*.145f,r,6.6f,.87f,6.6f,edge);
  m.box(p+Y*.36f,r,6.34f,.19f,6.34f,granite);
  for(int j=0;j<4;j++){
   auto d=forward(1.48f+j*.5f*PI),s=out(d);
   auto a=p+d*3.07f+Y*.452f,b=p+d*1.61f+Y*.958f;
   m.quad(a-s*3.07f,a+s*3.07f,b+s*1.61f,b-s*1.61f,granite,{0,0},{1.6f,.45f});
  }
  m.box(p+Y*.978f,r,3.28f,.135f,3.28f,edge);
  m.tube(p+Y*1.01f,p+Y*2.39f,1.147f,1.03f,granite,8);
  m.tube(p+Y*2.39f,p+Y*2.625f,1.02f,.748f,gold,12);
  m.tube(p+Y*2.625f,p+Y*3.38f,.647f,.293f,gold,12);
  int levels=close?12:4,across=close?10:4;
  for(int k=0;k<5;k++){
   auto d=forward(k*PI*.4f+.41f),s=out(d);
   auto surface=[&](float t,float x){
    float curl=sin(PI*t*.695f);
    float h=2.952f+t*(3.039f-.385f*sq(sin(k*1.92f))-.57f*x*x+.072f*sin(x*9.f));
    float w=.119f+.577f*sin(PI*t*.912f)+.037f*t;
    float reach=.29f+curl*1.028f-.295f*x*x+.084f*cos(x*9.4f+t*2.f)+.129f*sin(t*7.f+k);
    return p+Y*h+d*reach+s*(w*x+sin(t*5.f)*.075f);
   };
   u32 j=m.v.size();
   for(int y=0;y<=levels;y++)for(int x=0;x<=across;x++,j++){
    float u=float(y)/levels,v=2.f*x/across-1.f;
    auto dv=surface(u,v+.012f)-surface(u,v-.012f);
    auto du=surface(u+.012f,v)-surface(u-.012f,v);
    auto normal=unit(cross(du,dv));
    auto pigment=mix(rgb(0x80450a),rgb(0xffc34a),.49f+.362f*cos(v*9.f+u*3.f)+.147f*u);
    m.vertex(surface(u,v),normal,{v,u},{pigment,METAL,.31f});
    if(x&&y){
     u32 a=j-across-2;
     m.idx.insert(m.idx.end(),{a,j-1,j,a,j,a+1});
    }
   }
   if(close){
    auto last=surface(0,0);
    for(int i=1;i<=8;i++){
     auto q=surface(i*.125f,0)+d*.018f;
     m.rod(last,q,.036f,{0xffd058,METAL,.49f},5);last=q;
    }
    for(float side:{-1.f,1.f}){
     vec3 tip=p+Y*(5.36f+.25f*sin(float(k)+side))+d*.64f+s*(side*.25f);
     m.rod(p+Y*3.57f,tip,.043f,gold,5);
     m.tube(tip-Y*.125f,tip+Y*.047f,.066f,.031f,gold,5);
    }
   }
  }
  if(!close)return;
  for(int i=0;i<14;i++){
   auto d=forward(2.f*i*PI/14.f);
   auto centre=p+Y*2.52f+d*.87f;
   m.tube(centre-Y*.11f,centre+Y*.11f,.141f,.083f,gold,6);
  }
  for(int i=0;i<4;i++){
   auto a=p+(r+n)*3.94f,b=p+(r-n)*3.94f;
   for(int j=0;j<4;j++){
    auto q=mix(a,b,j*.25f),z=mix(a,b,(j+1)*.25f);
    m.rod(db.floorPoint(q,-.1f),q+Y*.83f,.055f,{0x99978c,METAL},6);
    auto mid=(q+z)*.5f+Y*.53f;
    m.bar(q+Y*.78f,mid,.027f,.027f,0x443c32);
    m.bar(mid,z+Y*.78f,.027f,.027f,0x443c32);
   }
   auto tmp=r;r=-n;n=tmp;
  }
 }
 static void monument(Mesh&m,bool close){
  // OSM node 1952740876. The dark granite shaft is 1.6 m across and
  // marked by bands for six dates, with an illuminated ring for 1997.
  auto p=db.floorPoint({809.79f,0,3823.44f});
  Paint stone(0x484647,STONE,.086f);
  m.block(p+Y*.08f,6.2f,.75f,6.2f,stone);
  m.block(p+Y*.77f,3.74f,.79f,3.74f,stone);
  m.tube(p+Y*1.11f,p+Y*4.75f,1.1f,.86f,stone,4);
  m.tube(p+Y*4.75f,p+Y*19.6f,.86f,.785f,stone,close?12:6);
  m.tube(p+Y*19.6f,p+Y*20.f,.842f,.89f,{0x6a6858,METAL,.19f},10);
  if(close)for(int year:{1842,1860,1898,1982,1984,1990,1997}){
   float t=(year-1842)/206.f,w=mix(.872f,.797f,t),h=4.75f+t*14.85f;
   m.tube(p+Y*h,p+Y*(h+.074f),w,w,{0xbfb5a4,PLAIN,year==1997?1.62f:.09f},12,false);
  }
  for(vec3 q:{vec3(943.75f,0,3828.47f),vec3(946.5f,0,3828.15f),vec3(855.53f,0,3802.89f),
              vec3(852.84f,0,3802.5f),vec3(850.4f,0,3803.05f)}){
   auto foot=db.floorPoint(q,-.15f);
   m.tube(foot,foot+Y*(q.x>900?15.f:12.f),.101f,.044f,{0xb8b8b2,METAL,.09f},5,false);
   if(close){
    m.tube(foot,foot+Y*.51f,.27f,.27f,stone,8);
    auto top=foot+Y*(q.x>900?15.f:12.f);
    m.tube(top,top+Y*.09f,.082f,.045f,{0xe4ac4c,METAL,.24f},6);
    m.bar(foot+X*.161f+Y,top,.017f,.017f,0x897661);
   }
  }
 }
};
} // namespace landmark_detail
