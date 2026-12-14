#include "pedestrian_tiles.hpp"
#include <iostream>

static void check(bool valid,const char*why){if(!valid)throw std::runtime_error(why);}

int main(){
 {
  Optics o;
  auto&eye=o.filters[cameraMode::Eyes];auto&tape=o.filters[cameraMode::Tape];
  auto&body=o.filters[cameraMode::Body];auto&film=o.filters[cameraMode::Film];
  check(!eye.softness&&!eye.degrees,"normal vision starts blurred");
  check(tape.softness>body.softness&&body.softness>film.softness&&film.softness>0,"lens ordering");
  Camera c;c.update(1.7f);
  check(o.shutter(cameraMode::Tape,1.f,c,false)==0,"first frame shutter");
  o.remember(cameraMode::Tape,1.f,c);
  check(abs(o.shutter(cameraMode::Tape,1.03f,c,false)-tape.degrees/360)<.001f,"tape shutter");
  check(!o.shutter(cameraMode::Body,1.03f,c,false)&&!o.shutter(cameraMode::Tape,1.03f,c,true),"blur across cut or still");
  c.eye+=X*32.f;
  check(!o.shutter(cameraMode::Tape,1.03f,c,false),"blur across teleport");
  o.mounted=true;
  check(o.shutter(cameraMode::Tape,1.03f,c,false)>0,"no angular shutter on a moving vessel");
  for(int j=0;j<20&&tape.softness>0;j++)tape.nextSoftness();
  for(int j=0;j<20&&tape.degrees>0;j++)tape.nextAngle();
  check(!tape.degrees&&!tape.softness&&body.degrees&&body.softness,"filters cannot turn off independently");
  tape.nextAngle();check(tape.degrees>0&&!tape.softness,"motion coupled to lens softness");
 }
 {
  Optics::PaneFocus f;
  f.update(40.f,true);check(f.available&&!f.value,"rain cue began out of focus");
  for(int tick=0;tick<285;++tick){
   f.update(40.f+tick/30.f,true);
   check(f.value==0&&f.mode==Optics::PaneFocus::Street,"rain focus shifted without input");
  }
  check(f.toggle(50.f),"failed to select near glass");
  f.update(50.5f,true);float before=f.value;
  check(!f.toggle(50.5f),"pressing twice should restore the road");
  f.update(50.5f,true);check(before>.1f&&f.value==before,"focus jumped at reversal");
  f.update(51.9f,true);check(!f.value,"delayed return to clear view");
  f.toggle(52.f);f.update(52.655f,true);
  check(abs(f.value-.5f)<.001f,"manual glass cue timing");
  f.update(105.f,true);check(f.value==1,"manual glass focus drifted");
  f.update(105.f,false);
  check(!f.available&&!f.value&&f.mode==Optics::PaneFocus::Street,"rain focus leaked into a different camera");
  f.mode=Optics::PaneFocus::Glass;f.update(57.f,true);check(f.value==1,"direct glass photograph");
 }
 for(int mode=0;mode<cameraMode::Count;mode++){
  Optics lens;
  lens.weather(mode,40.f,.88f);
  if(mode==cameraMode::Eyes)check(lens.wet==0.f,"bare eyes picked up lens beads");
  else{
   check(abs(lens.wet-.88f)<.0001f,"rain missing from camera");
   lens.weather(mode,40.5f,0.f);
   float trail=lens.wet;
   check(trail>.25f&&trail<.47f,"a wet lens did not drain indoors");
   for(int pass=0;pass<8;pass++)lens.weather(mode,40.5f,0.f);
   check(lens.wet==trail,"temporal samples changed droplet age");
   lens.weather(mode,42.5f,0.f);lens.weather(mode,44.f,0.f);
   check(lens.wet<.005f,"rain persisted in a dry interior");
   lens.weather(mode,45.f,.88f);lens.weather(cameraMode::Eyes,45.f,.88f);
   check(lens.wet==0.f,"rain leaked into ordinary vision");
  }
 }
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
 // One pulse per physical step, with the same response at 30 and 120 Hz.
 auto loadAfter=[](int rate){
  Motion pulse;
  check(!pulse.footfall(.018f,.06f,true,1.f/rate),"smooth grade triggered contact");
  check(!pulse.footfall(.16f,.06f,false,1.f/rate),"midair rise triggered contact");
  check(pulse.footfall(.157f,.06f,true,1.f/rate),"missed stair edge");
  for(int k=1;k<rate/15;k++)pulse.footfall(0,.06f,true,1.f/rate);
  return pulse.load;
 };
 check(loadAfter(30)>.26f&&abs(loadAfter(30)-loadAfter(120))<.0001f,"rate-dependent plant");
 // Ascend the surveyed flight east of Sir Cecil's Ride at both paces.
 vec3 trail(4295.7f,0,4148.19f);
 pedestrianTiles(city,trail);
 for(bool walking:{true,false}){
  Walker h;h.place(city.surfacePoint(trail),PI*.5f);
  Controls commands;commands.fwd=1;commands.walk=walking;
  float floor=h.p.y,peak=0;int plants=0;
  for(int j=0;j<(walking?480:204);j++){
   float y=h.p.y;
   h.tick(city,commands,1.f/120);
   if(h.p.y-y>.064f&&h.motion.contact>.24f)plants++;
   peak=max(peak,h.motion.load);
   check(h.eyeH>1.45f&&h.eyeH<1.85f,"posture changed on hill stairs");
  }
  std::cout<<(walking?"Walk":"Jog")<<" climbed "<<h.p.y-floor<<" m with "<<plants<<" planted steps\n";
  check(h.p.y>floor+.72f&&plants>=5&&peak>.21f,"missed physical hillside steps");
 }
 jog.place(start,0);
 check(length(jog.motion.turn)==0&&!jog.motion.ready&&jog.phase==0,"teleport must reset gait");
 std::cout<<"Walk and jog checked at 30 and 120 Hz, sprint override, camera mounts and inertia\n";
}
