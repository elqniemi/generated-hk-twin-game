#pragma once

namespace ferry::pier {
// Keep the long seaward part of each gangway open to the harbour.
// The shorter passenger sections follow the same mitred joints as the
// floor and rails, including the dogleg around the Pier 7 west stair.
struct Shelter {
 Mesh&m;
 const Approach&walk;
 int lod;
 Paint trim,stripe;
 const Paint stainless{0x9ca6a3,METAL},underside{0xd6d5bd,PLAIN,.063f};
 const Paint bulb{0xffefd7,PLAIN,1.58f};
 void bay(size_t i,bool first,bool last){
  auto a=walk.line[i-1],b=walk.line[i],u=walk.rim[i-1],v=walk.rim[i];
  auto d=unit(horiz(b-a));
  float run=dist(a,b);
  int spans=max(1,int(ceil(run/4.28f)));
  auto axis=[&](float t){return mix(a,b,t);};
  auto rail=[&](float t){return mix(u,v,t);};
  auto top=[&](float t,float x){return axis(t)+rail(t)*x+Y*(3.25f-abs(x)*.217f);};
  auto roof=walk.crossing==2?Paint(0x466960,METAL):Paint(0x718189,METAL);
  for(float s:{-1.f,1.f}){
   auto p=top(0,s*1.099f),q=top(1,s*1.099f);
   auto l=top(0,0),h=top(1,0);
   auto dark=Y*.101f;
   if(s>0){
    m.quad(l,p,q,h,roof);
    m.quad(l-dark,h-dark,q-dark,p-dark,underside);
   }else{
    m.quad(l,h,q,p,roof);
    m.quad(l-dark,p-dark,q-dark,h-dark,underside);
   }
   m.bar(p-Y*.081f,q-Y*.081f,.123f,.246f,trim);
   if(!lod)continue;
   m.bar(p-Y*.104f,q-Y*.104f,.134f,.043f,stripe);
   for(float x:{0.f,.367f,.731f}){
    if(x==0&&s<0)continue;
    auto lift=Y*.019f;
    m.bar(top(0,s*x)+lift,top(1,s*x)+lift,.049f,.052f,stainless);
   }
   // Set the uprights into the top rail. The knee brackets are well
   // above the passenger envelope and share the slope of each bay.
   for(int j=first?0:1;j<=spans;j++){
    float t=float(j)/spans;
    auto foot=axis(t)+rail(t)*(s*.988f)+Y*1.056f;
    auto end=top(t,s*.988f)-Y*.095f;
    auto bar=unit(rail(t))*s;
    m.box((foot+end)*.5f,d,.092f,end.y-foot.y,.101f,trim);
    m.box(foot+Y*.106f,d,.163f,.284f,.159f,stainless);
    m.bar(end-Y*.093f,top(t,0)-Y*.141f,.077f,.094f,stainless);
    // At a ticket board the standard diagonal cuts across the legend,
    // especially at a mitred return. Use a short welded bracket there.
    auto shift=foot-walk.ticket.p;
    bool bySign=abs(dot(shift,walk.ticket.d))<1.97f&&abs(dot(shift,walk.ticket.r))<2.4f;
    m.bar(end-Y*(bySign?.172f:.566f),end-bar*(bySign?.121f:.56f)-Y*.033f,.066f,.081f,trim);
    if(lod==2){
     m.box(foot+Y*.279f,d,.103f,.068f,.114f,stripe);
     auto p0=end+bar*.118f;
     m.rod(p0-Y*1.811f,p0,.032f,stainless,6);
    }
   }
   for(float t:{0.f,1.f}){
    if(t==0?!first:!last)continue;
    m.bar(top(t,0)-Y*.056f,top(t,s*1.099f)-Y*.056f,.124f,.19f,trim);
   }
  }
  if(!lod)return;
  for(int j=0;j<spans;j++){
   float t=(j+.5f)/spans;
   auto p=top(t,0)-Y*.221f;
   m.box(p,d,1.607f,.088f,.317f,stainless);
   m.box(p-Y*.062f,d,1.48f,.05f,.249f,bulb);
   if(lod==2&&j%2==0)m.light(p-Y*.141f,rgb(0xffedcd)*.37f,4.52f);
  }
 }

 void sign(){
  const auto&gate=walk.ticket;
  bool hall=walk.stop.building==kowloon;
  float height=gate.signHeight;
  auto p=gate.p+Y*gate.signCenter;
  m.box(p,gate.r,2.966f,height+.075f,.164f,trim);
  for(float s:{-1.f,1.f}){
   auto a=p+gate.r*(s*1.014f)+Y*(height*.5f);
   m.bar(a,at(a,gate.p.y+(hall?2.79f:3.045f)),.045f,.06f,stainless);
  }
  if(!lod)return;
  for(float s:{-1.f,1.f}){
   auto n=gate.d*s,right=rightOf(n);
   auto face=p+n*.088f;
   m.rect(face,right*2.881f,Y*height,{0x122729,PLAIN,.044f});
   m.rect(face-Y*(height*.457f)+n*.003f,right*2.878f,Y*.028f,stripe);
   Gate::arrow(m,face-right*1.215f+n*.004f,right,height*.57f,{0x75ffb5,PLAIN,.862f});
   auto pass=face+right*1.168f+n*.006f;
   m.rect(pass-right*.28f,right*.018f,Y*(height*.72f),stainless);
   if(lod==2&&!db.glyphs.empty()){
    const auto&dest=walk.destination;
    string name=dest.zh+"|"+dest.name;
    if(s<0)switch(walk.stop.building){
     case kowloon:name="梳士巴利道|Salisbury Road";break;
     case 1109182693:name="新興海傍街|San Hing Praya Street";break;
     case 1103046964:name="露坪街|Lo Peng Street";break;
     default:name="民光街|Man Kwong Street";break;
    }
    m.sign(face-right*.057f+n*.007f+Y*.013f,right,1.747f,height*.921f,name,0xfffcf4,.699f);
    m.sign(pass+Y*.017f,right,.457f,height*.657f,s>0?"八達通|Octopus":"出閘|Exit",0xffc05c,.746f);
   }
  }
 }
 void build(){
  size_t end=walk.line.size()-1;
  // The Tsim Sha Tsui ticket barrier sits in the tiled passage.
  // Start its short awning on the public side of that passage.
  size_t start=walk.shelterStart();
  for(size_t i=start;i<=end;i++)bay(i,i==start,i==end);
  sign();
 }
};
}
