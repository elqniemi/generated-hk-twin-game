#pragma once
namespace nature {
// Illustrative wayfinding at mapped junctions. Orientation follows outbound
// trails. Do not invent distance-post IDs or give synthetic distances.
inline void finger(Mesh&m,vec3 p,vec3 direction,const string&label,float len,u32 color){
 vec3 r=unit(direction),n=out(r);
 vec3 a=p-r*.14f,b=a+r*len;
 m.box((a+b)*.5f,r,len,.287f,.084f,{color});
 for(float side:{-1.f,1.f}){
  vec3 shift=n*side*.043f;
  m.tri(b+shift-Y*.1435f,b+shift+r*.165f,b+shift+Y*.1435f,color);
  vec3 text=(a+b)*.5f+shift+n*side*.006f+r*.025f;
  m.sign(text,r*side,len-.19f,.237f,label,0xfff0cc,.135f);
  for(float y:{-.09f,.09f})m.circle(a+r*.044f+shift+Y*y,r*.015f,Y*.015f,chrome,6);
 }
 for(float y:{-.1435f,.1435f}){
  vec3 v=b+Y*y,w=b+r*.165f;
  m.quad(v-n*.042f,v+n*.042f,w+n*.042f,w-n*.042f,color);
 }
}
inline void junction(Mesh&m,vec3 pos,bool peak){
 vec3 p=db.floorPoint(pos);
 m.block(p+Y*.064f,.322f,.32f,.326f,{0xaea490,CONCRETE});
 m.block(p+Y*1.285f,.131f,2.52f,.131f,{0x876945,bark});
 m.block(p+Y*2.56f,.164f,.067f,.164f,0x423629);
 if(peak){
  finger(m,p+Y*2.31f,{-7,0,-9},"盧吉道|Lugard Road",1.33f,0x314936);
  finger(m,p+Y*1.97f,{-9,0,4},"夏力道|Harlech Road",1.39f,0x314936);
  finger(m,p+Y*1.63f,{10,0,2},"凌霄閣|Peak Tower",1.28f,0x764b27);
 }else{
  finger(m,p+Y*2.31f,{-.81f,0,-.59f},"紅香爐峰|Red Incense Burner Summit",1.83f,0x674529);
  finger(m,p+Y*1.97f,{1,0,-.31f},"金督馳馬徑|Sir Cecil's Ride",1.45f,0x294836);
  finger(m,p+Y*1.63f,{.4f,0,1},"蓮花宮山|Lin Fa Kung Hill",1.34f,0x294836);
 }
 // Location plaque sits below the rotating direction boards.
 vec3 r=peak?unit(vec3(.83f,0,-.55f)):unit(vec3(1,0,.25f)),n=out(r);
 m.box(p+Y*1.12f,r,.67f,.297f,.153f,0x473825);
 for(float s:{-1.f,1.f}){
  vec3 q=p+Y*1.12f+n*.081f*s;
  m.rect(q,r*.65f*s,Y*.274f,0xf5ebca);
  m.sign(q+n*.006f*s,r*s,.58f,.216f,peak?"港島徑|Hong Kong Trail":"爐峰坳|Lo Fung Au",0x293926,.04f);
 }
}
inline void lookout(Mesh&m){
 // Low, weathered granite shelves either side of the loop around trig 144.
 // Keep the mapped trail and the survey pillar clear.
 constexpr vec3 slabs[]={{3333.7f,1.10f,4061.1f},{3336.1f,1.47f,4060.2f},
   {3331.8f,1.33f,4066.6f},{3329.5f,1.28f,4060.8f},{3327.4f,1.52f,4065.5f},
   {3340.2f,1.26f,4062.8f},{3334.5f,.97f,4067.3f},{3338.9f,.89f,4069.1f}};
 for(auto point:slabs){
  float size=point.y;vec3 p=db.floorPoint(point);
  u32 id=slot(p);
  rock(m,p-Y*size*.14f,id,size,.59f);
  for(int j=0;j<4;j++){
   RNG rng(id+u32(j));vec3 d=forward(rng.f()*2*PI);
   vec3 q=db.floorPoint(p+d*size*.85f);
   if(j%2)shrub(m,q,id+j,rng.range(.19f,.52f),10,2);
   else rock(m,q,id+j,rng.range(.16f,.53f),.7f);
  }
 }
}
} // namespace nature
