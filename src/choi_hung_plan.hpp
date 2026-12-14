#pragma once
// The Tan Fung House elevation and the games deck above the multi-storey
// car park. Local +X follows the long edge of the surveyed garage to the SE.
// The origin is at midcourt, in HK1980 game metres.
namespace choi_hung {
constexpr u32 garage=1108224404u;
constexpr float level=11.46f;
inline const vec3 origin(4396.49f,level,-1727.14f);
inline const vec3 right=unit(vec3(47.36f,0,71.29f)),back=out(right);
inline vec3 point(float x,float y,float z){return origin+right*x+Y*y+back*z;}
inline vec2 local(vec3 p){return {dot(p-origin,right),dot(p-origin,back)};}
constexpr float hoops[]={-1.6f,16.75f};
constexpr float lamps[]={-10.78f,7.57f,25.93f};
constexpr float benches[]={-28,-21,-8,-4,2,6,14,20,29};
inline bool onDeck(vec3 p){
 if(abs(p.y-level)>.105f||abs(p.x-origin.x)>45||abs(p.z-origin.z)>51)return false;
 auto a=local(p);return abs(a.x)<42.8f&&abs(a.y)<23.82f;
}
inline bool clear(vec3 p){
 auto a=local(p);float x=a.x,z=abs(a.y);
 if(abs(x)>42.3f||z>23.34f)return false;
 for(float c:hoops)if(abs(x-c)<.92f&&abs(z-15.15f)<1.17f)return false;
 for(float c:lamps)if(abs(x-c)<.36f&&(z<.36f||abs(z-17.7f)<.36f))return false;
 for(float c:benches)if(abs(x-c)<1.34f&&abs(z-22.43f)<.58f)return false;

 return true;
}

// The survey has centrelines around an open podium. Keep the four
// stairwells and both bridges, but only fence the actual outer edge.
inline bool perimeter(u32 id){
 return id==230013210u||(id>=230017957u&&id<=230017984u);
}
inline bool opening(vec2 p){
 return (p.y<-21.52f&&abs(p.x+17.6f)<1.17f)||
        (p.y>21.2f&&abs(p.x-34.5f)<1.2f)||
        (p.y<-20.16f&&p.x<-33.22f)||(p.y>20.44f&&p.x<-38.66f)||
        (abs(p.y)>20.22f&&p.x>39.41f);
}
}
