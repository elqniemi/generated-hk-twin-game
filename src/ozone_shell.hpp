#pragma once
#include "ozone_design.hpp"

namespace ozone::design {
// A paired brass portal identifies the hotel transfer both on the public
// walk beside Elements and in the recessed lobby off the cocktail lounge.
inline void entrance(const Bench&b,bool lower){
 auto&m=b.m;
 Paint dark{0x27212a,METAL},edge{0x967243,METAL},trim{0xc09762,METAL};
 Paint warm{0xffdca2,PLAIN,1.81f},indigo{0x3d61fc,PLAIN,1.67f};
 b.box(0,1.693f,-.062f,3.719f,3.527f,.133f,{0x39343b,STONE});
 b.box(0,1.287f,.007f,2.38f,2.627f,.049f,dark);
 for(int sign:{-1,1}){
  float s=float(sign);
  b.box(s*.491f,1.242f,.041f,.968f,2.536f,.027f,{0x9b805b,METAL});
  b.box(s*.031f,1.242f,.059f,.023f,2.511f,.011f,edge);
  b.box(s*.557f,1.215f,.059f,.046f,2.454f,.011f,edge);
  b.box(s*.607f,1.215f,.062f,.009f,2.454f,.013f,trim);
  b.box(s*1.057f,1.274f,.043f,.126f,2.586f,.156f,edge);
  b.box(s*1.115f,1.29f,.119f,.023f,2.562f,.022f,warm);
  b.box(s*1.479f,1.301f,.047f,.594f,2.553f,.078f,{0x302a34,METAL});
  for(float x:{1.23f,1.266f,1.695f,1.737f})
   b.box(s*x,1.301f,.086f,.016f,2.553f,.013f,trim);
  b.box(s*1.819f,1.664f,.047f,.048f,3.438f,.153f,trim);
  b.box(s*1.778f,1.687f,.111f,.02f,3.382f,.016f,indigo);
 }
 b.box(0,2.919f,.026f,3.531f,.644f,.116f,dark);
 b.box(0,3.273f,.054f,3.551f,.06f,.118f,trim);
 b.box(0,2.564f,.048f,3.532f,.071f,.158f,edge);
 b.box(0,2.535f,.128f,2.131f,.027f,.032f,warm);
 b.label(0,2.992f,.093f,2.494f,.327f,"O Z O N E",0xffd29a,1.391f);
 b.label(0,2.716f,.092f,2.742f,.095f,"T H E    R I T Z - C A R L T O N",0xf4e7ca,.638f);
 b.box(1.476f,1.353f,.098f,.237f,.512f,.039f,trim);
 b.box(1.476f,1.433f,.119f,.192f,.253f,.009f,{0x211e21,PLAIN});
 b.label(1.476f,1.484f,.128f,.168f,.076f,lower?"118":"G",0xffdea6,1.891f);
 for(int s:{-1,1}){
  vec3 p=b.at(1.476f,1.396f,.133f),d=b.r*(s*.04f)+Y*(lower?-.031f:.031f);
  m.bar(p,p+d,.013f,.009f,warm);
 }
 vec3 p=b.at(1.476f,1.197f,.138f);
 m.circle(p,b.r*.047f,Y*.047f,warm,16);
 m.circle(p+b.n*.004f,b.r*.036f,Y*.036f,dark,16);
 b.label(-1.475f,1.789f,.093f,.34f,.204f,"118",0xffdac2,.921f);
 b.label(-1.475f,1.601f,.093f,.314f,.054f,lower?"SKY  BAR":"LIFT",0xffdbc9,.713f);
 b.box(0,.018f,.062f,2.299f,.043f,.189f,edge);
}
inline void lobbyWall(const Bench&b,float side){
 auto&m=b.m;
 Paint slate{0x2a2530,STONE},brass{0xb58a52,METAL},edge{0x715031,METAL};
 Paint light{0xffd294,PLAIN,1.67f};
 float x=3.116f*side;
 b.box(x,1.623f,-.046f,2.52f,3.763f,.134f,slate);
 b.box(x,.112f,.039f,2.521f,.199f,.089f,edge);
 b.box(x,3.287f,.035f,2.515f,.217f,.083f,edge);
 for(int j=0;j<=15;j++){
  float u=(1.887f+j*.163f)*side;
  b.box(u,1.701f,.047f,.027f,2.946f,.052f,j%4?edge:brass);
 }
 b.box(x,1.652f,.071f,1.971f,2.563f,.032f,brass);
 b.box(x,1.652f,.085f,1.932f,2.519f,.034f,{0x181921,METAL});
 // The small salon plaques borrow the irregular cell pattern on the
 // soffit upstairs. There are no photographs or external logos.
 for(int upper:{0,1}){
  float y=upper?2.135f:.432f;
  cells({x-.956f,y},{x+.956f,y+.714f},6,2,2366u+upper,[&](const Cell&c){
   c.pairs([&](vec2 a,vec2 v){
    if(a.x>v.x)return;
    m.bar(b.at(a.x,a.y,.109f),b.at(v.x,v.y,.109f),.009f,.011f,edge);
   });
   auto q=b.at(c.center.x,c.center.y,.113f);
   float d=.015f+.01f*(c.id%3);
   m.rect(q,(b.r+Y)*d,(b.r-Y)*d,{0xe4b877,PLAIN,.476f});
  });
 }
 b.box(x,1.628f,.11f,1.854f,.914f,.009f,slate);
 b.label(x,1.887f,.119f,1.681f,.197f,side<0?"THE RITZ-CARLTON":"L E V E L   1 1 8",0xe6c6a9,.871f);
 b.label(x,1.663f,.119f,1.587f,.127f,side<0?"香港麗思卡爾頓酒店":"高空酒吧   /   觀景露台",0xfee8c9,.786f);
 b.box(x,1.509f,.114f,1.264f,.014f,.016f,brass);
 b.label(x,1.353f,.12f,1.384f,.081f,side<0?"W E S T    K O W L O O N":"B A R    /    T E R R A C E",0xf3ddc2,.752f);
 b.box(4.271f*side,1.699f,.052f,.119f,3.271f,.078f,brass);
 b.box(4.263f*side,1.698f,.098f,.034f,3.269f,.018f,light);
}
inline Mesh lobby(){
 Mesh m;
 Bench b(m,threshold(),rightOf(-forward(streetYaw())));
 entrance(b,true);
 for(float side:{-1.f,1.f})lobbyWall(b,side);
 Paint brass{0xb68753,METAL},dark{0x24212a,METAL};
 b.box(0,3.522f,.596f,8.936f,.214f,1.413f,dark);
 b.box(0,3.531f,1.306f,8.956f,.135f,.032f,brass);
 b.box(0,3.398f,1.271f,8.931f,.034f,.064f,{0x5079ff,PLAIN,1.737f});
 b.box(0,3.393f,.36f,8.831f,.04f,.037f,{0xffd9a1,PLAIN,1.681f});
 for(int j=0;j<52;j++)b.box((j-25.5f)*.169f,3.401f,.824f,.015f,.046f,.844f,brass);
 for(float x:{-3.041f,-1.426f,0.f,1.426f,3.041f}){
  vec3 q=b.at(x,3.355f,.837f);
  m.tube(q,q+Y*.094f,.114f,.127f,dark,12);
  m.circle(q-Y*.002f,b.r*.091f,b.n*.091f,brass,12);
  m.circle(q-Y*.005f,b.r*.073f,b.n*.073f,{0xffe6c2,PLAIN,2.45f},12);
 }
 // Fit the bronze threshold grille to the public walking surface.
 for(int j=0;j<13;j++){
  float z=.176f+.036f*j;
  auto p=[&](float x,float a){return db.floorPoint(b.at(x,0,a),.202f);};
  m.quad(p(-1.134f,z),p(1.134f,z),p(1.134f,z+.036f),p(-1.134f,z+.036f),j%2?dark:brass);
 }
 return m;
}
inline void hall(Mesh&m){
 constexpr float half=1.861f;
 entrance(Bench(m,{liftX,0,liftZ},X),false);
 m.block({liftX,3.489f,(liftZ+back)*.5f},3.748f,.144f,back-liftZ,{0x474050,Mirror});
 m.block({liftX,3.323f,back-.021f},3.743f,.173f,.17f,bronze);
 m.block({liftX,3.812f,back-.02f},3.744f,.82f,.146f,black);
 for(int sign:{-1,1}){
  float x=liftX+sign*half;
  m.block({x,1.717f,(liftZ+back)*.5f},.123f,3.579f,back-liftZ,{0x583736,Wood});
  for(int j=0;j<20;j++){
   float z=liftZ+(back-liftZ)*((j+.5f)*.05f);
   m.block({x-.064f*sign,1.739f,z},.095f,3.411f,.024f,j%5?bronze:gold);
  }
  m.block({x,1.7f,back+.052f},.171f,3.437f,.116f,gold);
  m.block({x-sign*.121f,3.401f,.5f*(liftZ+back)},.079f,.064f,back-liftZ,{0xffd591,PLAIN,1.858f});
 }
 m.text({liftX,3.104f,back+.123f},X,Y,.124f,"L I F T     /     G",{0xf7dfaf,LABEL,1.31f},1.719f);
 m.block({liftX,3.126f,back+.023f},3.66f,.268f,.139f,black);
 m.light({liftX,2.94f,liftZ+1.236f},{.88f,.473f,.233f},3.488f);
}
// The cut corners follow the hotel's surveyed crown, so the terrace
// balustrade looks directly down the tapered south face of the tower.
inline vector<vec2> terraceOutline(){
 return {{-width,front},{width,front},{width,corner-width},
         {corner-rim,rim},{rim-corner,rim},{-width,corner-width}};
}
inline void screen(Mesh&m,vec3 a,vec3 b,float h,bool outside){
 vec3 r=unit(b-a),n=out(r);
 float span=distance(a,b);
 int count=max(1,int(ceil(span/2.258f)));
 if(outside&&abs(a.z-rim)<.01f&&abs(b.z-rim)<.01f&&!(count%2))count++;
 float pitch=span/count;
 auto base=.5f*(a+b);
 Paint finish=outside?steel:bronze;
 m.box(base+Y*.037f,r,span,.081f,.093f,finish);
 m.box(base+Y*(h-.05f),r,span,.096f,.122f,finish);
 for(int i=0;i<count;i++){
  vec3 joint=a+r*(i*pitch),center=joint+r*(pitch*.5f);
  vec3 post=joint+Y*(h*.5f);
  if(!outside||!i)m.box(post,r,outside?.053f:.064f,h,.079f,finish);
  else m.box(post,r,.012f,h,.018f,{0x798692,METAL});
  m.pane(center+Y*(h*.5f),r*(pitch-.012f),Y*(h-.144f),{outside?0x243442u:0x394556u,47,outside?2.f:1.f});
  if(outside){
   for(float y:{.19f,1.044f}){
    for(float side:{-1.f,1.f}){
     vec3 q=joint+Y*y+r*(side*.079f);
     if(!i&&side<0)continue;
     m.rod(q-n*.029f,q+n*.029f,.017f,steel,6);
    }
    if(i)m.box(joint+Y*y,r,.211f,.047f,.054f,steel);
   }
  }else if(i==count/2){
   // Slim, etched bands make a full-height sliding panel legible.
   for(int k=-3;k<=3;k++){
    vec3 d=center+Y*1.23f+r*(k*.071f);
    m.rect(d,(r+Y)*.011f,(Y-r)*.011f,{0xb6b8bf,PLAIN,.217f});
   }
  }
 }
 if(outside){
  m.box(base+Y*.147f,r,span,.235f,.164f,{0x312e3d,Basalt});
  m.box(base+Y*.252f-n*.076f,r,span,.037f,.034f,{0xffd6a1,PLAIN,.974f});
  m.rod(a+Y*1.058f,b+Y*1.058f,.029f,steel,10);
 }else m.box(b+Y*(h*.5f),r,.063f,h,.078f,finish);
}
inline void outer(Mesh&m){
 auto outline=terraceOutline();
 vector<vec3> plane;
 for(vec2 q:outline)plane.push_back(xyz(q));
 m.polygon(plane,{},{0x6a6265,Deck});
 for(size_t i=1;i<plane.size();i++){
  vec3 a=plane[i],b=plane[(i+1)%plane.size()];
  screen(m,a,b,4.291f,true);
  m.box((a+b)*.5f-Y*.368f,unit(b-a),length(b-a),.762f,.241f,{0x3b4149,PLATE});
  for(float t=.144f;t<1;t+=.28f)m.light(mix(a,b,t)+Y*.374f,{.261f,.129f,.068f},1.813f);
 }

}
inline void shell(Mesh&m,int quality){
 horizontal(m,{0,.5f*(back+front)},-.007f,width*2,front-back,gold);
 horizontal(m,{liftX,.5f*(liftZ+back)},0,3.722f,back-liftZ,black);
 cells({-width,back},{width,front},24,11,1663231u,[&](const Cell&c){
  RNG r(c.id);
  auto tint=Paint(black.c*r.range(.813f,1.123f),Inlay);
  // Distance to the cut edge is affine on each triangle. A fragment
  // footprint can integrate the actual 8 mm brass joint at any angle.
  c.pairs([&](vec2 a,vec2 b){
   float altitude=abs(dot(vec2(b.y-a.y,a.x-b.x),a-c.center))/length(b-a);
   u32 j=m.v.size();
   m.vertex(xyz(a),Y,{0,0},tint);m.vertex(xyz(b),Y,{0,0},tint);
   m.vertex(xyz(c.center),Y,{altitude,0},tint);m.idx.insert(m.idx.end(),{j,j+1,j+2});
  });
 });
 ceiling(m,quality);
 for(auto c:columns)pillar(m,c,quality);
 hall(m);outer(m);
 for(int side:{-1,1}){
  float s=float(side);
  float low=side<0?-width:liftX+1.861f,high=side<0?liftX-1.861f:width;
  m.block({.5f*(low+high),2.073f,back-.061f},high-low,4.35f,.131f,{0x47312f,Wood});
  for(float x=low+.195f;x<high;x+=.19f)
   m.block({x,2.071f,back+.013f},.042f,4.249f,.053f,{0x3b2729,Wood});
  m.block({.5f*(low+high),.112f,back+.056f},high-low,.213f,.077f,bronze);
  screen(m,{s*width,0,back},{s*width,0,front},4.216f,false);
  screen(m,{s*1.632f,0,front},{s*10.611f,0,front},3.171f,false);
  screen(m,{s*13.309f,0,front},{s*width,0,front},3.171f,false);
  for(float x:{1.632f,10.611f,13.309f}){
   m.block({s*x,1.541f,front},.082f,3.082f,.167f,gold);
   m.block({s*x,1.541f,front-.093f},.034f,3.082f,.031f,{0xffdaae,PLAIN,.672f});
  }
 }
 m.block({0,3.669f,front},2*width,1.081f,.214f,{0x302636,Mirror});
 m.block({0,3.172f,front},2*width,.083f,.297f,bronze);
 m.block({0,3.348f,front-.113f},2*width,.033f,.051f,{0x517cee,PLAIN,.916f});
 for(float x:{0.f,-11.96f,11.96f}){
  m.block({x,3.336f,front-.123f},1.776f,.327f,.067f,black);
  m.text({x,3.348f,front-.168f},-X,Y,.103f,"T E R R A C E",{0xffe6c6,LABEL,.874f},1.48f);
  m.text({x,3.345f,front+.171f},X,Y,.124f,"O Z O N E   /   1 1 8",{0xffe6c6,LABEL,.823f},1.782f);
  m.block({x,.008f,front},x?2.611f:3.227f,.016f,.221f,bronze);
 }
}
} // namespace ozone::design
