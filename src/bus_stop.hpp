#pragma once
// Public transport flags retain the route membership and bilingual labels
// from the same OSM node as the street layer. Dimensions and fittings are
// an interpretation, independent of the order in which the tile streams in.
namespace bus {
struct Call {string number,terminus;};
struct Board {
 string code,operatorName;
 vector<Call> lines;
 bool roof=false,seats=false,studs=false;
 u32 colour=0x50865b,letter=0xf4f5ef;
 explicit Board(const Feature* meta){
  static const string names[]={"BUS","KMB","Citybus","LWB","MTR BUS","NLB","GMB"};
  static constexpr u32 colours[]={0x50865b,0xcd1222,0xf5c328,0xe9771f,0x1e5777,0x267c85,0x197e53};
  int type=meta?min(int(meta->sub),6):0;
  colour=colours[type];operatorName=names[type];if(type==2)letter=0x163772;
  if(!meta)return;
  roof=meta->flags&1;seats=meta->flags&2;studs=meta->flags&4;
  auto list=split(meta->name,';');
  if(!list.empty())code=list.front();
  for(size_t j=1;j<list.size();j++){
   auto mark=list[j].find('~');
   if(mark!=string::npos&&mark>0)lines.push_back({list[j].substr(0,mark),list[j].substr(mark+1)});
  }
 }
};
inline void canopy(Mesh&m,Mesh&detail,const Board&b,vec3 p,vec3 r,const string&name){
 vec3 n=out(r);
 auto centre=p-r*1.78f-n*.783f;
 Paint paint(b.colour,PLAIN,.044f),alloy(0x9ca3a2,METAL),joint(0x474e59,METAL);
 // Mount the uprights independently so neither can float on a grade.
 for(float side:{-1.f,1.f}){
  auto q=centre+r*(side*1.649f)-n*.545f;
  auto foot=db.floorPoint(q,-.031f);
  m.bar(foot,q+Y*2.636f,.099f,.102f,alloy);
  m.box(q+Y*.133f,r,.158f,.371f,.164f,joint);
  m.bar(q+Y*2.314f,q+Y*2.596f+n*1.006f,.079f,.078f,alloy);
  for(float h:{1.86f,2.29f,2.508f})detail.box(q+Y*h,r,.135f,.036f,.124f,joint);
 }
 // Rolled, folded edges, separated roof sheets and a continuous gutter.
 auto curve=[&](float t){return centre+n*(t*1.534f-.772f)+Y*(2.576f+.082f*t+.085f*sin(PI*t));};
 for(int i=0;i<5;i++){
  auto a=curve(i*.2f),c=curve((i+1)*.2f);
  m.quad(a-r*1.98f,c-r*1.98f,c+r*1.98f,a+r*1.98f,alloy,{0,0},{.18f,2.f});
  m.quad(c-r*1.98f-Y*.063f,a-r*1.98f-Y*.063f,a+r*1.98f-Y*.063f,c+r*1.98f-Y*.063f,0xc3c8c3);
  for(float side:{-1.963f,1.963f})
   m.box3((a+c)*.5f+r*side-Y*.046f,r*.055f,Y*.176f,c-a,paint);
  for(float rib:{-.96f,0.f,.96f})
   detail.box3((a+c)*.5f+r*rib-Y*.066f,r*.041f,Y*.116f,c-a,joint);
 }
 m.box(curve(0)-Y*.051f,r,4.01f,.178f,.165f,alloy);
 m.box(curve(1)-Y*.129f,r,4.03f,.271f,.095f,paint);
 m.box(curve(1)-Y*.248f,r,4.05f,.046f,.121f,alloy);
 m.sign(curve(1)-Y*.126f+n*.053f,r,3.83f,.212f,name,b.letter,.62f);
 m.box(centre+Y*2.538f+n*.364f,r,3.34f,.071f,.176f,joint);
 m.rect(centre+Y*2.499f+n*.364f,r*3.23f,n*.139f,{0xfdf6da,PLAIN,1.46f});
 m.light(centre+Y*2.252f,vec3(.69f,.64f,.52f),4.21f);
 auto frame=centre-r*1.645f+Y*1.264f+n*.017f;
 m.box(frame,n,1.101f,2.024f,.113f,joint);
 for(float side:{-1.f,1.f}){
  auto face=frame+r*(side*.065f);
  m.image(face,-n*.975f*side,Y*1.86f,POSTER,2,3,.54f);
  m.pane(face+r*(side*.009f),n*1.04f,Y*1.922f,{0x537884,47});
 }
 if(b.seats)bench(m,centre-r*.27f-n*.212f,r);
}
inline void build(Mesh&m,Mesh&detail,vec3 p,vec3 traffic,const Feature&point,const Feature*meta){
 Board b(meta);vec3 road=out(traffic);
 string name=point.name.empty()?"巴士站|Bus stop":point.name;
 if(b.roof)canopy(m,detail,b,p,traffic,name);
 else if(b.seats)bench(m,p-traffic*1.41f-road*.723f,traffic);
 if(b.studs){
  auto q=p+traffic*.625f;
  Surface::groundPoly(detail,{q-road*.49f-traffic*.261f,q+road*.49f-traffic*.261f,
                          q+road*.49f+traffic*.261f,q-road*.49f+traffic*.261f},
                          {0xe5bc4a,TACTILE},p.y-db.ground(p)+.009f,.73f);
 }
 // Pole and circular head turn across the pavement to face approaching
 // riders. Both faces are readable, with independent glyph orientation.
 vec3 n=-traffic,r=rightOf(n);
 Paint paint(b.colour,PLAIN,.13f),paper(0xfaf8ea,PLAIN,.21f),ink(0x101718,LABEL,.19f);
 auto top=p+Y*2.689f;
 m.rod(p-Y*.167f,top,.041f,chrome,9);
 m.tube(p-Y*.08f,p+Y*.21f,.134f,.112f,dark,8);
 m.tube(p+Y*.205f,p+Y*.252f,.116f,.087f,chrome,8);
 m.tube(top-n*.041f,top+n*.041f,.424f,.424f,paint,26);
 auto pocket=p+Y*1.179f;
 m.box(pocket,r,.502f,1.016f,.123f,paint);
 int count=min(12,int(b.lines.size())),cols=count>6?3:count>2?2:1,rows=max(1,(count+cols-1)/cols);
 float width=.664f/cols,height=min(.156f,.392f/rows);
 for(float side:{-1.f,1.f}){
  auto axis=r*side,normal=n*side,q=top+normal*.044f;
  m.text(q+Y*.261f,axis,Y,.101f,b.operatorName,{b.letter,LABEL,.57f},.426f);
  m.sign(q-Y*.269f,axis,.546f,.111f,name,b.letter,.573f);
  if(count==0)m.text(q,axis,Y,.159f,"巴士站",{b.letter,LABEL,.61f},.57f);
  for(int j=0;j<count;j++){
   auto c=q+axis*((j%cols-(cols-1)*.5f)*width)+Y*(((rows-1)*.5f-j/cols)*height);
   bool night=b.lines[j].number[0]=='N';
   m.rect(c,axis*(width-.007f),Y*(height-.007f),night?Paint(0x101828,PLAIN,.06f):paper);
   m.text(c+normal*.006f,axis,Y,height*.886f,b.lines[j].number,
          night?Paint(0xf9f6ec,LABEL,.55f):ink,width-.025f);
  }
  auto sign=pocket+normal*.066f;
  m.rect(sign,axis*.444f,Y*.937f,paper);
  m.rect(sign+normal*.004f+Y*.397f,axis*.443f,Y*.144f,paint);
  m.sign(sign+normal*.009f+Y*.398f,axis,.429f,.129f,name,b.letter,.56f);
  int printed=min(int(b.lines.size()),9);
  for(int j=0;j<printed;j++){
   auto&call=b.lines[j];
   auto c=sign+normal*.006f+Y*(.269f-.081f*j);
   m.rect(c+axis*-.156f,axis*.113f,Y*.066f,{0x263344,PLAIN,.128f});
   m.text(c+normal*.005f-axis*.156f,axis,Y,.054f,call.number,{0xffffff,LABEL,.56f},.099f);
   auto label=call.terminus.empty()?name:call.terminus;
   detail.sign(c+axis*.055f,axis,.284f,.061f,label,0x243849,.17f);
   detail.rect(c-Y*.04f,axis*.419f,Y*.003f,0x818994);
  }
  m.text(sign+normal*.008f-Y*.427f,axis,Y,.051f,b.operatorName,{b.colour,LABEL,.27f},.31f);
  detail.pane(sign+normal*.014f,axis*.45f,Y*.947f,{0x54686e,47});
  for(float k:{-.215f,.215f})for(float h:{-.462f,.462f})
   detail.circle(sign+normal*.011f+axis*k+Y*h,axis*.009f,Y*.009f,chrome,6);
 }
 if(!b.code.empty()){
  auto placard=p+Y*1.991f+r*.202f;
  auto text=b.code;
  auto pos=text.find_first_of("0123456789");
  if(pos&&pos<4&&text.size()<=7)text.insert(pos,"|");
  m.box(placard,r,.312f,.363f,.062f,{0x111921,PLAIN,.02f});
  for(float s:{-1.f,1.f})m.sign(placard+n*(s*.036f),r*s,.27f,.29f,text,0xfaf9e9,.52f);
 }
}
}
