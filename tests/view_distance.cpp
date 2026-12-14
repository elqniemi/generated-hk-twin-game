#include "city.hpp"

namespace {
void require(bool ok,const char*reason){
 if(!ok)throw std::runtime_error(reason);
}

void terrain(vec3 eye,int quality){
 HorizonData m;m.build(eye,quality);
 int extent=sight::outerRing(quality)*20;
 require(m.v.size()<65535,"primitive restart address used");
 int cursor=0;
 for(auto&patch:m.patches){
  require(patch.first==cursor&&patch.end>cursor&&patch.end%6==0,"misordered ground block");
  for(int j=patch.first;j<patch.end;j++){
   auto point=m.v.at(m.idx.at(j)).pos;
   require(clamp(point,patch.lo,patch.hi)==point,"ground block underbounds a triangle");
  }
  cursor=patch.end;
 }
 require(cursor==int(m.idx.size()),"incomplete ground partition");
 int selected=0;
 for(int view=0;view<16;view++){
  Camera camera;camera.eye=eye;camera.dir=forward(view*PI/8.f);camera.update(1.7778f);
  vector<Horizon::Run> submissions;
  int n=Horizon::ranges(m.patches,[&](auto&patch){return camera.intersects(patch.lo,patch.hi);},
     [&](int a,int b){
      require(a<b&&(submissions.empty()||submissions.back().end<a),"overlapping horizon spans");
      submissions.push_back({a,b});selected+=b-a;
     });
  require(n>0&&n<=Horizon::drawLimit,"ground submission budget");
  for(auto&patch:m.patches)if(camera.intersects(patch.lo,patch.hi)){
   require(std::any_of(submissions.begin(),submissions.end(),[&](auto span){
    return span.first<=patch.first&&span.end>=patch.end;
   }),"visible ground was skipped");
  }
 }
 require(selected<16*int(m.idx.size())*.65f,"ground culling ineffective");
 require(!Horizon::ranges(m.patches,[](auto&){return false;},[](int,int){}),"all-hidden terrain was submitted");
 if(quality==3){
  std::cout<<"Ultra horizon "<<m.v.size()<<" vertices, "<<m.idx.size()/3<<" triangles, "
           <<m.v.size()*sizeof(m.v.front())+m.idx.size()*sizeof(u16)<<" bytes, "
           <<selected/(16*3)<<" mean visible triangles over 16 headings\n";
 }
 auto centre=round((eye+vec3(35000,0,28000))/160.f)*160.f-vec3(35000,0,28000);
 double area=0;
 map<Key,float> ring;
 for(size_t i=0;i<m.idx.size();i+=3){
  auto&v=m.v.at(m.idx[i]);
  vec3 p=v.pos,q=m.v.at(m.idx[i+1]).pos,r=m.v.at(m.idx[i+2]).pos;
  float a=cross(q-p,r-p).y*.5f;
  require(a>0&&std::isfinite(p.y),"invalid horizon face");
  area+=a;
  for(vec3 point:{p,q,r}){
   auto [it,inserted]=ring.emplace(Key{int(point.x-centre.x),int(point.z-centre.z)},point.y);
   require(inserted||abs(it->second-point.y)<.001f,"torn coarse ring corner");
  }
 }
 require(area==4.*extent*extent,"overlap or missing ground between horizon rings");
 for(int step=1;step<=8;step*=2){
  int pitch=step*20;
  int edge=step==8?sight::middleRing(quality)*20:(quality==0?24:quality==1?48:64)*pitch;
  for(int s:{-1,1})for(int j=-edge+pitch;j<edge;j+=pitch*2){
   auto edgeHeight=[&](int side,int at){return ring.at(side?Key{s*edge,at}:Key{at,s*edge});};
   for(int side:{0,1}){
    float y=(edgeHeight(side,j-pitch)+edgeHeight(side,j+pitch))*.5f;
    require(abs(y-edgeHeight(side,j))<.001f,"coarse to fine horizon seam");
   }
  }
 }
 require(float(extent-80)>sight::skylineRange(quality),"skyline outside the ground ring");
}

void streetLamps(){
 LampShadows atlas;
 vec3 centre(12756,22,-16178);
 std::array<vec3,6> locations{X*3.f,Z*3.f,X*13.f,-X*5.f,-Z*11.f,Z*54.f};
 auto populate=[&](){
  atlas.reset(centre);
  for(auto p:locations){
   Light lamp{p+centre+Y*6.4f,vec3(2),15.5f,vec2(1,0),true};
   atlas.select(lamp);atlas.select(lamp);
  }
  require(atlas.count==4,"lamp shadow budget");
 };
 populate();
 auto expected=atlas.lamps;
 std::reverse(locations.begin(),locations.end());populate();
 auto projection=LampShadows::projection();
 for(int i=0;i<atlas.count;i++){
  auto &lamp=atlas.lamps[i];
  require(expected[i].p==lamp.p&&atlas.find(lamp.p)==i,"lamp order changed across tile traversal");
  require(!atlas.contains(lamp,lamp.p+Y,lamp.p+2.f*Y),"upward lamp shadow");
  require(atlas.contains(lamp,lamp.p-7.f*Y-X,lamp.p-2.f*Y+X),"below lamp caster discarded");
 }
 for(float y:{.39f,2.4f,6.17f,17.92f})for(float x:{-2.27f,.23f,1.86f}){
  vec3 p(x*y,-y,-.538f*y);
  vec4 q=projection*vec4(p,1.f);
  vec3 uvw=vec3(q)*(.5f/q.w)+.5f;
  vec3 address(.5f+p.x/(4.8f*y),.5f-p.z/(4.8f*y),64.f/63.f*(1.f-.375f/y));
  require(distance(uvw,address)<.00001f,"street light projection differs from material lookup");
 }
}

void districts(){
 using namespace skyline_sectors;
 std::set<Key> keys;
 size_t count=0,triangles=0,raw=0,compact=0,children=0,draws=0;
 for(auto&[sector,cells]:skyline.sectors){
  Mesh mesh;
  vec3 origin=midpoint(sector);
  for(auto k:cells){
   auto start=mesh.v.size();
   require(keys.insert(k).second&&parent(k)==sector,"duplicate skyline cell");
   require(dist(center(k)*3.f,origin)<680.f,"unsafe hierarchy bounds");
   for(auto&f:skyline.sky.load(k)){
    for(auto p:f.p)require(all(lessThanEqual(abs(flat(p-center(k)*3.f)),vec2(632.f))),"skyline overhang");
    auto previous=mesh.v.size();Skyline::block(mesh,f,0);
    if(previous<mesh.v.size())count++;
   }
   if(start!=mesh.v.size())children++;
  }
  if(mesh.v.empty())continue;
  draws++;
  for(auto&v:mesh.v){
   Vertex16 code(v,origin);
   vec3 p=vec3(code.position[0],code.position[1],code.position[2])*Vertex16::step+origin;
   require(distance(p,v.pos)<.055f&&v.pos.y>=-80&&v.pos.y<=1080,"packed sector position or extent");
   require(code.normal==v.normal&&code.colour==v.color&&code.light==v.emit,"packed sector finish");
   if(v.emit!=0)require(v.uv==vec2(code.grid[0],code.grid[1]),"window address lost");
  }
  triangles+=mesh.idx.size()/3;
  raw+=mesh.v.size()*sizeof(Vertex)+mesh.idx.size()*sizeof(u32);
  compact+=mesh.v.size()*sizeof(Vertex16)+mesh.idx.size()*(mesh.v.size()>65535?sizeof(u32):sizeof(u16));
 }
 std::cout<<count<<" towers, "<<triangles<<" triangles, "<<children<<" active cells in "<<draws
          <<" sectors, "<<raw<<" -> "<<compact<<" static buffer bytes\n";
 require(keys.size()==skyline.sky.index.size()&&count>8000,"incomplete skyline");
 require(compact*100<raw*62&&draws*2<children,"skyline batching budget");
}
}
int main(){
 db.init();skyline.init();
 for(int q=0;q<4;q++){
  terrain({-1422,396,5318},q);terrain({3401,147,4146},q);
  Camera c;c.nearPlane=q==2?.045f:.075f;c.update(1.7f);
  vec3 p=-Z*sight::skylineRange(q);
  require(c.intersects(p-vec3(3),p+vec3(3)),"camera rejects visible far skyline");
 }
 Landmark model;model.lo=vec3(0);model.hi=vec3(22,112,22);model.layer=69;
 require(model.detail({-480,23,17},3)==pair<int,bool>(1,false),"Ultra landmark range");
 require(model.detail({-480,23,17},2)==pair<int,bool>(0,false),"High landmark range");
 require(model.detail({-55,23,17},2)==pair<int,bool>(1,true),"close survey model");
 streetLamps();
 districts();
}
