#pragma once
#include "macchina_car_geometry.hpp"

namespace macchina::car_detail {

// The largest lettering uses custom outlines. Keep a separate shape for
// each glyph so its vertices follow the curvature of the fairing.
inline void arc(Mesh&m,const Map&f,Paint p,vec2 c,vec2 r,vec2 inside,
                float begin=0,float end=turn,int steps=22){
 patch(m,steps,1,p,[&](int i,int j){
  float t=mix(begin,end,float(i)/steps);
  vec2 q=c+(j?inside:r)*vec2(cos(t),sin(t));return f(q.x,q.y);
 },end-begin==turn);
}
inline void lowerE(Mesh&m,const Map&f,Paint p){
 arc(m,f,p,{.406f,.38f},{.409f,.39f},{.147f,.176f},.08f,5.25f,22);
 decal(m,f,p,{{.304f,.405f},{.814f,.405f},{.814f,.315f},{.304f,.315f}});
 decal(m,f,p,{{.365f,.197f},{.59f,.197f},{.727f,.246f},{.727f,.061f},
              {.571f,.009f},{.382f,-.009f},{.32f,.022f}});
}
inline void lowerN(Mesh&m,const Map&f,Paint p,bool ascender){
 strip(m,f,p,0,0,.285f,ascender?1.f:.746f);
 decal(m,f,p,{{.181f,.61f},{.32f,.71f},{.426f,.761f},{.566f,.771f},{.671f,.748f},
              {.762f,.684f},{.808f,.578f},{.822f,.45f},{.822f,0},{.537f,0},
              {.537f,.413f},{.519f,.481f},{.481f,.518f},{.419f,.53f},{.354f,.513f},
              {.294f,.458f},{.22f,.342f}});
}
inline void mclaren(Mesh&m,const Map&base,float x,float y,float w,float h,bool chevron=true){
 // Normalised to the cap height. A slight rake and the stepped red accent
 // reflect the period wordmark across the engine cover and scuttle.
 auto f=scaleMap(base,x-w*.5f,y,w/5.91f,h,.105f*h);
 decal(m,f,ink,{{0,0},{.112f,1},{.451f,1},{.638f,.52f},{.853f,1},{1.174f,1},
  {1.249f,0},{.941f,0},{.921f,.511f},{.706f,0},{.525f,0},{.347f,.51f},{.303f,0}});
 arc(m,f,ink,{1.71f,.38f},{.43f,.39f},{.142f,.154f},.88f,5.395f);
 decal(m,f,ink,{{1.966f,.68f},{1.966f,.47f},{1.81f,.526f},{1.697f,.535f},
  {1.697f,.761f},{1.84f,.747f}});
 decal(m,f,ink,{{1.966f,.084f},{1.966f,.293f},{1.81f,.24f},{1.697f,.226f},
  {1.697f,0},{1.84f,.014f}});
 decal(m,f,ink,{{2.017f,0},{2.017f,1},{2.335f,1},{2.335f,.241f},{2.744f,.241f},{2.744f,0}});
 arc(m,f,ink,{3.132f,.38f},{.392f,.39f},{.124f,.144f});
 strip(m,f,ink,3.257f,0,3.548f,.745f);
 decal(m,f,ink,{{3.608f,0},{3.608f,.745f},{3.883f,.745f},{3.883f,.607f},
  {3.984f,.714f},{4.088f,.764f},{4.207f,.768f},{4.207f,.492f},{4.071f,.488f},
  {3.985f,.448f},{3.919f,.371f},{3.897f,.258f},{3.897f,0}});
 lowerE(m,scaleMap(f,4.201f,0,1,1),ink);
 lowerN(m,scaleMap(f,5.064f,0,1,1),ink,false);
 if(chevron)decal(m,f,red,{{5.344f,.883f},{5.748f,1.467f},{6.132f,1.467f},
                           {6.132f,.373f},{5.875f,.883f}});
}
inline void shellWord(Mesh&m,const Map&base,float x,float y,float w,float h){
 auto f=scaleMap(base,x-.5f*w,y,w/3.293f,h);
 decal(m,f,ink,{{.852f,.921f},{.717f,.983f},{.47f,1.013f},{.268f,.991f},{.113f,.926f},
  {.04f,.837f},{.018f,.712f},{.033f,.599f},{.106f,.514f},{.227f,.449f},
  {.526f,.363f},{.587f,.321f},{.576f,.266f},{.496f,.229f},{.358f,.225f},
  {.177f,.263f},{.03f,.331f},{.03f,.077f},{.225f,.014f},{.431f,-.012f},
  {.634f,.01f},{.782f,.068f},{.883f,.177f},{.91f,.304f},{.881f,.431f},
  {.806f,.525f},{.684f,.589f},{.372f,.682f},{.335f,.72f},{.365f,.769f},
  {.481f,.789f},{.652f,.763f},{.852f,.682f}});
 lowerN(m,scaleMap(f,.967f,0,1,1),ink,true);
 lowerE(m,scaleMap(f,1.841f,0,1,1),ink);
 strip(m,f,ink,2.704f,0,2.965f,1);strip(m,f,ink,3.028f,0,3.29f,1);
}
inline void shell(Mesh&m,const Map&base,const Map&top,float x,float y,float w,float h){
 auto f=scaleMap(base,x,y,w,h),g=scaleMap(top,x,y,w,h);
 vector<vec2> outline={{-.041f,0},{-.081f,.024f},{-.309f,.024f},{-.361f,.232f},{-.487f,.348f}};
 for(int j=0;j<=24;j++){
  float t=PI*(1.f-j/24.f);
  outline.push_back({.5f*cos(t),.447f+.553f*sin(t)});
 }
 outline.insert(outline.end(),{{.487f,.348f},{.361f,.232f},{.309f,.024f},{.081f,.024f},{.041f,0}});
 decal(m,f,0xc71b17,outline);
 for(int j=0;j<9;j++){
  float a=mix(.005f,PI-.005f,j/9.f)+.044f,b=mix(.005f,PI-.005f,(j+1)/9.f)-.044f;
  auto petal=[](float t){return vec2(.424f*cos(t),.41f+.514f*sin(t));};
  float l=.214f-j*.0535f;
  decal(m,g,0xffcb16,{{l+.025f,.09f},petal(a),petal(.5f*(a+b)),petal(b),{l-.026f,.09f}});
 }
}
inline void eight(Mesh&m,const Map&base,const Map&top,float x,float y,float w,float h,Paint face){
 // Draw the two touching bowls as one outline to avoid a bar across
 // the waist. The two inner contours leave the base paint visible.
 auto layer=[&](const Map&map,float shrink,Paint paint){
  const auto f=scaleMap(map,x,y,w,h);
  Outlines paths(3);
  auto ellipse=[&](int id,float y,float a,float b,float start,float end,int n){
   for(int j=0;j<n;j++){
    float angle=mix(start,end,float(j)/n);
    paths[id].push_back({a*cos(angle),y+b*sin(angle)});
   }
  };
  ellipse(0,.282f,.5f-shrink,.282f-shrink*.7f,1.055f,-PI-1.055f,24);
  ellipse(0,.749f,.46f-shrink,.251f-shrink*.7f,PI+1.012f,-1.012f,22);
  ellipse(1,.283f,.163f+shrink,.094f+shrink*.7f,0,turn,16);
  ellipse(2,.741f,.14f+shrink,.087f+shrink*.7f,0,turn,16);
  projectDecal(m,f,paint,paths);
 };
 layer(base,0,ink);layer(top,.041f,face);
}
} // namespace macchina::car_detail
