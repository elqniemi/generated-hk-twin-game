#pragma once
#include "shop_plan.hpp"
#include "shop_goods.hpp"

namespace retail {
// Piece space is shared with collision. +n faces the aisle, +r runs along
// the countertop, and the fixture starts at the finished floor.
struct FixtureMesh:Goods {
 const Plan&room;
 const Piece&piece;
 int lod;
 float w,d,front;
 Paint enamel,ink;
 FixtureMesh(Mesh&m,const Plan&room,const Piece&item,int level):
  Goods(m,room.at(item.x,0,item.z),item.face?rightOf(-float(item.face)*room.r):room.r),
  room(room),piece(item),lod(level),w(item.w),d(item.d),front(.5f*d),enamel(room.colors.bg),ink(room.colors.ink){}
 vec3 attendant()const{return at(-.099f,0,-front+.32f);}
 bool staffed()const{return piece.kind==Fixture::Checkout&&d>=1.215f&&w>=1.24f;}
 void checkout()const{
  // Register, split bagging counter and impulse purchases. The illuminated
  // customer display and card reader sit just above the scanner window.
  float deck=min(d-.023f,.624f),mid=front-.5f*deck-.017f;
  bool express=w<1.17f||d<.51f;
  Paint trim(0x314047,METAL),stone(0xe4ddca,STONE),till(0x1e292d),display(0x24576a,PLAIN,.84f);
  box(0,.069f,mid-.016f,w-.081f,.138f,deck-.065f,dark);
  box(0,.508f,mid,w-.046f,.774f,deck-.037f,enamel);
  box(0,.913f,mid,w,.073f,deck,stone);
  for(float y:{.16f,.854f})box(0,y,front-.027f,w-.029f,.031f,.022f,trim);
  if(!express){
   face(0,.521f,front-.031f,w-.12f,.526f,{0xece7db,PLAIN,.127f});
   signText(m,at(0,.527f,front-.021f),r,w-.216f,.266f,room.name,{pale(room.colors.bg)?room.colors.ink:room.colors.bg,LABEL,.084f});
  }
  float screen=express?0.f:-w*.166f;
  box(screen,.98f,mid-.041f,.341f,.061f,.245f,till);
  box(screen,1.076f,mid-.056f,.062f,.176f,.062f,trim);
  box(screen,1.212f,mid-.032f,.362f,.244f,.079f,till);
  face(screen,1.213f,mid+.012f,.332f,.208f,display);
  label(screen,1.241f,mid+.017f,.274f,.043f,"WELCOME",0xeffeff,.983f);
  label(screen,1.183f,mid+.017f,.277f,.042f,"歡迎光臨",0xdffff8,.804f);
  if(!express){
   box(screen+.36f,.966f,mid,.235f,.032f,.215f,rubber);
   m.rect(at(screen+.36f,.986f,mid),r*.178f,n*.149f,{0x355553,GLASS});
   m.rect(at(screen+.36f,.991f,mid),r*.171f,n*.006f,{0xf75b29,PLAIN,1.32f});
   auto terminal=at(screen,1.038f,front-.085f);
   auto angle=unit(n*.71f-Y),up=out(r);
   m.box(terminal-Y*.046f,r,.11f,.097f,.104f,till);
   auto normal=unit(Y+up*1.41f);
   m.box3(terminal,r*.119f,angle*.176f,normal*.027f,till);
   m.rect(terminal+normal*.017f-angle*.039f,r*.091f,angle*.058f,{0x5dcccb,PLAIN,.711f});
   if(lod>=1)for(int j=0;j<3;j++)for(int k=-1;k<=1;k++){
    auto q=terminal+r*(k*.031f)+angle*(.014f+.022f*j)+normal*.018f;
    m.rect(q,r*.024f,angle*.015f,j==2&&k?Paint(k>0?0x4ab27b:0xc57139):chrome);
   }
   if(w>1.41f){
    // Cardboard gum trays face the queue.
    float x=w*.361f;
    for(int k=0;k<2;k++){
     float y=.967f+.127f*k;
     box(x,y,mid,.313f,.033f,.213f,trim);
     line(x,y+.017f,mid+.067f,.287f,.124f,2,piece.id+u32(k),min(lod,1));
    }
   }
  }
  if(lod>=1){
   float edge=-.5f*w+.018f;
   box(edge,1.405f,mid,.029f,.922f,.034f,chrome);
   box(edge+.177f,1.879f,mid,.383f,.177f,.056f,enamel);
   label(edge+.177f,1.882f,mid+.039f,.346f,.085f,"收銀  PAY",room.colors.ink,.643f);
   box(edge+.177f,1.973f,mid,.382f,.015f,.041f,{0xfaefbf,PLAIN,.98f});
   box(0,.284f,front-.014f,w-.149f,.022f,.018f,chrome);
   // Clip a narrow receipt to the printer, away from the screen.
   if(!express){
    box(screen-.276f,1.018f,mid,.14f,.127f,.154f,till);
    m.rect(at(screen-.276f,1.116f,mid),r*.089f,Y*.084f+n*.033f,0xf5f2e7);
   }
  }
  if(staffed()){
   // Back stock above the clerk. Warm downlight and a short cupboard.
   box(0,.512f,-front+.059f,w-.049f,1.021f,.112f,0x9c8973);
   box(0,1.902f,-front+.079f,w-.02f,.281f,.15f,0xced0c5);
   box(0,1.751f,-front+.124f,w-.046f,.016f,.056f,{0xffe6c6,PLAIN,1.27f});
   for(float s:{-.23f,.23f}){
    face(w*s,1.896f,-front+.161f,w*.437f,.229f,0xdedbcf);
    box(w*s,1.841f,-front+.181f,.129f,.015f,.032f,chrome);
   }
  }
 }
 void produce()const{
  RNG rng(piece.id);
  float limit=min(d,.81f);
  int bins=clamp(int(round(w/.515f)),1,7);
  float pitch=w/bins;
  constexpr u32 skin[]={0xeb7023,0xa6231d,0x92b846,0xffc149,0x794729,0xb6cb43};
  constexpr const char*names[]={"ORANGE","APPLE","PEAR","MANGO","KIWI","LIME"};
  box(0,.21f,0,w,.419f,d-.014f,{0x435d4b,PLATE});
  box(0,.97f,-front+.039f,w,1.94f,.066f,{0x696b50,PLASTER});
  box(0,1.923f,0,w,.166f,d,0x32594e);
  label(0,1.92f,front+.011f,w-.093f,.092f,"鮮果   FRUIT",0xffedb5,.53f);
  box(0,1.818f,front-.098f,w-.097f,.023f,.051f,{0xffe4bd,PLAIN,1.21f});
  int phase=rng.i(6);
  for(int j=0;j<3;j++)for(int k=0;k<bins;k++){
   float x=(k+.5f-.5f*bins)*pitch,y=.459f+.428f*j,z=limit*(.273f-.247f*j);
   float b=limit*.38f;
   int type=(phase+2*j+k)%6;
   box(x,y,z,pitch-.025f,.13f,b,{j==1?0x7d5431u:0x305b42u,PLATE});
   box(x,y+.062f,z+b*.489f,pitch-.016f,.028f,.018f,0xb59860);
   if(lod)for(int i=-2;i<=2;i++)face(x+i*pitch*.169f,y,z+b*.51f,pitch*.106f,.021f,0x16271c);
   int columns=clamp(int((pitch-.037f)/.117f),2,7);
   int rows=lod&&b>.21f?2:1;
   for(int row=0;row<rows;row++)for(int i=0;i<columns;i++){
    auto c=at(x+(i+.5f-.5f*columns)*(pitch-.053f)/columns,y+.116f+row*.046f,z+.038f-.112f*row);
    float rad=min(.054f,(pitch-.048f)*.459f/columns)*rng.range(.87f,1.09f);
    oval(c,unit(Y+r*rng.range(-.21f,.21f)),rad,rad*(type==2?1.34f:.94f),rgb(skin[type])*rng.range(.84f,1.08f),lod>=2?7:4);
    if(lod>=2&&type&&i%2){
     auto bud=c+Y*(rad*.83f);
     m.tri(bud,bud+r*.037f+Y*.018f,bud+n*.021f+Y*.006f,0x527833);
    }
   }
   if(k%2==0){
    float px=x-.045f;
    box(px,y-.026f,z+b*.513f,.219f,.125f,.011f,0xffd564);
    label(px,y+.005f,z+b*.514f+.012f,.186f,.043f,names[type],0x742315);
    label(px,y-.05f,z+b*.514f+.012f,.185f,.059f,"$"+to_string(8+2*rng.i(10)),0x962112);
   }
  }
 }
 void bakery()const{
  box(0,.281f,0,w,.56f,d,0x72442c);
  box(0,1.643f,0,w,.106f,d,0x7b4a2d);
  box(0,1.086f,-front+.027f,w,1.055f,.051f,0x674225);
  for(float s:{-.5f,.5f})box(s*(w-.027f),1.073f,front-.016f,.027f,1.16f,.027f,chrome);
  for(int j=0;j<3;j++){
   float y=.581f+.329f*j;
   box(0,y,0,w,.036f,d,chrome);
   box(0,y+.282f,front-.078f,w-.082f,.025f,.062f,{0xffc685,PLAIN,.984f});
   int count=clamp(int(w/.207f),2,14);
   for(int k=0;k<count;k++){
    auto c=at((k+.5f-.5f*count)*(w-.067f)/count,y+.027f,.035f);
    if(j==0){
     turn(c,Y,lod?9:5,{{0,.054f,0x9f4f1b},{.046f,.073f,0xf3b732},{.059f,.062f,0xffda73},{.059f,0,0xffba24}});
    }else if(j==1){
     turn(c,Y,lod?8:5,{{0,.068f,0xb05d29},{.045f,.084f,0xdd8a34},{.103f,.061f,0xffc05c},{.115f,0,0xf1ad48}});
    }else{
     m.box(c+Y*.057f,r,.158f,.105f,.142f,0x794230);
     m.box(c+Y*.071f,r,.16f,.019f,.145f,0xffedd4);
     m.box(c+Y*.116f,r,.16f,.015f,.145f,0xf7dcbe);
     oval(c+Y*.145f,Y,.027f,.034f,rgb(0xb31f27),5);
    }
   }
   face(0,y,front+.003f,.167f,.069f,0xfee8b6);
   label(0,y,front+.008f,.151f,.058f,"$"+to_string(7+5*j),0x6a2c15);
  }
  m.pane(at(0,1.082f,front-.007f),r*(w-.045f),Y*1.018f,{0xb9a892,47});
 }
 void kitchen()const{
  RNG rng(piece.id);
  box(0,.462f,0,w,.924f,d,{0x8e989e,METAL});
  box(0,.942f,0,w,.041f,d,chrome);
  box(0,1.555f,-front+.033f,w,1.132f,.061f,{0xd7d5bb,MOSAIC});
  int modules=clamp(int(round(w/.661f)),1,5);
  float span=w/modules;
  for(int i=0;i<modules;i++){
   float x=(i+.5f-.5f*modules)*span;
   box(x,.5f,front-.013f,span-.038f,.739f,.039f,dark);
   box(x,.76f,front+.022f,.175f,.023f,.042f,chrome);
   float z=front-.181f;
   if(i%2==0){
    box(x,1.196f,0,span-.076f,.459f,d-.148f,chrome);
    face(x,1.207f,front-.067f,span-.135f,.207f,0x1c2429);
    for(float a:{-.27f,0.f,.27f}){
     auto c=at(x+a*span,1.383f,front-.071f);
     m.circle(c+n*.009f,r*.019f,Y*.019f,{a>0?0xff7339u:0x4fca6cu,PLAIN,.692f},7);
    }
    box(x,1.033f,front-.055f,span-.117f,.031f,.117f,dark);
   }else for(int k=-1;k<=1;k++){
    auto c=at(x+k*span*.254f,.964f,z);
    turn(c,Y,7,{{0,.046f,0xeee8dc},{.141f,.058f,0xffe8cb},{.162f,.063f,0x2d2927},{.182f,0,0x352d2b}});
    m.rect(c+Y*.081f+n*.059f,r*.071f,Y*.053f,enamel);
   }
   box(x,1.824f,front-.113f,span-.025f,.505f,.041f,dark);
   face(x,1.824f,front-.086f,span-.042f,.472f,{rgb(room.colors.bg),PLAIN,.244f});
   string title=room.trade==Cafe?"COFFEE":room.trade==Roast?"SIU MEI":i%2?"NOODLES":"MILK TEA";
   label(x,1.957f,front-.079f,span-.081f,.059f,title,room.colors.ink,.57f);
   for(int j=0;j<3;j++){
    float y=1.861f-j*.093f;
    label(x+span*.269f,y,front-.078f,span*.33f,.068f,"$"+to_string(16+rng.i(29)),room.colors.ink,.632f);
    face(x-span*.157f,y,front-.081f,span*.391f,.015f,ink);
   }
  }
 }
 void baskets()const{
  // Nested plastic hand baskets sit in a welded frame at the entrance.
  int count=5+int(piece.id%6);
  Paint red(room.seven?0xbc251b:0x195d51),handle(0x282e2e);
  box(0,.091f,0,w,.034f,d,chrome);
  for(float x:{-.4f,.4f})for(float z:{-.39f,.39f})
   box(x*w,.039f,z*d,.047f,.078f,.049f,rubber);
  box(0,.223f,0,w-.11f,.214f,d-.094f,red);
  if(lod)for(int k=-4;k<=4;k++)
   face(k*.037f,.227f,(d-.091f)*.5f,.014f,.133f,0x331716);
  for(int j=0;j<count;j++){
   float y=.325f+.048f*j;
   box(0,y,0,w-.026f,.035f,d-.023f,red);
   if(lod)for(float s:{-.45f,.45f})box(0,y+.021f,s*d,w-.082f,.013f,.017f,handle);
  }
  float top=.341f+.048f*(count-1);
  box(0,top,0,w-.065f,.012f,d-.071f,0x421f20);
  for(float s:{-.5f,.5f}){
   auto q=at(s*(w-.065f),top+.015f,0);
   auto b=q+Y*.143f+n*.094f;
   m.bar(q,b,.017f,.017f,handle);
   if(s>0)m.bar(b,b-r*(w-.065f),.021f,.017f,handle);
  }
  box(0,.441f,front-.009f,.182f,.068f,.011f,0xf2e5c7);
  label(0,.44f,front+.001f,.162f,.035f,"BASKETS",0x91251c);
 }
 void hotDrinks()const{
  if(w<1.18f||d<.517f){kitchen();return;}
  Paint red(0xbc331f),coffee(0x2a211e),cream(0xfaf0d7),trim(0x939c9e,METAL);
  // Self-service coffee machine, stacked takeaway cups and backlit
  // menu. The adjacent warming cabinet has its own amber strip lights.
  box(0,.479f,0,w,.924f,d-.014f,coffee);
  box(0,.934f,0,w,.063f,d,trim);
  box(0,1.572f,-front+.03f,w,1.214f,.057f,{0xb7bbb8,METAL});
  box(0,2.025f,0,w,.287f,d,red);
  label(0,2.042f,front+.006f,w-.131f,.126f,"HOT FOOD     /     COFFEE",0xfffae7,.759f);
  box(0,1.865f,front-.067f,w-.058f,.028f,.075f,{0xffd69a,PLAIN,1.259f});
  int cupboards=clamp(int(round(w/.471f)),2,6);
  for(int j=0;j<cupboards;j++){
   float a=w/cupboards,x=(j+.5f-.5f*cupboards)*a;
   box(x,.496f,front-.013f,a-.021f,.773f,.023f,{0x7d4930,PLASTER});
   box(x,.803f,front+.007f,.154f,.024f,.025f,chrome);
  }
  float x=-w*.5f+.311f,z=front-.092f;
  box(x,1.356f,-.078f,.521f,.785f,d-.213f,dark);
  box(x,1.541f,z-.093f,.487f,.333f,.221f,coffee);
  box(x,1.015f,z-.073f,.466f,.061f,.245f,trim);
  for(int j=0;j<5;j++)box(x,1.049f,z-.115f+.027f*j,.408f,.01f,.009f,dark);
  face(x,1.581f,z+.023f,.33f,.169f,{0x3f5154,PLAIN,.67f});
  label(x,1.614f,z+.027f,.294f,.051f,"LATTE  $15",0xfdf6dc,.852f);
  label(x,1.554f,z+.027f,.295f,.048f,"BLACK  $12",0xe4f0ff,.843f);
  for(float t:{-.089f,.089f}){
   box(x+t,1.352f,z-.026f,.061f,.091f,.059f,trim);
   auto a=at(x+t,1.053f,z-.038f);
   turn(a,Y,lod?9:5,{{0,.042f,cream},{.139f,.055f,cream},{.145f,.057f,cream},{.144f,0,coffee}});
   m.rect(a+Y*.076f+n*.056f,r*.069f,Y*.072f,red);
  }
  float middle=w*.5f-.311f;
  box(middle,1.356f,-.031f,.523f,.768f,d-.145f,trim);
  face(middle,1.346f,z-.008f,.478f,.644f,0x493326);
  for(int j=0;j<3;j++){
   float y=1.069f+.191f*j;
   box(middle,y,z,.462f,.023f,.129f,trim);
   box(middle,y+.154f,z+.012f,.457f,.018f,.047f,{0xffb051,PLAIN,1.25f});
   for(int k=-1;k<=1;k++){
    auto bun=at(middle+.142f*k,y+.063f,z+.027f);
    oval(bun,Y,.061f,.046f,rgb(j?0xefaa47:0xf2dfbf),lod?8:4);
    if(lod&&j)m.rod(bun+Y*.022f-r*.049f,bun+Y*.022f+r*.049f,.016f,0x8e3724,5);
   }
  }
  m.pane(at(middle,1.362f,z+.094f),r*.482f,Y*.682f,{0xf4ca94,47});
  label(middle,1.694f,z+.097f,.434f,.054f,"HOT  $9",0xffecb2,.643f);
  int stacks=clamp(int((w-1.183f)/.145f),0,8);
  for(int j=0;j<stacks;j++){
   auto a=at((j+.5f-stacks*.5f)*.145f,.972f,z-.054f);
   float top=.227f+.086f*(j%3);
   turn(a,Y,lod?8:5,{{0,.041f,red},{top-.103f,.061f,red},{top,.059f,cream},{top,0,coffee}});
   if(lod)for(int k=0;k<4;k++){
    vec3 cap=a+Y*(top-.025f*k);
    m.rod(cap,cap-Y*.008f,.062f,cream,8);
   }
  }
  m.light(at(middle,1.608f,front+.109f),vec3(.373f,.174f,.047f),1.71f);
 }
 void table()const{
  float width=min(w-.08f,1.434f),span=min(.637f,width*.5f);
  float z=front-.5f*d;
  Paint wood(0xa0663e,PLASTER),pad(0x386253);
  box(0,.759f,z,span,.058f,d*.86f,wood);box(0,.391f,z,.081f,.724f,.081f,chrome);
  box(0,.039f,z,span*.73f,.054f,d*.58f,dark);
  for(float s:{-1.f,1.f}){
   float chair=s*width*.391f;
   box(chair,.229f,0,width*.197f,.457f,d*.94f,pad);
   box(chair+s*width*.086f,.703f,0,.062f,.637f,d*.94f,pad);
   if(lod){
    auto c=at(s*span*.286f,.792f,0);
    turn(c,Y,9,{{0,.072f,0xd2cabc},{.035f,.09f,0xf4eece},{.061f,.119f,0xfffbeb},{.068f,0,0xd4cab8}});
   }
  }
 }
 void clothes()const{
  box(0,.115f,0,w,.229f,d,{0x594532,PLASTER});
  box(0,1.917f,0,w,.061f,d,0x967555);
  box(0,1.732f,0,w-.017f,.026f,.035f,chrome);
  for(float s:{-.5f,.5f})box((w-.039f)*s,1.069f,0,.036f,1.679f,.037f,chrome);
  constexpr u32 cloth[]={0x944439,0x25445d,0x45675a,0xffedcf,0xe2a467,0xa37481,0x626677};
  RNG rng(piece.id);
  int units=clamp(int(w/.29f),1,12);
  for(int j=0;j<units;j++){
   float x=(j+.5f-units*.5f)*(w-.067f)/units;
   auto knee=at(x,.65f+rng.range(-.12f,.17f),-.021f);
   float sway=rng.range(-.052f,.052f);
   auto collar=at(x,1.632f,0),across=n*(d*.395f)+r*sway;
   vec3 tint=rgb(rng.pick(cloth));
   m.rod(collar,collar+Y*.107f,.007f,chrome,5);
   for(int i=0;i<4;i++){
    auto p=[&](int i){return across*(.5f*i-1)+r*(i%2?.023f:-.014f);};
    vec3 a=p(i),b=p(i+1);
    m.quad(knee+a,knee+b,collar+b*.711f,collar+a*.711f,{tint*(i%2?.726f:.949f),PLASTER});
   }
   for(float s:{-1.f,1.f})m.bar(collar,collar+across*s-Y*.159f,.023f,.019f,0x75563b);
  }
 }
 void display()const{
  bool jewelry=piece.kind==Fixture::Jewels;
  Paint backing(jewelry?0x40252c:0x1d303a),trim(jewelry?0xd4b071:0x82959c,METAL);
  RNG rng(piece.id);
  box(0,.296f,0,w,.59f,d,backing);
  box(0,1.314f,-front+.037f,w,1.46f,.067f,backing);
  box(0,2.067f,0,w,.073f,d,trim);
  for(int k=0;k<3;k++){
   float y=.611f+k*.476f;
   box(0,y,0,w,.033f,d,trim);
   box(0,y+.428f,front-.049f,w-.069f,.013f,.058f,{jewelry?0xffe8b3u:0xdfedffu,PLAIN,1.08f});
   bool tablet=!jewelry&&k==0&&w>1.17f;
   int count=clamp(int(w/(jewelry?.482f:tablet?.412f:.269f)),1,11);
   for(int j=0;j<count;j++){
    float x=(j+.5f-.5f*count)*w/count;
    auto c=at(x,y+.021f,0);
    if(jewelry){
     m.tube(c,c+Y*.204f,.113f,.076f,0xebe4ce,8);
     m.tube(c+Y*.204f,c+Y*.273f,.076f,.046f,0xe5ddcb,8);
     for(float s:{-.057f,.057f})m.rod(c+r*s+Y*.233f+n*.029f,c+Y*.099f+n*.11f,.006f,trim,5);
     m.circle(c+Y*.093f+n*.118f,r*.021f,Y*.027f,trim,8);
    }else{
     constexpr u32 gradient[]={0x0293b7,0xb3416b,0x6641ab,0x154381,0x216c5a,0xac5b31,0x436fc3};
     float width=tablet?.247f:.089f,height=tablet?.171f:.182f;
     auto right=unit(r+n*rng.range(-.17f,.17f)),up=unit(Y-out(right)*.161f);
     auto normal=cross(right,up),center=c+Y*.152f;
     m.box(c+Y*.033f,r,tablet?.266f:.153f,.059f,.143f,0x817d76);
     m.box3(center,right*width,up*height,normal*.017f,0x0b1216);
     auto screen=center+normal*.011f;
     m.rect(screen,right*(width-.012f),up*(height-.021f),{rng.pick(gradient),PLAIN,.549f});
     if(lod){
      uint time=8+rng.i(10);
      string clock=to_string(time)+":"+(j%2?"32":"08");
      m.text(screen+normal*.004f+up*.031f,right,up,.028f,clock,{0xf7fbff,LABEL,.641f},width-.021f);
      for(int a=-1;a<=1;a++)m.rect(screen+normal*.003f+right*(.022f*a)-up*.058f,
         right*.015f,up*.016f,{a==1?0xf9a935u:0xdbfbffu,PLAIN,.733f});
      float price=tablet?4599:2599+300*rng.i(7);
      face(x,y+.046f,front-.087f,.139f,.066f,0xe5e5e2);
      label(x,y+.046f,front-.083f,.127f,.043f,"$"+to_string(int(price)),0x173554);
     }
    }
   }
  }
  m.pane(at(0,1.332f,front-.041f),r*(w-.032f),Y*1.398f,{0x87a5a9,47});
 }
 void build()const{
  if(lod)m.pane(at(0,.009f,0),r*(w+.31f),n*(d+.21f),{0x15120e,SHADOW,2});
  switch(piece.kind){
   case Fixture::Checkout:checkout();break;
   case Fixture::Produce:produce();break;
   case Fixture::Pastries:bakery();break;
   case Fixture::Kitchen:kitchen();break;
   case Fixture::Baskets:baskets();break;
   case Fixture::HotDrinks:hotDrinks();break;
   case Fixture::Table:table();break;
   case Fixture::Phones:case Fixture::Jewels:display();break;
   case Fixture::Garments:clothes();break;
   case Fixture::Shelves:case Fixture::Chiller:
    shelving(w,d,2.166f,piece.id,lod,piece.kind==Fixture::Chiller,room.trade==Pharmacy?4:-1);break;
   case Fixture::Island:
    for(float s:{-1.f,1.f})
     Goods(m,p+n*(s*d*.25f),r*s).shelving(w,d*.5f,1.441f,piece.id+(s>0?1985u:0u),lod,false,room.trade==Pharmacy?4:-1);
    for(float s:{-1.f,1.f}){
     vec3 end=p+r*(s*w*.5f)+Y*.746f;
     m.box(end,n,d-.016f,1.423f,.036f,0x424845);
     print(m,end+r*(s*.022f),-s*n*(d-.085f),Y*.996f,55+(piece.id+(s>0))%11,.19f);
    }
    break;
  }
 }
};
} // namespace retail
