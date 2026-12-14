#pragma once
#include "base.hpp"

// Joint transforms take a bind-space point to a posed point in metres.
// The axes match tools/citizens.py, including the hinge plane under roll.
namespace anatomy {
inline mat3 basis(vec3 a,vec3 b){
 vec3 x=unit(a);
 vec3 z=unit(cross(x,b),unit(cross(x,abs(x.y)<.8f?Y:Z)));
 return {x,cross(z,x),z};
}
inline mat4x3 place(mat3 r,vec3 from,vec3 to){
 return {r[0],r[1],r[2],to-r*from};
}
inline void pivot(mat4x3&pose,vec3 center,mat3 rotation){
 pose=rotation*pose;
 pose[3]+=center-rotation*center;
}
struct Limb {
 vec3 root,hinge,tip;
 // Return the reached position so a cup, a sleeve or the next joint
 // never separates even when the requested point is just out of reach.
 vec3 solve(mat4x3&upper,mat4x3&lower,vec3 start,vec3 target,vec3 pole)const{
  vec3 u=hinge-root,v=tip-hinge;
  float a=length(u),b=length(v);
  vec3 axis=unit(target-start,-Y);
  float d=clamp(distance(target,start),abs(a-b)+.002f,a+b-.0004f);
  float x=(a*a-b*b+d*d)/(2*d),y=sqrt(max(.000001f,a*a-x*x));
  vec3 middle=start+axis*x+unit(pole-axis*dot(axis,pole),Z)*y;
  vec3 end=start+axis*d;
  upper=place(basis(middle-start,end-middle)*transpose(basis(u,v)),root,start);
  lower=place(basis(end-middle,start-middle)*transpose(basis(v,-u)),hinge,middle);
  return end;
 }
};
// Joint centres of the two shared rigs. Paired bind transforms at a
// shoulder, elbow or wrist must give the same point in every motion clip.
inline Limb arm(bool female,float sign){
 if(female)return {{sign*.15922f,1.31486f,.01971f},{sign*.32302f,1.13468f,.01870f},{sign*.43993f,1.01285f,.16998f}};
 return {{sign*.19435f,1.40493f,.01439f},{sign*.36360f,1.21064f,.01204f},{sign*.50044f,1.08085f,.20570f}};
}
} // namespace anatomy
