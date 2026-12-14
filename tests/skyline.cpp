#include "skyline.hpp"
#include "distant.hpp"

// Exercise the same unpacking, remapping and geometry paths as the renderer.
// No GL context is required. Run from the repository root.
namespace {
void require(bool ok,const string&what){
 if(!ok)throw std::runtime_error(what);
}
struct Extent {
 vec3 lo{1e6f},hi{-1e6f};
 void include(vec3 p){
  require(all(lessThan(abs(p),vec3(50000))),"non-finite or out-of-range position");
  lo=min(lo,p);hi=max(hi,p);
 }
};
Extent checkMesh(const Mesh&m){
 require(!m.idx.empty()&&m.idx.size()%3==0,"empty or incomplete mesh");
 Extent b;
 for(auto i:m.idx)require(i<m.v.size(),"triangle index");
 for(const auto&v:m.v){
  b.include(v.pos);
  require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y)&&std::isfinite(v.emit),"invalid surface");
  if((v.color>>24)==44)require(all(greaterThanEqual(v.uv,vec2(-1e-5f)))&&
     all(lessThanEqual(v.uv,vec2(1.00001f))),"photo UV outside atlas");
 }
 for(const auto&v:m.boxes){
  auto d=(abs(v.r)+abs(v.u)+abs(v.n))*.5f;
  b.include(v.center+d);b.include(v.center-d);
 }
 return b;
}
size_t triangles(const Mesh&m){return m.idx.size()/3+m.boxes.size()*12;}
bool same(const Mesh&a,const Mesh&b){
 if(a.idx!=b.idx||a.v.size()!=b.v.size()||a.boxes.size()!=b.boxes.size())return false;
 for(size_t i=0;i<a.v.size();i++){
  auto&u=a.v[i];auto&v=b.v[i];
  if(u.pos!=v.pos||u.uv!=v.uv||u.color!=v.color||u.normal!=v.normal||u.emit!=v.emit)return false;
 }
 for(size_t i=0;i<a.boxes.size();i++){
  auto&u=a.boxes[i];auto&v=b.boxes[i];
  if(u.center!=v.center||u.r!=v.r||u.u!=v.u||u.n!=v.n||u.color!=v.color||u.emit!=v.emit)return false;
 }
 return true;
}
// The narrow fittings must still touch the source after simplification.
// Test distance to the interior of a face as well as exposed roof edges.
bool contact(const Mesh&host,vec3 p,float limit){
 for(size_t i=0;i<host.idx.size();i+=3){
  auto a=host.v[host.idx[i]].pos,b=host.v[host.idx[i+1]].pos,c=host.v[host.idx[i+2]].pos;
  auto n=cross(b-a,c-a);
  float area=len2(n);
  if(area<1.e-10f||sq(dot(p-a,n))>area*sq(limit))continue;
  auto edge=[&](vec3 u,vec3 v){
   auto line=v-u;
   return len2(p-u-line*clamp(dot(p-u,line)/len2(line),0.f,1.f))<sq(limit);
  };
  if(edge(a,b)||edge(b,c)||edge(c,a))return true;
  if(dot(cross(b-a,p-a),n)>=0&&dot(cross(c-b,p-b),n)>=0&&dot(cross(a-c,p-c),n)>=0)return true;
 }
 return false;
}
void civic(const Mesh&host,int layer){
 using L=landmark_detail::Lighting;
 Mesh m;L::build(m,layer,1);
 require(L::supported(layer)&&!m.idx.empty()&&m.idx.size()%6==0,"missing architectural lights");
 require(m.boxes.empty()&&m.transparent.empty()&&m.lights.empty()&&m.idx.size()<=480,"civic light budget");
 for(size_t i=0;i<m.idx.size();i+=6){
  auto a=m.v[m.idx[i]].pos,b=m.v[m.idx[i+1]].pos,c=m.v[m.idx[i+2]].pos,d=m.v[m.idx[i+5]].pos;
  require(len2(cross(b-a,d-a))>.0005f,"degenerate accent");
  for(float t:{0.f,.5f,1.f}){
   auto p=mix(a+d,b+c,t)*.5f;
   require(contact(host,p,.116f),"unsupported fitting "+to_string(layer)+" #"+to_string(i/6));
  }
  for(auto p:{a,b,c,d})require(contact(host,p,.286f),"detached edge "+to_string(layer)+" #"+to_string(i/6));
 }
}
void wheel(){
 using W=HarbourWheel;
 require(W::cabins==42,"gondola count");
 for(float t:{0.f,.722f,4.36f})for(int i=0;i<W::cabins;i++){
  auto p=W::pivot(i,t),q=W::pivot(i+1,t);
  require(abs(distance(p,W::hub)-W::radius)<.001f&&
          abs(dot(p-W::hub,out(W::along())))<.001f,"wheel axis");
  require(abs(distance(p,q)-2*W::radius*sin(W::step*.5f))<.001f,"uneven cabin spacing");
  require(distance(p,W::pivot(i,t+2*PI))<.001f,"rotation wrap");
  require(p.y-2.65f>=9.5f,"cabin intersects boarding deck");
 }
 Mesh frame,near,repeat,far;
 W::structure(frame,2,1);W::rotating(near,2,.75f,1);
 W::rotating(repeat,2,.75f,1);W::rotating(far,0,.75f,1);
 checkMesh(frame);checkMesh(near);checkMesh(far);
 require(same(near,repeat),"wheel seek changed mesh");
 require(triangles(far)<300&&triangles(near)<20000,"wheel detail budget");
}

