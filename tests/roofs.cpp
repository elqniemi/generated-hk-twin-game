#include "houses.hpp"
#include <iostream>

static void check(bool ok,const char*message){
 if(!ok)throw std::runtime_error(message);
}
static double parcelArea(const Feature&f){
 double a=0;
 vec3 last=f.p.back()-f.p[0];
 for(auto&v:f.p){
  vec3 q=v-f.p[0];a+=cross(last,q).y;
  last=q;
 }
 return std::abs(a)*.5;
}
static void validate(const Mesh&m){
 for(auto&v:m.v)check(std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.uv.x+v.uv.y+v.emit),"non-finite roof vertex");
 for(auto&box:m.boxes){
  auto p=box.center+box.r+box.u+box.n;
  check(std::isfinite(p.x+p.y+p.z),"non-finite fixture");
 }
 for(auto j:m.idx)check(j<m.v.size(),"invalid roof triangle");
}
int main(){
 db.init();
 Pack roofs;roofs.open("roofs");
 size_t n=0,coverage=0,panels=0,pads=0,homes=0,numbers=0,forms=0,plants=0,errors=0;
 double worst=0;
 for(auto&[key,meta]:roofs.index){
  auto observed=roofs::annotations(key),buildings=db.blocks.load(key);
  n+=observed.size();
  for(auto&f:buildings){
   roofs::Profile profile(f,observed);
   if(profile.tag){
    ++coverage;
    check(profile.tag->b>=.54999f&&profile.tag->b<=1.00001f,"unreliable footprint match");
    if(profile.house){
     ++homes;
     check(f.sub==0&&f.shops.empty(),"a registered tenant is overwritten");
     if(!profile.number.empty())++numbers;
     roofs::Front front(f,profile);
     check(front.wall.b>=f.a+2.55f&&front.wall.b<=f.b,"bad eaves");
    }
    if(profile.rise>.1f){
     ++forms;
     Mesh m;profile.cover(m,f);validate(m);
     double area=0;
     for(size_t j=0;j<m.idx.size();j+=3){
      auto&a=m.v[m.idx[j]];auto&b=m.v[m.idx[j+1]];auto&c=m.v[m.idx[j+2]];
      if((a.color>>24)!=roofs::finish)continue;
      check(a.pos.y>=f.b-profile.rise-.001f&&a.pos.y<=f.b+.001f,"height spike");
      area+=.5*abs(cross(b.pos-a.pos,c.pos-a.pos).y);
     }
     double mismatch=std::abs(area-parcelArea(f))/parcelArea(f);
     worst=std::max(worst,mismatch);
     if(mismatch>.0025){
      if(++errors<6)std::cerr<<"area mismatch on "<<f.id<<" "<<area<<" "<<parcelArea(f)<<"\n";
     }
    }
   }
   if(!profile.fixtures.empty()){
    Mesh m;profile.equipment(m);validate(m);
    check(!m.boxes.empty(),"empty mapped equipment");
    for(auto g:profile.fixtures){
     check(abs(g->p[1].y-f.b)<.08f,"floating roof hardware");
     if(g->k==81)++panels;
     if(g->k==82)++pads;
    }
   }
   if(!(hash32(f.id)%13)&&f.b-f.a>=6.4f&&f.p.size()>=3&&profile.rise<.1f){
    roofs::Plant plant(f);
    if(plant.pads.empty())continue;
    ++plants;
    for(auto p:plant.pads)check(roofs::clearance(f.p,p.p)>p.space,"plant outside parcel");
    Mesh m;plant.detail(m,f,vec3(.59),f.sub==1,true);validate(m);
   }
  }
 }
 std::cout<<n<<" annotations, "<<coverage<<" envelopes, "<<forms<<" pitched / curved, "
          <<homes<<" houses, "<<numbers<<" numbers, "<<panels<<" arrays, "<<pads<<" helipads, "
          <<plants<<" plant checks, "<<errors<<" errors, worst projected area error "<<worst<<"\n";
 check(!errors,"roof coverage");
 check(n==coverage+pads+panels&&panels==26&&pads==5&&homes==34084&&numbers==22728,"unexpected annotation count");
 check(forms>2900&&plants>1000,"missing roof sample");
}
