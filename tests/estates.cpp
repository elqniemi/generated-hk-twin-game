#include "estates.hpp"
#include <iostream>

static void check(bool valid,const char*message){
 if(!valid)throw std::runtime_error(message);
}
struct Segment{vec3 a,b;};
static float gap(Segment p,Segment q){
 vec3 d=p.b-p.a,e=q.b-q.a;
 float det=cross(d,e).y;
 if(abs(det)>1.e-7f){
  float t=cross(q.a-p.a,e).y/det,s=cross(q.a-p.a,d).y/det;
  if(t>=0&&t<=1&&s>=0&&s<=1)return 0;
 }
 return min(min(dist(p.a,foot(p.a,q.a,q.b)),dist(p.b,foot(p.b,q.a,q.b))),
            min(dist(q.a,foot(q.a,p.a,p.b)),dist(q.b,foot(q.b,p.a,p.b))));
}
static u32 validate(const Mesh&m,u32 h){
 auto inspect=[&](vec3 p){
  check(std::isfinite(p.x+p.y+p.z),"non-finite mesh");
  for(int j=0;j<3;j++){u32 bits;memcpy(&bits,&p[j],4);h=hash32(h^bits);}
 };
 for(auto&v:m.v){
  inspect(v.pos);
  check(std::isfinite(v.uv.x+v.uv.y+v.emit),"invalid material");
  h=hash32(h^v.color^v.normal);
 }
 for(auto&b:m.boxes){
  inspect(b.center);inspect(b.r);inspect(b.u);inspect(b.n);h=hash32(h^b.color);
 }
 for(auto i:m.idx){check(i<m.v.size(),"invalid index");h=hash32(h^i);}
 check(m.idx.size()%3==0,"unfinished triangle");
 return h;
}
static u32 build(Key k,int lod,int quality){
 Mesh m;Groups near;
 estates::draw(m,near,k,lod,quality);
 if(!lod||(!quality&&lod==1))
  check(m.v.empty()&&m.boxes.empty()&&near.parts.empty(),"distant geometry");
 u32 h=validate(m,0);
 for(auto&[part,group]:near.parts)h=validate(group.m,h);
 return h;
}
int main(){
 db.init();
 const Pack&archive=estates::survey();
 map<Key,vector<Segment>> walls;
 vector<Segment> walks,edges;
 unordered_map<u32,vec3> entries;
 array<size_t,10> count{};
 for(auto&[k,dir]:archive.index){
  for(auto&f:archive.load(k)){
   check(f.k==84&&f.sub>=estates::Wall&&f.sub<=estates::Well,"bad estate type");
   ++count[f.sub];
   check(!f.p.empty()&&f.p.size()<=48,"bad extent");
   for(auto p:f.p)check(dist(p,center(k))<176&&std::isfinite(p.x+p.z),"misplaced item");
   if(f.sub==estates::Wall||f.sub==estates::Fence){
    vector<vec3> path{db.floorPoint(f.p.front())};
    for(size_t i=1;i<f.p.size();i++){
     walls[k].push_back({f.p[i-1],f.p[i]});
     estates::followGround(path,path.back(),db.floorPoint(f.p[i]));
    }
    for(size_t i=1;i<path.size();i++){
     auto a=path[i-1],b=path[i];
     int samples=int(ceil(dist(a,b)/.45f));
     for(int j=1;j<samples;j++){
      auto p=mix(a,b,float(j)/samples);
      check(abs(p.y-db.ground(p))<.18f,"wall detached from terrain");
     }
    }
   }else if(f.sub==estates::Gate){
    check(f.p.size()==2&&dist(f.p[0],f.p[1])>=1.31f,"bad opening");
    for(int j=0;j<2;j++)if(!(f.flags&(1024<<j)))walls[k].push_back({f.p[j],f.p[j]});
   }else if(f.sub==estates::Entry){
    check(f.p.size()==3&&entries.emplace(f.id,f.p[2]).second,"duplicate door");
    auto gate=(f.p[0]+f.p[1])*.5f,door=f.p[2],across=(f.p[1]-f.p[0])*.46f;
    walks.push_back({gate,door});
    vec3 side=out(unit(door-gate));
    if(dot(side,across)<0)side=-side;
    auto head=side*min(.79f,length(across));
    vec3 p[]={gate-across,gate+across,door+head,door-head};
    float turn=0;
    for(int j=0;j<4;j++){
     vec3 a=p[j],b=p[(j+1)%4],c=p[(j+2)%4];
     float next=cross(b-a,c-a).y;
     check(abs(next)>.0001f&&turn*next>=0,"folded approach paving");
     edges.push_back({a,b});turn=next;
    }
   }else if(f.sub==estates::Plot){
    check(f.p.size()>=3,"bad yard");
    Mesh fast;
    estates::yard(fast,f,0);
    check(!fast.idx.empty(),"empty yard");
    for(auto&v:fast.v){
     float y=v.pos.y-db.ground(v.pos);
     check(y>.015f&&y<.129f,"yard detached from terrain");
    }
   }
  }
  build(k,2,2);build(k,2,0);build(k,1,1);build(k,0,2);
 }
 size_t matched=0,rendered=0;
 for(auto&[k,dir]:archive.index){
  auto tags=roofs::annotations(k);
  for(auto&f:db.blocks.load(k)){
   auto it=entries.find(f.id);if(it==entries.end())continue;
   roofs::Profile profile(f,tags);
   roofs::Front front(f,profile);
   int i=front.entrance;
   check(profile.house&&i>=0&&size_t(i)<f.p.size(),"unmatched house");
   Architecture style(front.wall);front.style(style);
   Edge e(front.wall,i,style);
   vec3 door=e.center+e.r*(front.reverse?1.f:-1.f)*max(0.f,e.w*.5f-1.13f);
   check(dist(door,it->second)<.022f,"door moved");
   ++matched;
   Mesh house;
   front.lower(house,i,e,style,false);front.lower(house,i,e,style,true);
   validate(house,0);
   if(!house.boxes.empty())++rendered;
  }
 }
 auto least=[&](Segment s){
  float clearance=1e5f;
  auto k=key((s.a+s.b)*.5f);
  for(int x=k.first-1;x<=k.first+1;x++)
   for(int z=k.second-1;z<=k.second+1;z++){
    auto it=walls.find({x,z});if(it==walls.end())continue;
    for(auto line:it->second)clearance=min(clearance,gap(line,s));
   }
  return clearance;
 };
 float minimum=1e5f;
 for(auto s:walks)minimum=min(minimum,least(s));
 check(minimum>.586f,"entrance corridor interrupted");
 for(auto s:edges)check(least(s)>.001f,"paved edge crosses wall or post");
 float footway=1e5f,street=1e5f;
 std::set<Key> context;
 for(auto&[k,list]:walls)for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++)context.insert({k.first+dx,k.second+dz});
 for(auto k:context){
  auto inspect=[&](const Feature&f,float radius,float&result){
   for(size_t i=1;i<f.p.size();i++){
    auto a=horiz(f.p[i-1]),b=horiz(f.p[i]);
    int n=max(1,int(ceil(dist(a,b)/80)));
    for(int j=0;j<n;j++)
     result=min(result,least({mix(a,b,float(j)/n),mix(a,b,float(j+1)/n)})-radius);
   }
  };
  for(auto&f:db.paths.load(k))if((f.sub==1||f.sub==23)&&!(f.flags&8))inspect(f,0,footway);
  for(auto&f:db.streets.load(k))if(f.k==2&&f.sub<=6&&!(f.flags&96))inspect(f,f.a*.5f,street);
 }
 Key sample{-75,-111};
 auto high=build(sample,2,2);
 check(build({-5,-101},2,2)!=0,"missing Hong Lok Yuen");
 check(high&&high==build(sample,2,2),"unstable tile order");
 ++seed;
 check(build(sample,2,2)!=high,"unchanged finish");
 --seed;
 check(build(sample,2,2)==high,"seed reset failed");
 std::cout<<archive.index.size()<<" tiles, "<<count[1]<<" walls, "<<count[2]<<" fences, "
          <<count[3]<<" gates, "<<count[4]<<" plots, "<<matched<<" approaches, "<<rendered
          <<" doors, "<<count[6]<<" beds, "<<count[7]<<" wells\n"
          <<"Minimum clearance (m): doorway "<<minimum<<", footway "<<footway<<", carriageway "<<street<<std::endl;
 check(count[1]>15000&&count[2]>4000&&count[3]>5000&&count[4]>4600,"missing features");
 check(matched==entries.size()&&matched>3200&&rendered==matched,"door coverage");
 check(footway>.81f&&street>.28f,"public route obstructed");
}
