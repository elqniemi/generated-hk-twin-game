#include "pedestrian_tiles.hpp"
#include <iostream>

static void check(bool valid,const char*why){if(!valid)throw std::runtime_error(why);}

int main(){
 db.init();City city;
 vec3 start=db.floorPoint({549.8f,0,-104.f},streets::roadway);
 pedestrianTiles(city,start);
 auto run=[&](bool walk,int rate,bool sprint=false){
  Walker w;w.place(start,3.f);Controls input;input.fwd=1;input.walk=walk;input.sprint=sprint;
  for(int j=0;j<rate;j++)w.tick(city,input,1.f/rate);
  return w;
 };
 auto walk=run(true,120),jog=run(false,120);
 check(abs(length(walk.v)-1.6f)<.01f&&abs(length(jog.v)-3.85f)<.01f,"street pace");
 check(abs(length(run(true,120,true).v)-7.4f)<.01f,"sprint overrides walk");
 check(abs(walk.phase/dist(start,walk.p)-4.08f)<.045f,"walking stride");
 check(dist(walk.p,run(true,30).p)<.04f,"frame-rate dependent walk");
 check(jog.phase>walk.phase,"jog cadence");
 Camera eyes,body,film,locked;
 jog.setCamera(eyes);jog.setCamera(body,1,66,cameraMode::Body);
 jog.setCamera(film,1,66,cameraMode::Film);
 jog.setCamera(locked,0,66,cameraMode::Eyes);
 check(eyes.eye.y-body.eye.y>.26f&&body.fov>eyes.fov&&film.fov<eyes.fov,"camera mount and angle");
 check(locked.eye==jog.p+Y*jog.eyeH&&locked.roll==0&&distance(locked.dir,forward(jog.yaw))<.0001f,"zero sway");
 check(abs(eyes.roll)<.04f&&abs(eyes.eye.y-locked.eye.y)<.05f,"unbounded sway");
 Motion m;
 m.integrate(PI-.005f,0,X,X,0,.01f);m.integrate(-PI+.005f,0,X,X,.02f,.01f);
 check(m.turn.x>.1f&&m.turn.x<.15f&&m.grade>0,"wrapped yaw or climb");
 m.integrate(0,0,X,X,.02f,.01f);
 check(length(m.turn)==0.f,"cut should reset rotational inertia");
 jog.place(start,0);
 check(length(jog.motion.turn)==0&&!jog.motion.ready&&jog.phase==0,"teleport must reset gait");
 std::cout<<"Walk and jog checked at 30 and 120 Hz, sprint override, camera mounts and inertia\n";
}
