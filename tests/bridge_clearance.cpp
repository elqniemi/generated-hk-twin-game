#include "../tools/bearing_fit.hpp"
#include "terrain.hpp"

namespace {
void require(bool valid,const string&what){if(!valid)throw std::runtime_error(what);}

// Exercise the actual swept lane, not just its spine. Both shaft corners
// and overhanging crossheads can occupy a lane on the adjacent tile.
void swept(){
 using namespace bearing_fit;
 Lane road{{153,2,7},{175,2,7},Z*3.f,Z*4.f,4.62f,Street,false};
 Pad cap{{160,7,2},Z,2,.75f,6.6f,7.3f};
 require(road.hits(cap),"beam in the outside lane");
 cap.low=6.67f;
 require(!road.hits(cap),"covered lane has sufficient headroom");
 Pad corner{{161,1,2.4f},unit(X+Z),1.2f,.81f,0,9};
 require(road.hits(corner),"rotated corner meets flaring lane");
 corner.p.z-=.8f;
 require(!road.hits(corner),"clear corner");
 Lane ramp{{4,0,0},{4,8,50},X*2.f,X*2.f,2.25f,Walk,false};
 Pad lintel{{3,5,4},X,1,.6f,4.9f,5.1f};
 require(!ramp.hits(lintel),"grade at remote end of ramp");
 lintel.p.z=17.f;
 require(ramp.hits(lintel),"sloping landing headroom");
}

// The centre of each elastomer seat must actually touch the mesh. Use
// rendered triangles so a change of diagonal or a cross-tile taper is
// caught even if the analytic centreline is unchanged.
void contacts(){
 int count=0;
 float worst=0;
 Mesh m;
 for(auto&[tile,_]:db.streets.index){
  auto ways=highways::load(tile);quays::Strip bank;bank.load(tile);bank.filter(ways);
  for(auto&f:ways){
   if(f.k!=2||(f.flags&96)!=32)continue;
   require(f.id!=1481059303u&&f.id!=1481059305u,"duplicate deck at Central Ferry Pier");
   bool loaded=false;
   bearings::survey().each({f.id,f.b,bearings::Road},[&](const bearings::Pier&post){
    if(!loaded){m.clear();Surface::road(m,f,0);loaded=true;}
    float gap=1e6f;
    for(size_t j=0;j<m.idx.size();j+=3){
     auto&first=m.v[m.idx[j]];
     if(unpackSnorm4x8(first.normal).y>-.55f)continue;
     auto a=first.pos,b=m.v[m.idx[j+1]].pos,c=m.v[m.idx[j+2]].pos;
     auto area=cross(b-a,c-a).y;
     if(abs(area)<.0001f)continue;
     float u=cross(post.seat-a,c-a).y/area,v=cross(b-a,post.seat-a).y/area;
     if(u<-.002f||v<-.002f||u+v>1.002f)continue;
     gap=min(gap,abs((a.y-post.seat.y)+u*(b.y-a.y)+v*(c.y-a.y)));
    }
    if(gap>.009f)throw std::runtime_error("Seat gap on "+to_string(f.id)+" = "+to_string(gap));
    worst=max(worst,gap);count++;
   });
  }
 }
 int expected=0;
 for(auto&row:bearings::survey().rows)if(row.span.kind==bearings::Road)expected+=row.count;
 require(count==expected,"lost road fragment or duplicate support");
 std::cout<<count<<" bridge contacts, maximum seat error "<<worst<<" m\n";
}
void geometry(const bearings::Pier&p,Mesh&m,bool detail){
 m.clear();bearings::draw(m,p,detail);
 auto pads=bearing_fit::Field::pads(p);
 auto check=[&](vec3 v){
  for(auto&pad:pads){
   if(v.y<pad.low-.003f||v.y>pad.high+.003f)continue;
   auto d=v-pad.p;
   if(abs(dot(d,pad.r))<=pad.w&&abs(dot(d,out(pad.r)))<=pad.d)return;
  }
  throw std::runtime_error("Bearing geometry outside the tested footprint");
 };
 for(auto&v:m.v)check(v.pos);
 for(auto&box:m.boxes)for(float x:{-.5f,.5f})for(float y:{-.5f,.5f})for(float z:{-.5f,.5f})
  check(box.center+box.r*x+box.u*y+box.n*z);
}
void audit(){
 const auto&index=bearings::survey();
 Railway rail;rail.load();surface::load();
 bearing_fit::Field field;field.load(rail);
 array<int,5> count{};
 int capsules=0,shifted=0;
 Mesh m;
 for(auto&row:index.rows){
  auto&owner=row.span;
  index.each(owner,[&](const bearings::Pier&p){
   count[owner.kind]++;
   shifted+=abs(p.offset)>.005f;
   require(abs(p.offset)*2+p.width<p.span+.002f&&p.depth<=p.run,"unsupported head");
   auto base=p.base();
   require(p.seat.y-base.y>p.drop,"inverted shaft");
   for(float x:{-.5f,.5f})for(float z:{-.5f,.5f}){
    auto corner=base+p.r*(x*p.width)+out(p.r)*(z*p.depth);
    require(corner.y+.075f<db.ground(corner),"floating footing");
   }
   if(auto conflict=field.conflict(p))
    throw std::runtime_error("Support "+to_string(owner.id)+" overlaps class "+to_string(int(conflict)));
   field.place(p);
   geometry(p,m,false);geometry(p,m,true);
   p.collision([&](vec3 a,vec3 b,float radius,float height){
    for(auto q:{a,b}){
     auto delta=q-base;
     require(abs(dot(delta,p.r))+radius<=p.width*.5f+.004f&&
             abs(dot(delta,out(p.r)))+radius<=p.depth*.5f+.004f,"oversized obstruction");
     require(abs(q.y+height-p.seat.y)<.002f,"wrong obstruction height");
    }
    capsules++;
   });
  });
 }
 int physical=0;
 for(auto i=index.physical.begin();i!=index.physical.end();){
  auto k=i->first;
  index.collision(k,[&](vec3 a,vec3 b,float radius,float h){physical++;});
  do{i++;}while(i!=index.physical.end()&&i->first==k);
 }
 require(count[0]>12000&&count[1]>2800&&count[2]>2500&&count[3]>190&&count[4]>=12,"missing support network");
 require(shifted>1000&&capsules==physical&&physical>int(index.sites.size()),"incomplete physical index");
 std::cout<<index.sites.size()<<" clear supports, "<<shifted<<" offset shafts, "<<physical<<" collision capsules\n";
}
}
int main(){db.init();swept();contacts();audit();}
