// Rasterise GIS triangles directly on the same global 5-metre lattice as the
// runtime. Repeated coordinates on a vertical retaining wall take the lower
// adjacent road level. Coordinates are left in HK1980 until projection.
#include <cstdint>
#include <cmath>
#include <algorithm>
struct XYZ{float e,n,h;};
struct Tri{uint16_t a,b,c;};
extern "C" int sample(float*dst,int cols,int rows,const XYZ*v,const Tri*fs,int count){
 int done=0;
 for(int k=0;k<count;k++){
  const auto&t=fs[k];
  auto pt=[](XYZ p){return XYZ{(p.e-800000)*.2f,(848000-p.n)*.2f,p.h};};
  XYZ a=pt(v[t.a]),b=pt(v[t.b]),c=pt(v[t.c]);
  if(!std::isfinite(a.e+a.n+a.h+b.e+b.n+b.h+c.e+c.n+c.h))continue;
  double x=b.e-a.e,y=b.n-a.n,u=c.e-a.e,w=c.n-a.n;
  double det=x*w-u*y;
  if(std::abs(det)<1e-8)continue;
  int i0=std::max(0,int(std::ceil(std::min({a.e,b.e,c.e})-.0005f)));
  int i1=std::min(cols-1,int(std::floor(std::max({a.e,b.e,c.e})+.0005f)));
  int j0=std::max(0,int(std::ceil(std::min({a.n,b.n,c.n})-.0005f)));
  int j1=std::min(rows-1,int(std::floor(std::max({a.n,b.n,c.n})+.0005f)));
  for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++){
   double dx=double(i)-a.e,dy=double(j)-a.n;
   auto r=(dx*w-dy*u)/det,s=(dy*x-dx*y)/det;
   if(r<-.00001||s<-.00001||r+s>1.00001)continue;
   float&pixel=dst[j*cols+i];float z=a.h+(b.h-a.h)*r+(c.h-a.h)*s;
   if(z<-15||z>1100)continue;
   if(std::isnan(pixel)||z<pixel)pixel=z;
   done++;
  }
 }
 return done;
}

// Compute the least upper and greatest lower cones that bound all samples in
// one connected road footprint. Their midpoint is Lipschitz too. This avoids
// flattening an entire district, or averaging together roads over a tunnel.
extern "C" int grades(float*dem,const unsigned char*mask,const int*indices,int size,int stride,
                      float*upper,float*lower,float bound){
 for(int i=0;i<size;i++){
  int p=indices[i];upper[p]=lower[p]=dem[p];
 }
 int rounds=0;
 for(;rounds<32;rounds++){
  bool changed=false;
  for(int s:{1,-1}){
   for(int k=0;k<size;k++){
    int p=indices[s<0?size-1-k:k];
    for(int delta:{1,stride,stride-1,stride+1}){
     int q=p-s*delta;
     if(!mask[q])continue;
     float limit=bound*((delta==stride||delta==1)?1.f:1.414214f);
     float up=upper[q]+limit,lo=lower[q]-limit;
     if(up<upper[p]){upper[p]=up;changed=true;}
     if(lo>lower[p]){lower[p]=lo;changed=true;}
    }
   }
  }
  if(!changed)break;
 }
 for(int i=0;i<size;i++){
  int p=indices[i];dem[p]=.5f*(upper[p]+lower[p]);
 }
 return rounds;
}
