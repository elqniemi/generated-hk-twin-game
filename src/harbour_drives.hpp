#pragma once
#include "road_tunnel_path.hpp"

// Race-car route cards follow the very same one-way centre lines as the
// physical bores and the street routing graph. Each pair is north, south.
namespace motortrip{
struct Route{
 const char*code,*shortName,*name,*zh,*from,*to;
};
inline constexpr array<Route,6> choices={{
 {"cross-n","Cross-Harbour","Cross-Harbour Tunnel","海底隧道","Wan Chai","Hung Hom"},
 {"cross-s","Cross-Harbour","Cross-Harbour Tunnel","海底隧道","Hung Hom","Wan Chai"},
 {"west-n","Western","Western Harbour Crossing","西區海底隧道","Sai Ying Pun","West Kowloon"},
 {"west-s","Western","Western Harbour Crossing","西區海底隧道","West Kowloon","Sai Ying Pun"},
 {"east-n","Eastern","Eastern Harbour Crossing","東區海底隧道","Quarry Bay","Lam Tin"},
 {"east-s","Eastern","Eastern Harbour Crossing","東區海底隧道","Lam Tin","Quarry Bay"}
}};
inline const road_tunnels::Bore&bore(int id){return road_tunnels::network().bores.at(id);}
inline float start(int id){return min(27.f,bore(id).entry*.38f);}
inline float finish(int id){return bore(id).length-8.f;}
inline string caption(int id){
 auto&route=choices.at(id);
 return string(route.shortName)+"    /    "+route.to;
}
inline string overview(int id){
 auto&route=choices.at(id);
 return string(route.from)+" to "+route.to;
}
}