void clockGallery(const Landmark&site){
 using namespace ferry::arcade;
 auto mesh=site.geometry(skyline.models,1,true);
 auto shell=site.geometry(skyline.models,1);
 auto b=checkMesh(mesh);
 require(abs(b.hi.y-mastTop)<.005f&&site.hi.y>=b.hi.y,"clock mast bounds");
 require(site.detail(origin+Y*6.f,1).second&&!site.detail(origin+Y*6.f,0).second,
         "street level gallery selection");
 require(same(mesh,site.geometry(skyline.models,1,true)),"unstable clock gallery");
 auto stock=[](const Mesh&g){
  return std::count_if(g.v.begin(),g.v.end(),[](const Vertex&v){return (v.color>>24)==retail::packageMat;});
 };
 require(!stock(shell)&&stock(mesh)>500,"gallery merchandise detail selection");
 require(!mesh.transparent.empty()&&mesh.transparent.size()%3==0,"missing arch panes");
 int canopy=0;
 for(auto i:mesh.transparent){
  require(i<mesh.v.size(),"invalid glazing index");
  auto&v=mesh.v[i];auto q=local(v.pos);
  if(q.y>11.2f){
   require(v.pos.y>8.85f,"canopy below walking clearance");canopy++;
  }
 }
 require(canopy>60&&mesh.lights.empty(),"street canopy or local light budget");
 require(triangles(mesh)>triangles(shell)&&triangles(mesh)-triangles(shell)<24000,"extra gallery geometry budget");
 Mesh dark,lit,next;
 for(auto n:{-ferry::arcade::axis,ferry::arcade::axis,-street,street}){
  auto p=point(0,dialHeight,0)+n*2.467f;
  for(auto*g:{&lit,&dark,&next})landmark_detail::Clock::face(*g,p,n,g==&next?611:610,g!=&dark,true);
 }
 checkMesh(lit);
 require(!same(lit,dark)&&!same(lit,next),"Central backlit dials or hands");
 std::cout<<"Central gallery "<<triangles(mesh)<<" on foot / "<<triangles(shell)
          <<" nearby triangles, "<<mesh.transparent.size()/3<<" glazing triangles\n";
}

void waterfront(const Landmark&cc){
 using namespace landmark_detail;
 auto walk=cc.geometry(skyline.models,1,true);
 auto low=cc.geometry(skyline.models,1);
 auto bounds=checkMesh(walk);
 require(triangles(walk)>triangles(low)&&triangles(walk)<26000,"promenade detail budget");
 require(all(greaterThanEqual(bounds.lo,cc.lo))&&all(lessThanEqual(bounds.hi,cc.hi)),"promenade bounds");
 int water=0;
 for(const auto&v:walk.v)if((v.color>>24)==SEA){
  require(v.pos.y-db.ground(v.pos)>.09f,"pool overlaps park");
  water++;
 }
 require(water==8,"two reflecting pools");
 require(sceneMinute(0)==610&&sceneMinute(43200)==610&&sceneMinute(300)==615,"scene clock wrap");
 Mesh first,later,repeat,night;
 Clock::build(first,sceneMinute(0),false);
 Clock::build(later,sceneMinute(60),false);
 Clock::build(repeat,sceneMinute(43200),false);
 Clock::build(night,sceneMinute(0),true);
 checkMesh(first);checkMesh(night);
 require(same(first,repeat)&&!same(first,later)&&!same(first,night),"clock hands and backlight");
 Mesh flower,land,detail;
 Harbour::flower(flower,true);Harbour::monument(land,true);
 auto bloom=checkMesh(flower),shaft=checkMesh(land);
 require(abs(bloom.hi.y-db.ground({946.41f,0,3843.94f})-6.f)<.09f,"Bauhinia height");
 require(abs(shaft.hi.y-db.ground({809.79f,0,3823.44f})-20.f)<.03f,"Expo monument height");
 require(triangles(flower)<4500,"close sculpture budget");
 Piers::build(detail,61,true);
 auto pier=checkMesh(detail);
 require(pier.lo.y<4.2f&&pier.hi.y>20.f&&pier.hi.z-pier.lo.z>78,"Star Ferry clearance");
 Mesh small,large;
 Site::media(small,false);Site::media(large,true);
 checkMesh(small);checkMesh(large);
 require(triangles(small)<triangles(large)&&triangles(small)<400,"distant M+ display");
 // Every possible eye in the panorama's cell must retain nearby details.
 for(const auto&entry:skyline.landmarks){
  const auto&s=entry.second;
  vec3 center=round(horiz(s.lo)/80.f)*80.f;
  for(float x:{-160.f,0.f,160.f})for(float z:{-160.f,0.f,160.f}){
   auto tile=center+vec3(x,0,z);
   for(float a:{-40.f,40.f})for(float b:{-40.f,40.f}){
    auto eye=tile+vec3(a,0,b);
    if(dist(eye,clamp(eye,s.lo,s.hi))<113)
     require(Skyline::nearby(s,tile),"close model in depth panorama");
   }
  }
 }
}

