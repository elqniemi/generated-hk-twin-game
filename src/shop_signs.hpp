#pragma once
#include "metro.hpp"

// Each physical frontage gets its own streams for names, signwriting, joinery
// and stock. A change to a rack must not change the business next door.
struct Trade { const char *zh,*en; };
struct SignColors { u32 bg,ink; };

namespace retail {
enum Kind {
 Pharmacy, Grocery, Roast, Jewellery, Electronics, Diner, Fruit, Fashion, Bakery,
 Bank, Lobby, Office, Beauty, Watches, General, Cafe, Workshop, Mobile, Finishes, Exchange, Kinds
};
constexpr Trade families[]={
 {"明記","Ming Kee"},{"美華","Mei Wah"},{"永安","Wing On"},{"金龍","Kam Lung"},{"和興","Wo Hing"},
 {"新昌","Sun Cheong"},{"順利","Shun Lee"},{"福星","Fook Sing"},{"百樂","Pak Lok"},{"榮泰","Wing Tai"},
 {"好景","Ho King"},{"佳成","Kai Shing"},{"德豐","Tak Fung"},{"翠蘭","Tsui Lan"},{"文記","Man Kee"},
 {"廣源","Kwong Yuen"},{"新興","Sun Hing"},{"大生","Tai Sang"},{"永隆","Wing Lung"},{"天祥","Tin Cheung"},
 {"利記","Lee Kee"},{"金城","Kam Shing"},{"新華","Sun Wah"},{"合成","Hop Shing"},{"萬福","Man Fook"},
 {"華發","Wah Fat"},{"祥記","Cheung Kee"},{"美景","Mei King"},{"金海","Kam Hoi"},{"樂天","Lok Tin"},
 {"康泰","Hong Tai"},{"海記","Hoi Kee"},{"寶興","Po Hing"},{"龍記","Lung Kee"},{"瑞豐","Shui Fung"},
 {"金星","Kam Sing"},{"嘉利","Ka Lee"},{"安達","On Tat"},{"建生","Kin Sang"},{"聯昌","Luen Cheong"},
 {"興記","Hing Kee"},{"添福","Tim Fook"},{"明珠","Ming Chu"},{"金華","Kam Wah"},{"華興","Wah Hing"},
 {"永順","Wing Shun"},{"新景","Sun King"},{"恒豐","Hang Fung"},{"利源","Lee Yuen"},{"東成","Tung Shing"},
 {"榮發","Wing Fat"},{"安記","On Kee"},{"美心","Mei Sum"},{"佳寶","Kai Po"},{"廣記","Kwong Kee"},
 {"德興","Tak Hing"},{"華泰","Wah Tai"},{"萬昌","Man Cheong"},{"成記","Shing Kee"},{"金豐","Kam Fung"}
};
// English sign copy uses the local names of the trades, not literal fragments.
constexpr Trade suffixes[9][4]={
 {{"大藥房","Dispensary"},{"中西大藥房","Pharmacy"},{"藥業","Medicine Co."},{"藥房","Dispensary"}},
 {{"士多","Store"},{"便利店","Convenience Store"},{"超級市場","Supermarket"},{"食品","Foods"}},
 {{"燒味飯店","Siu Mei"},{"燒鵝","Roast Goose"},{"燒臘","BBQ"},{"燒味","BBQ Restaurant"}},
 {{"珠寶","Jewellery"},{"金行","Goldsmith"},{"珠寶金行","Jewellery"},{"珠寶公司","Jewellers"}},
 {{"電器","Electric Co."},{"電訊","Telecom"},{"數碼","Digital"},{"手機","Mobile"}},
 {{"茶餐廳","Cafe"},{"冰室","Bing Sutt"},{"粥麵","Congee & Noodles"},{"雲吞麵","Wonton Noodles"}},
 {{"生果","Fruit"},{"鮮果店","Fresh Fruit"},{"果欄","Fruit Co."},{"水果店","Fruit Shop"}},
 {{"時裝","Fashion"},{"服飾","Boutique"},{"時裝店","Collection"},{"潮流服飾","Mode"}},
 {{"餅家","Bakery"},{"西餅","Cakes"},{"麵包店","Bakery"},{"餅店","Cake Shop"}}
};

string upperAscii(string s){
 for(char& c:s)if(c>='a'&&c<='z')c+='A'-'a';
 return s;
}
inline bool sevenEleven(const string&upper){
 return upper.find("7-ELEVEN")!=string::npos||upper.find("7 ELEVEN")!=string::npos||
        upper.find("7-11")!=string::npos||upper.find("7ELEVEN")!=string::npos;
}
string nameFor(int family,int kind,RNG& rng){
 auto f=families[family%std::size(families)];
 auto suffix=rng.pick(suffixes[clamp(kind,0,8)]);
 string cn=string(f.zh)+suffix.zh;
 if(rng.yes(kind==Roast||kind==Fruit||kind==Diner?.33f:.1f))return cn;
 string en=string(f.en)+" "+suffix.en;
 return cn+"|"+(rng.yes(.56f)?upperAscii(en):en);
}

// Full-width Latin/digits in the LandsD building names are not necessarily
// in the font subset. Keep complete renderable lines, never a row of '?'.
string readableLabel(const string& name){
 string out;
 for(const auto& line:split(name,'|')){
  string s;
  for(size_t i=0;i<line.size();){
   if(i+1<line.size()&&u8(line[i])==0xc2&&u8(line[i+1])==0xa0){s+=' ';i+=2;continue;}
   if(i+2<line.size()&&u8(line[i])==0xef&&(u8(line[i+1])==0xbc||u8(line[i+1])==0xbd)){
    int ascii=32+64*(u8(line[i+1])-0xbc)+u8(line[i+2])-0x80;
    if(ascii>=33&&ascii<=126){s+=char(ascii);i+=3;continue;}
   }
   s+=line[i++];
  }
  bool ok=!s.empty();
  for(auto c:utf8(s))if(!db.glyphs.count(c)){ok=false;break;}
  if(ok&&s!=out){
   if(!out.empty())out+='|';
   out+=s;
  }
 }
 // Some name-only OSM records combine Chinese and English on a single
 // line. Split at a script boundary only when the two sides are unambiguous.
 // Keep mixed-script brand names and all explicitly supplied line breaks.
 if(out.find('|')==string::npos){
  size_t space=out.find(' ');
  if(space>=6&&space!=string::npos&&space+2<out.size()){
   auto chinese=utf8(out.substr(0,space));
   bool split=std::all_of(chinese.begin(),chinese.end(),[](u32 c){return c>=0x3400&&c<=0x9fff;});
   int latin=0;
   for(auto c:utf8(out.substr(space+1))){
    if(c>=0x3400)split=false;
    if((c>='A'&&c<='Z')||(c>='a'&&c<='z'))++latin;
   }
   if(split&&latin>=2)out[space]='|';
  }
 }
 return out;
}
u32 labelKey(const string& name){
 u32 code=2166136261u^u32(name.size());
 for(unsigned char c:name)code=(code^c)*16777619u;
 return code;
}
// Optional little-endian table. The pack's nine original classes remain usable
// by themselves. Do not equate bank with jeweller or shopping mall with tailor.
struct TradeIndex {
 vector<pair<u32,u8>> rows;
 TradeIndex(){
  std::ifstream in("data/facade_types.hk",std::ios::binary);
  char magic[4];
  if(!in.read(magic,4)||std::memcmp(magic,"HKT1",4))return;
  u32 key;u8 kind;
  while(in.read(reinterpret_cast<char*>(&key),4)&&in.read(reinterpret_cast<char*>(&kind),1)){
   if(kind<Kinds)rows.emplace_back(key,kind);
  }
 }
 int lookup(const string& name,int fallback)const{
  auto key=labelKey(name);
  auto it=std::lower_bound(rows.begin(),rows.end(),key,[](const auto& a,u32 k){return a.first<k;});
  return it!=rows.end()&&it->first==key?it->second:fallback;
 }
};
int kindFor(const string& name,int type){
 static const TradeIndex trades;
 auto has=[&](const char* s){return name.find(s)!=string::npos;};
 if(has("找換")||has("Money Exchange")||has("Currency Exchange"))return Exchange;
 if(has("電訊")||has("寬頻")||has("China Mobile")||has("China Unicom")||has("HKBN")||has("Telecom"))return Mobile;
 if(has("磁磚")||has("雲石")||has("Sanitary Ware")||has("Building Materials")||has("Decoration Materials"))return Finishes;
 if(has("麵包")||has("餅家")||has("Bakery"))return Bakery;
 if(has("Pizza")||has("Coffee")||has("咖啡"))return Cafe;
 if(has("燒味")||has("燒鵝")||has("燒臘")||has("叉燒"))return Roast;
 if(has("銀行")||has(" Bank")||has("HSBC"))return Bank;
 if(has("商場")||has("酒店")||has(" Mall")||has(" Hotel"))return Lobby;
 // A counter of hanging roasts is too specific for a generic fast food tag.
 return trades.lookup(name,type==Roast?Cafe:type>=0&&type<Kinds?type:General);
}

SignColors scheme(int type,const string& name,RNG& rng){
 constexpr SignColors signs[][4]={
  {{0xeeebd9,0xc41c1b},{0xaa181c,0xfff8df},{0x006a55,0xf2fff3},{0xf1eddd,0x126450}},
  {{0x155a55,0xffecd4},{0x004b8a,0xfffbec},{0xe8c65c,0x8e190d},{0x981920,0xffe994}},
  {{0x9e1416,0xffda73},{0xf0cd75,0x8a1110},{0x77161c,0xffefc4},{0x254338,0xfcd889}},
  {{0x601323,0xffd484},{0x211c18,0xedc681},{0x9f151a,0xffdd94},{0x233d3a,0xf7d292}},
  {{0x064692,0xf4f8ff},{0xd64b16,0xfff9ef},{0x20232b,0x67e6ec},{0x85283a,0xfff9fb}},
  {{0x08605c,0xfff5cc},{0xe9e1bd,0x9e1d16},{0x822020,0xfdd264},{0x233732,0xf0dc9c}},
  {{0x2a5b2b,0xffedb5},{0xe6b441,0x6c2410},{0x902821,0xffffbf},{0x234d41,0xe6e48d}},
  {{0x151619,0xf4eee2},{0xe4dbcd,0x292221},{0x482536,0xffe6dc},{0x252834,0xf4f4f3}},
  {{0x66311e,0xffe4ae},{0xefe2bb,0x783c21},{0xba5025,0xffefcd},{0x4a2d24,0xffdb9d}},
  {{0xf0eee7,0xa31f24},{0x123765,0xf6faff},{0x7d1924,0xfff8f2},{0x174959,0xf3fffb}},
  {{0x252c30,0xf9dfaa},{0x43332a,0xfff6d5},{0x18272c,0xede2c9},{0x373439,0xfff9e3}},
  {{0xf6f0df,0x274c5d},{0x345065,0xe5f4ff},{0xede9db,0x793731},{0x165864,0xfffaf4}},
  {{0xe7d9d3,0x612346},{0x412138,0xffddeb},{0x431928,0xfff0ec},{0xe8ded8,0x3e3133}},
  {{0x1e2022,0xfbe9bc},{0x282f3e,0xfff4e3},{0x41342f,0xfadca4},{0x26373e,0xf0e3c2}},
  {{0x2b3134,0xfff9e8},{0x274457,0xf9f3dc},{0xf1e3cc,0x48342c},{0x852134,0xffefe0}},
  {{0x303426,0xf6e6c6},{0x59352b,0xffe3c2},{0x173b38,0xe9e2ca},{0x392c2b,0xfff5e6}},
  {{0x153b60,0xe7f0f3},{0x8e2124,0xffea9d},{0xe5dcbe,0x533321},{0x27413e,0xf3e7ae}}
 };
 auto has=[&](const char* s){return name.find(s)!=string::npos;};
 if(has("7")&&sevenEleven(upperAscii(name)))return {0x00614d,0xfff4e6};
 if(has("Starbucks"))return {0x134237,0xfaf8ef};
 if(has("Mannings")||has("萬寧"))return {0xeb621a,0xfff9ef};
 if(has("Watsons")||has("屈臣氏"))return {0x00747b,0xfaeded};
 if(has("HSBC")||has("滙豐")||has("中國銀行"))return {0xecebe6,0x9c131d};
 if(has("恒生銀行")||has("Hang Seng Bank"))return {0x135e48,0xfffcf4};
 if(has("渣打銀行")||has("Standard Chartered"))return {0x12467f,0xf5f2e7};
 if(has("東亞銀行")||has("Bank of East Asia"))return {0x982032,0xf5f0e2};
 if(has("Circle K")||has("OK便利店"))return {0xae1917,0xfffbec};
 if(has("惠康")||has("Wellcome"))return {0xab1816,0xffde55};
 if(has("百佳")||has("PARKnSHOP"))return {0x174c8b,0xfff8e9};
 if(has("McDonald")||has("麥當勞"))return {0x351e1c,0xffcd48};
 if(has("肯德基")||has("KFC")||has("Pizza Hut"))return {0xae1727,0xfff9f1};
 if(has("大家樂")||has("Café de Coral"))return {0xc45518,0xfff9e6};
 if(has("大快活")||has("Fairwood"))return {0xd56a14,0xfff8ea};
 if(has("太平洋咖啡")||has("Pacific Coffee"))return {0x71201e,0xffeed9};
 if(has("CSL")||has("csl."))return {0x103f84,0xffffff};
 if(has("周大福"))return {0x821529,0xffebb2};
 // Branches of a mapped chain share a visual identity across the city.
 if(type==Mobile)type=Electronics;
 if(type==Finishes)type=General;
 if(type==Exchange)type=Office;
 return signs[type][name.empty()?rng.i(4):hash32(labelKey(name))%4];
}
bool pale(u32 bg){return ((bg>>16)+((bg>>8)&255)+(bg&255))>510;}
void outline(Mesh& m,vec3 p,vec3 r,float w,float h,float thickness,Paint color){
 for(float s:{-.5f,.5f}){
  m.rect(p+r*(w-thickness)*s,r*thickness,Y*h,color);
  m.rect(p+Y*(h-thickness)*s,r*(w-2*thickness),Y*thickness,color);
 }
}
// Projecting signs can draw the same bilingual label four times. Measure once,
// then reuse the decoded lines for all copies. A line ends at the next '|'.
struct SignLabel {
 struct Line {
  vector<u32> chars;
  float width=0,margin=0;
  void set(const string& s){
   chars=utf8(s);width=margin=0;
   for(auto ch:chars){
    auto it=db.glyphs.find(ch);
    float step=it==db.glyphs.end()?.58f:it->second.width;
    width+=step;
    // Each square glyph is centred over its advance. Account for the
    // overhang at both ends of a Latin line as well as the visible ink.
    if(ch==chars.front()||ch==chars.back())margin=max(margin,1.f-step);
   }
  }
  float fit(float w,float h)const{return chars.empty()?0.f:min(h,w/max(.01f,width+margin));}
 } top,bottom;
 explicit SignLabel(const string& name){
  size_t end=name.find('|');
  if(end==string::npos){top.set(name);return;}
  top.set(name.substr(0,end));
  size_t start=end+1;
  bottom.set(name.substr(start,name.find('|',start)-start));
 }
 void draw(Mesh& m,vec3 p,vec3 r,float w,float h,Paint ink)const{
  if(bottom.chars.empty()){
   m.text(p,r,Y,top.fit(w,h*.97f),top.chars,top.width,ink,w);
   return;
  }
  float a=top.fit(w,h*.68f),b=bottom.fit(w,h*.33f);
  m.text(p+Y*b*.5f,r,Y,a,top.chars,top.width,ink,w);
  m.text(p-Y*a*.5f,r,Y,b,bottom.chars,bottom.width,ink,w);
 }
};
void signText(Mesh& m,vec3 p,vec3 r,float w,float h,const string& name,Paint ink){
 SignLabel(name).draw(m,p,r,w,h,ink);
}
} // namespace retail

