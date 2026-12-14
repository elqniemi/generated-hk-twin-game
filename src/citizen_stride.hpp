#pragma once
#include "pose_chain.hpp"
#include <functional>

namespace anatomy {
using Ground=std::function<float(vec3)>;
// Applied after foot plant and pose blending, so clearance follows the
// moving hand and the actual rim instead of the centre of the route.
using CanopySpace=std::function<float(vec3 carrier,vec3 rim,float radius)>;
struct Umbrella {
 static constexpr float rimHeight=.694f,radius=.568f;
 float open=1.f,fold=0.f;
 void fit(mat4x3&shaft,vec3 p,const mat3&frame,float width,const CanopySpace&space){
  vec3 rim=p+shaft[3]+shaft[1]*rimHeight;
  width*=radius;
  float target=space(p,rim,width);
  // As the runner descends the rim also follows the leaning shaft.
  // Reserve its lateral sweep before applying the spoke deformation.
  float sweep=.395f*length(horiz(shaft[1]))/width;
  open=clamp(target-sweep*(1.f-smoothstep(.246f,.556f,target)),.042f,1.f);
  fold=1.f-smoothstep(.046f,.267f,open);
  if(open<.49f){
   // Move the canopy to the hand's side as it closes. Keep the runner
   // beside the face on a line from the grip towards the upper arm.
   vec3 side=unit(frame[0])*.272f+unit(frame[2])*.181f;
   vec3 carry=unit(Y+(side-horiz(shaft[3]))/.65f);
   auto before=unit(shaft[1]);
   auto axis=cross(before,carry);
   float angle=float(atan2(length(axis),dot(before,carry)))*(1.f-smoothstep(.13f,.49f,open));
   pivot(shaft,shaft[3],mat3(rotate(mat4(1),angle,unit(axis,X))));
   if(open>.042f){
    // A passing elbow can still move a partially folded panel towards
    // the neighbour. Limit the width at its new height once more.
    vec3 carried=p+shaft[3]+shaft[1]*(rimHeight-.394f*fold);
    open=clamp(space(p,carried,width)-.013f,.042f,open);
   }
  }
 }
 void shape(vec3&pos,vec3&normal)const{
  // Fold the cloth and its supporting ribs around the shaft together.
  // Retain the spoke length in the closed pose. Leave the fixed pole,
  // ferrule and hand grip alone.
  if(pos.y<.55f)return;
  float r2=sq(pos.x)+sq(pos.z);
  if(r2<.00012f){
   if(abs(pos.y-.649f)<.016f)pos.y-=.388f*fold;
   return;
  }
  float drop=.905f-pos.y;
  float span=sqrt(sq(drop)+(1.f-sq(open))*r2);
  pos.y=mix(pos.y,.905f-span,fold);
  // Cofactors of the squeeze and drop transform. Keep the specular
  // lobe normal to the cloth even on a nearly vertical folded panel.
  float ny=normal.y;
  normal*=mix(1.f,drop/span,fold);
  normal+=horiz(pos)*(ny*fold*(1.f-sq(open))/span);
  normal.y=ny*open;
  pos.x*=open;pos.z*=open;
 }
};
inline Limb leg(bool female,float sign){
 if(female)return {{sign*.09914f,.85576f,.02392f},{sign*.14217f,.46635f,.05085f},{sign*.17714f,.07003f,.02419f}};
 return {{sign*.11117f,.93515f,-.01209f},{sign*.15532f,.50724f,.02339f},{sign*.19926f,.07277f,.01210f}};
}

// Store the supporting points of the rendered outsole, including toe-off
// and heel-strike. This is measured once for each LOD at load time.
struct Sole {
 array<vec3,8> rim{};
 template<class Samples>
 void fit(const Samples&body,int foot){
  int i=0;
  for(float pitch:{-.96f,-.23f,0.f,.31f})for(float roll:{-.037f,.037f}){
   float bottom=1e6f;
   for(auto&v:body){
    if(v.a!=foot||v.w>.001f||v.p.y>.108f)continue;
    float h=v.p.y+pitch*v.p.z+roll*v.p.x;
    if(h<bottom){bottom=h;rim[i]=v.p;}
   }
   ++i;
  }
 }
 float low(const mat4x3&pose,vec3 normal=Y)const{
  float h=1e6f;
  for(auto q:rim)h=min(h,dot(normal,pose*vec4(q,1)));
  return h;
 }
};
struct Contact {
 vec3 p{},r{},d{};
 void shade(Mesh&m)const{
  if(len2(r)>.0001f)m.pane(p,r,d,{0x0c1112,SHADOW,1});
 }
};

// Sample the actual deck under the front, back and both edges of each
// shoe. The original clip still controls forward travel and toe-off.
// Adjusting only vertical support prevents sliding on a sloping footway.
template<class Pose>
inline void plant(Pose&pose,const array<Sole,2>&soles,bool female,const mat3&scale,
                  vec3 p,const Ground&floor,float amount,Contact*shadows){
 mat3 inverseScale=inverse(scale);
 struct Target{mat4x3 foot;vec3 goal;float shift,stance;};
 Target fit[2];
 float rise=0,weight=0,limit=.14f;
 for(int k:{0,1}){
  float sign=k?-1.f:1.f;
  auto chain=leg(female,sign);
  int j=k?18:11;
  mat4x3 shoe=scale*pose[j];
  vec3 ankle=shoe*vec4(chain.tip,1),dir=unit(horiz(shoe[2])),across=out(dir);
  vec3 middle=ankle+dir*.058f,q=p+middle;
  float toe=floor(q+dir*.108f),heel=floor(q-dir*.108f);
  float left=floor(q-across*.041f),right=floor(q+across*.041f);
  auto grade=dir*clamp((toe-heel)/.216f,-.432f,.432f)+across*clamp((right-left)/.082f,-.31f,.31f);
  bool step=abs(toe-heel)>.109f||abs(right-left)>.083f;
  // A curb is a step, not a forty-five degree ramp. Keep the sole
  // level on the upper edge when the support samples straddle it.
  if(step)grade=vec3(0);
  float y=step?max(max(toe,heel),max(left,right)):(toe+heel+left+right)*.25f;
  float original=soles[k].low(shoe);
  vec3 up=unit(Y-grade);
  auto axis=cross(Y,up);
  if(len2(axis)>1e-8f)pivot(shoe,ankle,mat3(rotate(mat4(1),float(atan2(length(axis),up.y)),unit(axis))));
  float clearance=soles[k].low(shoe,Y-grade)+dot(grade,middle)-(y-p.y);
  float lift=clamp(original+.004f-clearance,-.186f,.186f);
  shoe[3].y+=lift;
  auto&target=fit[k];
  target.foot=inverseScale*shoe;
  target.goal=target.foot*vec4(chain.tip,1);
  target.shift=lift/scale[1].y;
  target.stance=1.f-smoothstep(.009f,.071f,original);
  rise+=target.shift*target.stance;weight+=target.stance;
  // Lower the hips before a straight knee would have to hyperextend.
  float reach=distance(chain.root,chain.hinge)+distance(chain.hinge,chain.tip)-.001f;
  vec3 v=pose[0]*vec4(chain.root,1)-target.goal;
  limit=min(limit,sqrt(max(0.f,reach*reach-len2(horiz(v))))-v.y);
  if(!step&&target.stance>.08f){
   float a=amount*sqrt(target.stance);
   shadows[k]={at(q,y+.009f),(across+Y*dot(across,grade))*(.211f*a),
               (dir+Y*dot(dir,grade))*(.364f*a)};
  }
 }
 float hips=clamp(min(rise/max(weight,.2f),limit),-.137f,.106f);
 for(auto&joint:pose)joint[3].y+=hips*amount;
 for(int k:{0,1}){
  auto chain=leg(female,k?-1.f:1.f);
  int j=k?16:9;
  auto&target=fit[k];
  mat4x3 thigh,shin;
  vec3 start=pose[0]*vec4(chain.root,1);
  start.y+=hips*(1.f-amount);
  vec3 reached=chain.solve(thigh,shin,start,target.goal,{k?-.12f:.12f,0,1});
  // Match a tiny amount of soft tissue stretch at full extension. The
  // knee remains on the hinge, including on the shorter of the two rigs.
  vec3 axis=chain.tip-chain.hinge;
  auto correction=outerProduct(target.goal-reached,axis)/len2(axis);
  shin+=mat4x3(correction[0],correction[1],correction[2],-correction*chain.hinge);
  for(int n:{0,1,2}){
   auto&original=pose[j+n];
   original[3].y-=hips*amount;
   auto&to=n==0?thigh:n==1?shin:target.foot;
   original+=(to-original)*amount;
  }
 }
}

// The canopy and shaft pivot together about the original hand grip.
// The rest of the upper body inclines slightly into the weather.
template<class Pose>
inline void shelter(Pose&pose,bool female,float phase,u32 id){
 float a=2.f*PI*fract(phase);
 float offset=(hash32(id^0xab97u)&4095u)*(.000244140625f*2.f*PI);
 vec3 waist=pose[0]*vec4(0,female?.856f:.935f,.01f,1);
 float lean=.046f+.017f*sin(offset)+.011f*sin(2.f*a+offset);
 auto tilt=mat3(rotate(mat4(1),lean,X));
 pivot(pose[1],waist,mat3(rotate(mat4(1),lean*.5f,X)));
 for(int j:{2,3,4,5,6,7,8,12,13,14,15,20,22,23,24})pivot(pose[j],waist,tilt);
 auto grip=pose[20][3];
 // Extend the telescopic shaft just enough to clear the lowered crown.
 pose[20][1]*=female?1.043f:1.021f;
 pivot(pose[20],grip,mat3(rotate(rotate(mat4(1),.057f*sin(offset)+.019f*sin(a+.37f),Z),
                               .034f*cos(offset)+.012f*cos(2*a),X)));
 vec3 neck=pose[4]*vec4(0,female?1.46f:1.55f,.015f,1);
 pivot(pose[4],neck,mat3(rotate(mat4(1),.067f+.021f*cos(a+offset),X)));
}
} // namespace anatomy
