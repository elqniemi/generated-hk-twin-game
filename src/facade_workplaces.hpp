#pragma once
#include "facade_clearance.hpp"
#include "facade_districts.hpp"
#include "shop_signs.hpp"

namespace frontage {
// The utility class in blocks.hk includes everything from small huts to
// multi-storey factories. Only dress substantial, identifiable blocks.
// Keep the ground floor closed and do not invent extra retail entrances.
enum class Workplace { Plain,Factory,School,Institution };
inline Workplace workplace(const Feature& f,bool civic,townscape::Street street){
 if(f.sub!=3||f.b-f.a<8.f)return Workplace::Plain;
 auto has=[&](const char* word){return f.name.find(word)!=string::npos;};
 if(has("學校")||has("小學")||has("中學")||has("學院")||has("書院")||has("School")||has("SCHOOL")||has("College"))
  return Workplace::School;
 if(has("Church")||has("教堂")||has("廟")||has("Temple")||has("MTR ")||has("Station")||has("Terminal"))
  return Workplace::Plain;
 if(has("工業")||has("工廠")||has("工場")||has("貨倉")||has("倉庫")||has("Industrial")||has("Factory")||
    has("Warehouse")||has("Godown")||has("Manufacturing")||(!civic&&street==townscape::Workshop&&f.b-f.a>15))
  return Workplace::Factory;
 return f.b-f.a>13.f?Workplace::Institution:Workplace::Plain;
}

// Paint the building's own name on a solid stair core. Keep a complete
// single-script line and skip unsuitable labels rather than truncating.
inline void factoryName(Mesh& m,vec3 p,vec3 r,float w,float h,const string& name){
 if(h<12.f)return;
 auto parts=split(retail::readableLabel(name),'|');
 if(parts.empty())return;
 auto chars=utf8(parts.front());
 if(chars.size()<2||chars.size()>12)return;
 for(auto glyph:chars)if(glyph<0x3400||glyph>0x9fff||!db.glyphs.count(glyph))return;
 float step=min(w*.716f,(h-.66f)/chars.size());
 if(step<.61f)return;
 float length=step*chars.size();
 auto base=p+Y*(h-.26f-length*.5f);
 m.rect(base,r*(step+.22f),Y*(length+.15f),{0xe9dfbd,PLASTER},{0,0},{.4f,length*.18f});
 auto n=out(r);
 for(size_t j=0;j<chars.size();j++){
  auto uv=db.glyphs.at(chars[j]).uv;
  auto center=base+Y*(step*((chars.size()-1)*.5f-j))+n*.025f;
  m.rect(center,r*(step*.851f),Y*(step*.851f),{0x782d23,LABEL,.087f},uv,uv+db.glyphSize);
 }
}

template<class Edge>
void campusBase(Mesh& m,const Edge& e,const townscape::Finish& t,const string& name){
 float h=e.podium-e.g;
 if(!e.cls||h<2.8f||h>5.3f||abs(e.g-e.base)>1.65f)return;
 auto r=e.r,n=e.n;
 auto lintel=at(e.center,e.podium);
 if(transit().hit(at(e.center,e.g),r,e.w,-.14f,.29f,h))return;
 float height=min(1.91f,h-1.48f);
 auto center=lintel-Y*(1.025f+height*.5f);
 int bays=clamp(int(round(e.w/3.37f)),1,54);
 m.rect(center+n*.052f,r*(e.w-.32f),Y*height,{0x456578,TOWER,.11f},{0,0},{bays*2,1});
 m.rect(center+n*.091f-Y*(height*.5f),r*e.w,Y*.178f,{t.accent,STONE});
 for(int i=0;i<=bays;i++){
  auto pier=center+r*((float(i)/bays-.5f)*(e.w-.261f))+n*.127f;
  m.rect(pier,r*.258f,Y*(height+.147f),{t.paint,MOSAIC},{0,0},{.083f,height*.31f});
 }
 auto label=retail::readableLabel(name);
 if(label.empty())return;
 float width=min(e.w-.46f,11.67f);
 auto panel=lintel-Y*.488f+n*.134f;
 m.rect(panel,r*width,Y*.916f,{t.accent*.56f,METAL});
 retail::outline(m,panel+n*.015f,r,width-.11f,.852f,.023f,{0xcbb481,METAL});
 retail::signText(m,panel+n*.032f,r,width-.31f,.773f,label,{0xffedc2,LABEL,.265f});
}

template<class Edge>
void loadingBays(Mesh& m,const Edge& e,const townscape::Finish& t){
 float h=e.podium-e.g-.14f;
 if(e.w<6.2f||!e.cls||h<2.8f||h>5.3f||abs(e.g-e.base)>1.65f)return;
 auto r=e.r,n=e.n;
 int bays=clamp(int(e.w/6.4f),1,4);
 float pitch=e.w/bays,w=min(4.78f,pitch-.83f);
 for(int j=0;j<bays;j++){
  auto p=at(e.center,e.g+.08f)+r*((j+.5f)*pitch-e.w*.5f);
  if(transit().hit(p,r,w+.36f,-.2f,.32f,h))continue;
  auto center=p+Y*(h*.5f)+n*.06f;
  m.rect(center,r*(w+.25f),Y*h,{0x353d40,METAL});
  m.rect(center+n*.029f-Y*.086f,r*w,Y*(h-.22f),{mix(t.accent,vec3(.69f),.62f),SHUTTER},{0,0},{w*.39f,h*.81f});
  m.box(p+n*.136f+Y*(h-.168f),r,w+.213f,.331f,.263f,{t.accent,METAL});
  for(float side:{-.5f,.5f}){
   auto guard=p+r*(w+.192f)*side+n*.16f+Y*.51f;
   m.box(guard,r,.14f,1.02f,.128f,{0xe1ad43,METAL});
   for(float at:{-.255f,.122f})m.rect(guard+n*.069f+Y*at,r*.141f,Y*.176f,0x353931);
  }
 }
}

// Opaque bands, factory clerestories and sheltered school walkways have
// their own floor pitch. Leave the surveyed perimeter and roof untouched.
template<class Edge>
void workElevation(Mesh& m,const Feature& f,const Edge& e,const townscape::Finish& t,
                   Workplace use,bool far,bool letter){
 bool factory=use==Workplace::Factory,school=use==Workplace::School;
 auto r=e.r,n=e.n,p=at(e.center,e.podium);
 float h=e.top-e.podium;
 float pitch=factory?4.28f:school?3.61f:3.88f;
 int measured=int(f.flags)-(e.podium>e.base?1:0);
 bool plausible=measured>0&&h/measured>2.83f&&h/measured<5.41f;
 int levels=clamp(plausible?measured:int(round(h/pitch)),1,44);
 float fh=h/levels;
 float core=e.w<8.f?.41f:clamp(e.w*(factory?.17f:.113f),1.2f,4.6f);
 float direction=f.id%2?1.f:-1.f;
 float width=e.w-core;
 auto hall=p+r*(core*direction*.5f),shaft=p-r*(width*direction*.5f);
 int bays=clamp(int(round(width/(factory?1.18f:1.75f))),1,132);
 auto tint=mix(t.accent,rgb(factory?0x637b7f:0x50738a),.76f);
 vec2 uv(float(e.id%47),float((e.id>>10)%43));
 m.rect(hall+Y*(h*.5f),r*width,Y*h,{tint,TOWER,factory?.46f:.31f},uv,uv+vec2(bays,levels));
 auto trim=mix(t.paint,t.accent,school?.66f:.54f);
 m.rect(shaft+Y*(h*.5f),r*core,Y*h,{trim,school?MOSAIC:PLASTER},{0,0},{core*.27f,h*.27f});
 if(far)return;
 if(factory)loadingBays(m,e,t);
 else campusBase(m,e,t,letter?f.name:string());
 if(factory&&letter&&core>1.68f)factoryName(m,shaft+n*.109f,r,core,h,f.name);
 bool gallery=school&&e.cls;
 float depth=gallery?.476f:.182f,band=fh*(factory?.44f:school?.34f:.28f);
 // A deep sill and short return shade the floor below. Alternating coloured
 // aprons keep long factory elevations legible across the street.
 for(int i=0;i<levels;i++){
  auto start=hall+Y*(fh*i);
  auto paint=factory&&i%4==0?mix(t.paint,t.accent,.49f):t.paint;
  m.rect(start+n*depth+Y*(band*.5f),r*width,Y*band,{paint,school?MOSAIC:CONCRETE},{0,0},{width*.31f,band*.31f});
  m.rect(start+n*(depth*.5f),r*width,n*depth,{trim*.61f,SLAB});
  m.rect(start+n*(depth+.019f)+Y*(band-.071f),r*width,Y*.119f,{t.accent,METAL});
  if(gallery)m.rect(start+n*depth+Y*(band+.183f),r*width,Y*.046f,chrome);
 }
 int step=factory?5:school?2:4;
 for(int i=0;i<bays;i+=step){
  auto center=hall+r*((float(i)/bays-.5f)*width+.113f)+Y*(h*.5f);
  m.rect(center+n*(depth+.037f),r*.221f,Y*h,{t.paint,PLASTER},{0,0},{.06f,h*.29f});
  m.rect(center+r*.111f+n*(depth*.5f),-n*depth,Y*h,{trim,CONCRETE});
 }
 if(core>1.24f){
  auto slot=shaft+r*(direction*(core*.5f-.167f))+Y*(h*.5f);
  m.rect(slot+n*.065f,r*.264f,Y*h,{t.accent,METAL});
  if(!letter||!factory)m.rect(shaft+Y*(h*.5f)+n*.061f,r*(core*.38f),Y*h,{tint,TOWER,.53f},uv,uv+vec2(1,levels));
 }
}
} // namespace frontage
