#pragma once
#include "shop_plan.hpp"
#include "irradiance.hpp"

// A second scale of the street transport solver. The shop is solved in
// local coordinates so even a skewed unit has whole, unbroken shelf rows.
// Keep only a filtered volume for each nearby store. The table of probes,
// ray sweeps and per-lamp visibility are transient and shared between stores.
namespace retail {
struct ShopLight {
 GLuint texture=0;
 int quality=-1;
 vec3 origin{},scale{};
 ShopLight()=default;
 ShopLight(const ShopLight&)=delete;
 ShopLight&operator=(const ShopLight&)=delete;
 ~ShopLight(){if(texture)glDeleteTextures(1,&texture);}

 static float fixtureHeight(Fixture kind){
  switch(kind){
   case Fixture::Chiller:case Fixture::Shelves:return 2.166f;
   case Fixture::Island:return 1.441f;
   case Fixture::Kitchen:case Fixture::Garments:return 1.84f;
   case Fixture::HotDrinks:return 1.52f;
   case Fixture::Baskets:return .59f;
   case Fixture::Table:return .76f;
   default:return 1.02f;
  }
 }
 static void solve(Irradiance&v,const Plan&room,const vector<Light>&lamps,int quality){
  int limit=quality>=3?32:24;
  float span=max(room.width,room.depth);
  float pitch=max(quality>=3?.235f:.31f,span/(limit-2));
  int w=min(limit,2+int(ceil(span/pitch))),h=2+int(ceil(room.ceiling/pitch));
  // Centre on the aisle, with one solid border voxel. The public glazing
  // has an open boundary which lets outgoing light escape to the street.
  v.startGrid(w,h,pitch,{-.5f*w*pitch,-pitch,.5f*(room.depth-w*pitch)},2);
  for(int z=0;z<w;z++)for(int x=0;x<w;x++){
   auto p=v.position(x,0,z);
   v.column(x,z,-pitch,0,vec3(.39f,.373f,.33f));
   v.column(x,z,room.ceiling,h*pitch,vec3(.72f,.71f,.67f));
   if(abs(p.x)>.5f*room.width||p.z>room.depth){
    v.column(x,z,0,room.ceiling,room.tech()?vec3(.32f,.39f,.46f):vec3(.57f,.51f,.43f));
    continue;
   }
   for(auto&piece:room.furniture){
    if(abs(p.x-piece.x)>piece.halfX()||abs(p.z-piece.z)>piece.halfZ())continue;
    auto colour=piece.kind==Fixture::Chiller?vec3(.17f,.23f,.27f):
                piece.kind==Fixture::Produce?vec3(.43f,.28f,.13f):vec3(.32f,.286f,.243f);
    v.column(x,z,0,fixtureHeight(piece.kind),colour);
   }
  }
  vector<float> potential(v.cells.size());
  for(auto&lamp:lamps)v.illuminate({room.local(lamp.p),lamp.color,lamp.radius},&potential);
  for(auto&piece:room.furniture)if(piece.kind==Fixture::Chiller){
   // Chilled cases use cool light strips along the customer side.
   vec3 normal=piece.face?-X*float(piece.face):-Z;
   vec3 p=vec3(piece.x,1.58f,piece.z)+normal*(.5f*piece.d+.19f);
   v.illuminate({p,vec3(.195f,.312f,.411f),1.63f},&potential);
  }
  v.solve(Y,{},vec3(.042f,.047f,.055f));
  // Alpha is the *fraction* of local light reaching an air voxel. The
  // shader still evaluates the high-frequency specular lobes per light.
  for(size_t i=0;i<v.cells.size();++i){
   const auto&c=v.cells[i];if(c.solid)continue;
   float energy=c.source.x+c.source.y+c.source.z;
   float visible=(.026f+energy)/(.026f+potential[i]);
   vec3 diffuse=clamp(c.incoming+.026f*c.source,vec3(0),vec3(1));
   v.pixels[i]=packUnorm4x8(vec4(sqrt(diffuse),visible));
  }
 }
 void bind(Renderer&r,const Plan&room,const vector<Light>&lamps,float blend){
  glActiveTexture(GL_TEXTURE5);
  if(!texture){
   glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_3D,texture);
   glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
   glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
   for(auto axis:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R})
    glTexParameteri(GL_TEXTURE_3D,axis,GL_CLAMP_TO_EDGE);
  }else glBindTexture(GL_TEXTURE_3D,texture);
  if(quality!=r.quality){
   static Irradiance job;
   quality=r.quality;
   solve(job,room,lamps,quality);
   origin=room.at(job.lower.x,job.lower.y,job.lower.z);scale=1.f/job.span();
   glTexImage3D(GL_TEXTURE_3D,0,GL_RGBA8,job.width,job.width,job.height,0,GL_RGBA,GL_UNSIGNED_BYTE,job.pixels.data());
  }
  r.world.set("shopLight",vec3(room.r.x,room.r.z,blend));
  r.world.set("volumeOrigin",origin);r.world.set("volumeScale",scale);
 }
 static void restore(Renderer&r){
  glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_3D,r.indirect.texture);
  r.world.set("shopLight",vec3(0));
  r.world.set("volumeOrigin",r.indirect.minimum);
  r.world.set("volumeScale",r.indirect.inverseExtent);
 }
};
} // namespace retail
