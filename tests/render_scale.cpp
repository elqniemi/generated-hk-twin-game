#include "render_scale.hpp"
#include <iostream>
#include <stdexcept>
int main(){
 auto check=[](bool pass){if(!pass)throw std::runtime_error("render scale regression");};
 for(int q=0;q<4;q++){
  RenderScale s;
  float ceiling=RenderScale::preset(q),ratio=ceiling;
  auto play=[&](int count,float dt){
   for(int i=0;i<count;i++){
    bool changed=s.update(dt,ratio,q);
    check(ratio>=RenderScale::minimum(q)&&ratio<=ceiling);
    if(changed)check(s.skip==3);
   }
  };
  play(128,.1f);check(ratio==ceiling);
  s.toggle(q,ratio);check(s.automatic);
  play(6,1.f/30);play(1,.18f);play(120,1.f/30);check(ratio==ceiling);
  play(120,1.f/15);check(ratio==RenderScale::minimum(q));
  play(50,1.f/60);check(ratio==RenderScale::minimum(q));
  play(160,1.f/35);check(ratio>RenderScale::minimum(q));
  auto stable=ratio;
  play(300,1.f/30);check(ratio==stable);
  play(2300,1.f/60);check(ratio==ceiling);
  play(120,1.f/29);check(ratio==ceiling);
  s.toggle(q,ratio);check(!s.automatic&&ratio==ceiling);
 }
 RenderScale manual;
 float ratio=1.f;
 for(float level:{.84f,.67f,.5f,1.f}){
  manual.cycle(ratio);check(!manual.automatic&&ratio==level);
 }
 std::cout<<"Scale limits, upload stalls, steady 30 Hz, recovery and manual presets passed\n";
}
