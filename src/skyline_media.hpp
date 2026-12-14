#pragma once
#include "render.hpp"

// Endpoints run from the viewer's left to right on the water-facing
// elevation. A roof datum is a support level, a wall datum a panel centre.
// These seats were measured separately on both levels of the survey meshes.
namespace harbour_media {
struct Site {
 u32 building;
 vec2 left,right;
 float datum,height;
 bool roof;
 u32 accent;
 vec3 axis()const{return unit(xyz(right-left));}
 float width()const{return length(right-left);}
 vec3 centre()const{
  return xyz((left+right)*.5f,datum+(roof?.42f+height*.5f:0.f));
 }
};
constexpr Site sites[]={
 {1103126706,{-508,4276.8f},{-539,4268.2f},155.8f,8.4f,false,0xff121b}, // HSBC
 {1103126040,{-258.9f,4159.1f},{-286.9f,4151.f},163.8f,8.6f,false,0xff1350}, // AIA Central
 {1103127595,{524.8f,4413.f},{478.6f,4409.6f},99.f,12.f,true,0xff841b}, // YF Life
 {1103127100,{889.4f,4318.2f},{843.f,4321.8f},182.f,13.4f,true,0xff760e}, // Immigration Tower
 {1103127638,{589.5f,4418.8f},{531.8f,4413.8f},97.4f,14.f,true,0x356eff}, // Harcourt House
 {1108244317,{425.5f,2720.18f},{499.5f,2704.96f},60.8f,15.2f,true,0xff1531}, // Star House
 {1108244285,{827.f,2667.7f},{907.f,2661.55f},60.6f,17.4f,true,0x31aaff}, // Sheraton
 {1103126518,{289.8f,4234.1f},{256.8f,4222.4f},119.9f,9.3f,false,0xff1a18}, // CITIC
 {1103126983,{1145.6f,4295.1f},{1100.f,4298.7f},169.3f,11.5f,false,0xff2728}, // China Resources
 {1103126792,{1294.6f,4264.45f},{1251.6f,4268.58f},199.2f,11.4f,true,0xffdd94}, // Sun Hung Kai
 {1103122548,{-1188.5f,3676.15f},{-1209.2f,3670.74f},202.2f,5.86f,false,0xff4034}, // COSCO
 {1103121746,{-1168,3562.79f},{-1206,3552.69f},95.6f,8.8f,false,0xff5146}, // Wing On
 {1103127901,{-364,4454.f},{-389,4481.2f},166.8f,8.9f,false,0xff1e27}, // ICBC
 {1103126642,{-563.4f,4270.f},{-579.2f,4265.8f},176.5f,5.5f,false,0x18eb85}, // Standard Chartered
 {1103121089,{-1639.87f,3442.44f},{-1648.45f,3440.54f},85.1f,4.1f,true,0xffd24b}, // Talon
 {1103127031,{1494.2f,4306.2f},{1473.f,4312.2f},108.5f,6.6f,true,0xffd778}, // The Sun's Group
};
static_assert(std::size(sites)==16);

// Distant blocks normally lose their low wings. Retain the host under a
// roof board, including Star House across the water from Central.
inline bool roofHost(u32 id){
 switch(id){
  case sites[2].building:case sites[4].building:case sites[5].building:
  case sites[6].building:case sites[14].building:case sites[15].building:return true;
  default:return false;
 }
}
inline void panel(Mesh&screen,Mesh&frame,int id,bool near){
 auto&s=sites[id];
 auto p=s.centre(),r=s.axis(),n=out(r);
 float w=s.width(),h=s.height;
 screen.rect(p,r*w,Y*h,{s.accent,HARBOUR_SIGN,float(id)});
 // Opaque cabinet faces inland. At distance all visible displays fit in
 // two submissions, with no animated geometry or texture streaming.
 frame.box(p-n*.32f,r,w+.32f,h+.33f,.54f,{0x24303a,METAL});
 if(!near)return;
 Paint steel(0x5b6670,METAL);
 int posts=max(3,int(ceil(w/4.7f)));
 for(int i=0;i<posts;i++){
  vec3 foot=p+r*(w*((i+.5f)/posts-.5f))-n*.72f-Y*(h*.5f);
  if(s.roof){
   frame.bar(foot-Y*.64f,foot+Y*(h-.26f),.21f,.31f,steel);
   frame.bar(foot-n*min(3.4f,h*.38f)-Y*.6f,foot+Y*(h*.68f),.15f,.18f,steel);
  }else{
   // Short returns span the narrow reveal in front of the curtain wall.
   for(float level:{.14f,.86f})
    frame.box(foot+Y*(level*h)-n*.85f,r,.21f,.26f,2.1f,steel);
  }
 }
 for(float y:{-.46f,0.f,.46f})frame.box(p+Y*(y*h)-n*.85f,r,w,.17f,.24f,steel);
 for(float end:{-1.f,1.f})
  frame.box(p+r*(end*(w*.5f+.09f))-.15f*n,r,.16f,h+.4f,.42f,steel);
}
struct Displays {
 GPU face,frame;
 GLuint sheet=0;
 u32 mask=0;
 void release(){
  if(sheet)glDeleteTextures(1,&sheet);
  sheet=mask=0;face.release();frame.release();
 }
 void bind(){
  glActiveTexture(GL_TEXTURE11);
  if(sheet){glBindTexture(GL_TEXTURE_2D,sheet);return;}
  int w,h,n;
  auto pixels=stbi_load("data/harbour_marks.png",&w,&h,&n,2);
  if(!pixels||w!=1024||h!=1024||n!=2){
   stbi_image_free(pixels);
   throw std::runtime_error("Invalid harbour sign coverage");
  }
  glGenTextures(1,&sheet);glBindTexture(GL_TEXTURE_2D,sheet);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RG8,w,h,0,GL_RG,GL_UNSIGNED_BYTE,pixels);
  stbi_image_free(pixels);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,5);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
  glGenerateMipmap(GL_TEXTURE_2D);
 }
 void draw(Renderer&r){
  const auto&cam=r.cam;
  u32 next=0;
  // Only rebuild the tiny static batch at a range crossing. Looking
  // around or changing a campaign doesn't invalidate the batch.
  float limit=r.quality==0?1920.f:r.quality==1?3110.f:3810.f;
  bool visible=false;
  for(int i=0;i<16;++i){
   auto p=sites[i].centre();
   float d=distance(cam.eye,p);
   if(d>=limit)continue;
   next|=1u<<i;
   if(d<524)next|=1u<<(16+i);
   visible|=cam.intersects(p-vec3(46,19,21),p+vec3(46,19,21));
  }
  if(!visible){if(!next&&sheet)release();return;}
  if(next!=mask){
   Mesh f,b;
   for(int i=0;i<16;i++)if(next&(1u<<i))panel(f,b,i,next&(1u<<(i+16)));
   face.upload(f);frame.upload(b);mask=next;
  }
  bind();r.draw(frame);
  // One depth unit separates the LED surface from its opaque backing
  // when both quantise to the same depth across the harbour.
  glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(0,-1);
  r.draw(face);
  glDisable(GL_POLYGON_OFFSET_FILL);
 }
};
} // namespace harbour_media
