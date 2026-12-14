#include "../src/ferry_vessel.hpp"
#include "../src/harbour_water.hpp"

namespace {
using namespace ferry;
void require(bool ok,const char*what){
 if(!ok)throw std::runtime_error(what);
}
size_t triangles(const Mesh&m){return (m.idx.size()+m.transparent.size())/3+12*m.boxes.size();}
bool finitePoint(vec3 p){
 return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);
}
void validate(const Mesh&m){
 for(auto&v:m.v){
  require(finitePoint(v.pos)&&length(vec3(unpackSnorm4x8(v.normal)))>.94f,"invalid vessel vertex");
  require(std::isfinite(v.emit)&&std::isfinite(v.uv.x)&&std::isfinite(v.uv.y),"bad wake or glass parameter");
 }
 for(auto indices:{&m.idx,&m.transparent}){
  require(indices->size()%3==0,"incomplete triangle");
  for(auto index:*indices)require(index<m.v.size(),"vertex index out of bounds");
  for(size_t j=0;j<indices->size();j+=3){
   auto p=m.v[indices->at(j)].pos,q=m.v[indices->at(j+1)].pos,r=m.v[indices->at(j+2)].pos;
   require(len2(cross(q-p,r-p))>1.e-14f,"degenerate vessel triangle");
  }
 }
 for(const auto&b:m.boxes)
  require(finitePoint(b.center)&&dot(cross(b.r,b.u),b.n)>1.e-10f,"reflected or degenerate vessel instance");
 for(auto&l:m.lights)require(finitePoint(l.p)&&l.radius>0,"invalid cabin light");
}
bool contains(const Instance&b,vec3 p){
 p-=b.center;
 for(auto v:{b.r,b.u,b.n})if(abs(dot(p,v))>len2(v)*.5f)return false;
 return true;
}
void climb(const Spec&v,const Mesh&m,float direction){
 float next=direction>0?deck::stairFoot-.31f:deck::stairHead+.31f;
 vec3 p{0,direction>0?v.deck:v.upper,next};
 float expected=direction>0?v.upper:v.deck;
 int count=0;
 for(int k=0;k<110;k++){
  auto q=p+Z*(.048f*direction);
  require(support(v,p,q,q.y),"stair entry, ascent or exit blocked");
  if(abs(p.y-q.y)>.001f){
   ++count;
   require((q.y-p.y)*direction>0&&abs(p.y-q.y)<.19f,"stair step height or direction");
  }
  for(const auto&box:m.boxes)
   require(!contains(box,q+Y*.94f)&&!contains(box,q+Y*1.72f),"solid ceiling or fitting in passenger stair");
  p=q;
 }
 require(count==deck::rises&&abs(p.y-expected)<.01f,"missing stair rise or wrong landing");
}
void walk(const Spec&v,const Mesh&m){
 for(float s:{-1.f,1.f}){
  auto p=spawn(v,s);
  float h=0;
  require(support(v,p,p,h)&&h==v.deck,"closed-door spawn");
  auto q=boarding(v,s);
  require(!support(v,p,q,h)&&!support(v,p,q,h,-s),"walked out of a closed gate");
  require(support(v,p,q,h,s)&&h==v.deck,"open boarding gate blocked");
  require(!support(v,p,q+Z*.91f,h,s),"passed through door post");
  require(!support(v,p,q+X*(s*.26f),h,s),"left the vessel off a berth");
  for(bool upper:{false,true}){
   float y=upper?v.upper:v.deck;
   vec3 a={s*1.271f,y,deck::start(v,upper)+.4f};
   for(;a.z<deck::end(v,upper)-.4f;a.z+=.063f)
    require(support(v,a,a,h)&&h==y,"stair guard or seat blocks centre passage");
   require(!support(v,a,{0,y,deck::end(v,upper)},h),"walked through bridge");
   require(!support(v,a,{s*deck::stairHalf,y,-2.16f},h),"passed through stair guard");
  }
  climb(v,m,s);
 }
 int passengers=0;
 for(int i=0;i<int(seats(v).size());i++){
  auto p=seats(v)[i].p;
  float y;
  require(!support(v,p,p,y),"walked through a seat");
  if(occupied(v,i)){
   ++passengers;
   require(i%deck::count(v)!=0&&i%deck::count(v)!=deck::count(v)-1,"blocked passenger access");
  }
 }
 require(passengers>=5&&passengers<int(seats(v).size()*.2f),"missing passengers or no free seats");
 require(sheltered(v,spawn(v,1))&&sheltered(v,{0,v.upper,2}),"rain reaches covered saloon");
 if(!deck::star(v))require(!sheltered(v,{0,v.upper,-13}),"outside terrace sheltered");
}
void banks(const Spec&v){
 Mesh whole,shell;
 vessel::Cabin(whole,v,3).build();
 vessel::Cabin(shell,v,3).build(false);
 size_t count=triangles(shell);
 for(int i=0;i<4;i++){
  Mesh m;vessel::Cabin(m,v,3).seating(i);
  require(triangles(m)>0,"empty cached seating bank");count+=triangles(m);
 }
 require(count==triangles(whole),"bank partition loses or duplicates seats");

 // Validate clipping with independently projected sightlines on a
 // rotated, heeling vessel at an outer-island coordinate.
 mat4 frame{vec4(X,0),vec4(Y,0),vec4(-Z,0),vec4(-13939,.69f,12116,1)};
 frame=rotate(rotate(frame,1.963f,Y),.02f,Z);
 int rejected=0,seen=0;
 for(vec3 eye:{spawn(v,1)+Y*1.65f,vec3(0,v.deck+1.66f,-5.24f),vec3(1.34f,v.deck+1.66f,1.1f),
               vec3(0,v.upper+1.66f,1.89f),vec3(0,v.upper+1.66f,deck::start(v,true)+.52f),
               vec3(17,5,12),vec3(-12,10,-7)}){
  for(vec3 dir:{X,-X,Z,-Z,unit(vec3(-.5f,.28f,-1)),unit(vec3(1,-.38f,.97f))}){
   Camera c;
   c.eye=vec3(frame*vec4(eye,1));c.dir=mat3(frame)*dir;
   c.fov=65;c.update(1.68f);
   auto mask=vessel::Sight(c,frame).visible(v);
   for(int i=0;i<4;i++)if(!(mask&(1<<i)))++rejected;
   for(auto&seat:seats(v))for(float h:{.438f,1.164f}){
    vec3 q=seat.p+Y*h;
    vec4 clip=c.vp*vec4(mat3(frame)*(q-eye),1);
    if(clip.w<.04f||abs(clip.x)>=clip.w||abs(clip.y)>=clip.w)continue;
    float plane=v.upper-.102f;
    if((eye.y-plane)*(q.y-plane)<0){
     vec3 hit=mix(eye,q,(plane-eye.y)/(q.y-eye.y));
     if(abs(hit.x)<v.beam*.5f-.112f&&hit.z>deck::start(v,false)&&hit.z<deck::end(v,false)&&
        (abs(hit.x)>deck::stairHalf||hit.z<deck::stairFoot||hit.z>deck::stairHead))continue;
    }
    int bank=(seat.p.y==v.upper?2:0)+(seat.p.x>0?1:0);
    require(mask&(1<<bank),"visible seat rejected by stair or frustum culling");
    ++seen;
   }
  }
 }
 require(rejected>20&&seen>200,"seat bank test missed a visibility case");
}
// Fixed geometry contracts for the two island saloons and the shared
// Star Ferry. Count source data before the optional GPU index packing.
void cabinFittings(const Spec&v,const Mesh&m,int lod){
 using namespace vessel;
 if(deck::star(v)){
  struct Counts {size_t verts,opaque,windows,boxes;};
  constexpr Counts original[]={{180,270,0,26},{1380,1950,0,164},
                              {6110,10116,264,1142},{75680,139722,672,2397}};
  const auto&n=original[lod];
  require(m.v.size()==n.verts&&m.idx.size()==n.opaque&&m.transparent.size()==n.windows&&
          m.boxes.size()==n.boxes,"island fittings changed the Star Ferry mesh");
  return;
 }
 bool hybrid=v.kind==Vessel::HKKF;
 if(lod<2){
  require(triangles(m)==size_t(lod?(hybrid?2242:2194):462),"island detail reached the distant shell");
  return;
 }
 bool fast=lod==2;
 size_t baseline=fast?(hybrid?117976:118504):(hybrid?1766688:1774168);
 size_t bytes=m.v.size()*sizeof(Vertex)+m.boxes.size()*sizeof(Instance)+
              (m.idx.size()+m.transparent.size())*sizeof(u32);
 require(bytes*100<=baseline*103,"island saloon exceeded its shared mesh allowance");
 require(triangles(m)*100<=size_t(fast?(hybrid?11602:11654):(hybrid?73896:74062))*103,
         "island fittings exceeded the triangle allowance");
 require(m.transparent.size()==size_t(fast?330:822)&&m.lights.size()==30,
         "changed window, shadow or light count on an island boat");
 for(auto&light:m.lights){
  require(abs(abs(light.p.x)-2.33f)<.001f&&abs(light.radius-4.518f)<.001f,
          "saloon light moved outside its fitting");
  require(hybrid?light.color.b>light.color.r:light.color.r>light.color.b,
          "swapped the hybrid downlights and express cove colours");
 }
 auto countFinish=[&](Paint p){
  u32 target=p.pack();
  auto match=[&](const auto&q){return q.color==target;};
  return std::count_if(m.v.begin(),m.v.end(),match)+std::count_if(m.boxes.begin(),m.boxes.end(),match);
 };
 require((countFinish({IslandSaloon::warmStrip})>0)==!hybrid&&
         (countFinish({IslandSaloon::squareLens})>0)==hybrid,"wrong cabin lens profile");
 require(countFinish({IslandSaloon::headCover,upholstery})==(hybrid?(fast?24:480):0),
         "lost the folded cloth on the end rows or applied it to the express");
 require(seats(v).size()==328,"cabin detail changed passenger capacity");
}
void ship(const Spec&v){
 banks(v);
 size_t previous=0;
 std::cout<<v.name<<"  ";
 for(int lod=0;lod<4;lod++){
  Mesh m;
  vessel::Cabin(m,v,lod).build();
  validate(m);
  cabinFittings(v,m,lod);
  size_t count=triangles(m);
  require(count>previous&&count<array<size_t,4>{650,3800,17200,76000}[lod],"vessel LOD triangle budget");
  if(lod>=2){
   require(m.lights.size()>=12&&m.transparent.size()>48,"missing fixtures or cabin glazing");
   walk(v,m);
  }else require(m.lights.empty()&&m.transparent.empty(),"distant vessel allocated passenger effects");
  previous=count;std::cout<<count<<"  ";
 }
 Mesh gate;
 vessel::Cabin(gate,v,2).gateLeaf();validate(gate);
 require(!gate.boxes.empty(),"missing gate leaf");
 if(!deck::star(v))
  require(gate.idx.empty()&&gate.transparent.size()==6&&gate.boxes.size()<=10,
          "gate trim added a render pass or an extra pane");
 std::cout<<"triangles, "<<seats(v).size()<<" seats\n";
}
// The exterior is built in the same frame on both ends. Check the
// triangles actually submitted to the vessel cache, including on Fast.
void starExterior(){
 using namespace vessel;
 const auto&v=spec(Vessel::Star);
 for(int lod:{2,3}){
  Mesh m;
  Model shell(m,v,lod);shell.starHull();shell.starRoof();
  validate(m);
  int bottoms=0,roof=0,aprons=0,rails=0;
  array<int,4> names{};
  for(auto&u:m.v){
   auto p=u.pos;
   auto kind=u.color>>24;
   if(p.y<0.f){
    // Retain the moulded stations and flare below the boot stripe.
    bool match=false;
    for(vec2 q:{vec2(16.88f,.094f),vec2(16.13f,1.386f),vec2(14.54f,2.705f),
                vec2(12.97f,3.719f),vec2(11.35f,4.267f),vec2(8.f,4.3f)})
     if(abs(p.y+1.07f)<.0001f&&abs(abs(p.z)-q.x*.945f)<.0001f&&
        abs(abs(p.x)-q.y*.74f)<.0001f)match=true;
    require(match,"the exterior changed the submerged hull");
    ++bottoms;
   }
   if(kind==roofPaint){
    require(length(flat(p)-u.uv)<.0001f,"roof joints or vent shading lost registration");
    ++roof;
   }
   if(kind==hullPaint){
    require(p.y>=.216f,"enamel crossed the waterline");
    if(u.emit>.18f){
     require(abs(u.uv.x-p.z)<.0001f&&abs(p.z)>=11.35f,"bulwark left the mooring deck");
     ++rails;
    }
   }
   if(kind==housePaint){
    require(abs(p.y-v.upper-Topside::ringY-u.uv.y)<.0001f,"buoy floats off its mounting");
    ++aprons;
   }
   if(kind==LABEL){
    require(abs(p.z)>14.54f&&abs(p.z)<16.17f,"vessel name overlaps a fairlead");
    ++names[(p.z>0?2:0)+(p.x>0?1:0)];
   }
  }
  require(bottoms==48&&roof>100&&aprons==4*4*Topside::bays&&rails==4*4*4,
          "incomplete Star Ferry exterior on a playable LOD");
  for(int count:names)require(count>20&&count==names[0],"unequal paint at the two ends");
  require(m.transparent.size()==6*4*(Topside::bays+1),"missing clear pilot house lights");
  for(auto i:m.transparent){
   auto&u=m.v.at(i);
   require((u.color>>24)==saloonGlass&&abs(u.pos.z)>=Topside::join-.0001f&&
           u.pos.y>v.upper+.9f,"wheelhouse glass crossed the end rail");
  }
  for(const auto&b:m.boxes){
   auto extent=(abs(b.r)+abs(b.u)+abs(b.n))*.5f;
   if(abs(b.center.x)-extent.x>=deck::sideWall(v,true)-deck::radius||
      abs(b.center.z)-extent.z>=deck::end(v,true)-deck::radius)continue;
   require(b.center.y-extent.y>v.upper+2.f||b.center.y+extent.y<v.deck,
           "new exterior fitting enters a passenger aisle");
  }
 }
}

