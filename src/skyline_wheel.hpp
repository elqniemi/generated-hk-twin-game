#pragma once

// Hong Kong Observation Wheel. The long centre line of OSM way 323202868
// runs along the feet of the frame. The axle is perpendicular to it.
// All travel is derived from scene time so a seek also repositions the cars.
struct HarbourWheel {
 static constexpr int cabins=42;
 static constexpr float step=2.f*PI/cabins;
 static constexpr vec3 hub{-291.089f,39.6f,3731.594f};
 static constexpr float radius=27.35f;
 static vec3 along(){return unit(vec3(9.169f,0,25.62f));}
 static vec3 radial(float angle){return along()*sin(angle)+Y*cos(angle);}
 static vec3 pivot(int i,float angle){return hub+radial(i*step+angle)*radius;}

 GPU frame,rotor;
 int detail=-1,weather=-1,inside=-1,builtInside=-1;
 float tick=-1;

 static void structure(Mesh&m,int lod,float lights){
  vec3 r=along(),n=out(r);
  Paint enamel(0xe4e5e3,PLAIN,.18f*lights),red(0xd52b43,PLAIN,.4f*lights);
  for(float side:{-1.f,1.f}){
   auto top=hub+n*(side*2.35f);
   for(float end:{-1.f,1.f}){
    auto bottom=at(hub+n*(side*5.34f)+r*(end*13.05f),6.2f);
    if(lod){
     m.tube(bottom,top,.65f,.43f,enamel,9);
     m.box(at(bottom,5.83f),r,3.8f,3.25f,2.1f,{0x938e88,CONCRETE});
     for(int j=1;j<=4;j++){
      auto v=unit(top-bottom),p=mix(bottom,top,.2f*j);
      float rad=.76f-.054f*j;
      m.rod(p-v*.105f,p+v*.105f,rad,red,8);
     }
    }else m.bar(bottom,top,1.3f,1.22f,enamel);
   }
   m.bar(at(top+side*n*2.9f-r*13.f,7.35f),at(top+side*n*2.9f+r*13.f,7.35f),.65f,.76f,enamel);
  }
  m.tube(hub-n*2.97f,hub+n*2.97f,1.73f,1.73f,red,lod?20:8);
  if(!lod)return;
  for(float s:{-1.f,1.f}){
   auto p=hub+s*n*3.f;
   m.circle(p,r*1.63f,Y*1.63f,enamel,24);
   m.circle(p+s*n*.02f,r*1.56f,Y*1.56f,red,24);
   m.circle(p+s*n*.04f,r*.32f,Y*.32f,enamel,12);
  }
  // Boarding deck, low barriers, and a light steel awning on each side.
  m.box(at(hub,9.24f),r,16.f,.52f,10.8f,{0x99938c,SLAB});
  m.box(at(hub,7.15f),r,15.5f,3.8f,9.9f,{0x676863,METAL});
  for(float s:{-1.f,1.f}){
   auto p=at(hub+s*n*4.f,9.5f);
   for(int j=-3;j<=3;j++){
    auto foot=p+float(j)*r*2.5f;
    m.box(at(foot,7.3f),r,.45f,4.5f,.45f,0x555458);
    m.box(foot+Y*1.63f,r,.1f,3.26f,.11f,enamel);
   }
   m.box(p+Y*3.27f,r,16.3f,.23f,3.17f,red);
   m.box(p+Y*3.1f+s*n*1.48f,r,16.f,.125f,.125f,{0xffe6bd,PLAIN,lights*1.7f});
   for(float y:{.49f,1.07f})for(float end:{-1.f,1.f})
    m.box(p+Y*y+end*r*4.5f,r,6.f,.055f,.055f,enamel);
   // The measured terrain slopes by over a metre across this small site.
   // Sink the lowest few risers and both stringers into the grade.
   auto edge=p+n*s*1.4f,step=n*s*.29f-Y*.175f;
   for(int i=0;i<22;i++)m.box(edge+step*(i+.5f),r,2.88f,.18f,.31f,{0xb7b5af,SLAB});
   for(float end:{-1.f,1.f}){
    auto post=edge+r*end*1.4f;
    m.bar(post-Y*.25f,post-Y*.25f+step*22.f,.15f,.34f,0x434651);
    for(int i=0;i<22;i+=4)m.bar(post+step*float(i),post+step*float(i)+Y,.063f,.063f,enamel);
    m.bar(post+Y,post+Y+step*20.f,.08f,.08f,enamel);
   }
  }
 }

