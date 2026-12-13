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
 if(has("7-Eleven")||has("7 Eleven")||has("7-11"))return {0x00614d,0xfff4e6};
 if(has("Starbucks"))return {0x134237,0xfaf8ef};
 if(has("Mannings")||has("萬寧"))return {0xeb621a,0xfff9ef};
 if(has("Watsons")||has("屈臣氏"))return {0x00747b,0xfaeded};
 if(has("HSBC")||has("滙豐")||has("中國銀行"))return {0xecebe6,0x9c131d};
 if(has("Circle K")||has("OK便利店"))return {0xae1917,0xfffbec};
 if(has("McDonald")||has("麥當勞"))return {0x351e1c,0xffcd48};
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
void signText(Mesh& m,vec3 p,vec3 r,float w,float h,const string& name,Paint ink){
 auto line=split(name,'|');
 if(line.empty())return;
 // Bound both axes, including for single-line restaurant names and English-only brands.
 auto print=[&](vec3 at,const string& s,float height){
  m.text(at,r,Y,min(height,w/max(.01f,width(s))),s,ink,w);
 };
 if(line.size()==1||line[1].empty()){print(p,line[0],h*.97f);return;}
 float a=min(h*.68f,w/max(.01f,width(line[0]))),b=min(h*.33f,w/max(.01f,width(line[1])));
 print(p+Y*b*.51f,line[0],a);
 print(p-Y*a*.47f,line[1],b);
}
} // namespace retail

string inventedShop(RNG& rng,int type){
 return retail::nameFor(rng.i(std::size(retail::families)),type,rng);
}

void blade(Mesh& m,vec3 p,vec3 r,const string& name,SignColors colors,u32 key){
 using namespace retail;
 RNG rng(key);
 auto names=split(name,'|');if(names.empty())return;
 auto cs=utf8(names.front());
 bool vertical=cs.size()>=2&&cs.size()<=7&&rng.yes(.76f);
 for(auto c:cs)if(c<0x3400||c>0x9fff||!db.glyphs.count(c))vertical=false;
 float w=vertical?rng.range(.72f,1.21f):rng.range(1.65f,3.35f);
 float h=vertical?min(5.5f,w*(cs.size()+.44f)):rng.range(.8f,1.41f);
 float gap=rng.range(.39f,.82f),depth=rng.range(.148f,.29f);
 vec3 n=out(r),c=p+n*(w*.5f+gap)+Y*h*.5f;
 for(float s:{-.36f,.36f}){
  vec3 b=c+Y*h*s-n*w*.5f;
  m.box(b-n*gap*.5f,r,.105f,.097f,gap+.19f,dark);
  m.bar(b,b-n*gap+Y*.53f,.042f,.048f,chrome);
 }
 if(!vertical)m.bar(c+n*w*.39f+Y*h*.51f,p+Y*(h+1.25f),.039f,.041f,dark);
 bool neon=!pale(colors.bg)&&rng.yes(.57f);
 Paint ink(colors.ink,LABEL,neon?1.38f:pale(colors.bg)?.13f:1.04f);
 m.box(c,n,w+.08f,h+.08f,depth,dark);
 m.box(c,n,w-.02f,h-.02f,depth+.025f,{colors.bg,PLAIN,neon?.16f:.49f});
 for(float side:{1.f,-1.f}){
  vec3 dir=-n*side,base=c+r*(depth*.5f+.026f)*side;
  if(neon||key%3==0)outline(m,base,dir,w-.1f,h-.1f,.024f,{colors.ink,PLAIN,neon?1.43f:.28f});
  if(vertical){
   float step=min(w*.94f,(h-.18f)/cs.size()),size=min(w-.14f,step);
   for(size_t j=0;j<cs.size();j++){
    auto uv=db.glyphs.at(cs[j]).uv;
    vec3 pos=base+Y*(step*((cs.size()-1)*.5f-j));
    m.rect(pos,dir*size,Y*size,ink,uv,uv+db.glyphSize);
   }
  }else signText(m,base,dir,w-.25f,h-.16f,name,ink);
 }
 if(neon){
  for(float s:{-.5f,.5f})m.box(c+r*depth*s+n*(w*.5f+.045f),r,.025f,h,.026f,{colors.ink,PLAIN,1.17f});
 }
 m.light(c-Y*h*.34f,rgb(colors.bg)*.82f+rgb(colors.ink)*.21f,5.7f);
}
