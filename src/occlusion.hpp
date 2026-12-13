#pragma once
// Low resolution conservative Z coverage of building walls. A cell counts
// only if both horizontal edges lie completely inside one projected face.
// Keeping the farthest corner depth avoids culling anything on that face.
struct Coverage {
 static constexpr int W=120,H=72;
 array<float,W*H> depths;
 mat4 view;
 vec3 origin;
 bool used=false;
 void reset(){used=false;}
 void start(vec3 p,const mat4&vp){
  origin=p;view=vp;depths.fill(1e8f);used=true;
 }
 void add(vec3 a,vec3 b,float base,float roof){
  if(roof-base<1.6f)return;
  auto A=view*vec4(at(a,base)-origin,1);
  auto B=view*vec4(at(b,base)-origin,1);
  auto up=view[1]*(roof-base);
  vec4 verts[4]={A,B,B+up,A+up};
  float far=.01f;
  vec2 lo(1e5),hi(-1e5),v[4];
  for(int j=0;j<4;j++){
   auto p=verts[j];if(p.w<.14f)return;
   far=max(far,p.w);
   vec2 q=(vec2(p)*(1/p.w)+1.f)*vec2(.5f*W,.5f*H);
   lo=min(lo,q);hi=max(hi,q);v[j]=q;
  }
  if(lo.x>=W||hi.x<=0||hi.x-lo.x<1||hi.y-lo.y<1)return;
  int i0=max(0,int(ceil(lo.y))),i1=min(H,int(floor(hi.y)));
  if(i0>=i1)return;
  float px=-1e6f,qx=1e6f;
  for(int y=i0;y<=i1;y++){
   float x0=1e6f,x1=-1e6f;
   for(int i=0,k=3;i<4;k=i++){
    auto a=v[k],b=v[i];
    if((a.y>y)==(b.y>y))continue;
    float x=a.x+(b.x-a.x)*((y-a.y)/(b.y-a.y));
    x0=min(x0,x);x1=max(x1,x);
   }
   if(y>i0){
    int L=max(0,int(ceil(max(px,x0)))),R=min(W,int(floor(min(qx,x1))));
    for(int x=L;x<R;x++){auto&z=depths[(y-1)*W+x];z=min(z,far);}
   }
   px=x0;qx=x1;
  }
 }
 bool hidden(vec3 a,vec3 b)const{
  if(!used)return false;
  vec2 lo(1e6f),hi(-1e6f);float near=1e6f;
  auto p=view*vec4(a-origin,1);auto span=b-a;
  vec4 x=view[0]*span.x,y=view[1]*span.y,z=view[2]*span.z;
  for(auto q:{p,p+x,p+y,p+x+y,p+z,p+x+z,p+y+z,p+x+y+z}){
   if(q.w<1.8f)return false;
   near=min(near,q.w);
   vec2 uv=(vec2(q)*(1/q.w)+1.f)*vec2(.5f*W,.5f*H);
   lo=min(uv,lo);hi=max(uv,hi);
  }
  int top=min(H,int(ceil(hi.y))),right=min(W,int(ceil(hi.x)));
  for(int v=max(0,int(floor(lo.y)));v<top;v++)
   for(int u=max(0,int(floor(lo.x)));u<right;u++)
    if(depths[v*W+u]>=near-.15f)return false;
  return true;
 }
};