 static void cabin(Mesh&m,vec3 p,vec3 r,vec3 n,Paint colour,Paint glass,float lights,bool aboard=false){
  // Bevelled glass, tapered sill and a door on each boarding side.
  constexpr vec2 ring[]={{-1,-1.05f},{-.71f,-1.35f},{.71f,-1.35f},{1,-1.05f},
                         {1,1.05f},{.71f,1.35f},{-.71f,1.35f},{-1,1.05f}};
  Paint lining(0xffe6c1,PLAIN,lights*1.24f);
  for(int j=0;j<8;j++){
   auto v=ring[j],w=ring[(j+1)%8];
   vec3 a=r*v.x+n*v.y,b=r*w.x+n*w.y;
   auto course=[&](float lo,float hi,float f,float g,Paint paint){
    m.quad(p+a*f+Y*lo,p+b*f+Y*lo,p+b*g+Y*hi,p+a*g+Y*hi,paint);
   };
   course(-1.f,-.46f,.81f,1,colour);
   if(!aboard)course(-.46f,.71f,1,1,glass);
   course(.71f,.79f,1,1.03f,lining);
   course(.79f,.97f,1.03f,.91f,colour);
   m.tri(p+Y*.97f,p+Y*.97f+b*.91f,p+Y*.97f+a*.91f,colour);
   m.tri(p-Y,p-Y+a*.81f,p-Y+b*.81f,{0x513437,METAL});
   m.rect(p+a*1.005f+Y*.125f,unit(b-a)*.084f,Y*1.17f,colour);
  }
  if(aboard){
   Paint alloy(0x9b9792,METAL),pad(0x373c43,PLAIN,.119f);
   for(float s:{-1.f,1.f}){
    auto side=p+r*(s*.72f);
    m.box(side-Y*.61f,n,1.66f,.11f,.428f,pad);
    m.box(side-Y*.57f,n,1.62f,.042f,.411f,0x743c41);
    m.box(p+s*.86f*r-Y*.37f,n,1.67f,.42f,.085f,pad);
    for(float a:{-.61f,.61f})m.bar(side+Y*-.62f+a*n,side-Y+a*n,.05f,.05f,alloy);
    m.box(p+r*(s*.935f)-Y*.342f,n,2.035f,.043f,.043f,alloy);
    m.box(p+r*(s*.712f)+Y*.814f,n,1.9f,.026f,.061f,lining);
   }
   for(auto v:ring)m.box(p+r*v.x*.963f+n*v.y*.963f+Y*.133f,r,.044f,1.22f,.054f,alloy);
   m.box(p+Y*.835f,r,1.66f,.117f,2.143f,0xe3d3bd);
   m.box(p-Y*.99f,r,1.62f,.04f,2.17f,{0x595353,SLAB});
  }
  for(float side:{-1.f,1.f}){
   auto middle=p+side*n*1.356f+Y*.125f;
   m.rect(middle,r*.057f,Y*1.17f,colour);
   m.rect(middle-Y*.38f,r*1.42f,Y*.052f,lining);
  }
 }

