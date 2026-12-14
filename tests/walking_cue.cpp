#include "walking_cue.hpp"
#include <iostream>

int main(){
 try{
  auto expect=[](const WalkingCue&cue, WalkingCue::Kind expected,const char*message){
   if(cue.kind!=expected)throw std::runtime_error(string(message)+" returned "+cue.title());
   if(!std::isfinite(cue.remaining)||!std::isfinite(cue.bearing))throw std::runtime_error("Invalid indoor cue");
  };
  using W=WalkingCue;
  vec3 p(0);
  auto test=[&](vector<vec3> points,vec3 look=-Z){return W::find(Path{points},p,look,nullptr);};
  expect(test({-9.f*Z}),W::Follow,"Straight path");
  expect(test({-1.6f*Z,-3.f*Z}),W::Finish,"Near destination");
  expect(test({-5.f*Z,5.f*X-5.f*Z}),W::Right,"Right corner");
  expect(test({-5.f*Z,-5.f*X-5.f*Z}),W::Left,"Left corner");
  expect(test({-5.f*Z,5.f*X-5.f*Z},Z),W::Face,"Looking away");
  expect(test({-2.f*Z,-5.f*Z+1.5f*Y}),W::Rise,"Upstairs");
  expect(test({-8.f*Z,-12.f*Z-1.5f*Y}),W::Descend,"Downstairs");
  expect(test({-1.f*Z,-2.f*Z+.15f*X,-2.05f*Z+.14f*X,-11.f*Z}),W::Follow,"Survey kink");
  Metro m;string packed(20,0);Reader data(packed);Feature lift(data);lift.p={-5.f*Z,-5.f*Z+12.f*Y};m.lifts.push_back(&lift);
  Path up{lift.p,17,"Platform 3",1};
  expect(W::find(up,p,-Z,&m),W::LiftUp,"Approaching lift");
  up.points.erase(up.points.begin());
  auto here=W::find(up,-5.f*Z,-Z,&m);
  expect(here,W::LiftUp,"Standing in lift");
  if(here.title().substr(0,1)!="E")throw std::runtime_error("Missing action at lift");
  std::cout<<"Turns, stairs, facing, lift and arrival cues passed\n";
 }catch(std::exception&e){std::cerr<<e.what()<<"\n";return 1;}
}
