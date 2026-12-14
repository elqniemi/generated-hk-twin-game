#pragma once
#include "base.hpp"

// Art direction for the generated blocks. The positions come from the local
// gazetteer, in the same east/south metres as blocks.hk. They are centres of
// influence, not administrative boundaries or a survey of individual colours.
namespace townscape {
// Also used by facadeFlats in data/facade.glsl.
enum Skin : u8 { Plain, Canvas, Loggia, Ribbon, Ceramic, Piers };
enum Screen : u8 { Grid, Fluted, Visor, Frame, Lantern };
enum Street : u8 { Local, Neon, Market, Boutique, Dockside, Workshop };
// The tray, any stays and the clearance test share this strip above the lintel.
constexpr float signZone(Street street){return street==Neon?10.4f:6.6f;}
struct Palette {
 u32 walls[6], trim[3], glass[3];
 Skin first,second;
 Screen screen;
 Street street;
};

// Adjacent neighbourhoods can share an architectural vocabulary while the
// balance of rendered concrete, mosaic tile, anodised frames and glass changes.
// Western District, the north shore, hillside blocks and the south coast.
constexpr Palette western{
 {0x70c9b8,0xf09b7e,0xffd57f,0x88b9d1,0xf4ddc1,0xb6d5aa},{0x206b77,0xbf5235,0x246e59},{0x318687,0x527fb0,0x567c82},
 Ceramic,Canvas,Fluted,Market};
constexpr Palette sheungWan{
 {0xf6cb8c,0xd78e6a,0x9dc6af,0xeccabe,0x81b2ab,0xe7dcbf},{0x774832,0x225d59,0x9f4f3e},{0x317679,0x686a71,0x557ca1},
 Canvas,Piers,Frame,Market};
constexpr Palette central{
 {0xd4e5e0,0xdac6ae,0xe1e0d5,0xb3cad5,0xe6b699,0x9ac4bb},{0x987044,0x305373,0x395757},{0x226178,0x447fa7,0x357879},
 Piers,Loggia,Fluted,Boutique};
constexpr Palette hills{
 {0xeed8c3,0xf2bcaf,0x99ccd1,0xf5edd4,0xb1c3de,0xd7d8b7},{0x387076,0xa46e50,0x59748c},{0x548189,0x4f7794,0x708796},
 Loggia,Piers,Frame,Local};
constexpr Palette wanChai{
 {0x4bbdc1,0xe78b6e,0xf6c776,0xf5dad2,0xa6cba3,0xe9dac3},{0x197e7e,0xc3533d,0x475896},{0x2d8192,0x456ba2,0x6a686f},
 Ceramic,Canvas,Visor,Market};
constexpr Palette causeway{
 {0x81bfce,0xe0abb0,0xecd29a,0xd9e1d8,0xb3c3de,0x81c7b2},{0xb8445c,0x297396,0xb87a36},{0x376ca3,0x468f94,0x605875},
 Piers,Ceramic,Lantern,Boutique};
constexpr Palette northPoint{
 {0xea9d8a,0xa7cec9,0xc3cf94,0xe8cdaa,0x8dbad1,0xefd4ad},{0xc05e46,0x35797b,0x586f83},{0x39868b,0x567284,0x526fa0},
 Ribbon,Ceramic,Visor,Market};
constexpr Palette eastern{
 {0xa8cfd5,0x99c3a9,0xf1dfc4,0xd4aeab,0x87a9ca,0xd7d5c7},{0x33578c,0x296e72,0xaf7963},{0x43729f,0x3e798c,0x398675},
 Piers,Ribbon,Frame,Local};
constexpr Palette south{
 {0x8ccac8,0xe8a475,0xe8d7af,0xc7dcc5,0x90b7d3,0xedece2},{0x236e83,0x35577c,0xad5945},{0x388895,0x5386a2,0x627b98},
 Loggia,Ceramic,Visor,Dockside};

// Kowloon. Distinct signs, awnings and service bays on the older trading
// streets, pale stone near the harbour and horizontal factory windows east.
constexpr Palette mongKok{
 {0x81bbac,0xe3aa71,0xe9d2a9,0xb9c9b2,0xd98b75,0x83aeb9},{0x167367,0xb0432f,0x275779},{0x276d78,0x4d637c,0x657376},
 Canvas,Ceramic,Lantern,Neon};
constexpr Palette yauMaTei{
 {0xd6ac7d,0xb3b486,0xe3ceb1,0xdb9586,0x8db4ae,0xd4cdc0},{0x814031,0x355e4e,0xaf7438},{0x507485,0x537078,0x7d695b},
 Canvas,Ribbon,Visor,Market};
constexpr Palette shamShuiPo{
 {0xb2c576,0x83b0a1,0xe7bd7a,0xd59f7c,0xbbc5c6,0xddd4ad},{0xa57030,0x387457,0x4d6177},{0x536e76,0x6a756b,0x437985},
 Ribbon,Canvas,Grid,Workshop};
constexpr Palette tsimShaTsui{
 {0xd8d7cb,0xe3c8ad,0xe7e2db,0xa7c8bd,0x9bb7c9,0xd9b7aa},{0x9b6b46,0x354968,0x435f63},{0x385d87,0x286975,0x82715d},
 Piers,Loggia,Frame,Boutique};
constexpr Palette kowloonCity{
 {0xf0b584,0x90bfaa,0xe3d39d,0xccc6bf,0xe19277,0x9fbccb},{0xac6837,0x247267,0x456686},{0x587482,0x528683,0x536884},
 Ceramic,Canvas,Grid,Market};
constexpr Palette kaiTak{
 {0xd4dce4,0xaed1c6,0xedd3b6,0xe3e1d8,0xb1c9de,0xd2c3bd},{0x346b94,0x477e79,0xb78752},{0x4168a1,0x3a8188,0x577a8d},
 Loggia,Piers,Fluted,Boutique};
constexpr Palette lionRock{
 {0xe7b4a1,0xf4da82,0x9ccfb6,0x93bdde,0xe5dcca,0xbbbed7},{0x3b8890,0xc26655,0x4871ac},{0x537b9e,0x467c79,0x546476},
 Ceramic,Piers,Visor,Local};
constexpr Palette kwunTong{
 {0xc4cdc2,0xa9bbc0,0xdcae86,0xd8cdb5,0x89b4b1,0xbc998b},{0x326074,0xb46139,0x557462},{0x326881,0x49616f,0x418385},
 Ribbon,Piers,Frame,Workshop};

// Rail towns, industrial valleys and village/coastal housing.
constexpr Palette kwaiChung{
 {0x93b9ba,0xceba97,0xbdc7bc,0xc7afaf,0x94b0cf,0xdaaa87},{0x39567a,0x9c5437,0x2d7071},{0x456c88,0x456873,0x527a80},
 Ribbon,Ceramic,Grid,Workshop};
constexpr Palette tsuenWan{
 {0xd6c977,0xaabfd7,0xf1cfa6,0x9ec5b2,0xd6d5c7,0xd5a294},{0xb9603e,0x39716c,0x496896},{0x478588,0x45678e,0x5683a3},
 Ceramic,Ribbon,Frame,Market};
constexpr Palette shaTin{
 {0xbdd7a9,0xe5c296,0xa0c7cf,0xe5dcd1,0xc2c9dc,0xd9b2a1},{0x247663,0x46688a,0xb97342},{0x3d7681,0x517f9c,0x508078},
 Piers,Ceramic,Fluted,Local};
constexpr Palette tseungKwanO{
 {0xa2c8e1,0xd4e0d5,0x9ccbbb,0xe6c6b8,0xf1e3cc,0xb5b7d6},{0x39658f,0x258283,0x9d645c},{0x3a8099,0x4570a0,0x36776e},
 Loggia,Piers,Frame,Local};
constexpr Palette yuenLong{
 {0xf1c175,0xe4d8ba,0x82bdad,0xd88c71,0xb7bf92,0xb3c9cf},{0x347459,0xb45c33,0x485f82},{0x477474,0x597388,0x6f7257},
 Canvas,Loggia,Visor,Market};
constexpr Palette tinShuiWai{
 {0xa7d1ba,0xeac88b,0xc2c7d9,0xe4b5ac,0x9bc4db,0xe0decb},{0x35867a,0x446dab,0xbc6c5a},{0x4f748b,0x507fa3,0x3e827d},
 Piers,Ceramic,Visor,Local};
constexpr Palette tuenMun{
 {0xe4c6a9,0x93c6cd,0xb1c0d0,0xcbcac3,0xe3a279,0xb4c494},{0x296d83,0xc16843,0x527858},{0x3b708c,0x478487,0x566776},
 Ribbon,Loggia,Grid,Dockside};
constexpr Palette north{
 {0xedd5a3,0xb3c9a1,0xe4b398,0x9ebfb9,0xc2cdd5,0xdbd6c2},{0x477c59,0x995242,0x487189},{0x597b74,0x5c7691,0x607880},
 Ceramic,Loggia,Visor,Market};
constexpr Palette islands{
 {0xefe9d4,0xaed5c7,0xf0c196,0xa4c8db,0xe29482,0xe1d6b1},{0x206982,0xb0533e,0x478a78},{0x3d8096,0x4d75a0,0x518182},
 Loggia,Canvas,Visor,Dockside};
constexpr Palette village{
 {0xe4d6be,0xc4cfb4,0xe5b19a,0x9ec6c7,0xc8bcac,0xede8d6},{0x636e4b,0x985442,0x387079},{0x517984,0x476c76,0x5a7070},
 Plain,Canvas,Grid,Local};

struct Centre {
 const Palette& palette;
 float x,z,dx,dz;
 constexpr Centre(const Palette& p,float x,float z,float rx,float rz):palette(p),x(x),z(z),dx(1.f/rx),dz(1.f/rz){}
};
constexpr Centre centres[]={
 {western,-3725,4048,1450,1250},{western,-2317,3640,1000,880},
 {sheungWan,-1480,3597,850,860},{central,-648,3988,930,770},{central,69,4250,770,790},
 {hills,-889,4658,1600,970},{hills,-1433,5435,2300,1600},{hills,2308,5732,1640,1430},
 {wanChai,815,4428,1120,1100},{causeway,2114,4290,1040,920},{causeway,2945,4550,690,780},
 {northPoint,3545,3138,1690,1550},{eastern,4982,3676,1510,1300},
 {eastern,6629,4390,1230,1400},{eastern,8126,6058,1960,1570},
 {south,-1578,7603,2200,2190},{south,90,8215,2400,2200},{hills,3272,8957,2060,1680},
 {islands,5610,10740,2400,2100},{islands,8810,9503,1900,1900},
 {mongKok,540,-156,805,860},{mongKok,382,-625,720,640},
 {shamShuiPo,-382,-1190,1350,930},{shamShuiPo,-434,-193,940,830},
 {yauMaTei,558,980,935,871},{yauMaTei,733,1562,800,754},
 {tsimShaTsui,983,2229,1440,970},{tsimShaTsui,-232,1315,1030,1330},
 {hills,1288,-1731,1140,1140},{hills,1597,343,915,1300},
 {kowloonCity,2613,-1235,1110,940},{kowloonCity,2572,248,1125,1070},{kowloonCity,2240,1340,1190,970},
 {kaiTak,3511,-1009,970,1140},{kaiTak,3440,720,1050,1580},
 {lionRock,2267,-2372,1440,1430},{lionRock,3644,-3285,1880,1530},{lionRock,4724,-1473,1310,1190},
 {kwunTong,3486,-1955,873,730},{kwunTong,4573,-657,1650,1350},{kwunTong,6373,754,1850,1550},
 {kwunTong,7549,2250,1170,1120},{lionRock,6954,-465,1480,1480},
 {kwaiChung,-3662,-4646,2350,2330},{kwaiChung,-1954,-1850,1490,1120},
 {tsuenWan,-5262,-5832,2420,2270},{tsuenWan,-6938,-3268,2570,2470},{tsuenWan,-9398,-5274,2780,1540},
 {shaTin,2668,-6926,2880,2390},{shaTin,4996,-7945,2190,2010},{shaTin,6762,-11494,2440,3100},
 {kwunTong,3174,-8652,1020,1020},
 {tseungKwanO,9795,1129,2320,2790},{tseungKwanO,11129,3269,1770,1870},
 {yuenLong,-14263,-13907,2880,2370},{yuenLong,-17286,-12663,2310,2110},
 {tinShuiWai,-16725,-15610,2320,2190},{tuenMun,-19311,-7964,3350,3720},{tuenMun,-16767,-6232,3110,2030},
 {north,676,-14439,2950,2630},{north,-3688,-20200,2730,2900},{north,-2455,-19480,2510,2380},
 {islands,11149,-7006,2870,2840},{islands,-15456,2164,2510,2110},{islands,-23101,3508,3840,2620}
};

inline const Palette& paletteAt(vec2 p){
 // A small number of multiply/adds per centre, no map searches on streaming
 // or any dependency on the order in which the surrounding tiles are loaded.
 const Palette* best=((p.x<-11300&&p.y>-4500)||p.y>9850)?&islands:&village;
 float nearest=1;
 for(const auto& site:centres){
  float d=sq((p.x-site.x)*site.dx)+sq((p.y-site.z)*site.dz);
  if(d<nearest){nearest=d;best=&site.palette;}
 }
 return *best;
}

inline bool curtainWall(const Feature& f){return f.sub==1||(f.sub==2&&f.b-f.a>40.f);}
struct Finish {
 vec3 paint,accent;
 Skin skin;
 Screen screen;
 Street street;
 // A shared pattern and phase keep office stacks and mechanical floors
 // registered from a surveyed street face to its simplified skyline ring.
 u8 pattern=0;
 int screenStride()const{return screen==Fluted?2:screen==Frame?4:screen==Lantern?5:6;}
 int firstRefuge()const{return 10+pattern%6;}
 int refugePitch()const{return 13+int(screen)+2*(pattern%4);}
 vec3 trimLight()const{
  constexpr u32 colours[]={0xffcb8d,0x88cff1,0x99dbd3,0xffd9ba,0xb7c9f8,0xf6a37f,0x9ac4ff,0xfbefe1};
  return rgb(colours[pattern]);
 }
 float residentialPitch(float base,RNG& rng)const{
  if(skin==Canvas)return rng.range(2.42f,2.93f);
  if(skin==Loggia)return rng.range(2.93f,3.54f);
  if(skin==Ribbon)return rng.range(3.12f,3.68f);
  return base;
 }
 float residentialPitch(u32 building)const{
  // Recover the existing street draws for the skyline only. The first
  // three choose the finish, AC rate and balcony type.
  RNG rng(building);
  for(int j=0;j<3;j++)rng.next();
  float base=rng.range(2.46f,3.54f);
  rng.next();rng.next(); // opening and spandrel before a skin override
  return residentialPitch(base,rng);
 }
 float towerPitch()const{
  float u=pattern*(1.f/7.f);
  return screen==Fluted?mix(1.22f,1.53f,u):screen==Frame?mix(1.59f,1.98f,u):mix(1.31f,1.88f,u);
 }
 vec2 towerAddress(u32 edge)const{
  // The horizontal phase rounds up to the nearest complete structural
  // bay. Even with 160 panes it never spills into the next pattern.
  int offset=256*pattern+int((edge>>8)%89),stride=screenStride();
  // Five screen profiles share sixteen vertical phases. Separate wings
  // used to inherit identical offices wherever the fin intervals matched.
  int row=int(screen)+5*int((edge>>20)&15);
  return vec2(((offset+stride-1)/stride)*stride,256+128*row);
 }
 explicit Finish(const Feature& f){
  bool curtain=curtainWall(f);
  // Ignore road class in p.y. A ring's bounding centre hardly moves when
  // distant outlines lose small setbacks. Jitter softens district edges by
  // a few plots without tying the layout to the seed, camera or chunk grid.
  vec2 low(0),high(0);
  if(!f.p.empty())low=high=flat(f.p.front());
  for(auto p:f.p){low=min(low,flat(p));high=max(high,flat(p));}
  u32 key=hash32(f.id^0x156ae193u);
  vec2 jitter=vec2(key&255u,(key>>8)&255u)*.5f-63.75f;
  auto& palette=paletteAt((low+high)*.5f+jitter);
  RNG rng(f.id^0x63124bf1u);
  pattern=u8(hash32(f.id^seed^0x739abCu)&7);
  street=palette.street;
  paint=rgb(curtain?rng.pick(palette.glass):rng.pick(palette.walls));
  accent=rgb(rng.pick(palette.trim));
  // A minority of neutral infill and scattered refurbishments prevent
  // each neighbourhood reading as one freshly painted development.
  constexpr u32 stone[]={0xc1b9a7,0xdcd6cb,0xb7c4c0,0xded7ba,0xccb8ae};
  constexpr u32 metal[]={0x455b68,0x697077,0x50727d,0x576a7e,0x777366};
  float fade=rng.yes(.21f)?rng.range(.65f,.97f):rng.range(.01f,.26f);
  vec3 base=rgb(curtain?rng.pick(metal):rng.pick(stone));
  paint=clamp(mix(paint,base,fade)*rng.range(.91f,1.08f),vec3(0),vec3(1));
  accent=mix(accent,base,fade*.56f);
  skin=rng.yes(.48f)?palette.first:rng.yes(.59f)?palette.second:Skin(rng.i(Piers+1));
  screen=rng.yes(.46f)?palette.screen:Screen(rng.i(Lantern+1));
  float h=f.b-f.a;
  if(skin==Canvas&&h>66.f)skin=rng.yes(.47f)?Loggia:Piers;
  if(skin==Ribbon&&h>90.f)skin=Ceramic;
 }
};
} // namespace townscape
