#pragma once
#include "draw_distance.hpp"

// Distant ground uses the same measured heights, surface normals and
// coarse-ring seams at every heading. Keep only the referenced vertices,
// then group the indices by azimuth once when the 80 m grid moves.
struct HorizonData {
 struct Point {vec3 pos;u32 normal;};
 static_assert(sizeof(Point)==16);
 struct Patch {vec3 lo,hi;int first,end;float angle;};
 vector<Point> v;
 vector<u16> idx;
 vector<Patch> patches;

 void build(vec3 p,int quality){
  int cx=int(round((35000+p.x)/160))*8,cz=int(round((28000+p.z)/160))*8;
  auto ht=[](int x,int z){return x<0||x>=3188||z<0||z>=2401?0.f:.1f*db.horizon[z*3188+x];};
  int b=quality==0?24:quality==1?48:64;
  int inner=0;
  v.clear();idx.clear();patches.clear();
  v.reserve(b*b*14);idx.reserve(b*b*80);
  vector<u16> grid;
  for(int step=1;step<=16;step*=2){
   int extent=step==16?sight::outerRing(quality):step==8?sight::middleRing(quality):b*step;
   int row=extent*2/step+1;
   grid.resize(row*row);
   for(int i=-extent;i<=extent;i+=step)for(int j=-extent;j<=extent;j+=step){
    if(abs(i)<inner&&abs(j)<inner)continue;
    int x=cx+i,z=cz+j;
    float y=ht(x,z);
    // Odd boundary samples lie on the adjacent coarser triangle.
    if(abs(i)==extent&&j%(step*2))y=.5f*(ht(x,z-step)+ht(x,z+step));
    if(abs(j)==extent&&i%(step*2))y=.5f*(ht(x-step,z)+ht(x+step,z));
    vec3 pos(x*20-35000,y,z*20-28000);
    float radius=quality==0?300:quality==1?430:580;
    float weight=1-smoothstep(radius-145,radius,dist(pos,p));
    pos.y-=.14f+weight*max(8.f,y*.35f);
    auto n=unit(vec3(ht(x-step,z)-ht(x+step,z),40*step,ht(x,z-step)-ht(x,z+step)));
    // WebGL reserves 0xffff for primitive restart.
    if(v.size()>=65535)throw std::runtime_error("Horizon index budget exceeded");
    grid[((i+extent)*row+(j+extent))/step]=u16(v.size());
    v.push_back({pos,packSnorm4x8(vec4(n,0))});
   }
   constexpr int tile=8;
   for(int i=0;i<row-1;i+=tile)for(int j=0;j<row-1;j+=tile){
    vec3 lo(1e6),hi(-1e6);
    int first=int(idx.size());
    for(int u=i;u<min(row-1,i+tile);u++)for(int w=j;w<min(row-1,j+tile);w++){
     int x=u*step-extent,z=w*step-extent;
     if(x>=-inner&&x<inner&&z>=-inner&&z<inner)continue;
     int k=u*row+w;
     u16 a=grid[k],b=grid[k+1],c=grid[k+row],d=grid[k+row+1];
     for(u16 id:{a,b,c,d}){lo=min(lo,v[id].pos);hi=max(hi,v[id].pos);}
     idx.insert(idx.end(),{a,b,c,c,b,d});
    }
    if(int(idx.size())==first)continue;
    vec3 delta=(lo+hi)*.5f-p;
    patches.push_back({lo,hi,first,int(idx.size()),std::atan2(delta.x,delta.z)});
   }
   inner=extent;
  }
  std::sort(patches.begin(),patches.end(),[](auto&a,auto&b){
   return a.angle==b.angle?a.first<b.first:a.angle<b.angle;
  });
  vector<u16> byAngle;byAngle.reserve(idx.size());
  for(auto&patch:patches){
   int start=int(byAngle.size());
   byAngle.insert(byAngle.end(),idx.begin()+patch.first,idx.begin()+patch.end);
   patch.first=start;patch.end=int(byAngle.size());
  }
  byAngle.swap(idx);
 }
};

struct Horizon {
 GLuint vao=0,vbo=0,ibo=0;
 vector<HorizonData::Patch> patches;
 struct Run{int first,end;};
 static constexpr int drawLimit=10;
 Horizon()=default;
 Horizon(const Horizon&)=delete;
 Horizon&operator=(const Horizon&)=delete;
 ~Horizon(){
  if(vao){glDeleteBuffers(1,&vbo);glDeleteBuffers(1,&ibo);glDeleteVertexArrays(1,&vao);}
 }
 void upload(vec3 p,int quality){
  HorizonData m;m.build(p,quality);
  if(!vao){
   glGenVertexArrays(1,&vao);glBindVertexArray(vao);
   glGenBuffers(1,&vbo);glGenBuffers(1,&ibo);
   glBindBuffer(GL_ARRAY_BUFFER,vbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
   GPU::attr(0,3,GL_FLOAT,sizeof(HorizonData::Point),0);
   GPU::attr(2,4,GL_BYTE,sizeof(HorizonData::Point),offsetof(HorizonData::Point,normal));
  }else{
   glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
  }
  glBufferData(GL_ARRAY_BUFFER,m.v.size()*sizeof(m.v.front()),m.v.data(),GL_STATIC_DRAW);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,m.idx.size()*sizeof(u16),m.idx.data(),GL_STATIC_DRAW);
  glBindVertexArray(0);
  patches.swap(m.patches);
 }
 // Keep the largest hidden gaps. Even a very broken view between
 // towers has a fixed submission limit and needs no index uploads.
 template<class Visible,class Submit>
 static int ranges(const vector<HorizonData::Patch>&patches,Visible visible,Submit submit){
  array<Run,drawLimit-1> gaps{};
  int count=0,start=-1,previous=-1;
  for(auto&patch:patches)if(visible(patch)){
   if(start<0)start=patch.first;
   else if(patch.first>previous){
    int length=patch.first-previous,i=count;
    while(i&&gaps[i-1].end-gaps[i-1].first<length){
     if(i<drawLimit-1)gaps[i]=gaps[i-1];
     i--;
    }
    if(i<drawLimit-1){gaps[i]={previous,patch.first};count=min(drawLimit-1,count+1);}
   }
   previous=patch.end;
  }
  if(start<0)return 0;
  std::sort(gaps.begin(),gaps.begin()+count,[](auto a,auto b){return a.first<b.first;});
  for(int i=0;i<count;i++){submit(start,gaps[i].first);start=gaps[i].end;}
  submit(start,previous);
  return count+1;
 }
 void draw(Renderer&r)const{
  r.global();
  glBindVertexArray(vao);glUniform1i(r.inst,0);
  // M46 uses projected world coordinates. Retire the redundant UV,
  // emission and colour streams without quantising any survey position.
  glVertexAttrib4f(3,1,1,1,46.f/255.f);glVertexAttrib1f(4,0);
  auto&c=r.cam;
  r.draws+=ranges(patches,[&](auto&patch){
   vec3 mid=.5f*(patch.lo+patch.hi);
   vec3 margin(max(.22f,distance(mid,c.eye)/max(c.focal,32.f)));
   return c.intersects(patch.lo-margin,patch.hi+margin);
  },[&](int first,int end){
   glDrawElements(GL_TRIANGLES,end-first,GL_UNSIGNED_SHORT,reinterpret_cast<void*>(size_t(first)*sizeof(u16)));
   r.triangles+=(end-first)/3;
  });
 }
};
