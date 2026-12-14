#pragma once
#include "ferry_arcade.hpp"

// The Cultural Centre's survey has the complete saddle roof and 41 wall
// sections, but just a few texels of pink for the entire outside wall.
// Follow the two surveyed eaves of each section, retaining their slopes.
namespace landmark_detail {
inline void culturalWall(Mesh&m,vec3 a,vec3 b,vec3 n,int level,bool close){
 vec3 r=unit(horiz(b-a));
 if(dot(out(r),n)<0){std::swap(a,b);r=-r;}
 float span=dist(a,b);
 int bays=max(1,int(round(span/5.6f)));
 bool front=n.z>.15f||n.x<-.8f;
 int sections=level&&front?bays*4:bays;
 constexpr float sill=12.4f,grade=4.2f;
 Paint wall(0xead1c1,close?MOSAIC:PLAIN);
 // Uplight fades towards the top edge. A short tile repeat gives a real
 // grout line on foot. At distance, use its area-averaged colour.
 u32 start=m.v.size();
 for(int i=0;i<=sections;i++){
  float t=float(i)/sections;
  vec3 p=mix(a,b,t);
  float fall=level&&front?sq(cos(float(i)*PI*.125f)):.55f;
  wall.e=front?.32f+fall*.34f:.09f;
  m.vertex(at(p,sill),n,{span*t*.16f,sill*.16f},wall);
  wall.e=front?.055f+.051f*fall:.04f;
  m.vertex(p,n,{span*t*.16f,p.y*.16f},wall);
  if(i){
   u32 j=start+2*i;
   m.idx.insert(m.idx.end(),{j-2,j,j+1,j-2,j+1,j-1});
  }
 }
 if(!front){
  m.quad(at(a,grade),at(b,grade),at(b,sill),at(a,sill),wall,{0,0},{span*.16f,1.3f});
  return;
 }
 // Glazed lobby behind the triangular piers and a raking tiled apron.
 auto low=at(a,grade),high=at(b,grade);
 m.quad(low,high,at(high,sill),at(low,sill),{0x453c31,GLASS,.25f});
 // The bronze-glazed slot at the bottom of the saddle divides the halls.
 if(min(a.x,b.x)>568.9f&&max(a.x,b.x)<573.6f){
  auto p=(a+b)*.5f+n*.125f;
  m.rect(at(p,19.94f),r*3.23f,Y*15.3f,{0x3e3736,GLASS,.15f});
  for(float x:{-1.6f,0.f,1.6f})m.rect(at(p,19.94f)+n*.06f+r*x,r*.13f,Y*15.3f,{0xa8865d,METAL,.32f});
  for(int j=0;j<7;j++)m.rect(at(p,12.6f+j*2.15f)+n*.05f,r*3.23f,Y*.085f,{0xb98d5c,METAL,.45f});
 }
 if(!level)return;
 auto ledge=[&](vec3 p){return at(p,8.5f)+n*1.12f;};
 m.quad(ledge(a),ledge(b),at(b,sill),at(a,sill),{0xb19582,close?MOSAIC:PLAIN,.08f},{0,0},{span*.16f,.67f});
 m.quad(at(a,sill)+n*.06f,at(b,sill)+n*.06f,at(b,sill+.12f)+n*.06f,at(a,sill+.12f)+n*.06f,0x80695d);
 for(int j=0;j<bays;j++){
  auto l=mix(low,high,float(j)/bays),h=mix(low,high,float(j+1)/bays);
  auto c=(l+h)*.5f;
  m.tri(mix(l,c,.27f)+n*.18f,mix(h,c,.27f)+n*.18f,ledge(c),{0xdcbba1,PLAIN,.11f});
  auto pier=mix(h,c,.27f)+n*.18f;
  m.tri(pier,pier-n*1.1f,ledge(c),0x926f5c);
  if(close){
   m.rect(l+n*.053f+Y*2.1f,r*.93f,Y*3.91f,{0x715036,GLASS,.42f});
   for(float h:{1.12f,3.8f})m.rect(c+n*.09f+Y*h,r*dist(c,l)*2.f,Y*.072f,{0xa09983,METAL});
  }
  m.quad(ledge(l),ledge(h),at(h,8.5f),at(l,8.5f),0x554539);
  m.rect(at(c+n*1.11f,8.45f),r*dist(l,h)*.81f,Y*.085f,{0xffd597,PLAIN,.92f});
  m.rect(l+n*.083f+Y*2.08f,r*.144f,Y*4.16f,{0xffd69a,PLAIN,.72f});
 }
}

// The two reflecting pools lie in a paved square. A generalised park
// polygon beneath them shares their surface height in the district data.
inline void palm(Mesh&m,vec3 p,u32 id,bool close){
 RNG rng(id);
 vec3 foot=db.floorPoint(p,.031f);
 auto crown=foot+Y*rng.range(6.7f,9.3f)+vec3(rng.range(-.47f,.47f),0,rng.range(-.47f,.47f));
 auto axis=unit(crown-foot);
 m.tube(foot,crown,.222f,.147f,{0x988571,CONCRETE},close?8:4,false);
 if(close){
  m.circle(foot+Y*.05f,X*.81f,-Z*.81f,{0x55504b,METAL},12);
  m.tube(foot,mix(foot,crown,.06f),.311f,.218f,0x736658,8,false);
  for(int i=1;i<18;i++){
   auto b=mix(foot,crown,i/20.f);
   float w=mix(.241f,.164f,i/20.f);
   m.tube(b,b+axis*.066f,w,w-.006f,0x796451,8,false);
  }
  m.tube(crown-axis*1.02f,crown+axis*.08f,.165f,.222f,0x6d763c,8,false);
 }
 // Outer fronds droop below the crown. Each rib carries swept, tapered
 // leaflets that leave daylight between adjacent leaves at street level.
 int count=close?19:10;
 for(int k=0;k<count;k++){
  float angle=k*2.4f+rng.range(-.18f,.18f),h=float(k)/count;
  auto r=vec3(cos(angle),0,sin(angle)),n=out(r);
  float span=(1-h*h*.61f)*rng.range(2.62f,3.47f),rise=h*3.9f-1.88f;
  float curl=rng.range(-.39f,.39f);
  auto leaf=[&](float t){return crown+r*(t*span)+Y*(t*(rise+(1-t)*4.41f))+n*(t*t*curl);};
  auto pigment=mix(rgb(0x355633),rgb(0x7d9842),h)*rng.range(.75f,1.13f);
  if(!close){
   auto p=leaf(.56f);
   m.tri(crown,p-n*.41f,p+n*.41f,pigment);
   m.tri(p+n*.41f,p-n*.41f,leaf(1),pigment);
   continue;
  }
  for(int i=0;i<4;i++){
   auto a=leaf(i*.25f),b=leaf(i*.25f+.25f);
   m.quad(a-n*.025f,a+n*.025f,b+n*.025f,b-n*.025f,{pigment*1.29f});
  }
  for(int i=0;i<17;i++){
   float t=i*.053f+.061f,w=(.098f+.402f*sin(t*PI))*(.91f+.1f*cos(angle+i*3.71f));
   for(float s:{-1.f,1.f}){
    auto side=leaf(t+.106f)+n*(w*s)-Y*(w*(.76f+.17f*s));
    m.tri(leaf(t-.008f),leaf(t+.069f),side,{pigment*(s>0?1.07f:.9f)});
   }
  }
 }
}

inline void basin(Mesh&m,vec3 a,vec3 b,vec3 c,vec3 d,u32 id,bool close){
 constexpr float water=4.46f,kerb=4.59f;
 m.quad(at(d,water),at(c,water),at(b,water),at(a,water),{0x2d6872,SEA});
 int side=0;
 for(auto edge:{pair{a,b},pair{b,c},pair{c,d},pair{d,a}}){
  vec3 u=edge.first,v=edge.second,t=unit(v-u);
  float w=dist(u,v);
  m.box(at((u+v)*.5f,kerb-.38f),t,w+.31f,.71f,.31f,{0x917d70,SLAB});
  m.box(at((u+v)*.5f,kerb),t,w+.39f,.075f,.402f,{0xe8cdb5,STONE});
  if(w>12){
   for(int i=0;i<4;i++){
    auto p=mix(u,v,(i+.5f)*.25f)-out(t)*2.38f;
    palm(m,p,id+side*7+i,close);
   }
   if(close)for(int i=0;i<12;i++){
    auto p=mix(u,v,(i+.5f)/12.f);
    m.rect(at(p+out(t)*.172f,4.51f),t*.24f,Y*.06f,{0xffda9b,PLAIN,1.43f});
   }
  }
  side++;
 }
}

inline void promenade(Mesh&m,int level,bool close){
 // The quay follows way 1118061040. The coping also closes the gap where
 // the last land sample slopes to zero over the 5 m terrain lattice.
 constexpr vec3 coast[]={{492.52f,0,2825.01f},{493.87f,0,2829.8f},{507.98f,0,2879.82f},
   {509.11f,0,2883.81f},{515.3f,0,2888.8f},{521.37f,0,2888.33f},{626.89f,0,2879.74f},
   {645.03f,0,2878.26f},{654.48f,0,2877.44f},{663.83f,0,2867.08f}};
 constexpr float deck=4.53f;
 auto joint=[&](size_t i){
  vec3 p=coast[i];
  auto left=out(unit(i?p-coast[i-1]:coast[1]-p));
  auto right=out(unit(i+1<std::size(coast)?coast[i+1]-p:p-coast[i-1]));
  return (left+right)/(1.f+dot(left,right));
 };
 auto a=at(coast[0],deck);
 for(size_t i=1;i<std::size(coast);i++){
  auto b=at(coast[i],deck),r=unit(b-a);
  float len=dist(a,b);
  auto u=joint(i-1),v=joint(i);
  // A battered granite toe conceals the sawteeth of the last DTM
  // triangles on the seaward side. Miter joins keep the bends watertight.
  auto t=at(a+u*6.24f,-.87f),q=at(b+v*6.24f,-.87f);
  auto l=at(a+u*.44f,4.04f),h=at(b+v*.44f,4.04f);
  m.quad(t,q,h,l,{0x51534f,ROCK},{0,0},{len*.31f,2.38f});
  m.quad(l,h,b,a,{0x92887c,CONCRETE},{0,0},{len*.22f,.13f});
  m.quad(a,b,b-v*5.f,a-u*5.f,{0xb7ada2,SLAB},{0,0},{len*.22f,1.1f});
  m.quad(a-Y*.36f+u*.11f,b-Y*.36f+v*.11f,b+v*.11f,a+u*.11f,{0xe1d0b6,SLAB});
  if(level){
   auto postA=a-u*.28f,postB=b-v*.28f;
   for(float height:{.41f,.77f,1.04f})m.bar(postA+Y*height,postB+Y*height,.052f,.066f,{0x989893,METAL});
   int count=max(1,int(round(len/2.82f)));
   for(int k=0;k<count;k++){
    auto p=mix(postA,postB,float(k)/count);
    m.box(p+Y*.5f,r,.11f,1.07f,.145f,{0x566162,METAL});
   }
  }
  a=b;
 }
 if(!level)return;
 // Match the exact diagonal and height of each underlying DTM cell.
 // The tile courses run parallel to the long sides of the basins.
 for(int x=495;x<650;x+=5)for(int z=2775;z<2885;z+=5){
  if(x>610&&z<2855)continue;
  if(z<2775+(x-510)*.32f&&x<578)continue;
  if(z<2800+(x-578)*1.51f&&x>=578&&x<610)continue;
  if(x<492.3f+.282f*(z-2825)||z+5>2888.94f-.081f*(x-515))continue;
  auto p=vec3(x,0,z);u32 start=m.v.size();
  for(auto q:{p,p+Z*5.f,p+X*5.f,p+(X+Z)*5.f}){
   auto uv=vec2(dot(q,vec3(.756f,0,.654f)),dot(q,vec3(-.654f,0,.756f)));
   m.vertex(db.floorPoint(q,.061f),Y,uv*vec2(.258f,.461f),{0xcabaaf,STONE});
  }
  m.idx.insert(m.idx.end(),{start,start+1,start+2,start+2,start+1,start+3});
 }
 basin(m,{521.75f,0,2817.55f},{542.79f,0,2835.79f},{538.23f,0,2841.03f},{517.13f,0,2822.84f},184574179,close);
 basin(m,{548.27f,0,2840.51f},{569.63f,0,2858.85f},{565.02f,0,2864.14f},{543.7f,0,2845.76f},184574177,close);
}

// Four dial centres obtained by barycentric interpolation of the 3DS UVs.
// The photographic hands remain in the reduced mesh. Nearby, draw a new
// enamel face and hands just above each one, keyed to the same scene time
// as the Central Plaza light clock.
inline int sceneMinute(float seconds){
 return (610+int(floor(mod(seconds,43200.f)/60.f)))%720;
}

struct Clock {
 GPU gpu;
 int displayed=-1;
 void release(){gpu.release();displayed=-1;}

