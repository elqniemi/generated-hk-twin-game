#include "exploration.hpp"
#include <iostream>

static void check(bool result,const char*reason){
 if(!result)throw std::runtime_error(reason);
}

int main(){
 using Service=hillside::Timetable;
 Service service;
 // Epoch seconds are UTC on both Emscripten and supported native targets.
 for(int i=0;i<1440;i++){
  int minute=(i+480)%1440;
  auto t=std::time_t(19707*86400LL+i*60);
  check(Service::minute(t)==minute&&Service::minute(t+59)==minute,"HK minute drift");
  check(service.target(t)==(minute<360?0:minute<600?-1:1),"day boundary or wrong direction");
 }
 for(auto mode:{"up","down","off","auto"}){
  service.select(Service::parse(mode),false);
  service.sync(false,0); // 08:00 HKT
  check(hillside::direction==(service.mode==Service::Up?1:service.mode==Service::Stopped?0:-1),"override");
 }
 service.sync(true,7200);
 check(hillside::direction==-1,"ride interrupted by reversal");
 service.sync(false,7200);
 check(hillside::direction==1,"uphill after landing");
 Explore game;game.init();
 for(int n=5;n<=23;n++){
  auto&belt=hillside::machine(n);
  auto p=belt.point(.55f*belt.run);
  check(rainShadow::covered(p+Y*1.63f),"rain reaching a covered conveyor");
  check(!rainShadow::covered(p+Y*47.f),"cover projected into sky");
 }
 check(rainShadow::covered(ferry::arcade::point(0,6,0)),"rain under Central clock");
 check(!rainShadow::covered(ferry::arcade::point(0,35,0)),"dry above clock");
 for(auto mode:{Service::Up,Service::Down,Service::Stopped}){
  game.escalator.select(mode,false);
  game.visitEscalator();
  auto&m=hillside::machine(mode==Service::Down?23:5);
  check(game.player.mode==-3&&!game.player.flying,"not on walkway");
  check(dot(forward(game.player.yaw),m.d)*(mode==Service::Down?-1:1)>.999f,"facing away");
  check(dist(game.player.p,mode==Service::Down?m.b:m.a)<3.6f,"wrong landing");
  check(hillside::direction==(mode==Service::Up?1:mode==Service::Down?-1:0),"wrong service");
 }
 auto&m=hillside::machine(5);
 service.select(Service::Up,false);
 auto mid=m.tread(m.run*.6f,0);
 service.select(Service::Down,true);
 service.update(.01f,mid,-3);
 check(hillside::direction==1,"manual reversal dislodged passenger");
 service.update(.01f,hillside::start(1),-3);
 check(hillside::direction==-1,"manual setting lost at landing");
 game.ui.directory.open(game.rooms.data,game.player.p,"escalator");
 check(game.ui.directory.escalator(),"missing connection");
 auto point=CityMap::address(game.ui.directory,game.ui.directory.results.front());
 check(dist(point.at,hillside::start(-1))<.01f,"map sends passenger to wrong end");
 game.escalator.select(Service::Down,false);
 check(game.warp(point,false)&&game.player.mode==-3,"map lost opening to escalator");
 check(dist(game.player.p,hillside::start(-1))<.01f,"warp on wrong flight");
 std::cout<<"1,440 service minutes, four selections, deferred reversal and both arrival levels checked.\n";
}
