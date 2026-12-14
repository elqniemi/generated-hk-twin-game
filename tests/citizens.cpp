#include "../src/citizens.hpp"
#include "../src/rail.hpp"
#include <chrono>

// No GL context. Also exercises the exact Vertex format used by streaming.
namespace {
void require(bool ok,const char*what){
 if(!ok)throw std::runtime_error(what);
}
bool same(const Mesh&a,const Mesh&b){
 if(a.v.size()!=b.v.size()||a.idx!=b.idx||a.transparent!=b.transparent)return false;
 for(size_t i=0;i<a.v.size();i++){
  auto&u=a.v[i];auto&v=b.v[i];
  if(u.pos!=v.pos||u.normal!=v.normal||u.color!=v.color||u.uv!=v.uv||u.emit!=v.emit)return false;
 }
 return true;
}
void valid(const Mesh&m){
 require(!m.idx.empty()&&m.idx.size()%3==0,"empty or incomplete body");
 for(auto v:m.v){
  require(std::isfinite(len2(v.pos)),"non-finite pose");
  require(abs(length(vec3(unpackSnorm4x8(v.normal)))-1.f)<.018f,"bad normal");
  auto material=v.color>>24;
  if(material==SHADOW)continue;
  require(material>=Cycle::Cloth&&material<=Cycle::Cornea,"unbound material");
  require(v.emit<0&&std::isfinite(v.emit)&&std::isfinite(dot(v.uv,v.uv)),"invalid bind space");
 }
 for(auto i:m.idx)require(i<m.v.size(),"triangle range");
 for(size_t i=0;i<m.idx.size();i+=3){
  auto material=m.v[m.idx[i]].color>>24;
  for(size_t j=1;j<=2;j++)require(m.v[m.idx[i+j]].color>>24==material,"mixed triangle finish");
 }
 for(auto i:m.transparent)require(i<m.v.size(),"contact range");
}
void motion(const Crowd&crowd){
 Mesh m;
 for(int k=0;k<2;k++){
  auto&rig=crowd.people[k];
  require(rig.frames>=24,"walk undersampled");
  for(int clip=0;clip<Cycle::Clips;clip++){
   size_t vertices=10000;
   for(int lod=0;lod<3;lod++){
    vector<vec3> last;
    float greatest=0;
    for(int f=0;f<=32;f++){
     m.clear();
     rig.draw(m,vec3(0),mat3(1),float(f)/32,34+k,k,lod,Cycle::Clip(clip));
     if(!f){
      valid(m);
      require(m.v.size()<vertices,"LOD did not reduce geometry");
      vertices=m.v.size();
      if(lod==2)require(vertices<1150,"distant mesh too dense");
     }
     require(m.v.size()==vertices,"animation changed topology");
     float bottom=10,top=-10,gripDistance=10;
     for(size_t i=0;i<m.v.size();i++){
      vec3 p=m.v[i].pos;
      bottom=min(bottom,p.y);top=max(top,p.y);
      if(clip>=Cycle::Grip&&p.y>1.003f&&p.y<1.42f)
       gripDistance=min(gripDistance,dist(p,{-.247f,0,.40573f}));
      if(f){
       greatest=max(greatest,distance(last[i],p));
       last[i]=p;
      }else last.push_back(p);
     }
     bool seated=clip>=Cycle::Seat&&clip<=Cycle::Hold;
     require(bottom>-.006f&&bottom<(seated?.024f:.014f),"feet off floor");
     require(top>(seated?1.19f:1.45f)&&top<(seated?1.56f:2.35f),"adult stature");
     if(clip==Cycle::Rain)require(top>1.88f,"missing canopy");
     if(clip>=Cycle::Grip)require(gripDistance<.038f,"hand lost contact with pole");
    }
    if(clip<Cycle::Idle)require(greatest>.064f&&greatest<.17f,"walk frozen or discontinuous");
    else require(greatest>.003f&&greatest<.056f,"idle frozen or discontinuous");
   }
  }
  // Ankle travel in the flat portion of stance should cancel the caller's
  // 1.30 m stride. Test the roll-free interval on each side.
  for(int foot:{11,18}){
   auto&clip=rig.motion[Cycle::Walk];
   int a=foot==11?4:20,b=a+7;
   float delta=clip[b][foot][3].z-clip[a][foot][3].z;
   require(abs(delta+1.30f*float(b-a)/clip.size())<.002f,"planted foot slides");
   const auto&body=rig.mesh[0][Cycle::Body].samples;
   size_t toe=0;
   while(toe<body.size()&&(body[toe].a!=foot||body[toe].w>0||body[toe].p.y>.025f))toe++;
   require(toe<body.size(),"rig missing sole");
   for(u32 id=0;id<8;id++){
    auto position=[&](int f){
     m.clear();
     float t=float(f)/clip.size();
     rig.draw(m,1.30f*t*Z,mat3(1),t,id,k,0,Cycle::Walk);
     return m.v[toe].pos;
    };
    vec3 atStart=position(a);
    require(distance(atStart,position(b))<.002f,"body scaling moved planted shoe");
   }
  }
 }
}
void footing(const Crowd&crowd){
 Mesh m;
 int probes=0;
 anatomy::Ground slope=[&](vec3 p){++probes;return p.z*.193f-p.x*.076f;};
 for(int k:{0,1})for(int lod:{0,1}){
  auto&rig=crowd.people[k];
  auto&body=rig.mesh[lod][Cycle::Body].samples;
  for(int foot:{11,18}){
   size_t toe=0;
   while(toe<body.size()&&(body[toe].a!=foot||body[toe].w>0||body[toe].p.y>.031f))toe++;
   require(toe<body.size(),"no rendered shoe contact");
   vec3 planted{};
   for(int f=4;f<=11;f++){
    float t=(f+(foot==11?0:16))/32.f;
    auto p=1.30f*t*Z;
    p.y=slope(p)+.013f;
    m.clear();probes=0;
    rig.draw(m,p,mat3(1),t,347+k,k,lod,Cycle::Walk,0,false,nullptr,0,&slope);
    require(probes==8,"pavement sample budget");
    valid(m);
    float gap=1e6f;
    for(size_t j=0;j<body.size();j++)if(body[j].a==foot&&body[j].w==0){
     vec3 shoe=m.v[j].pos;
     gap=min(gap,shoe.y-slope(shoe));
    }
    require(gap>-.01f&&gap<.017f,"planted shoe unsupported on slope");
    if(f==4)planted=m.v[toe].pos;
    else require(distance(m.v[toe].pos,planted)<.004f,"shoe slipping along slope");
   }
  }
  // Tilting the canopy must preserve its relation to the closed hand.
  for(auto pose:rig.motion[Cycle::Rain]){
   auto wrist=anatomy::arm(k,1.f).tip;
   auto gap=[&](){return distance(pose[20][3],pose[7]*vec4(wrist,1));};
   float original=gap();
   anatomy::shelter(pose,k,.37f,413);
   require(abs(gap()-original)<.0002f,"umbrella separated from hand");
  }
  anatomy::Ground curb=[](vec3 p){return p.z>.44f?.145f:0.f;};
  for(int i=0;i<32;i++){
   vec3 p=Z*(1.3f*i/32.f);p.y=curb(p)+.013f;
   m.clear();
   rig.draw(m,p,mat3(1),i/32.f,319+k,k,lod,Cycle::Rain,0,false,nullptr,0,&curb);
   valid(m);
   for(auto&v:m.v)require(v.pos.y>-.025f&&v.pos.y<2.66f,"bad step height");
  }
 }
 probes=0;m.clear();
 crowd.walker(m,{},Z,17.1f,.1f,98345,true,&slope);
 require(!probes,"offscreen ground sampling");
}
void wardrobe(const Crowd&crowd){
 std::set<int> cuts;
 for(int k:{0,1})for(int lod:{0,1,2}){
  auto&rig=crowd.people[k];
  for(u32 id=31;id<47;id++){
   auto anchor=vec3(3.2f,1.3f,-11.4f);
   auto outfit=[&](float t,float amount){
    Mesh m;
    int calls=0;
    anatomy::CanopySpace target=[&](vec3 wearer,vec3 rim,float width){
     ++calls;
     require(wearer==anchor&&rim.y>anchor.y+1.5f&&width>.48f&&width<.65f,"canopy reference frame");
     return amount;
    };
    rig.draw(m,anchor,mat3(1),t,id,k,lod,Cycle::Rain,0,false,nullptr,0,nullptr,1.f,&target);
    require(calls==1,"unused or repeated canopy query");
    valid(m);
    return m;
   };
   auto open=outfit(.15f,1.f),turn=outfit(.57f,1.f),closed=outfit(.15f,0.f);
   auto&body=rig.mesh[lod][Cycle::Body].samples;
   require(open.idx==closed.idx&&open.v.size()==closed.v.size()&&turn.v.size()==open.v.size(),"outfit topology");
   for(size_t i=0;i<open.v.size();i++){
    auto&a=open.v[i];auto&b=turn.v[i];auto&c=closed.v[i];
    require(a.uv==b.uv&&a.emit==b.emit&&a.color==b.color,"moving garment texture");
    int key=int(floor(-a.emit*.5f));
    cuts.insert(key%16);
    if(i<body.size()){
     auto&v=body[i];
     require(vec2(v.p)==a.uv&&abs(v.p.z-(a.emit+float(key*2+1)))<.00001f,"bind coordinate loss");
     require(a.pos==c.pos,"closure changed wearer");
    }
   }
   auto&cloth=rig.mesh[lod][Cycle::Umbrella].samples;
   auto start=open.v.size()-cloth.size();
   // Interpolate the centres of the two grip rings. The shaft may
   // rotate in the hand, but the centre of the palm must not move.
   auto wrist=[&](const Mesh&m){
    vec3 lo(0),hi(0);
    int left=0,right=0;
    for(size_t j=0;j<cloth.size();j++){
     float y=cloth[j].p.y;
     if(abs(y+.091f)<.001f){lo+=m.v[start+j].pos;left++;}
     if(abs(y-.078f)<.001f){hi+=m.v[start+j].pos;right++;}
    }
    require(left>1&&right>1,"umbrella handle missing");
    return mix(lo/float(left),hi/float(right),.091f/.169f);
   };
   require(distance(wrist(open),wrist(closed))<.0003f,"umbrella pivot left the handle");
   vec3 face(0);
   int samples=0;
   for(size_t j=0;j<body.size();j++)if(body[j].slot==Cycle::Skin&&body[j].a==4){
    face+=closed.v[j].pos;samples++;
   }
   require(samples>0,"head missing");
   face/=float(samples);
   float width=0,fold=0;
   for(size_t i=start;i<open.v.size();i++){
    auto&a=open.v[i];auto&c=closed.v[i];
    if((a.color>>24)!=Cycle::Canopy)continue;
    require(distance(face,c.pos)>.139f,"folded cloth struck the carrier's face");
    for(size_t j=start;j<i;j++){
     if((open.v[j].color>>24)!=Cycle::Canopy)continue;
     width=max(width,dist(a.pos,open.v[j].pos));
     fold=max(fold,dist(c.pos,closed.v[j].pos));
    }
   }
   require(width>.959f&&fold<.287f,"canopy closing envelope");
  }
 }
 require(cuts.size()>=10,"missing garment variants");
}
void identities(Crowd&crowd){
 Mesh a,b;
 auto walk=[&](Mesh&m,float t){m.clear();crowd.walker(m,{9,1,7},-Z,2,t,12345,false);};
 walk(a,.125f);walk(b,.625f);require(same(a,b),"stride seam");
 walk(b,.192f);require(!same(a,b),"no movement");
 u32 old=seed;
 seed^=17291;walk(b,.125f);require(!same(a,b),"seed ignored");
 seed=old;crowd.load();walk(b,.125f);require(same(a,b),"reload changed mesh");
 std::set<u32> shirts,hair,bags;
 std::set<int> cuts;
 int wet=0,pack=0,glasses=0,shortSleeves=0;
 for(u32 id=0;id<96;id++){
  Cycle::Look look(id,id%2);
  shirts.insert(Paint(look.color[Cycle::Top]).pack());
  hair.insert(Paint(look.color[Cycle::Hair]).pack());cuts.insert(look.hair);
  bags.insert(Paint(look.color[Cycle::Bag]).pack());
  pack+=look.pack;glasses+=look.glasses;shortSleeves+=look.shortSleeves;
  a.clear();b.clear();
  crowd.walker(a,vec3(0),X,2,.125f,id,true);
  crowd.walker(b,vec3(0),X,2,.125f,id,false);
  wet+=!same(a,b);
 }
 require(cuts.size()==5,"hair styles missing");
 require(shirts.size()>=12&&hair.size()>=6&&bags.size()>=4,"palette collapsed");
 require(wet>30&&wet<95&&pack>8&&glasses>8&&shortSleeves>8,"props or clothing missing");
}
Camera camera(vec3 eye,vec3 facing){
 Camera c;c.eye=eye;c.dir=facing;c.update(1.6f);return c;
}
void trains(const Crowd&crowd){
 Mesh a,b;
 mat4 frame(1);
 int visible=0;
 for(int i=0;i<64;i++){
  float side=i%2?1.f:-1.f;
  bool seated=i%4<2;
  float bay=4.32f*((i/4)%4-1.5f);
  Camera c=camera({side*(seated?1.169f:.61f),seated?1.202f:1.64f,bay},seated?-X*side:-Z);
  a.clear();
  int n=crowd.passengers(a,frame,c,3.f,i,2,7);
  require(n>=0&&n<=7,"passenger cap");
  visible+=n;
  for(auto&v:a.v){
   if((v.color>>24)==SHADOW)continue;
   vec3 p=v.pos;
   require(abs(p.x)>.27f&&abs(p.x)<1.405f,"aisle or side wall intrusion");
   require(abs(p.z-4.32f*round(p.z/4.32f))>.79f,"doorway occupied");
   require(dist(p,c.eye)>.254f,"player overlap");
   require(p.y>.002f&&p.y<1.98f,"carriage floor or handles");
   float pole=4.32f*(floor(p.z/4.32f)+.5f);
   bool hand=p.y>1.003f&&p.y<1.42f;
   require(hand||dist(p,{sign(p.x)*.72f,0,pole})>.035f,"upright overlap");
  }
 }
 require(visible>90,"sparse train");
 // Exercise eye positions along the walkable aisle, including the edges
 // and the narrower space around the poles. Always preserve a clear path.
 for(int i=0;i<60;i++){
  float side=i%2?1.f:-1.f;
  float t=4.32f*(i%15)/15;
  float x=abs(t-2.16f)<.21f?.523f:(i%4<2?.83f:.34f);
  Camera c=camera({x*side,1.64f,t},unit(vec3(side*.74f,0,i%3?-1.f:1.f)));
  a.clear();
  int n=crowd.passengers(a,frame,c,7,i/3,i%3,6,1+i%2);
  require(n<=6,"tier budget");
  for(auto&v:a.v)if((v.color>>24)!=SHADOW)
   require(dist(v.pos,c.eye)>.21f,"passenger encroached on moving player");
 }
 a.clear();
 Camera c=camera({.43f,1.64f,-1.76f},-Z);
 require(!crowd.passengers(a,frame,c,0,9,2,0)&&a.v.empty(),"budget ignored");
 require(!crowd.passengers(a,frame,c,0,9,2,4,0)&&a.v.empty(),"solid coach populated");
 require(!crowd.passengers(a,translate(frame,X*100.f),c,0,9)&&a.v.empty(),"distant coach populated");
 require(crowd.passengers(a,frame,c,4,9)>0,"no visible passengers");
 valid(a);
 crowd.passengers(b,frame,c,4,9);require(same(a,b),"repeated time changed passengers");
 b.clear();crowd.passengers(b,frame,c,5,9);require(!same(a,b),"stationary passengers frozen");
 // The same riders should follow the translated, banked and rotated car.
 mat4 moved=rotate(rotate(translate(frame,{431.f,9.f,-152.f}),.88f,Y),.046f,X);
 auto shifted=camera(vec3(moved*vec4(c.eye,1)),mat3(moved)*c.dir);
 b.clear();crowd.passengers(b,moved,shifted,4,9);
 require(a.idx==b.idx&&a.v.size()==b.v.size(),"car transform changed roster");
 for(size_t i=0;i<b.v.size();i++)
  require(distance(vec3(moved*vec4(a.v[i].pos,1)),b.v[i].pos)<.00025f,"passenger left car frame");
}
int platform(const Crowd&crowd,int stationId,bool sweep){
 Metro station;station.load(stationId,false);
 int total=0;
 for(auto wall:station.walls){
  if(wall->sub!=1)continue;
  vec3 axis=unit(horiz(wall->p[0]-wall->p[1])),inside=out(axis);
  Camera c=camera(wall->p[0]+Y*1.6f+inside*2.7f,-axis);
  vector<vec3> taken;
  Mesh m;
  int count=crowd.platform(m,station,c,2,taken,2);
  require(count<=2&&int(taken.size())==count,"waiting cap");
  if(count&&!sweep){
   valid(m);
   Mesh repeat;
   vector<vec3> other;
   require(crowd.platform(repeat,station,c,2,other,2)==count&&same(m,repeat)&&taken==other,
           "platform changed on redraw");
   vector<vec3> saved=taken;
   crowd.platform(repeat,station,c,2,taken,2);
   for(size_t i=saved.size();i<taken.size();i++)for(vec3 p:saved)
    require(dist(p,taken[i])>=1.f,"waiting slot duplicated");
  }
  for(auto p:taken){
   bool floor=false;
   for(auto f:station.floors)floor|=abs(f->p.front().y-p.y)<.04f&&contains(*f,p);
   require(floor&&dist(p,c.eye)>.94f,"invalid platform location");
  }
  total+=count;
  if(!sweep&&total>=5)break;
 }
 return total;
}
// Optional wider sweep. Exercise real carriage chords, grades and slopes
// using both camera modes and all three quality tiers.
void network(const Crowd&crowd){
 int stations=0,placements=0;
 for(int i=0;i<int(db.stations.size());i++){
  int n=platform(crowd,i,true);
  stations+=n>0;placements+=n;
 }
 Railway rail;rail.load();
 int views=0,riders=0;
 Mesh m;
 for(const auto&svc:rail.services)for(int j=0;j<20;j++){
  float s=mix(svc.stops.front().s,svc.stops.back().s,(j+.51f)/20.f);
  auto frame=coaches::Pose(svc,s).matrix,inv=inverse(frame);
  for(bool seated:{true,false}){
   float side=j%2?1.f:-1.f;
   vec3 eye(side*(seated?1.169f:.43f),seated?1.202f:1.64f,seated?(j%4-1.5f)*4.32f:-1.76f);
   auto c=camera(vec3(frame*vec4(eye,1)),unit(mat3(frame)*(seated?-X*side:-Z)));
   m.clear();views++;
   riders+=crowd.passengers(m,frame,c,j*9.f,svc.id*11+j,j%3,12,2);
   for(auto&v:m.v)if((v.color>>24)!=SHADOW){
    vec3 p=vec3(inv*vec4(v.pos,1));
    require(abs(p.x)>.27f&&abs(p.x)<1.405f&&p.y>.002f&&p.y<1.98f,"carriage bounds");
    require(dist(eye,p)>.24f,"player overlap along route");
    require(abs(p.z-round(p.z/4.32f)*4.32f)>.79f,"door overlap along route");
   }
  }
 }
 require(riders>views&&stations>0,"network empty");
 std::cout<<placements<<" waiting placements at "<<stations<<" stations, "<<riders
          <<" riders in "<<views<<" views across "<<rail.services.size()<<" services\n";
}
void profile(const Crowd&crowd){
 using namespace std::chrono;
 Mesh m;
 auto c=camera({.43f,1.64f,-1.76f},-Z);
 anatomy::Ground slope=[](vec3 p){return .127f*p.x-.082f*p.z;};
 for(int scene=0;scene<4;scene++){
  auto draw=[&](float t){
   m.clear();
   if(scene==2)return crowd.passengers(m,mat4(1),c,t,852);
   int n=scene?24:6;
   for(int i=0;i<n;i++)crowd.walker(m,vec3(0),-Z,scene?i*1.95f+1:2,t,i,!scene,scene==3?&slope:nullptr);
   return n;
  };
  int n=draw(0);
  auto start=steady_clock::now();
  for(int i=0;i<150;i++)draw(i*.033f);
  double ms=duration<double,std::milli>(steady_clock::now()-start).count()/150;
  std::cout<<(scene==3?"slope":scene==2?"car":scene?"street":"rain")<<" "<<n<<" people, "<<m.v.size()
           <<" vertices, "<<m.idx.size()/3<<" opaque triangles, "<<ms<<" ms CPU\n";
 }
}
}
int main(int argc,char**argv){
 try{
  Crowd crowd;crowd.load();
  motion(crowd);footing(crowd);wardrobe(crowd);identities(crowd);trains(crowd);
  db.init();require(platform(crowd,db.ids.at("MOK"),false)>0,"empty MOK platform");
  for(int i=1;i<argc;i++){
   if(string(argv[i])=="--profile")profile(crowd);
   if(string(argv[i])=="--network")network(crowd);
  }
  std::cout<<"Citizen checks passed\n";
 }catch(const std::exception&e){
  std::cerr<<e.what()<<"\n";return 1;
 }
}