 static void face(Mesh&m,vec3 p,vec3 n,int minute,bool lit,bool pier=false){
  vec3 r=rightOf(n);
  auto radial=[&](float t){return Y*cos(t)+r*sin(t);};
  auto line=[&](vec3 a,vec3 b,float depth,float width,Paint c){
   auto half=unit(cross(b-a,n))*(width*.5f);
   auto v=p+n*depth;
   m.quad(v+a-half,v+b-half,v+b+half,v+a+half,c);
  };
  Paint bronze(0x263230,PLAIN,.013f),hand(0x191c1e,PLAIN,.004f);
  Paint face(lit?0xf9daa8:0xa2aba6,PLAIN,lit?1.03f:.07f);
  Paint ivory(0xffffea,PLAIN,lit?2.45f:.34f);
  if(pier){
   face={lit?0xd4e7edu:0xe8e8ddu,PLAIN,lit?.441f:.086f};
   ivory=bronze;
  }
  m.circle(p,r*1.35f,Y*1.35f,bronze,48);
  m.circle(p+n*.013f,r*1.218f,Y*1.218f,face,48);
  if(pier){
   // The rebuilt Central pier has cool, back-lit dials with simple
   // concentric rings. The Tsim Sha Tsui tower retains its fretwork.
   m.circle(p+n*.016f,r*.79f,Y*.79f,bronze,48);
   m.circle(p+n*.018f,r*.764f,Y*.764f,face,48);
  }else m.circle(p+n*.018f,r*.75f,Y*.75f,{lit?0xdaac72u:0x768582u,PLAIN,lit?.8f:.045f},32);
  for(int i=0;i<60;i++){
   vec3 u=radial(i*PI/30.f);
   m.rect(p+n*.019f+u*(pier?1.189f:1.28f),cross(u,n)*(i%5?.033f:.059f),u*.05f,ivory);
  }
  constexpr const char* numerals[]={"XII","I","II","III","IV","V","VI","VII","VIII","IX","X","XI"};
  for(int i=0;i<12;i++){
   vec3 u=radial(i*PI/6.f),across=cross(u,n);
   string digits=numerals[i];
   float offset=-.071f*(digits.size()-1);
   for(auto ch:digits){
    auto q=u*.978f+across*offset;
    auto w=across*.058f,h=u*.193f;
    if(ch=='I')line(q-h,q+h,.023f,.047f,bronze);
    else{
     auto root=ch=='V'?vec3(0):w;
     line(q-h-root,q+h+w,.023f,.044f,bronze);
     line(q-h+root,q+h-w,.023f,.044f,bronze);
    }
    offset+=.142f;
   }
  }
  // The eight-pointed star and the triangular tracery are visible even
  // when the individual numerals are only a few pixels high.
  if(!pier)for(int i=0;i<8;i++){
   auto a=radial(i*PI/4.f)*.744f,b=radial((i+.5f)*PI/4.f)*.489f;
   auto c=radial((i+1)*PI/4.f)*.744f;
   line(a,b,.031f,.042f,ivory);line(b,c,.031f,.042f,ivory);
   line(b,vec3(0),.031f,.03f,ivory);
  }
  for(int j:{0,1}){
   auto d=radial(minute*(j?PI/30.f:PI/360.f));
   auto w=cross(d,n)*(j?.042f:.063f);
   float h=j?1.14f:.824f;
   auto c=p+n*(j?.064f:.051f);
   m.quad(c-d*.173f-w,c-d*.173f+w,c+d*h+w*.43f,c+d*h-w*.43f,hand);
   m.circle(c+n*.003f+d*h*.66f,w*1.52f,d*.108f,hand,10);
  }
  m.circle(p+n*.08f,r*.105f,Y*.105f,hand,14);
 }

 static void build(Mesh&m,int minute,bool lit){
  constexpr vec3 dials[]={{514.526f,25.714f,2815.797f},{509.529f,25.714f,2811.549f},
                           {514.284f,25.714f,2811.168f},{509.796f,25.694f,2816.174f}};
  for(auto p:dials){
   auto n=unit(horiz(p-vec3(512,0,2813.67f)));
   face(m,p+n*.095f,n,minute,lit);
  }
 }
 void draw(Renderer&r,bool pier=false){
  int minute=sceneMinute(r.time);
  bool night=presets[r.weather].day<.55f;
  int key=minute+720*int(night);
  if(displayed!=key){
   Mesh m;
   if(pier){
    auto east=ferry::arcade::axis,south=ferry::arcade::street;
    for(auto n:{-east,east,-south,south})
     face(m,ferry::arcade::point(0,ferry::arcade::dialHeight,0)+n*2.467f,n,minute,night,true);
   }else build(m,minute,night);
   gpu.upload(m);displayed=key;
  }
  r.draw(gpu);
 }
};
} // namespace landmark_detail
