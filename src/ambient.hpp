#pragma once
#include "metro.hpp"
struct Cycle{
 struct Sample{int16_t x,y,z,nx,ny,nz;};
 vector<array<u8,4>> colors;
 vector<u16> idx;
 vector<Sample> pose;int frames=0;
 void load(string model){
  string file=slurp("data/"+model+".hk");int size=0;
  char*buf=stbi_zlib_decode_malloc(file.data(),file.size(),&size);
  if(!buf)throw std::runtime_error(model+" corrupt animation");
  string raw(buf,size);stbi_image_free(buf);Reader reader(raw);
  int count=reader.get<int>();colors.resize(count);idx.resize(reader.get<u32>());frames=reader.get<int>();
  pose.resize(count*frames);reader.bytes(colors.data(),count*4);reader.bytes(idx.data(),idx.size()*2);reader.bytes(pose.data(),pose.size()*sizeof(Sample));
 }
 void draw(Mesh&m,vec3 p,vec3 facing,float t,u32 id){
  vec3 r=out(facing);
  RNG rng(id);float scale=rng.range(.94f,1.115f);
  const u32 coats[]={0xf4ecd7,0x44464c,0x1e2b3d,0xc08651,0x2a545d,0xb45039,0x457898,0x885489,0x757370,0xe6e1d6,0xcdb89d,0x393e47};
  const u32 pants[]={0x354966,0x101c25,0x685748,0x4c5664,0x1a1618,0x374542,0x393c42};
  vec3 palette[]={vec3(1),rgb(rng.pick(coats)),rgb(rng.pick(pants)),vec3(rng.range(.66f,1.05f))};
  int base=m.v.size();float phase=fract(t)*frames;
  const Sample*a=pose.data()+int(phase)*colors.size(),*b=pose.data()+((int(phase)+1)%frames)*colors.size();
  float s=fract(phase);m.v.reserve(m.v.size()+colors.size());
  for(auto c:colors){
   vec3 q=mix(vec3(a->x,a->y,a->z),vec3(b->x,b->y,b->z),s)*(scale/8192.f);
   vec3 n=mix(vec3(a->nx,a->ny,a->nz),vec3(b->nx,b->ny,b->nz),s)*(1.f/2047.f);
   vec3 color=palette[c[3]]*vec3(c[0],c[1],c[2])/255.f;
   m.vertex(p+q.x*r+q.y*Y+q.z*facing,n.x*r+n.y*Y+n.z*facing,{0,0},{color});
   a++;b++;
  }
  for(auto i:idx)m.idx.push_back(i+base);
 }
};
struct Crowd{
 Cycle people[4];
 void load(){
  for(int i=0;i<4;i++)people[i].load(string(i%2?"maya":"sam")+to_string(i/2));
 }
 void walker(Mesh&m,vec3 p,vec3 d,float distance,float t,u32 id,bool wet){
  bool near=distance<13;
  people[(hash32(id)%2)+(near?0:2)].draw(m,p,d,t,id);
  RNG rng(id+1983);
  if(wet&&rng.yes(.62f)){
   vec3 top=p+d*.1f+Y*1.98f;
   const u32 colors[]={0x36435a,0x283333,0x813749,0x126b6f,0x3e456e,0x642e3e,0x12202c,0xbdb6a1};
   Paint tint(rng.pick(colors));
   auto h=p+d*.28f+Y*1.14f+out(d)*.24f;
   m.bar(h,top+Y*.11f,.014f,.014f,chrome);
   int n=10;
   for(int i=0;i<n;i++){
    vec3 a=forward(2*PI*i/n),b=forward(2*PI*(i+1)/n);
    vec3 x=top+a*.4f-Y*.078f,y=top+b*.4f-Y*.078f;
    vec3 u=top+a*.63f-Y*.235f,v=top+b*.63f-Y*.235f;
    m.tri(top,x,y,tint);m.quad(x,y,v,u,tint);
    if(near)m.bar(top-Y*.014f,u,.009f,.009f,dark);
   }
  }
 }
};
void car(Mesh&m,vec3 p,vec3 f,int kind,u32 id,bool near){
 RNG rng(id);
 vec3 r=out(f);
 const u32 paint[]={0xedece3,0x2a343d,0x6a8292,0x3b4149,0x233440,0x973738,0xc4c6c1};
 bool bus=kind==2,taxi=kind==1;
 Paint body(bus?0xc1aa7d:taxi?0xc81c20:rng.pick(paint),METAL);
 Paint roof=taxi?Paint(0xdce1df,METAL):body;
 Paint glass(0x0d1d25,GLASS,.04f);
 float w=bus?2.45f:1.75f,l=bus?10.7f:4.48f;
 auto box=[&](float x,float y,float z,float a,float b,float c,Paint col){m.box(p+r*x+Y*y+f*z,r,a,b,c,col);};
 box(0,.35f,0,w-.11f,.29f,l-.32f,rubber);
 box(0,.62f,0,w,.49f,l-.06f,body);
 box(0,.86f,0,w-.061f,.123f,l-.16f,body);
 if(bus){
  box(0,2.38f,0,w-.043f,3.54f,l-.12f,body);
  for(float y:{1.75f,3.37f}){
   box(0,y,0,w+.006f,1.14f,l-.052f,glass);
   for(float i=-4.5f;i<5;i+=1.36f)box(0,y,i,w+.03f,1.17f,.065f,dark);
   for(float s:{-1.f,1.f})for(float i=-4.25f;i<4.2;i+=1.36f)
    m.rect(p+r*s*(w*.5f+.026f)+Y*(y+.42f)+f*i,f*s*.97f,Y*.043f,{0xffe6ad,PLAIN,.65f});
  }
  box(0,4.14f,0,w-.04f,.18f,l-.22f,0xdcc794);
  box(0,4.29f,-2.f,w*.84f,.22f,3.5f,chrome);
  box(0,2.58f,0,w+.015f,.37f,l-.05f,0x692a2e);
  box(0,2.58f,l*.5f-.01f,w*.96f,.46f,.13f,rubber);
  const string routes[]={"1A  尖沙咀","6  九龍城","104  中環","2  旺角","112  銅鑼灣"};
  m.text(p+f*(l*.5f+.073f)+Y*2.59f,-r,Y,.32f,rng.pick(routes),{0xffad39,LABEL,1.1f},w*.86f);
  for(float z:{1.4f,4.16f}){
   box(-w*.5f,1.39f,z,.084f,2.29f,1.17f,dark);
   for(float s:{-.28f,.28f})box(-w*.5f-.048f,1.4f,z+s,.028f,1.9f,.47f,glass);
  }
  for(float s:{-1.f,1.f})m.image(p+r*s*(w*.5f+.06f)+Y*1.32f-f*2.26f,f*s*4.68f,Y*1.63f,POSTER,rng.i(9),3,.14f);
 }else{
  vec3 a=p+Y*.917f,b=p+Y*1.463f-f*.205f;
  for(float side:{1.f,-1.f}){
   auto l0=a-r*.827f+f*side*1.455f,r0=l0+r*1.654f;
   auto l1=b-r*.697f+f*side*.924f,r1=l1+r*1.394f;
   m.quad(l0,r0,r1,l1,glass);
   m.bar(l0,l1,.058f,.07f,roof);m.bar(r0,r1,.058f,.07f,roof);
   auto v0=a+r*side*.825f,v1=b+r*side*.694f;
   m.quad(v0-f*1.456f,v0+f*1.456f,v1+f*.928f,v1-f*.928f,glass);
   m.bar(v0-f*.19f,v1,.081f,.094f,rubber);
   box(side*.881f,1.02f,.86f,.18f,.12f,.238f,body);
   box(side*.875f,.854f,0,.027f,.037f,3.56f,chrome);
   for(float i:{-.89f,.13f})box(side*.883f,.78f,i,.018f,.033f,.185f,chrome);
   if(taxi)m.sign(p+r*side*.886f+Y*.611f+f*.44f,f*side,.69f,.26f,"的士|TAXI",0xffffff,.49f);
  }
  box(0,1.47f,-.205f,1.46f,.095f,1.98f,roof);
  if(taxi){
   box(0,1.615f,-.11f,.51f,.192f,.212f,{0xfcf7cd,PLAIN,.8f});
   for(float s:{-1.f,1.f})m.text(p+Y*1.615f+f*(-.11f+s*.114f),-r*s,Y,.177f,"TAXI",{0xc4211a,LABEL,.38f},.47f);
  }
 }
 for(float side:{-1.f,1.f}){
  float rad=bus?.49f:.334f;
  for(float i:{-1.f,1.f}){
   vec3 c=p+Y*rad+r*(w*.5f-.093f)*side+f*i*l*.323f;
   m.tube(c-r*.142f,c+r*.142f,rad,rad,rubber,near?16:9);
   if(near){
    m.tube(c+r*side*.144f,c+r*side*.158f,rad*.63f,rad*.63f,chrome,12);
    m.circle(c+r*side*.163f,Y*rad*.28f,f*rad*.28f,dark,8);
   }
  }
  auto light=side>0?Paint(0xfff4d0,PLAIN,1.5f):Paint(0xff2010,PLAIN,1.32f);
  box(0,.39f,side*l*.49f,w-.075f,.125f,.15f,chrome);
  box(0,.65f,side*(l*.5f-.024f),w*.56f,.207f,.05f,dark);
  box(0,.46f,side*(l*.5f+.039f),.526f,.138f,.031f,side>0?0xf9f9ef:0xffbb27);
  if(near)m.text(p+f*side*(l*.5f+.061f)+Y*.461f,-r*side,Y,.115f,"HK "+to_string(id%9700+100),{0x151d27,LABEL,.03f},.49f);
  for(float s:{-1.f,1.f}){
   box(s*w*.357f,.71f,side*(l*.5f-.016f),w*.19f,.17f,.06f,light);
   if(near)m.light(p+f*side*(l*.5f+.31f)+r*s*w*.357f+Y*.696f,light.c*(side>0?1.26f:.65f),side>0?5.7f:3.1f);
  }
 }
}
vec3 along(const vector<vec3>&path,float offset,float total,vec3&dir){
 if(path.size()<2)return path.front();
 float t=fmod(offset,total);
 for(size_t j=1;j<path.size();j++){
  auto a=path[j-1],b=path[j];float d=length(b-a);
  if(t<=d||j==path.size()-1){dir=unit(horiz(b-a));return mix(a,b,clamp(t/max(.001f,d),0.f,1.f));}
  t-=d;
 }
 return path[0];
}