// Optional hidden-window exercise of the actual Renderer and Distant API.
// Only submit this component, so the counts exclude streets, terrain and
// traffic. Compare pixels after a fresh and a retained background pass.
void render(int frames){
 require(glfwInit(),"GLFW init");
 glfwWindowHint(GLFW_VISIBLE,0);glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
 glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
 constexpr int w=960,h=600;
 auto*win=glfwCreateWindow(w,h,"Skyline check",nullptr,nullptr);
 require(win!=nullptr,"no GL window");glfwMakeContextCurrent(win);
 glewExperimental=true;require(glewInit()==GLEW_OK,"GLEW init");
 while(glGetError()!=GL_NO_ERROR){}
 Renderer r;r.init();r.temporal.enabled=false;
 Distant distant;
 int refresh=0;
 vector<Light> lights;
 auto frame=[&](bool split){
  r.begin();r.environment(false,lights);
  if(split){
   auto origin=round(horiz(r.cam.eye)/80.f)*80.f;
   skyline.drawNear(r,origin);
   distant.draw(r,origin,[&]{skyline.drawFar(r,origin);refresh++;});
   r.skyPending=false;r.environment(false,lights);
  }else skyline.draw(r);
  require(!glIsEnabled(GL_POLYGON_OFFSET_FILL),"leaked depth bias");
  r.finish();glFinish();
  require(glGetError()==GL_NO_ERROR,"GL error in skyline draw");
 };
 auto pixels=[&](){
  vector<u8> buf(w*h*4);
  glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,buf.data());
  return buf;
 };
 auto position=[&](vec3 p,float yaw,float pitch,int quality,int weather){
  PacketList::enabled=quality==0;r.quality=quality;r.ratio=quality?1.f:.58f;
  r.resize(w,h);r.weather=weather;r.time=2;
  r.cam.eye=p;r.cam.dir=forward(yaw)*cos(pitch)+Y*sin(pitch);r.cam.fov=53;
 };
 position({574,6.05f,2867},-.844f,.138f,0,1);
 frame(true);
 auto cold=pixels();
 int first=r.triangles;
 frame(true);
 require(refresh==1&&r.triangles>0&&first>r.triangles,"static depth cache");
 require(cold==pixels(),"depth cache altered a still frame");
 std::cout<<"Fast TST, "<<first<<" triangles on refresh, "<<r.triangles<<" on reuse\n";
 if(frames)for(bool split:{false,true}){
  auto start=r.cam.eye;
  auto t=glfwGetTime();
  for(int i=0;i<frames;i++){r.cam.eye=start+vec3(-.087f,0,-.076f)*float(i);frame(split);}
  std::cout<<"Skyline only, "<<(split?"split":"full")<<" draw, "<<1000*(glfwGetTime()-t)/frames<<" ms/frame\n";
  r.cam.eye=start;
 }
 position({574,6.05f,2867},-.844f,.138f,0,2);
 int n=refresh;frame(true);
 require(refresh==n+1&&cold!=pixels(),"night panorama missing");
 skyline.reset();
 position({357,25,2979},-2.45f,.103f,2,1);
 frame(false);
 require(r.triangles>5000&&r.triangles<180000,"harbour draw budget");
 auto daylight=pixels();int small=0,big=0;
 for(auto&entry:skyline.landmarks){
  auto&s=entry.second;
  small+=s.skin==0;big+=s.skin==1;
 }
 require(small>15&&big<15,"texture residency at harbour");
 std::cout<<"High harbour, "<<r.triangles<<" triangles, "<<big<<" close / "<<small<<" distant skins\n";
 position({533,24,2832},-.852f,.09f,2,2);
 frame(false);require(skyline.clock.displayed>=720,"unlit clock");
 position({357,25,2979},-2.45f,.103f,2,1);
 frame(false);require(daylight==pixels(),"return to harbour changed the still frame");
 position({21000,100,17000},1,0,2,1);frame(false);
 for(auto&entry:skyline.landmarks)require(entry.second.skin<0&&entry.second.lod<0,"remote landmark retained");
 skyline.reset();glfwDestroyWindow(win);glfwTerminate();
}
}