// The passenger's palms and the print in the native scene share two
// physical game landmarks. Check the actual triangles, including Fast.
void starLandmarks(){
 const auto&v=spec(Vessel::Star);
 auto seat=seats(v).at(89).p;
 require(!occupied(v,89)&&length(seat-vec3(3.0275f,1.65f,5.516f))<.0001f,"window-seat landmark moved");
 float level;
 vec3 actor{3.602f,v.deck,6.081f};
 require(support(v,actor,actor,level)&&level==v.deck,"window-rail position blocked");
 auto onSeat=[](const Mesh&m,vec3 p){
  for(size_t j=2;j<m.idx.size();j+=3){
   auto&a=m.v[m.idx[j-2]],&b=m.v[m.idx[j-1]],&c=m.v[m.idx[j]];
   if((a.color>>24)!=vessel::varnish||abs(a.pos.y-p.y)>.0001f||
      abs(b.pos.y-p.y)>.0001f||abs(c.pos.y-p.y)>.0001f)continue;
   float x=cross(b.pos-a.pos,p-a.pos).y;
   float y=cross(c.pos-b.pos,p-b.pos).y;
   float z=cross(a.pos-c.pos,p-c.pos).y;
   if(min(x,min(y,z))>=-.000001f||max(x,max(y,z))<=.000001f)return true;
  }
  return false;
 };
 for(int lod:{2,3}){
  Mesh lower;
  vessel::Cabin(lower,v,lod).seating(1);
  // Three supports across the 143 mm print, with air between the slats.
  for(float z:{-.064f,0.f,.064f})for(float x:{-.031f,.031f}){
   auto p=seat+vec3(x,lod==3?.511f:.4815f,z);
   require(onSeat(lower,p),"photograph no longer rests on the slats");
  }
  Mesh upper;
  vessel::Cabin(upper,v,lod).seating(3);
  auto enamelVertices=std::count_if(upper.v.begin(),upper.v.end(),[](auto&v){return (v.color>>24)==vessel::starSeat;});
  require(size_t(enamelVertices)/4==seats(v).size()/4,"upper saloon lost its enamel seat inserts");
 }
 Mesh cabin;
 vessel::Cabin fittings(cabin,v,3);
 fittings.overhead(false);fittings.overhead(true);
 require(cabin.lights.size()==32,"missing fluorescent bank");
 for(auto&light:cabin.lights){
  float x=light.p.y>v.upper?1.813f:2.431f;
  require(abs(abs(light.p.x)-x)<.001f&&
          abs(fract((light.p.z+11.31f)/2.8275f)-.5f)<.001f,"reflection out of register with lamp");
 }
 for(auto&vertex:cabin.v){
  vec3 p=vertex.pos;
  if(p.y<v.deck+.07f||p.y>v.deck+1.94f)continue;
  p.y=v.deck;
  require(!support(v,p,p,level),"new roof post obstructs a walkable aisle");
 }
 cabin.clear();
 fittings.windowRun(1,deck::start(v,false),v.access-deck::gateHalf,false);
 for(float z:{deck::start(v,false),v.access-deck::gateHalf}){
  auto centre=vec3(deck::sideWall(v,false)-.119f,v.deck+1.157f,z);
  int rail=0;
  for(auto&vertex:cabin.v)if((vertex.color>>24)==vessel::shipPaint&&
    abs(length(vertex.pos-centre)-.0225f)<.0001f)++rail;
  require(rail>=12,"portrait handrail or socket moved");
 }
}
void silhouettes(){
 Crowd crowd;crowd.load();
 for(auto&v:vessels){
  Mesh far;
  for(int i=0;i<int(seats(v).size());i++)if(occupied(v,i)){
   auto start=far.v.size(),before=triangles(far);
   Vessels::passenger(far,crowd,v,i,0,-1);
   require(triangles(far)>before&&triangles(far)<=before+88,"passenger silhouette budget");
   float high=0;
   for(size_t j=start;j<far.v.size();j++){
    auto delta=far.v[j].pos-seats(v)[i].p;
    require(abs(delta.x)<.245f&&abs(delta.z)<.397f,"passenger outside reserved seat");
    high=max(high,delta.y);
   }
   require(high>1.18f&&high<1.58f,"bad seated passenger height");
  }
  validate(far);
 }
}
void waterGrid(){
 vec3 centre={-14000.f,0,12160.f};
 for(int quality:{0,3}){
  Mesh m;
  harbourWater::surface(m,centre,quality);
  validate(m);
  require(triangles(m)<size_t(quality?8000:3600),"ocean vertex work above budget");
  require(m.v.front().pos.x<centre.x-sight::farPlane&&m.v.back().pos.z>centre.z+sight::farPlane,
          "sea stops before horizon");
  float spacing=quality?4.f:8.f;
  int local=0;
  for(auto&v:m.v){
   require(v.pos.y==.69f&&(v.color>>24)==SEA,"incorrect water datum or material");
   auto q=abs(v.pos-centre);
   if(max(q.x,q.z)>80.f)continue;
   require(mod(q.x,spacing)==0&&mod(q.z,spacing)==0,"water grid shifts under a moving camera");
   local++;
  }
  int n=int(160/spacing)+1;
  require(local==n*n,"missing near-water vertices");
 }
}
void wakes(){
 Mesh m;
 auto center=vec3(500,.69f,2900);
 for(float speed:{-7.f,0.f,7.f}){
  int calls=0;
  m.clear();
  wake::append(m,center,Z,speed,40.f,10.5f,true,3,7.f,[&](float age){
   ++calls;return center-Z*(speed*age)+X*(age*age*.118f);
  });
  validate(m);
  require(m.transparent.size()%6==0&&m.transparent.size()<=1494,"foam strip budget");
  require(calls==(speed==0?0:24),"stationary or moving route history count");
  float behind=0,turn=0;
  for(auto&v:m.v)if(v.emit<-.01f&&v.emit> -2.f){
   require(v.pos.y>.69f&&v.pos.y<.85f,"wake above or below waterline");
   behind=max(behind,(center.z-v.pos.z)*sign(speed));
   turn=max(turn,v.pos.x-center.x);
  }
  if(speed!=0)require(behind>85&&turn>26,"propeller wash ignores signed speed or curved course");
 }

 // Look down the departing wake without keeping the boat itself in
 // view. Turning away should discard only the current boat's ribbons.
 Camera c;
 c.eye=center-Z*45.f+Y*4.f;c.dir=unit(-Z-Y*.16f);c.update(1.7f);
 require(!c.intersects(center-vec3(22,1,22),center+vec3(22,15,22)),"test hull is still on camera");
 m.clear();int calls=0;
 auto pan=[&](){
  wake::draw(m,c,false,center,Z,7.f,40.f,10.5f,true,3,45.f,[&](float age){
   ++calls;return center-Z*(7.f*age+age*age*.75f);
  });
 };
 pan();validate(m);
 require(!m.transparent.empty()&&calls>1&&calls<24,"wake lost behind camera or unbounded deceleration trace");
 auto vertices=m.v.size(),indices=m.transparent.size();
 c.eye=center+Z*40.f;c.dir=Z;c.update(1.7f);calls=0;
 pan();
 require(calls>0&&m.v.size()==vertices&&m.transparent.size()==indices,"hidden wake altered other streamed geometry");
 c.eye=center+Z*350.f;c.update(1.7f);calls=0;
 pan();
 require(!calls,"culled waterline sampled route history");
}
}
int main(){
 try{
  db.init();for(auto&v:ferry::vessels)ship(v);starExterior();starLandmarks();silhouettes();waterGrid();wakes();
 }catch(std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
