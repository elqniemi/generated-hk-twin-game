#pragma once

// The HKCEC curtain wall, clock lantern and museum have no office-floor
// pattern. Their field lighting follows the survey skin in city_lights.glsl.
// These fittings sit on edges retained by both resolutions of the mesh.
namespace landmark_detail {
struct Civic {
 static void tape(Mesh&m,vec3 p,vec3 q,vec3 n,float width,Paint paint){
  vec3 u=unit(q-p),v=unit(cross(n,u))*width*.5f;
  auto bias=unit(cross(u,v))*.066f;
  m.quad(p+bias-v,q+bias-v,q+bias+v,p+bias+v,paint);
 }

 static void exhibition(Mesh&m){
  // The barrel vault's two springings and the lower pair of wings. The
  // crown joint is dark. Its short middle rib disappears in the low mesh.
  constexpr vec3 left[]={{820.438f,43.77f,3844.125f},{824.188f,52.517f,3830.125f},
   {830.125f,59.879f,3818.375f},{837.75f,65.45f,3809.5f},{846.75f,68.92f,3803.75f}};
  constexpr vec3 right[]={{893,52.517f,3824.688f},{885.312f,59.879f,3814.062f},
   {876.375f,65.45f,3806.438f},{866.562f,68.92f,3802.188f}};
  constexpr vec3 west[]={{806.75f,49.929f,3861.75f},{800,52.916f,3873.5f},
   {799.188f,54.643f,3887.75f},{793.562f,54.716f,3903.125f},{785.625f,53.25f,3914.812f}};
  constexpr vec3 east[]={{898.438f,44,3836.438f},{904.625f,46,3838.938f},
   {912,49,3847.938f},{923.562f,53.456f,3864.188f},{930.312f,53.51f,3876.625f},
   {938.562f,54.434f,3890.938f}};
  auto rim=[&](auto&path,vec3 n,bool side){
   for(size_t i=1;i<std::size(path);i++){
    auto p=path[i-1],q=path[i];
    tape(m,p,q,n,side?.39f:.25f,side?Paint(0x488bff,PLAIN,1.08f):Paint(0x9bc7ed,PLAIN,.51f));
   }
  };
  rim(left,-Z-X*.68f+Y*.45f,false);rim(right,-Z+X*.51f+Y*.43f,false);
  rim(west,-X-Z*.42f+Y*.38f,true);rim(east,X-Z*.62f+Y*.38f,true);

  // Flush deck markers in the sloping course immediately below the rail.
  // Interpolate the same mitred corners as Harbour::quay on this arc.
  auto coast=Harbour::edge(10);
  for(size_t j=1;j<coast.size();j++){
   vec3 p=at(coast[j-1],4.65f),q=at(coast[j],4.65f);
   auto u=Harbour::edgeNormal(coast,j-1),v=Harbour::edgeNormal(coast,j);
   float length=distance(p,q);
   int lamps=max(1,int(round(length/6.75f)));
   for(int k=0;k<lamps;k++){
    float s=(k+.5f)/lamps;
    auto r=unit(q-p),n=unit(mix(u,v,s));
    auto centre=mix(p,q,s)+mix(u,v,s)*.43f-Y*.245f;
    tape(m,centre-r*.55f,centre+r*.55f,n+Y*1.76f,.39f,
         {(j+k)%6?0xffbe6cu:0xe9efffu,PLAIN,2.24f});
   }
  }
 }

 static void museum(Mesh&m){
  // Two soffits on the recessed frontage and a reveal beside the glass stairs.
  constexpr vec3 westA{725.188f,12.40f,2844},westB{752.812f,12.37f,2842.188f};
  constexpr vec3 holdA{758.375f,12.35f,2845.062f},holdB{796.625f,12.30f,2842.5f};
  constexpr vec3 sillA{758.375f,15.59f,2845.062f},sillB{796.625f,15.54f,2842.5f};
  auto row=[&](vec3 p,vec3 q,int count){
   for(int i=0;i<count;i++){
    auto a=mix(p,q,(i+.29f)/count),b=mix(p,q,(i+.71f)/count);
    tape(m,a,b,Z-Y*.34f,.23f,{0xffd388,PLAIN,1.82f});
   }
  };
  row(westA,westB,8);row(holdA,holdB,11);
  tape(m,sillA,sillB,Z,.18f,{0xffe6bb,PLAIN,.83f});
 }

 static void lantern(Mesh&m){
  // Slim bronze uprights around the belfry above the four illuminated
  // clock dials. The close working clock remains a separate moving part.
  constexpr vec3 pillars[]={{509,0,2812.75f},{510.562f,0,2811.062f},
   {513.062f,0,2810.688f},{514.812f,0,2812.25f},{515.062f,0,2814.75f},
   {513.5f,0,2816.5f},{511,0,2816.75f},{509.125f,0,2815.125f}};
  for(auto p:pillars){
   auto n=unit(p-vec3(512,0,2813.67f));
   tape(m,at(p,36.34f),at(p,39.17f),n,.193f,{0xffb350,PLAIN,1.17f});
  }
 }
};
} // namespace landmark_detail