int main(int argc,char**argv)try{
 // Public terminal openings use the same fitted pedestrian spans as
 // the street walker. Exercise their real geometry in both detail tiers.
 db.init();
 skyline.init();skyline.init();
 map<int,const Landmark*> parts;
 map<u32,int> sources;
 size_t count[2]{},texels[2]{},bytes=skyline.models.file.size()+skyline.sky.file.size()+slurp("data/landmarks.txt").size();
 unsigned photos=0,sites=0,piers=0;
 for(auto&entry:skyline.landmarks){
  auto&s=entry.second;
  require(s.building==entry.first&&skyline.has(s.building),"block substitution");
  require(parts.emplace(s.layer,&s).second,"duplicate layer "+s.name);
  require(all(lessThan(s.lo,s.hi))&&s.range(0)<=s.range(2),"bad bounds "+s.name);
  if(s.surveyed())photos++;else sites++;
  for(const auto&f:s.supports){
   require(f.id==s.building&&f.p.size()>=3&&f.b>f.a,"support "+s.name);
   if(f.k==16&&f.sub==1){
    require(f.a<0&&f.b>2,"pier does not reach water "+s.name);
    piers++;
   }
  }
  Extent bounds[2];
  for(int lod:{0,1}){
   auto mesh=s.geometry(skyline.models,lod);
   auto b=bounds[lod]=checkMesh(mesh);
   require(all(greaterThanEqual(b.lo,s.lo-vec3(.8f)))&&all(lessThanEqual(b.hi,s.hi+vec3(.8f))),"geometry outside bounds "+s.name);
   if(!s.surveyed())continue;
   if(s.layer==9||s.layer==10||s.layer==37)civic(mesh,s.layer);
   if(lod&&(s.layer==69||s.layer==147)){
    auto walk=s.geometry(skyline.models,1,true);
    auto wall=checkMesh(walk);
    require(all(greaterThanEqual(wall.lo,s.lo-vec3(.8f)))&&all(lessThanEqual(wall.hi,s.hi+vec3(.8f))),
            "street-level cladding left the survey "+s.name);
    require(abs(wall.hi.y-b.hi.y)<.01f&&same(walk,s.geometry(skyline.models,1,true)),"unstable Central frontage");
    require(triangles(walk)>triangles(mesh)+950&&triangles(walk)<48000,"wrong on-foot budget "+s.name);
    std::cout<<s.name<<" on foot "<<triangles(walk)<<" versus survey "<<triangles(mesh)<<" triangles\n";
   }
   count[lod]+=triangles(mesh);
   string file="data/landmarks/"+to_string(s.layer)+"-"+to_string(lod)+".jpg";
   int w=0,h=0,n=0;
   auto pixels=stbi_load(file.c_str(),&w,&h,&n,3);
   require(pixels&&w%4==0&&h>0&&n==3&&max(w,h)<=1600,"unusable JPEG "+file);
   stbi_image_free(pixels);
   texels[lod]+=size_t(w)*h;
   bytes+=slurp(file).size();
  }
  require(abs(bounds[0].hi.y-bounds[1].hi.y)<1.2f,"lost crown "+s.name);
  if(landmark_detail::Lighting::supported(s.layer)){
   Mesh light;landmark_detail::Lighting::build(light,s.layer,1);
   auto b=checkMesh(light);
   require(all(greaterThanEqual(b.lo,s.lo-vec3(2)))&&all(lessThanEqual(b.hi,s.hi+vec3(2))),"detached lights "+s.name);
  }
 }
 require(photos>=140&&sites>=7&&piers>=12,"incomplete survey or sites");
 require(count[0]*3<count[1]&&count[0]<65000,"distant mesh budget");
 require(texels[0]*4<texels[1],"distant texture budget");
 require(bytes<22000000,"landmark asset budget");
 for(int i:{0,1,2,3,4,9,10,19,20,21,22,23,24,28,35,36,37,43,44,45,52,61,70,73,76,85,89,96,109,145})
  require(parts.count(i),"missing landmark layer "+to_string(i));
 auto atLayer=[&](int i)->const Landmark&{return *parts.at(i);};
 require(atLayer(0).hi.y>373&&atLayer(1).hi.y>419&&atLayer(2).hi.y>497&&atLayer(3).hi.y>378,"icon heights");
 require(atLayer(21).lo.y>396&&atLayer(21).hi.y>426,"Peak Tower datum");
 require(atLayer(9).lo.y<4.4f&&atLayer(9).hi.y>51&&atLayer(24).lo.y<0,"Tsim Sha Tsui datum");
 for(auto pair:{Key(19,70),Key(20,70),Key(22,89),Key(23,89),Key(13,85)}){
  auto&top=atLayer(pair.first);auto&base=atLayer(pair.second);
  require(top.lo.y<=base.hi.y+.01f&&dist(top.lo,clamp(top.lo,base.lo,base.hi))<80,"missing podium "+top.name);
 }
 require(atLayer(52).range(2)>4400&&atLayer(89).range(2)>4400,"distant link or podium missing");

 // Check membership by original source ID, including every individual
 // podium. Do not rely on names shared by adjacent building parts.
 Pack blocks;blocks.open("blocks");
 for(auto&cell:blocks.index)for(auto&f:blocks.load(cell.first)){
  auto i=skyline.landmarks.find(f.id);
  if(i==skyline.landmarks.end()||f.k!=1)continue;
  auto&s=i->second;Extent b;
  for(auto p:f.p)b.include(p);
  require(b.hi.x>s.lo.x&&b.hi.z>s.lo.z&&b.lo.x<s.hi.x&&b.lo.z<s.hi.z,"wrong source footprint "+s.name);
  sources[f.id]++;
 }
 for(auto&entry:skyline.landmarks)require(sources[entry.first]==1,"source ID "+entry.second.name);
 unsigned blocksSeen=0,shore=0,podium=0,points=0;
 bool elements=false,checkedSeed=false;
 for(auto&entry:skyline.sky.index){
  auto key=entry.first;
  for(auto&f:skyline.sky.load(key)){
   require(f.k==15&&!skyline.has(f.id),"duplicate distant landmark");
   require(f.b>f.a&&f.p.size()>=3,"distant building bounds");
   int tile=(f.flags>>8)&15;
   require(tile<9,"invalid parent tile");
   auto p=center({key.first*3+tile%3,key.second*3+tile/3});
   require((Skyline::covered(key,p,2)&(1<<tile))!=0&&Skyline::covered(key,p,0)==0,"mismatched parent tile");
   if(f.id==1108247065u){
    elements=(f.flags&8192)&&f.b>=23.5f&&f.a<5;
    for(int id:{43,44}){
     auto&part=atLayer(id);
     require(part.lo.y<=f.b&&!part.supports.empty()&&part.supports.front().b>=28.7f,"Cullinan podium joint");
    }
   }
   if(!checkedSeed&&f.b-f.a>110){
    Mesh a,b,c;u32 previous=seed;seed=852;
    Skyline::block(a,f,2);Skyline::block(b,f,2);
    seed=853;Skyline::block(c,f,2);seed=previous;
    require(same(a,b)&&!same(a,c),"seeded facades");
    require(abs(checkMesh(a).hi.y-f.b)<.002f,"changed district height");
    checkedSeed=true;
   }
   points+=f.p.size();blocksSeen++;
   shore+=(f.flags&4096)!=0;podium+=(f.flags&8192)!=0;
  }
 }
 require(elements&&checkedSeed&&blocksSeen>24000&&shore>2000&&podium>750,"incomplete skyline");
 wheel();waterfront(atLayer(28));clockGallery(atLayer(62));
 std::cout<<photos<<" photographic parts, "<<sites<<" other sites, "<<piers<<" piers\n"
          <<count[1]<<" near / "<<count[0]<<" far triangles, "<<texels[1]<<" near / "<<texels[0]<<" far texels\n"
          <<blocksSeen<<" outlines, "<<points<<" points, "<<shore<<" waterfront district, "<<podium<<" podiums\n"
          <<bytes<<" runtime bytes\n";
 if(argc>1&&string(argv[1])=="--gl")render(argc>2?clamp(std::stoi(argv[2]),0,1200):0);
 return 0;
}catch(const std::exception&e){
 std::cerr<<"Skyline check failed — "<<e.what()<<"\n";
 return 1;
}
