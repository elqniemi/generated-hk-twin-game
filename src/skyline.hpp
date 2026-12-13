#pragma once
#include "metro.hpp"

// Surveyed meshes preserve the three-dimensional silhouette and the mapped
// photographic skin. Distant texture copies keep the large sheets off the GPU.
struct Landmark {
 int layer=-1,lod=-1;
 u32 building;
 string name;
 vec3 lo,hi;
 GLuint texture=0;
 GPU mesh;
 void release(){
  if(texture){glDeleteTextures(1,&texture);texture=0;}
  mesh.release();lod=-1;
 }
 ~Landmark(){release();}
 void load(const Pack&models,int level){
  string raw=models.decode({layer,0});Reader read(raw);
  u32 nv=read.get<u32>(),near=read.get<u32>(),far=read.get<u32>();
  vector<vec3> pos(nv);vector<vec2> tex(nv);vector<u16> ids((near+far)*3);
  read.bytes(pos.data(),pos.size()*12);read.bytes(tex.data(),tex.size()*8);read.bytes(ids.data(),ids.size()*2);
  Mesh geo;
  int start=level?0:near,count=level?near:far;
  geo.idx.reserve(count*3);geo.v.reserve(count*3);
  for(int i=start;i<start+count;i++){
   auto pt=&ids[i*3];
   vec3 a=pos[pt[0]],b=pos[pt[1]],c=pos[pt[2]];
   vec3 n=unit(cross(b-a,c-a),Y);
   for(int k=0;k<3;k++){
    auto j=pt[k];
    geo.idx.push_back(geo.v.size());geo.vertex(pos[j],n,tex[j],{0xffffff,44});
   }
  }
  mesh.upload(geo);
  int w,h,n;
  const auto file="data/landmarks/"+to_string(layer)+"-"+to_string(level)+".jpg";
  auto pixels=stbi_load(file.c_str(),&w,&h,&n,3);
  if(!pixels)throw std::runtime_error("Missing "+file);
  if(!texture)glGenTextures(1,&texture);
  glBindTexture(GL_TEXTURE_2D,texture);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGB8,w,h,0,GL_RGB,GL_UNSIGNED_BYTE,pixels);
  glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  stbi_image_free(pixels);
  lod=level;
 }
};
struct Skyline {
 Pack models,sky;
 map<u32,Landmark> landmarks;
 struct Cell { Cluster geo;int detail=-1; };
 map<Key,Cell> visible;
 bool initialized=false;
 void init(){
  if(initialized)return;
  initialized=true;
  sky.open("skyline");models.open("landmarks");
  for(auto&s:split(slurp("data/landmarks.txt"),'\n')){
   auto t=split(s,'\t');if(t.size()!=11)throw std::runtime_error("Invalid model table");
   auto id=u32(stoul(t[0]));auto&o=landmarks[id];
   o.building=id;o.layer=stoi(t[1]);o.name=t[2];
   o.lo={stof(t[5]),stof(t[6]),stof(t[7])};o.hi={stof(t[8]),stof(t[9]),stof(t[10])};
  }
 }
 bool has(u32 id)const{return landmarks.find(id)!=landmarks.end();}
 void bake(Cell&cell,Key key,int lod){
  auto&m=cell.geo.m;
  for(auto&f:sky.load(key)){
   float top=f.b-1.6f,bottom=f.a-6.f,h=top-bottom;
   if(h<(lod?17.f:57.f))continue;
   vec3 mid(0);for(auto p:f.p)mid+=p;mid/=float(f.p.size());
   for(auto&p:f.p)p=at(mix(p,mid,.052f),top);
   RNG rng(f.id);bool glass=f.sub==1;
   m.polygon(f.p,{},Paint(0x929999,45));
   int floors=clamp(int(h/(glass?3.7f:3.1f)),1,120);
   vec3 tint=(glass?vec3(.39,.52,.62):vec3(.65,.62,.56))*rng.range(.8f,1.15f);
   for(size_t j=0;j<f.p.size();j++){
    auto p=f.p[j],q=f.p[(j+1)%f.p.size()];
    m.quad(at(p,bottom),at(q,bottom),q,p,{tint,45},{0,0},{round(dist(p,q)*.4f),floors});
   }
  }
  cell.geo.gpu.packets.kind=PacketList::Skyline;
  cell.detail=lod;cell.geo.bake();
 }
 void reset(){visible.clear();}
 void draw(Renderer&r){
  const auto&cam=r.cam;
  auto eye=cam.eye;
  auto key=::key(eye/3.f);
  float limit=r.quality==0?1670:r.quality==1?2800:3820;
  float inner=r.quality==0?252:r.quality==1?440:605;
  glActiveTexture(GL_TEXTURE11);
  for(auto&[id,s]:landmarks){
   float d=distance(clamp(eye,s.lo,s.hi),eye);
   float height=s.hi.y-s.lo.y;
   float range=min(5300.f,height*20.f+315);
   if(d>range+200){if(s.lod>=0)s.release();continue;}
   if(d>=range||!cam.intersects(s.lo,s.hi))continue;
   int lod=d<(r.quality==0?145:420)?1:0;
   if(s.lod!=lod)s.load(models,lod);
   glBindTexture(GL_TEXTURE_2D,s.texture);
   r.draw(s.mesh);
  }
  for(auto it=visible.begin();it!=visible.end();){
   if(dist(center(it->first)*3.f,eye)>limit+590)it=visible.erase(it);else ++it;
  }
  int rad=int(ceil(limit/480.f));
  r.world.set("inner",inner);
  for(int i=key.first-rad;i<=key.first+rad;i++)for(int j=key.second-rad;j<=key.second+rad;j++){
   Key k{i,j};
   if(!sky.index.count(k))continue;
   vec3 p=center(k)*3.f;
   float distance=dist(p,cam.eye);
   if(distance>limit||distance<inner-360)continue;
   if(!cam.intersects(p-vec3(300,10,300),p+vec3(300,580,300)))continue;
   auto&slot=visible[k];
   int lod=distance<(r.quality==0?724:1830)?1:0;
   if(slot.detail!=lod)bake(slot,k,lod);
   if(slot.geo.visible(cam,limit+456))r.draw(slot.geo.gpu);
  }
 }
} skyline;
