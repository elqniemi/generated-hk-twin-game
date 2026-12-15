#pragma once
#if defined(HARBOUR_FILM_MASTER)&&!defined(__EMSCRIPTEN__)
#include "night_uniform.hpp"
#include "night_recognition.hpp"
#include "ferry_deck.hpp"

// Native filming helper for One Frame Ahead. The director supplies local
// seconds before each frame, including on stills and repeated samples.
namespace night_walker {
enum class Shot { None, Register, Notice, Strip, Crossing, Portrait, Reverse };
inline Shot shot=Shot::None;
inline float seconds=0;
inline void take(Shot scene,float localSeconds){
 shot=scene;seconds=max(0.f,localSeconds);
}
inline bool checkoutShot(){return shot==Shot::Register||shot==Shot::Notice||shot==Shot::Strip;}
inline bool onBoard(){return shot==Shot::Portrait||shot==Shot::Reverse;}

inline void camera(Camera&,const mat4&);

// A reflection travels across the spectacles as the clerk looks up. Work
// in the till display's local axes. The luminous rows are below the focus
// plane of the camera, so integrate them as soft bands at the size of the
// physical screen and scanner in shop_counter.hpp.
inline vec4 counterLight(vec3 p,vec3 ray){
 if(ray.z<=.01f)return {};
 vec2 s=vec2(p-ray*(p.z/ray.z));
 auto edge=[](float d,float extent,float spread){
  return 1.f-smoothstep(extent-spread,extent+spread,abs(d));
 };
 float screen=edge(s.x,.166f,.016f)*edge(s.y,.1055f,.014f);
 float row=edge(s.y-.029f,.008f,.016f)*edge(s.x,.144f,.023f)+
           edge(s.y+.027f,.012f,.02f)*edge(s.x,.127f,.031f);
 float top=edge(s.y-.081f,.018f,.015f);
 float rule=edge(s.y-.059f,.003f,.013f);
 vec3 panel=mix(vec3(.18f,.61f,.59f),vec3(.76f,.99f,.861f),clamp(row+.35f*top,0.f,1.f));
 panel=mix(panel,vec3(.92f,.473f,.178f),.68f*rule);
 if(screen>.001f)return {panel,screen*(.076f+.16f*row+.041f*top+.053f*rule)};
 if(ray.y<-.01f){
  auto q=p-ray*((p.y+.22f)/ray.y);
  float band=edge(q.x-.36f,.0855f,.021f)*edge(q.z-.077f,.006f,.015f);
  if(band>.001f)return {.98f,.344f,.157f,.192f*band};
 }
 return {};
}

// Follow the three pictures from left to right with the irises. The face
// is skinned normally. Only the lids, cheeks and small muscles around the
// lips move relative to the head during the recognition shot.
inline void glance(const recognition::Actor&actor,const retail::FixtureMesh&counter,const Cycle::Pose&pose,
                   size_t start,float time,float raise){
 static const Cycle::Look look(employee,false);
 auto head=Cycle::headPose(pose[4],look,false);
 auto basis=mat3(counter.r,Y,counter.n);
 mat3 local=mat3(head),axes=basis*local;
 auto&skin=actor.crowd.people[0].mesh[0][Cycle::Body].samples;
 auto&m=counter.m;
 float blink=smoothstep(.439f,.506f,time)-smoothstep(.525f,.651f,time);
 float follow=smoothstep(.232f,.34f,time)+smoothstep(.872f,1.003f,time)+smoothstep(1.46f,1.572f,time);
 float forward=smoothstep(2.051f,2.209f,time);
 float strain=smoothstep(.62f,1.561f,time)-.71f*smoothstep(2.29f,2.869f,time);
 float lift=.00324f*raise+.00107f*strain;
 vec3 goal=mix(vec3(-.119f+.077f*follow,.948f,.793f),vec3(.179f,1.463f,2.18f),forward);
 mat3 aim[2];
 for(int i=0;i<2;++i){
  vec3 q((i?1.f:-1.f)*.0315f,1.6565f,.131f);
  vec3 d=unit(transpose(local)*(goal-head*vec4(q,1)));
  auto yaw=clamp(std::atan2(d.x,d.z),-.26f,.26f);
  auto pitch=clamp(-asin(clamp(d.y,-1.f,1.f)),-.116f,.249f);
  aim[i]=mat3(rotate(rotate(mat4(1),yaw,Y),pitch,X));
 }
 for(size_t j=0;j<skin.size();j++){
  auto&s=skin[j];auto p=s.p;
  if(s.a!=4||p.z<.073f)continue;
  auto&v=m.v[start+j];
  int side=p.x>0;
  if(s.slot==Cycle::Eye){
   vec3 q=p-vec3((side?1.f:-1.f)*.0315f,1.6565f,.131f);
   vec3 shifted=aim[side]*q;
   vec3 normal=aim[side]*s.n;
   if(s.n.z<-.9f){
    // Keep the reflection of the low till light on the corneal dome.
    // The four original catchlight vertices face into the eyeball.
    shifted.y-=.00219f;
    shifted.x+=.00079f;
    shifted.z+=.00033f;
    normal=-normal;
    v.color=Paint(0xfff5dc).pack();
    v.emit=1.08f;
   }else{
    auto radius=length(vec2(q));
    auto tint=s.c*vec3(1.09f,.985f,1.002f);
    if(radius>.0031f&&radius<.0055f)tint=vec3(117,64,33);
    v.color=Paint(tint/255.f,Cycle::Cornea).pack();
   }
   v.pos+=axes*(shifted-q-Z*(.012f*blink));
   v.normal=packSnorm4x8(vec4(unit(axes*normal),0));
  }else if(s.slot==Cycle::Skin){
   float x=abs(p.x),y=p.y-1.6565f;
   if(x>.078f||y>.075f||y<-.134f)continue;
   float area=smoothstep(.087f,.124f,p.z);
   float brow=exp(-sq((x-.027f)/.026f)-sq((y-.019f)/.012f));
   float lid=exp(-sq((x-.0315f)/.017f)-sq((y-.005f)/.006f));
   float lower=exp(-sq((x-.0315f)/.016f)-sq((y+.009f)/.011f));
   float jaw=(1.f-smoothstep(-.095f,-.073f,y))*(1.f-smoothstep(.022f,.051f,x));
   float drop=.00246f*smoothstep(1.44f,2.473f,time);
   float vy=lift*brow+(.0015f*raise-.0006f*strain)*lid+.00076f*strain*lower-drop*jaw;
   vec3 push(-sign(p.x)*brow*strain*.0012f,vy+blink*s.shape.w,.00133f*brow+.53f*blink*abs(s.shape.w));
   v.pos+=axes*(push*area);
  }
 }
 Camera cam;camera(cam,mat4(1));
 auto worldHead=basis*head;worldHead[3]+=counter.attendant();
 recognition::fringe(m,actor.wisps,cam,worldHead);
 // Fit low-iron prescription lenses to the rims. The register and
 // backstock light reflect across them at different grazing angles.
 const auto screen=counter.at(counter.tillX(),1.211f,counter.front-.406f);
 for(float side:{-1.f,1.f}){
  constexpr int facets=160,rings=52;
  const u32 stride=1+facets*rings;
  u32 center=u32(m.v.size());
  vector<vec4> reflections;
  reflections.reserve(stride);
  for(int ring=0;ring<=rings;ring++)for(int k=0;k<(ring?facets:1);k++){
   float a=2*PI*k/facets,radius=float(ring)/rings;
   float u=radius*sign(cos(a))*pow(abs(cos(a)),.67f);
   float v=radius*sign(sin(a))*pow(abs(sin(a)),.72f);
   float x=side*.035f+.0254f*u;
   auto p=vec3(x,1.655f+.0177f*v,.167f-.012f*sq(x/.062f)+.00183f*(1.f-sq(radius)));
   vec3 normal=unit(axes*vec3(6.244f*x+.126f*u,.182f*v,1.f));
   auto world=counter.attendant()+basis*(head*vec4(p,1));
   auto ray=reflect(unit(world-cam.eye),normal);
   reflections.push_back(counterLight(transpose(basis)*(world-screen),transpose(basis)*ray));
   float reflection=.63f*exp(-sq((ray.y+.34f)/.067f))+.89f*exp(-sq((ray.y-.267f)/.029f));
   auto tint=vec3(.096f,.16f,.143f)+vec3(.68f,.83f,.77f)*reflection;
   m.vertex(world,normal,{u,v},{tint,47,1.f});
  }
  // Use the ordinary soft decal falloff to blend a second, weak specular
  // image. Unlike the public glass material, this has no water or sky.
  m.v.reserve(m.v.size()+stride);
  for(u32 j=0;j<stride;j++){
   auto q=reflections[j];
   // Invert the smoothstep used by the radial decal, whose peak is .52.
   float t=.5f-sin(asin(1.f-2.f*clamp(q.w/.52f,0.f,1.f))/3.f);
   auto v=m.v[center+j];
   v.uv={.5f,.5f+.5f*sqrt(.93f*(1.f-t))};
   v.emit=0.f;v.color=Paint(vec3(q),SHADOW).pack();
   m.v.push_back(v);
  }
  for(u32 base:{center,center+stride})for(int k=0;k<facets;k++)for(int ring=0;ring<rings;ring++){
   u32 a=base+1+ring*facets+k,b=base+1+ring*facets+(k+1)%facets;
   if(!ring)m.transparent.insert(m.transparent.end(),{base,a,b});
   else m.transparent.insert(m.transparent.end(),{a-facets,a,b,b,b-facets,a-facets});
  }
 }
}

// The clerk looks up from the keys, stops scanning and leans towards the
// prints beyond the scanner. Keep both wrists and the packet on the till.
inline bool checkout(const Crowd&extras,const retail::FixtureMesh&counter){
 if(counter.piece.id!=employee)return false;
 if(shot==Shot::Crossing)return true;
 if(!checkoutShot())return false;
 const auto*actor=shot==Shot::Notice?&recognition::actor(extras):nullptr;
 const auto&crowd=actor?actor->crowd:wardrobe::cast(extras);
 bool react=shot==Shot::Notice||shot==Shot::Strip;
 float t=seconds;
 float phase=react?.753f+.094f*(1.f-exp(-(t+(shot==Shot::Notice?6.f:0.f))*.96f)):.073f+.136f*t;
 float raise=shot==Shot::Notice?smoothstep(2.17f,2.866f,t):0.f;
 retail::Cashier sale(crowd.people[0],false,phase,counter.tillX());
 if(react){
  float focus=shot==Shot::Strip?.288f*smoothstep(.04f,1.42f,t):.288f+.712f*smoothstep(.16f,1.179f,t);
  float hold=shot==Shot::Strip?0.f:smoothstep(1.43f,2.77f,t);
  auto&pose=sale.pose;
  vec3 neck=pose[4]*vec4(0,1.547f,.015f,1);
  auto tilt=rotate(rotate(rotate(mat4(1),.137f*focus-.037f*hold-.084f*raise,Y),
                   .321f*focus-.027f*hold-.192f*raise+.009f*sin(2.61f*t),X),-.065f*hold,Z);
  anatomy::pivot(pose[4],neck,mat3(tilt));
 }
 auto&m=counter.m;auto start=m.idx.size(),first=m.v.size();
 sale.draw(crowd,counter,employee,false,0,phase);
 // Apply the cloth trim before refining skin. The extra close-up
 // triangles never need testing against the shoulder stripes.
 wardrobe::tailor(m,start);
 if(actor){
  glance(*actor,counter,sale.pose,first,t,raise);
  recognition::detail(m,crowd.people[0],first,start);
 }
 return true;
}

// The actor catches warm edge light from the fluorescent backstock
// cabinet, and cooler green light reflected from the register display.
inline vec3 till(){return {513.13464f,5.08274f,-23.30161f};}
inline vec3 across(){return {.98205876f,0,-.18857515f};}
inline void fill(vector<Light>&lights){
 if(!checkoutShot())return;
 auto r=across(),n=out(r);
 lights.push_back({till()+Y*1.769f-r*.527f-n*.354f,{.361f,.315f,.179f},1.53f});
 lights.push_back({till()+Y*1.243f-r*.219f+n*.472f,{.054f,.167f,.123f},1.37f});
}

// The same enamel badge as the register rig, attached to its rolled chest.
inline void figure(Mesh&m,const Crowd&crowd,vec3 p,vec3 d,float phase,Cycle::Clip clip,
                   const Cycle::Pose&pose,const anatomy::Ground* pavement=nullptr){
 auto start=m.idx.size();
 auto axes=mat3(cross(Y,d),Y,d);
 crowd.people[0].draw(m,p,axes,phase,employee,false,0,clip,0,false,&pose,shirt,pavement);
 wardrobe::tailor(m,start);
 mat4x3 chest=axes*pose[2];
 vec3 q=p+chest*vec4(.078f,1.319f,.145f,1);
 vec3 right=unit(mat3(chest)*vec3(1,0,-.041f)),up=unit(mat3(chest)*vec3(0,1,-.166f));
 vec3 normal=unit(cross(right,up));
 m.box3(q,right*.087f,up*.036f,normal*.012f,0xf6ebd9);
 m.rect(q+normal*.007f-up*.009f,right*.087f,up*.008f,0xf06722);
 m.rect(q+normal*.008f+up*.005f,right*.058f,up*.005f,0x354147);
}

inline vec3 frontage(){return {512.269f,5.081f,-21.263f};}
inline vec3 track(){return out(across());}
inline vec3 position(){
 return frontage()-across()*1.52f+track()*((seconds-2.5f)*1.145f);
}
inline bool reserved(vec3 p){
 if(shot!=Shot::Crossing)return false;
 vec3 q=p-frontage();
 // Keep the crossing lane open throughout the shot. Excluding only the
 // immediate capsule would make a passer-by pop away in the middle.
 return abs(q.y)<.96f&&abs(dot(q,track()))<6.45f&&abs(dot(q,across())+1.52f)<1.296f;
}
inline void walk(Mesh&m,const Crowd&extras,const anatomy::Ground&ground){
 if(shot!=Shot::Crossing)return;
 const auto&crowd=wardrobe::cast(extras);
 vec3 p=position();p.y=ground(p)+.013f;
 float phase=.122f+seconds*1.145f/1.30f;
 auto pose=Cycle::sample(crowd.people[0].motion[Cycle::Walk],phase);
 float glance=smoothstep(.47f,1.47f,seconds)-smoothstep(2.121f,3.719f,seconds);
 auto neck=pose[4]*vec4(0,1.55f,.015f,1);
 auto turn=rotate(rotate(mat4(1),-.235f*glance,Y),.081f+.027f*sin(2.87f*seconds),X);
 anatomy::pivot(pose[4],neck,mat3(turn));
 figure(m,crowd,p,track(),phase,Cycle::Walk,pose,&ground);
}

inline bool featured(const ferry::Spec&v,float distance){
 return onBoard()&&v.kind==ferry::Vessel::Star&&distance<13.f;
}
inline bool reserved(const ferry::Spec&v,float distance,vec3 p){
 return featured(v,distance)&&p.y<v.upper&&p.x>0&&abs(p.z-5.516f)<4.2f;
}
inline vec3 marker(){return {3.602f,ferry::spec(ferry::Vessel::Star).deck,6.081f};}

inline Cycle::Pose lean(const Cycle&rig,float phase){
 using namespace anatomy;
 auto pose=Cycle::sample(rig.motion[Cycle::Idle],phase);
 auto waist=pose[0]*vec4(0,.935f,.01f,1);
 float bend=.211f+.009f*sin(phase*6.28f);
 auto lean=rotate(rotate(mat4(1),bend,X),-.061f,Z);
 pivot(pose[1],waist,mat3(rotate(mat4(1),bend*.58f,X)));
 for(int j:{2,3,4})pivot(pose[j],waist,mat3(lean));
 vec3 neck=pose[4]*vec4(0,1.548f,.015f,1);
 float look=-.396f-.115f*smoothstep(.20f,.67f,phase);
 pivot(pose[4],neck,mat3(rotate(rotate(rotate(mat4(1),look,Y),-.111f,X),.093f,Z)));

 // The rail is an actual 45 mm tube at deck + 1.157 m. Reach it with
 // both hands. The fingers curl over the tube while the weight transfer
 // moves the elbows and shoulders independently of those two anchors.
 float rail=ferry::deck::sideWall(ferry::spec(ferry::Vessel::Star),false)-.119f-marker().x;
 for(int side:{0,1}){
  float s=side?-1.f:1.f;
  auto limb=arm(false,s);
  int j=side?12:5;
  auto shoulder=pose[2]*vec4(limb.root,1);
  auto target=vec3(s*(side?.238f:.287f),1.233f,rail-(side?.077f:.075f));
  auto wrist=limb.solve(pose[j],pose[j+1],shoulder,target,{s*.324f,-.787f,-1});
  vec3 finger(s*.54947f,1.02577f,.29429f);
  auto palm=basis(finger-limb.tip,vec3(-s*.02868f,.0328f,.05989f));
  auto hand=basis(Z-X*(.169f*s)-Y*.047f,-X*s)*transpose(palm);
  pose[j+2]=place(hand,limb.tip,wrist);
  if(!side)pose[24]=pose[j+2];
  auto curl=mat3(rotate(mat4(1),1.06f,X))*hand;
  pose[j+3]=pose[22+side]=place(curl,finger,wrist+hand*(finger-limb.tip));
 }
 return pose;
}
inline void aboard(Mesh&m,const Crowd&extras,const ferry::Spec&v,float distance){
 if(!featured(v,distance)||shot!=Shot::Portrait)return;
 const auto&crowd=wardrobe::cast(extras);
 float phase=.147f+seconds*.126f;
 auto pose=lean(crowd.people[0],phase);
 figure(m,crowd,marker(),X,phase,Cycle::Idle,pose);
}
inline void fill(vector<Light>&lights,const ferry::Spec&v,float distance,const mat4&frame){
 if(!featured(v,distance))return;
 auto point=[&](vec3 p){return vec3(frame*vec4(p,1));};
 lights.push_back({point(marker()+vec3(-.43f,2.24f,.56f)),{.264f,.158f,.071f},2.12f});
 lights.push_back({point(marker()+vec3(.69f,1.76f,-.663f)),{.079f,.173f,.238f},2.51f});
}

inline void lens(Camera&cam,const mat4&frame,vec3 eye,vec3 target,float fov){
 cam.eye=vec3(frame*vec4(eye,1));cam.dir=unit(mat3(frame)*(target-eye));
 cam.nearPlane=.045f;cam.fov=fov;cam.roll=0;cam.interior=0;
}
inline void camera(Camera&cam,const mat4&frame=mat4(1)){
 float t=seconds;
 if(shot==Shot::Portrait){
  auto p=marker();
  float push=smoothstep(0.f,4.73f,t);
  lens(cam,frame,p+vec3(-2.104f+.192f*push,1.606f,-.187f+.041f*push),p+vec3(.21f,1.411f,-.214f),29.5f);
 }else if(shot==Shot::Reverse){
  float spin=smoothstep(.592f,2.927f,t);
  vec3 eye=marker()+vec3(.158f-.182f*spin,1.632f+.036f*spin,-.056f*sin(PI*spin));
  vec3 aim=vec3(3.0275f,2.161f,5.516f)-eye;
  float yaw=mix(.063f,atan(aim.z,aim.x),spin);
  float pitch=mix(-.037f,atan(aim.y,length(flat(aim))),smoothstep(1.16f,3.071f,t));
  lens(cam,frame,eye,eye+vec3(cos(yaw)*cos(pitch),sin(pitch),sin(yaw)*cos(pitch)),50.f);
  cam.roll=-.048f*sin(PI*spin);
 }else if(shot==Shot::Crossing){
  vec3 origin=frontage(),d=track(),n=-across();
  lens(cam,mat4(1),origin+d*(-1.16f-.171f*t)+Y*1.427f+n*8.94f,
       origin+d*((t-2.5f)*.81f)+Y*1.664f+n*.16f,30.75f);
 }else if(shot==Shot::Register||shot==Shot::Notice){
  auto at=[](float x,float y,float z){return till()+across()*x+Y*y+out(across())*z;};
  if(shot==Shot::Register){
   float u=smoothstep(0.f,5.f,t);
   // Skim the prep shelf just ahead of the steam cabinet. The same
   // sub-metre service aisle is used when the till faces the street.
   lens(cam,mat4(1),at(.471f+.053f*u,1.736f-.038f*u,-.226f+.033f*u),
        at(.006f-.074f*u,1.346f-.063f*u,.377f-.022f*u),58.f-2.85f*u);
  }else{
   float u=smoothstep(0.f,3.f,t);
   lens(cam,mat4(1),at(.371f-.167f*u,1.476f-.031f*u,.836f-.221f*u),
        at(.012f,1.566f+.019f*u,.199f),31.f-4.61f*u);
  }
 }
}
}
#endif