 // Each gondola hangs vertically below its own pin. Only the spoke web and
 // attachment points turn; neither the glazing nor the roof rolls with it.
 static void rotating(Mesh&m,int lod,float angle,float lights,int rider=-1){
  vec3 r=along(),n=out(r);
  Paint white(0xe6e1d9,PLAIN,lights*.55f),rim(0xff2446,PLAIN,lights*2.45f);
  Paint red(0xd71937,PLAIN,lights*.7f),glass(0x263e50,GLASS,.14f);
  auto strip=[&](vec3 a,vec3 b,float w,Paint paint){
   auto d=unit(cross(b-a,n))*w*.5f;
   m.quad(a-d,b-d,b+d,a+d,paint);
  };
  for(int i=0;i<cabins;i++){
   vec3 a=pivot(i,angle),b=pivot(i+1,angle);
   vec3 p=a-Y*1.65f;
   if(!lod){
    strip(a,b,.72f,rim);
    if(i%2==0)strip(hub,a,.39f,white);
    m.rect(p,r*2.28f,Y*2.03f,red);
    m.rect(p,n*2.91f,Y*2.03f,red);
    continue;
   }
   for(float s:{-1.f,1.f}){
    vec3 edge=s*n*1.72f;
    m.bar(a+edge,b+edge,.19f,.17f,rim);
    if(i%2==0)m.bar(hub+edge,a+edge,.15f,.14f,white);
    if(lod==2){
     vec3 next=pivot(i+2,angle);
     if(i%2==0)for(float t:{.33f,.51f,.7f}){
      m.bar(mix(hub,a,t)+edge,mix(hub,next,t)+edge,.075f,.076f,white);
     }
     m.bar(mix(hub,a,.947f)+edge,mix(hub,b,.947f)+edge,.108f,.11f,white);
     m.bar(a+edge,mix(hub,b,.947f)+edge,.076f,.072f,white);
     if(i%14==0)for(int j=0;j<5;j++){
      auto l=mix(hub,a,.06f+j*.175f)+edge;
      auto h=mix(hub,next,.235f+j*.175f)+edge;
      m.bar(l,h,.076f,.075f,white);
      m.bar(mix(hub,next,.06f+j*.175f)+edge,mix(hub,a,.235f+j*.175f)+edge,.076f,.075f,white);
     }
    }
   }
   m.bar(a-n*1.81f,a+n*1.81f,.15f,.15f,white);
   m.box(a-Y*.35f,r,.32f,.66f,.5f,white);
   Paint colour=i==0?Paint(0x393d43,METAL):red;
   if(lod==2||rider==i)cabin(m,p,r,n,colour,glass,lights,rider==i);
   else{
    m.box(p+Y*.1f,r,2.03f,1.47f,2.69f,glass);
    m.box(p+Y*.87f,r,2.1f,.26f,2.74f,colour);
    m.box(p-Y*.76f,r,2.f,.51f,2.67f,colour);
   }
  }
 }

 void release(){
  frame.release();rotor.release();detail=-1;tick=-1;
 }
 void draw(Renderer&r){
  const auto&cam=r.cam;
  float d=distance(cam.eye,hub);
  if(d>2250.f){if(detail>=0)release();return;}
  if(!cam.intersects(hub-vec3(19,36,31),hub+vec3(19,30,31)))return;
  int lod=d<168&&r.quality?2:d<(r.quality?460.f:180.f)?1:0;
  bool changed=lod!=detail||weather!=r.weather;
  float lights=1.f-presets[r.weather].day;
  if(changed){
   Mesh m;structure(m,lod,lights);frame.upload(m);detail=lod;weather=r.weather;
  }
  // The economical renderer may cache a far view from a fixed spatial grid.
  float rate=lod==2?30.f:lod?9.f:2.f;
  float t=!r.quality&&d>155.f?0.f:floor(r.time*rate)/rate;
  if(inside>=0){t=r.time;lod=2;}
  if(changed||tick!=t||builtInside!=inside){
   builtInside=inside;
   tick=t;Mesh m;rotating(m,lod,mod(t,300.f)*(2.f*PI/300.f),lights,inside);
   rotor.upload(m,GL_STREAM_DRAW);
  }
  r.draw(frame);r.draw(rotor);
 }
};
