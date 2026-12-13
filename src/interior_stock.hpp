#pragma once
#include "interior_objects.hpp"

namespace indoor {
// Recessed stock, strips of products and inclined trays use small, isolated
// crops of the game's own shop atlas. Their supports, casework, rails, goods
// and price tabs all occupy different depths. Never place a shop photograph
// across a navigable aisle.
struct Stock : FixtureFrame {
 explicit Stock(const FixtureFrame&frame):FixtureFrame(frame){}
 struct Sample {int cell;float l,t,r,b;};
 void stock(vec3 c,vec3 across,vec3 up,Sample part,float gain=1.f){
  vec2 origin(part.cell%3,part.cell/3);
  m.rect(c,across,up,{vec3(gain),SHOP,.42f},(origin+vec2(part.l,part.t)/418.f)/3.f,
         (origin+vec2(part.r,part.b)/418.f)/3.f);
 }
 Paint bronze{0xcd9f5e,METAL},light{0xffe6bd,PLAIN,1.14f},cold{0xe0f3ff,PLAIN,1.03f};
 void terminal(){
  float z=d*.5f;
  Paint blue(0x144065,METAL);
  box(0,1.087f,-.062f,w,2.14f,d-.123f,blue);
  box(0,1.031f,-.021f,w-.082f,1.763f,d,chrome);
  box(0,1.297f,z-.033f,w*.826f,.647f,.061f,dark);
  rect(-w*.078f,1.354f,z+.003f,w*.517f,.369f,{0x216692,PLAIN,.81f});
  label(-w*.078f,1.413f,z+.009f,w*.426f,.082f,"WELCOME",0xf4fdfa,.91f);
  for(int j=0;j<3;j++){
   rect(-w*.078f,1.319f-j*.051f,z+.006f,w*.357f,.018f,{0xb7ecf7,PLAIN,.69f});
   rect(w*.287f,1.229f+j*.094f,z+.005f,w*.148f,.023f,j==2?Paint(0x74e99e,PLAIN,.9f):chrome);
  }
  box(0,.965f,z-.031f,w*.934f,.064f,.194f,dark);
  for(int i=-1;i<=1;i++)for(int j=0;j<4;j++)
   box(i*.049f,.999f,z-.063f+j*.031f,.043f,.011f,.023f,j==3&&i?Paint(i>0?0x389358:0xc0412b):chrome);
  box(0,.819f,z-.005f,w*.466f,.061f,.063f,rubber);
  rect(0,.823f,z+.031f,w*.413f,.011f,{0x58ab78,PLAIN,.73f});
  box(0,2.044f,0,w,.249f,d+.01f,blue);
  label(0,2.049f,z+.014f,w*.671f,.183f,"ATM",0xf4fbff,.96f);
  for(float s:{-1.f,1.f})box(s*(w-.036f)*.5f,1.462f,z-.021f,.037f,.938f,.151f,blue);
  box(0,1.908f,z-.035f,w-.073f,.018f,.109f,cold);
 }
 void washers(){
  int count=clamp(int(round(w/.751f)),1,5);
  float step=w/count,z=d*.5f;
  Paint enamel(0xe4e7e5,METAL),marine(0x17677a,METAL);
  box(0,.059f,0,w,.118f,d,dark);
  for(int j=0;j<count;j++)for(int k=0;k<2;k++){
   float x=(j+.5f-count*.5f)*step,y=.532f+.917f*k;
   box(x,y+.046f,-.022f,step-.012f,.905f,d-.044f,enamel);
   box(x,y+.393f,z-.032f,step-.018f,.149f,.051f,marine);
   label(x-step*.323f,y+.392f,z+.003f,step*.19f,.089f,to_string(1+j+k*count));
   rect(x,y+.393f,z+.002f,step*.34f,.074f,0x0d2937);
   rect(x,y+.396f,z+.004f,step*.23f,.017f,{0x74e7cf,PLAIN,.914f});
   m.circle(pos(x+step*.347f,y+.395f,z),r*.039f,Y*.039f,chrome,10);
   float radius=min(step*.38f,.285f);
   vec3 mid=pos(x,y,z);
   m.tube(mid-n*.049f,mid+n*.038f,radius,radius*.949f,chrome,18);
   m.circle(mid+n*.041f,r*(radius*.843f),Y*(radius*.843f),rubber,18);
   m.circle(mid+n*.043f,r*(radius*.733f),Y*(radius*.733f),0x293f4f,18);
   m.circle(mid+n*.045f+Y*.068f-r*.063f,r*.059f,Y*.023f,0x577183,9);
   box(x+radius*.868f,y,z+.041f,.047f,.118f,.063f,marine);
  }
  box(0,1.996f,0,w,.141f,d,marine);
  label(0,1.998f,z+.01f,min(w-.073f,1.237f),.096f,"WASH   /   DRY");
 }
 void salon(){
  float back=-.5f*d;
  box(0,.449f,back+.19f,w-.022f,.889f,.362f,trim);
  box(0,.924f,back+.195f,w,.062f,.39f,{0xe7d7c6,STONE});
  box(0,1.564f,back+.044f,w-.061f,1.202f,.071f,trim);
  rect(0,1.56f,back+.082f,w-.196f,1.102f,{0x92b0b9,METAL,.153f});
  for(float s:{-1.f,1.f}){
   box(s*(w-.154f)*.5f,1.553f,back+.092f,.037f,1.144f,.029f,light);
   box(s*w*.249f,.746f,back+.379f,.122f,.03f,.027f,bronze);
   for(int j=0;j<3;j++){
    float h=.124f+fraction(id,j)*.113f;
    vec3 a=pos(s*(w*.373f-.089f*j),.957f,back+.225f);
    m.tube(a,a+Y*h,.035f,.032f,j==0?Paint(0xc69c67):j==1?Paint(0xe1e7dc):cloth,8);
    m.tube(a+Y*h,a+Y*(h+.034f),.014f,.014f,dark,7);
    m.rect(a+Y*h*.51f+n*.035f,r*.041f,Y*.056f,0xf5ebd6);
   }
  }
  vec3 c=pos(0,0,.26f);
  m.tube(c+Y*.013f,c+Y*.056f,.307f,.274f,chrome,14);
  m.tube(c+Y*.057f,c+Y*.431f,.067f,.058f,chrome,10);
  soft(c+Y*.495f,r,.532f,.148f,.458f,dark);
  soft(c+n*.228f+Y*.757f,r,.554f,.534f,.122f,rubber);
  for(float s:{-1.f,1.f}){
   m.box(c+r*(s*.268f)+Y*.612f,r,.045f,.209f,.171f,chrome);
   m.box(c+r*(s*.268f)+Y*.737f,r,.084f,.063f,.416f,rubber);
   m.bar(c+r*(s*.169f)+Y*.444f-n*.147f,c+r*(s*.169f)+Y*.131f-n*.476f,.029f,.029f,chrome);
  }
  m.box(c+Y*.131f-n*.476f,r,.422f,.034f,.132f,chrome);
 }
 void tag(float x,float y,float z,float width,int price){
  box(x,y,z,width,.074f,.014f,0x3e3224);
  rect(x,y,z+.009f,width-.009f,.063f,0xffe8b3);
  label(x,y,z+.014f,width*.89f,.057f,"$"+to_string(price),0x241e1a,0);
 }
 void goods(){
  bool rx=f.kind==Pharmacy,phone=f.kind==Electronics,market=f.kind==Market;
  float dz=d*.5f;
  Paint frame=phone?dark:rx?Paint(0xd8ded7):Paint(0x454c4e,METAL);
  int bays=clamp(int(round(w/(phone?.77f:.956f))),1,4);
  float unit=(w-.064f)/bays;
  box(0,.098f,0,w,.196f,d,frame);
  box(0,1.14f,-dz+.036f,w,2.088f,.063f,frame);
  box(0,2.118f,0,w,.16f,d,frame);
  for(int j=0;j<=bays;j++)box(unit*(j-bays*.5f),1.122f,0,.043f,1.951f,d,frame);
  box(0,2.03f,dz-.062f,w-.06f,.024f,.046f,cold);
  box(0,2.132f,dz+.007f,w-.023f,.083f,.023f,rx?Paint(0x166c60):phone?Paint(0x1d455e):Paint(0xb72d24));
  int rows=rx?6:phone?5:6;
  for(int j=0;j<bays;j++){
   u32 key=pick(id,j);
   float x=unit*(j+.5f-bays*.5f),z=dz-.195f;
   Sample part=rx?Sample{0,26,69,177,319}:phone?Sample{4,13,51,144,372}:
                    j%2?Sample{1,153,155,264,279}:Sample{1,260,125,393,278};
   // Stagger the extent to break up adjacent fridge doors.
   part.t+=fraction(key,96)*31;part.b-=fraction(key,44)*26;
   if(key%2)std::swap(part.l,part.r);
   stock(pos(x,1.101f,z),r*(unit-.039f),Y*1.847f,part,.82f);
   for(int row=0;row<rows;row++){
    float y=.186f+row*1.83f/rows,h=1.83f/rows;
    box(x,y,dz-.116f,unit-.035f,.023f,.209f,frame);
    rect(x,y+.008f,dz-.005f,unit-.051f,.042f,phone?0x627480:0xe9e3cb);
    float off=unit*(fraction(key,row)-.5f)*.512f;
    if((row+j)%2==0)tag(x+off,y+.009f,dz+.011f,min(unit*.33f,.175f),int(pick(key,row)%28+8)*(phone?11:1));
    if((row+j)%3!=1&&row!=2)continue;
    int count=clamp(int(unit/.124f),2,8);
    float step=(unit-.064f)/count;
    for(int k=0;k<count;k++){
     float a=x+(k+.5f-count*.5f)*step,front=dz-.034f-fraction(key,71+k)*.026f;
     float height=h*(.57f+.183f*fraction(key,53+k/2));
     float width=step*.882f;
     auto sample=part;
     sample.l=min(part.l,part.r)+fraction(key,row*50+k/2)*(abs(part.r-part.l)-28);
     sample.t=part.t+fraction(key,36+k/2)*86;sample.r=sample.l+22;sample.b=sample.t+36;
     box(a,y+.013f+height*.5f,front-.069f,width,height,.138f,rx?Paint(0xf6f1e4):phone?dark:Paint(0xa63626));
     stock(pos(a,y+.013f+height*.5f,front+.004f),r*(width-.006f),Y*(height-.005f),sample);
     if(!phone&&k%3==0)box(a,y+.024f+height,front-.062f,width*.46f,.024f,.061f,0xe3e6e5);
    }
   }
   if(market){
    if(glass)m.pane(pos(x,1.109f,dz+.033f),r*(unit-.023f),Y*1.851f,{0x8eabb6,47});
    box(x+unit*.41f,1.013f,dz+.082f,.025f,.557f,.032f,chrome);
    for(float y:{.741f,1.282f})box(x+unit*.41f,y,dz+.041f,.029f,.022f,.088f,chrome);
   }
  }
 }
 void produce(){
  constexpr Sample goods[]={{6,27,246,95,297},{6,328,244,406,289},{6,106,223,174,268},
                           {6,47,194,111,225},{6,319,173,375,208},{6,125,262,178,291}};
  constexpr u32 colours[]={0xda672e,0x8fa936,0xb63824,0xf2bc5c,0x6a8739,0xc67329};
  int count=clamp(int(round(w/.565f)),1,6);float step=w/count;
  box(0,.229f,0,w,.458f,d,{0x36554a,PLATE});
  box(0,.875f,-d*.458f,w,1.75f,.068f,trim);
  for(int j=0;j<3;j++)for(int i=0;i<count;i++){
   float x=(i+.5f-count*.5f)*step,y=.564f+j*.347f,z=d*(.271f-.26f*j);
   int k=pick(id,j*19+i)%6;
   box(x,y-.034f,z,step-.012f,.211f,.321f,j%2?Paint(0x225446):Paint(0x895032));
   stock(pos(x,y+.123f,z),r*(step-.035f),Y*.211f-n*.327f,goods[k]);
   box(x,y+.052f,z+.147f,step-.015f,.041f,.051f,wood);
   for(int t=0;t<3;t++){
    vec3 c=pos(x+(t-1)*step*.278f,y+.14f,z+.031f);
    m.tube(c-Y*.053f,c,.032f,.066f,colours[k],6,false);
    m.tube(c,c+Y*.05f,.066f,.032f,colours[k],6,false);
    m.circle(c+Y*.05f,r*.033f,n*.033f,colours[k],6);
   }
   if((j+i)%2==0)tag(x,y+.044f,z+.183f,.151f,10+int(pick(id,50+i+j)%25));
  }
  box(0,1.726f,0,w,.115f,d,trim);
  box(0,1.663f,d*.33f,w-.046f,.024f,.051f,light);
  label(0,1.733f,d*.5f+.009f,w*.712f,.088f,"新鮮水果  FRESH FRUIT");
 }
 void jewel(bool counter){
  float dz=d*.5f;
  Paint velvet(0x481c22,PLASTER),frame(0x39211e);
  float sill=counter?.658f:.674f,top=counter?1.208f:2.17f;
  box(0,sill*.5f,0,w,sill,d,frame);
  rect(0,sill*.55f,dz+.007f,w-.083f,sill-.153f,velvet);
  box(0,sill,0,w,.043f,d,bronze);
  if(counter){
   for(float s:{-1.f,1.f}){
    box(0,top,s*(dz-.014f),w,.052f,.033f,bronze);
    box(s*(w-.036f)*.5f,top,0,.036f,.052f,d,bronze);
   }
  }else box(0,top,0,w,.068f,d,bronze);
  box(0,top-.041f,dz-.047f,w-.06f,.021f,.064f,light);
  int count=clamp(int(round(w/.713f)),1,5);
  float step=(w-.036f)/count;
  for(int j=0;j<count;j++){
   float x=(j+.5f-count*.5f)*step;
   if(!counter)stock(pos(x,1.44f,-dz+.032f),r*(step-.016f),Y*1.427f,{3,13,94,224,288},.81f);
   for(int k=0;k<(counter?1:3);k++){
    float y=sill+.033f+k*.466f;
    box(x,y,0,step-.031f,.033f,d-.026f,velvet);
    stock(pos(x,y+.069f,.027f),r*(step-.058f),Y*.096f-n*(d*.641f),{3,23,248,224,289});
    if(k==1||counter){
     vec3 c=pos(x,y+.14f,-.046f);
     m.tube(c,c+Y*.128f,.116f,.081f,0xefe3cb,9);
     m.tube(c+Y*.127f,c+Y*.27f,.096f,.047f,0xf4ead8,9);
     for(float s:{-1.f,1.f})m.rod(c+r*s*.072f+Y*.23f+n*.029f,c+Y*.114f+n*.094f,.009f,bronze,5);
     m.circle(c+Y*.109f+n*.104f,r*.023f,Y*.033f,0xffdc83,8);
    }
   }
  }
  for(int j=0;j<=count;j++){
   float x=step*(j-count*.5f);
   for(float s:{-1.f,1.f})box(x,(top+sill)*.5f,s*(dz-.016f),.024f,top-sill,.032f,bronze);
   for(float y:{top,sill})box(x,y,0,.023f,.024f,d,bronze);
  }
  if(glass)m.pane(pos(0,(top+sill)*.5f,dz+.004f),r*(w-.045f),Y*(top-sill),{0x8d9598,47});
  if(glass&&counter)m.pane(pos(0,top+.036f,0),r*(w-.027f),n*d,{0x8a968e,47});
 }
 void pastry(vec3 c,int style,u32 key){
  float size=.95f+.086f*fraction(key,13);
  if(style==0){
   // Fluted pastry shell and a distinct custard centre.
   m.tube(c,c+Y*.037f,.049f*size,.071f*size,0xbd6b29,10,false);
   m.tube(c+Y*.037f,c+Y*.043f,.071f*size,.059f*size,0xf5c371,10,false);
   m.circle(c+Y*.044f,r*(.059f*size),n*(.059f*size),0xffce46,10);
   if(key%4==1)m.circle(c+Y*.045f+r*.012f,r*.019f,n*.013f,0xc38932,7);
  }else if(style==1){
   m.tube(c,c+Y*.036f,.063f,.082f,0xad5a27,9,false);
   m.tube(c+Y*.036f,c+Y*.082f,.082f,.052f*size,0xdc8d35,9,false);
   m.circle(c+Y*.082f,r*(.053f*size),n*(.053f*size),0xfacb6b,9);
   for(int k=-1;k<=1;k++)m.rect(c+Y*.083f+r*(k*.026f),r*.008f,n*.075f,0xd18a33);
  }else{
   // Individual layered sponge with cream and a dark fruit garnish.
   Paint batter=style==2?Paint(0x7d4227):Paint(0xe4c076);
   m.box(c+Y*.037f,r,.141f,.074f,.129f,batter);
   m.box(c+Y*.04f,r,.143f,.012f,.131f,0xffeac3);
   m.box(c+Y*.087f,r,.143f,.026f,.131f,0xffefd7);
   m.tube(c+Y*.1f,c+Y*.128f,.029f,.014f,style==2?0xa43628:0x752634,7);
  }
 }
 void cakes(){
  float dz=d*.5f;
  box(0,.271f,0,w,.542f,d,trim);
  box(0,.482f,dz,w,.037f,.021f,bronze);
  box(0,1.549f,0,w,.083f,d,wood);
  int bays=clamp(int(w/.82f),1,5);float step=w/bays;
  for(int j=0;j<=bays;j++){
   float x=step*(j-bays*.5f);
   for(float s:{-1.f,1.f})box(x,1.043f,s*(dz-.014f),.031f,1.01f,.03f,bronze);
   if(glass&&(j==0||j==bays))m.pane(pos(x,1.032f,0),n*(d-.032f),Y*.992f,{0xa1acae,47});
  }
  for(int i=0;i<bays;i++)for(int j=0;j<3;j++){
   float x=(i+.5f-bays*.5f)*step,y=.58f+.313f*j;
   stock(pos(x,y+.132f,-dz+.02f),r*(step-.035f),Y*.299f,{8,24,162+j*40.f,144,207+j*40.f},.88f);
   box(x,y,0,step-.027f,.026f,d,chrome);
   box(x,y,dz,step-.015f,.041f,.029f,bronze);
   box(x,y+.281f,dz-.069f,step-.044f,.017f,.037f,light);
   stock(pos(x,y+.076f,-.076f),r*(step-.064f),Y*.116f-n*(d-.261f),{8,25,253,141,311});
   box(x,y+.028f,dz-.163f,step-.067f,.022f,.234f,0x443425);
   u32 code=pick(id,i*42+j);
   int count=clamp(int((step-.077f)/.183f),1,6);
   for(int k=0;k<count;k++){
    if(k==count-1&&count>3&&code%7==2)continue;
    float along=x+(step-.079f)*((k+.5f)/count-.5f);
    pastry(pos(along,y+.04f,dz-.152f),code%4,pick(code,k));
   }
   tag(x,y+.032f,dz+.022f,.161f,8+int(code%13));
  }
  if(glass)m.pane(pos(0,1.038f,dz+.031f),r*w,Y*.971f,{0xb69d78,47});
 }
 void service(){
  if(f.service==Pastry){cakes();return;}
  bool roast=f.service==Roast||f.service==Noodles;
  float dz=d*.5f;
  box(0,.438f,0,w,.876f,d,roast?chrome:trim);
  box(0,.91f,0,w+.022f,.068f,d+.024f,roast?chrome:Paint(0xe4ddca));
  box(0,1.518f,-dz+.021f,w,1.167f,.045f,roast?Paint(0x879293,METAL):Paint(0x314d47,MOSAIC));
  int count=clamp(int(w/.65f),1,6);float step=w/count;
  for(int i=0;i<count;i++){
   float x=(i+.5f-count*.5f)*step;
   box(x,.49f,dz,step-.018f,.731f,.023f,roast?chrome:wood);
   box(x,.737f,dz+.021f,.155f,.023f,.031f,chrome);
   if(roast)stock(pos(x,1.433f,-dz+.055f),r*(step-.025f),Y*.948f,{2,242,65,404,236});
   else{
    box(x,1.56f,-.046f,step,.032f,d*.73f,wood);
    int cups=clamp(int(step/.128f),1,7);
    for(int j=0;j<cups;j++){
     vec3 q=pos(x+((j+.5f)/cups-.5f)*step,1.58f,-.052f);
     m.tube(q,q+Y*.154f,.038f,.052f,j%2?0xeaded1:0xfefff7,7);
     m.tube(q+Y*.155f,q+Y*.18f,.056f,.051f,trim,7);
    }
    if(i%2==0){
     box(x,1.166f,0,step-.053f,.438f,d-.091f,chrome);
     rect(x,1.124f,dz-.038f,step-.113f,.245f,dark);
     for(float s:{-1.f,1.f}){
      box(x+s*.115f,1.221f,dz-.017f,.056f,.066f,.065f,chrome);
      cup(pos(x+s*.115f,1.002f,dz-.043f));
     }
    }else for(int j=-1;j<=1;j++){
     vec3 a=pos(x+j*.142f,.944f,0);
     m.tube(a,a+Y*.25f,.057f,.057f,j==1?0x79391f:0x36504c,8);
     m.tube(a+Y*.25f,a+Y*.281f,.058f,.058f,bronze,8);
    }
   }
  }
  box(0,2.033f,0,w,.209f,d,roast?chrome:wood);
  box(0,1.914f,dz-.064f,w-.091f,.035f,.071f,light);
 }
 void draw(){
  if(meals(f.kind))service();
  else if(f.kind==Jeweller)jewel(false);
  else if(f.kind==Produce)produce();
  else goods();
 }
};
} // namespace indoor
