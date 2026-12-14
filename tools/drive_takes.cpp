// Rehearse a 120 Hz key recording for each harbour crossing. Every tenth
// of a second, evaluate the nine WASD combinations with the real drivetrain
// and hold a single combination. Only player inputs go in the film script.
#include "driving.hpp"
#include "harbour_drives.hpp"
#include <iostream>

int main(int argc,char**argv){
 db.init();City city;
 float cruise=argc>1?std::stof(argv[1]):37;
 for(int k=0;k<6;k++){
  auto&spec=motortrip::choices.at(k);auto&b=motortrip::bore(k);
  Walker w;Driving car;float t=2;
  car.startRoute(w,b,motortrip::start(k),t);
  float lane=b.lanes==3?0.f:-1.72f;
  string keys;float worst=0;
  std::cout<<spec.code<<" entry "<<b.entry<<" length "<<b.length<<"\n";
  for(int j=0;j<175;j++){
   int key=0;float best=1e9f;
   auto p=road_tunnels::locate(car.p);
   if(p.bore!=&b||!p.level(car.p,.18f)){std::cerr<<"Left drive at "<<j<<"\n";break;}
   worst=max(worst,abs(lane-p.offset));
   if(j%10==0)std::cout<<j/10<<" "<<p.s<<" "<<car.speed<<" "<<p.offset<<"\n";
   float ahead=clamp(car.speed*.59f,6.f,24.f);
   auto dir=yawOf(b.sample(p.s+ahead).point(lane)-car.p);
   // Correct a developing slide before the next keyboard state.
   auto desired=clamp(4.5f*driving_detail::wrap(dir-car.yaw)-.65f*car.yawRate,-1.f,1.f);
   for(int a:{0,1,-1})for(int steer:{0,1,-1}){
    auto test=static_cast<driving_detail::CarState&>(car);
    Controls in;in.fwd=a;in.strafe=steer;
    for(int tick=0;tick<12;tick++)test.dynamics(in,1.f/120,0);
    float score=abs(test.steer-desired)*.77f+abs(cruise-test.speed)+.018f*abs(steer);
    if(score<best){key=5+a*3+steer;best=score;}
   }
   keys+=char('0'+key);
   Controls in;in.fwd=(key-1)/3-1;in.strafe=(key-1)%3-1;
   for(int tick=0;tick<12;tick++){
    t+=1.f/120;car.tick(city,w,in,1.f/120,t,0);
   }
  }
  std::cout<<spec.code<<" "<<worst<<" "<<keys<<"\n";
 }
}
