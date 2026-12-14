#pragma once
#include <algorithm>
#include <cmath>

// Only the colour and depth buffer sizes vary. Terrain selection, procedural
// features, physics ticks, temporal output and the UI stay at their usual settings.
struct RenderScale {
 bool automatic=false;
 int samples=0,skip=3,fastWindows=0;
 float elapsed=0,slowest=0;
 static float preset(int quality){return quality==0?.58f:quality==1?.84f:1.f;}
 void reset(){
  samples=0;elapsed=slowest=0;skip=3;fastWindows=0;
 }
 void toggle(int quality,float&ratio){
  automatic=!automatic;
  ratio=automatic?std::min(preset(quality),std::max(.4f,ratio)):preset(quality);
  reset();
 }
 void cycle(float&ratio){
  automatic=false;
  ratio=ratio>.84f?.84f:ratio>.67f?.67f:ratio>.50f?.50f:1.f;
  reset();
 }
 bool update(float dt,float&ratio,int quality){
  if(!automatic)return false;
  if(!std::isfinite(dt)||dt<=0||dt>1.f){reset();return false;}
  if(skip){--skip;return false;}
  // Discard the slowest frame in each window. One tile upload or an
  // unusually late presentation should not lower the image resolution.
  elapsed+=dt;slowest=std::max(slowest,dt);++samples;
  if(elapsed<.65f||samples<7)return false;
  float average=(elapsed-slowest)/(samples-1);
  samples=0;elapsed=slowest=0;
  float next=ratio;
  if(average>1.f/28.f){
   fastWindows=0;
   next=std::max(.4f,ratio-(average>1.f/22.f?.12f:.06f));
  }else if(average<1.f/38.f){
   if(++fastWindows>=3){
    next=std::min(preset(quality),ratio+.04f);
    fastWindows=0;
   }
  }else fastWindows=0;
  if(std::abs(next-ratio)<.001f)return false;
  ratio=next;skip=3;return true;
 }
};