string inventedShop(RNG& rng,int type){
 return retail::nameFor(rng.i(std::size(retail::families)),type,rng);
}

namespace retail {
// Age enamel under a rain lip without baking lettering into the background.
// The coating follows the board, including both faces of a perpendicular sign.
void enamel(Mesh& m,vec3 p,vec3 r,float w,float h,u32 tint,float emit,u32 key,bool aged){
 RNG rng(key+931);
 vec2 uv(rng.f(),rng.f());
 vec3 color=rgb(tint);
 int mat=aged?PLASTER:PLAIN;
 float fade=aged?rng.range(.67f,.81f):.89f;
 float scale=aged?1.12f:1.f;
 vec3 n=out(r);
 // The frame occludes the edges of a recessed acrylic diffuser.
 u32 base=m.v.size();
 for(int j=0;j<=4;j++){
  float t=float(j)*.25f;
  float brightness=(j==0?fade:j==4?fade+.043f:1.f)*scale;
  vec3 c=p+Y*(h*(t-.5f));
  for(float x:{-.5f,.5f})
   m.vertex(c+r*w*x,n,uv+vec2(x*w*.245f,(1-t)*h*.28f),{color*brightness,mat,emit});
  if(j){
   u32 b=base+(j-1)*2;
   m.idx.insert(m.idx.end(),{b,b+1,b+3,b,b+3,b+2});
  }
 }
}
constexpr float bladeReach=4.28f;
void mountedBlade(Mesh& m,vec3 p,vec3 r,const string& name,SignColors colors,u32 key,
                  float headroom,float setback,bool aged,bool near,bool closed,bool large=false,
                  float reach=bladeReach){
 RNG rng(key);
 if(name.empty()||headroom<1.17f)return;
 SignLabel label(name);
 const auto&cs=label.top.chars;
 bool vertical=cs.size()>=2&&cs.size()<=7&&rng.yes(large?.92f:.76f)&&headroom>.56f*cs.size()+.41f;
 for(auto c:cs)if(c<0x3400||c>0x9fff||!db.glyphs.count(c))vertical=false;
 float w=vertical?rng.range(.71f,1.08f):rng.range(1.46f,2.77f);
 float h=min(headroom-.23f,vertical?min(5.14f,w*(cs.size()+.51f)):rng.range(.73f,1.26f));
 float gap=setback+rng.range(.02f,.21f),depth=rng.range(.14f,.238f);
 if(large){
  // Tall apartment signs on triangulated outriggers above the pavement.
  // Include the end stops and power feed in the 4.28 m clearance envelope.
  w=vertical?rng.range(1.17f,1.57f):rng.range(2.31f,2.77f);
  h=min(headroom-.23f,vertical?min(7.71f,w*(cs.size()+.48f)):rng.range(1.21f,1.89f));
  gap=rng.range(max(setback+.04f,vertical?1.66f:1.21f),bladeReach-.146f-w);
 }
 // Keep the outside edge, access hatch and catches within the allowed span.
 w=min(w,reach-.1f-gap);
 // Raise the projecting tray by half its lower metal casing.
 vec3 n=out(r),c=p+n*(w*.5f+gap)+Y*(h*.5f+.041f);
 Paint bracket(aged?0x554937:0x555e61,METAL),rim(aged?0x91806b:0x909a9a,METAL);
 // A bolted backplate, two outriggers and triangular braces remain visible
 // from below. Keep the struts within the measured roof height.
 m.box(p+n*.124f+Y*h*.5f,r,.158f,h*.81f,.283f,bracket);
 for(float s:{-.36f,.36f}){
  vec3 b=c+Y*h*s-n*w*.5f;
  m.box(b-n*gap*.5f,r,.109f,.089f,gap+.16f,bracket);
  m.bar(b-n*.064f,b-n*(gap-.184f)-Y*sign(s)*min(.51f,h*.295f),.048f,.047f,rim);
  if(large){
   vec3 rail=-Y*sign(s)*min(.29f,h*.16f);
   m.box(b-n*gap*.5f+rail,r,.081f,.067f,gap+.071f,rim);
   int spans=max(3,int(gap/.37f));
   auto prev=b;
   for(int j=1;j<=spans;j++){
    auto next=b-n*((gap-.096f)*j/spans)+(j%2?rail:vec3(0));
    m.bar(prev,next,.043f,.044f,bracket);prev=next;
   }
  }
  if(near){
   m.box(b-n*(gap-.209f),r,.226f,.217f,.131f,rim);
   m.box(b-n*.074f,r,depth+.029f,.169f,.102f,bracket);
  }
 }
 if(!vertical){
  auto stay=c+n*w*.373f+Y*(h*.5f+.026f);
  m.bar(stay,p+Y*(h+min(.93f,headroom-h-.058f)),.029f,.028f,bracket);
 }
 bool neon=!closed&&!pale(colors.bg)&&(large||rng.yes(.52f));
 Paint ink(colors.ink,LABEL,closed?.064f:neon?(large?1.034f:.974f):pale(colors.bg)?.082f:.67f);
 constexpr u32 tubing[]={0xff5427,0xff3369,0x33e7d1,0xfbb441,0x70cfff};
 Paint tube(rng.pick(tubing),PLAIN,closed?.06f:1.39f);
 m.box(c,n,w+.076f,h+.081f,depth,bracket);
 m.box(c,n,w-.014f,h-.015f,depth+.024f,dark);
 bool cells=vertical&&(large||(aged&&key%3==1));
 for(float side:{1.f,-1.f}){
  vec3 dir=-n*side,base=c+r*(depth*.5f+.026f)*side;
  vec3 face=r*side;
  enamel(m,base,dir,w-.065f,h-.067f,colors.bg,closed?.023f:neon?.097f:.29f,key,aged);
  base+=face*.009f;
  if(large){
   outline(m,base,dir,w-.1f,h-.112f,.042f,tube);
   if(!vertical||key%2==0)outline(m,base,dir,w-.249f,h-.261f,.023f,{colors.ink,PLAIN,closed?.04f:.74f});
  }else if(neon||key%3==0)outline(m,base,dir,w-.13f,h-.133f,.019f,{colors.ink,PLAIN,neon?.81f:.18f});
  if(vertical){
   float step=min(w*.968f,(h-.197f)/cs.size()),size=min(w-.156f,step*(cells?.91f:.985f));
   for(size_t j=0;j<cs.size();j++){
    auto uv=db.glyphs.at(cs[j]).uv;
    vec3 pos=base+Y*(step*((cs.size()-1)*.5f-j));
    if(large&&key%2==1){
     // Round illuminated medallions on one family of double-sided trays.
     float radius=min(w-.267f,step*.94f)*.5f;
     m.circle(pos+face*.004f,dir*radius,Y*radius,tube,near?16:10);
     m.circle(pos+face*.009f,dir*(radius-.04f),Y*(radius-.04f),{colors.bg,PLAIN,closed?.03f:.29f},near?16:10);
     size=radius*1.54f;
    }else if(cells&&j)m.rect(pos+Y*step*.5f,dir*(w-.139f),Y*(large?.051f:.023f),bracket);
    if(near)m.rect(pos+face*.007f-Y*.018f-dir*.014f,dir*size,Y*size,{0x211c16,LABEL},uv,uv+db.glyphSize);
    m.rect(pos+face*.022f,dir*size,Y*size,ink,uv,uv+db.glyphSize);
   }
  }else{
   if(near)label.draw(m,base+face*.009f-Y*.018f-dir*.014f,dir,w-.28f,h-.21f,{0x211c18,LABEL});
   label.draw(m,base+face*.023f,dir,w-.28f,h-.21f,ink);
  }
 }
 if(near){
  // Access hatch, lock strip and power feed on the visible edge.
  m.box(c+n*(w*.5f+.047f),r,depth*.81f,h*.83f,.027f,rim);
  for(float t:{-.387f,.387f})m.box(c+n*(w*.5f+.066f)+Y*h*t,r,depth*.96f,.057f,.038f,bracket);
  m.bar(p+n*.27f+Y*(h*.21f),p+n*gap+Y*(h*.164f),.026f,.027f,rubber);
 }
 if(large){
  for(float s:{-.5f,.5f})m.box(c+r*depth*s+n*(w*.5f+.045f),r,.034f,h,.029f,tube);
  if(near&&!closed){
   int bulbs=clamp(int(h/.294f),4,22);
   for(int i=0;i<bulbs;i++){
    auto q=c+n*(w*.5f+.081f)+Y*(h*((i+.5f)/bulbs-.5f));
    m.rect(q,r*(depth*.43f),Y*.061f,{0xffe6b2,PLAIN,1.32f});
   }
  }
 }else if(neon){
  for(float s:{-.5f,.5f})m.box(c+r*depth*s+n*(w*.5f+.045f),r,.019f,h,.021f,{colors.ink,PLAIN,.84f});
 }
 if(!closed){
  // The actual signwriter's colours determine the wash on its mounting
  // wall. Treat a dark enamel backing as a reflector, not an emitter.
  auto face=rgb(colors.bg),type=rgb(colors.ink);
  float area=clamp(w*h*.24f,.56f,1.27f);
  vec3 radiance=(face*face*(neon?.58f:.79f)+type*type*(neon?.61f:.236f))*area;
  m.light(c-Y*h*.27f,radiance,large?6.48f:5.03f);
 }
}
} // namespace retail
void blade(Mesh& m,vec3 p,vec3 r,const string& name,SignColors colors,u32 key){
 retail::mountedBlade(m,p,r,name,colors,key,7.f,.82f,false,true,false);
}
