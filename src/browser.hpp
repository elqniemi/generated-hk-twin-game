#pragma once
#ifdef __EMSCRIPTEN__
// GLFW's browser backend delivers CSS pixels but reports window sizes in
// drawing-buffer units. Convert absolute coordinates at the event, independent
// of the render scale, device pixel ratio, browser zoom and letterboxing.
static Harbour* webGame=nullptr;
// Analog axes go straight to the fixed-step simulation. Discrete actions
// share the keyboard path, including shortcuts that depend on the open panel.
extern "C" EMSCRIPTEN_KEEPALIVE void harbourPad(float side,float forward,int flags){
 if(!webGame)return;
 auto&p=webGame->pad;
 p={};
 if(webGame->ui.panel!=PLAY)return;
 p.strafe=side;p.fwd=forward;
 p.sprint=flags&1;p.super=flags&2;p.duck=flags&4;
 p.vertical=bool(flags&8)-p.duck;
}
extern "C" EMSCRIPTEN_KEEPALIVE void harbourKey(int code,int mods){
 if(!webGame)return;
 webGame->press(code,GLFW_PRESS,mods);
 webGame->press(code,GLFW_RELEASE,mods);
}
// Browsers deliver IME commits and clipboard text outside GLFW keypress.
// Refresh the 280k-entry directory only once at the end of the string.
extern "C" EMSCRIPTEN_KEEPALIVE void harbourText(int scalar){
 if(!webGame)return;
 if(webGame->ui.panel==SURFACE)webGame->ui.services.finding=true;
 if(!webGame->searching())return;
 if(scalar==-2){
  auto&u=webGame->ui;
  (u.panel==ATLAS?u.atlas.query:u.panel==FINDER?u.directory.query:u.panel==SURFACE?u.services.query:u.query).clear();
 }else if(scalar<0)webGame->searchChanged();
 else webGame->type(u32(scalar),false);
}
extern "C" EMSCRIPTEN_KEEPALIVE void harbourInput(int kind,double x,double y,double dx,double dy){
 if(!webGame)return;
 auto&g=*webGame;
 if(g.ui.panel==PLAY){
  if(kind==0)g.look({float(dx),float(dy)});
 }else{
  int w,h;glfwGetWindowSize(g.win,&w,&h);
  g.cursor(x*w,y*h);
  if(kind==1||kind==2)g.button(kind==1?GLFW_PRESS:GLFW_RELEASE);
  if(kind==4)g.drag=g.dragged=g.click=false;
 }
 if(kind==3)g.wheel(float(dy));
}
// The browser and the desktop client use the same synthesizer. Queue short
// stereo buffers while the GPU renders, avoiding a separate audio asset pack.
EM_JS(int, audioNeeded, (int enabled), {
 const a=Module['mixer'];
 if(!a||a.state!=='running')return 0;
 const t=a.currentTime;
 if(!enabled){Module['nextSample']=t;return 0;}
 const gap=(Module['nextSample']||0)-t;
 return gap<.115?Math.ceil((.203-Math.max(0,gap))*48000):0;
});
EM_JS(void, queueAudio, (float* pcm,int count), {
 const a=Module['mixer'];
 const buffer=a.createBuffer(2,count,48000);
 let left=buffer.getChannelData(0),right=buffer.getChannelData(1);
 for(let i=0,base=pcm>>2;i<count;i++){
  left[i]=HEAPF32[base+2*i];right[i]=HEAPF32[base+2*i+1];
 }
 const src=a.createBufferSource();
 src.buffer=buffer;src.connect(a.destination);
 const start=Math.max(a.currentTime+.006,Module['nextSample']||0);
 src.start(start);Module['nextSample']=start+count/48000;
});
void webFrame(void*p){
 auto&game=*static_cast<Harbour*>(p);
 static int step=0;
 static double loading=0,linkDeadline=0;
 static GLenum completion=0;
 // Yield between uploads so the browser can present progress, dispatch
 // context loss and drain GL commands before the next batch of resources.
 if(!EM_ASM_INT({return Module['graphicsAlive']($0)?1:0;},step)){
  webGame=nullptr;emscripten_cancel_main_loop();return;
 }
 try{
  if(step==0){
   completion=EM_ASM_INT({
    const ext=Module.ctx.getExtension('KHR_parallel_shader_compile');
    return ext?ext.COMPLETION_STATUS_KHR:0;
   });
   // Discover the adapter on the existing context before material and
   // shadow allocations. The launcher's explicit choices always win.
   game.options.quality=EM_ASM_INT({return Number(Module['graphicsLevel']());});
   game.ui.touch=EM_ASM_INT({return Module['touch']?1:0;});
   loading=glfwGetTime();game.prepare();++step;return;
  }
  if(step<=Renderer::setupSteps){
   // A synchronous LINK_STATUS query here can block the Windows browser
   // for several seconds. Poll only the extension's non-blocking status.
   // If the extension stalls, fall back to the normal validation path.
   if(step==Renderer::materialStep+1&&completion&&glfwGetTime()<linkDeadline){
    GLint ready=0;glGetProgramiv(game.r.world.id,completion,&ready);
    if(!ready)return;
   }
   game.r.setup(step-1);
   if(step==1)linkDeadline=glfwGetTime()+20;
   ++step;return;
  }
  if(step==Renderer::setupSteps+1){
   game.start(loading);webGame=&game;++step;return;
  }
  glfwPollEvents();
  if(glfwWindowShouldClose(game.win)){
   emscripten_cancel_main_loop();
   EM_ASM({ location.reload(); });return;
  }
  int width=EM_ASM_INT({return Module['width']||0;});
  int height=EM_ASM_INT({return Module['height']||0;});
  if(width>0&&height>0&&(width!=game.r.sw||height!=game.r.sh))glfwSetWindowSize(game.win,width,height);
  if(EM_ASM_INT({const p=Module['lockReleased'];Module['lockReleased']=0;return p|0;})&&game.ui.panel==PLAY)
   game.panel(MENU);
  // The launcher yields for an animation frame after start(). That wait
  // belongs to loading. Even 100 ms moves the Nathan Road bus over a metre
  // before the passenger gets to see the requested point on the route.
  if(!game.frame)game.last=glfwGetTime();
  game.render();
  static int previousService=-1;
  int moving=game.player.mode==-3&&hillside::underfoot(game.player.p)?game.player.conveyor.number:0;
  int service=moving*16+int(game.escalator.mode)*4+hillside::direction+1;
  if(service!=previousService){
   previousService=service;
   EM_ASM({
    const state=document.body.dataset;
    state.escalator='down off up'.split(' ')[$0&3];
    state.schedule='auto up down off'.split(' ')[($0>>2)&3];
    state.conveyor=String($0>>4);
   },service);
  }
  static int lastFocus=-2;
  const auto&glass=game.r.optics.focus;
  int ring=glass.available?int(glass.mode):-1;
  if(lastFocus!=ring){
   lastFocus=ring;
   EM_ASM({
    document.body.dataset.focus='off street glass'.split(' ')[$0+1];
    const focus=document.getElementById('padFocus');
    if(focus){
     focus.hidden=$0<0;
     focus.textContent=$0===1?'Focus street':'Focus rain';
    }
   },ring);
  }
  static int opticsState=-1;
  int optics=game.lens+int(game.walking)*4+int(game.r.hdr)*8+game.r.weather*16+int(game.automaticDoors)*128;
  auto&filter=game.r.optics.filters[game.lens];
  optics+=filter.softness*256+int(round(filter.degrees))*32768;
  if(opticsState!=optics){
   opticsState=optics;
   EM_ASM({
    const state=document.body.dataset;
    state.lens='eyes tape bodycam film80'.split(' ')[$0&3];
    state.pace=($0&4)?'walk':'jog';
    state.hdr=($0&8)?'on':'off';
    state.weather=String(($0>>4)&7);
    state.doors=($0&128)?'auto':'use';
    state.softness=String(($0>>8)&127);
    state.shutter=String($0>>15);
    const pace=document.getElementById('padWalk');
    if(pace)pace.textContent=($0&4)?'Jog':'Walk';
   },optics);
  }
  // Mirror the same interaction state as the on-screen prompt for
  // accessible launchers and offline keyboard tests. No tracking or I/O.
  static int lastDoor=-1;
  static string lastShop;
  auto*front=game.player.mode==-1&&!game.player.flying&&!game.rooms.active()?
      game.city.stores.facing(game.player.p,forward(game.player.yaw)):nullptr;
  int portal=front?(front->plan.owns(game.player.p)?4:front->door.travel>=.999f?3:
                     front->door.travel>0?2:1):0;
  if(portal!=lastDoor||(front&&lastShop!=front->plan.name)){
   lastShop=front?front->plan.name:"";lastDoor=portal;
   EM_ASM({
    document.body.dataset.store=UTF8ToString($0);
    document.body.dataset.entry='street closed moving open inside'.split(' ')[$1];
   },lastShop.c_str(),portal);
  }
  // Mirror the transit and lift controls only when their state changes.
  // This remains available with a hidden HUD and never exposes a position.
  {
   static int lastRoute=-2,lastView=-2,lastZone=-2,lastSpeed=-2;
   auto&ride=game.surfaceRide;
   int route=game.ui.panel==SURFACE?game.ui.services.route:ride.active?ride.route:-1;
   int view=ride.ship()?(game.crossing.active()?4:ride.view?ride.view:ride.deck.seated?3:0):-1;
   int speed=ride.ship()?int(round(ride.rate())):0;
   auto&w=game.player;auto&guest=game.city.ozoneBar.guest;
   int zone=game.lowerLift()?1:ozone::inside(w.p)?ozone::terrace(w.p)?3:2:0;
   if(zone>=2){
    if(guest.seated)zone|=4;
    if(guest.ordered)zone|=(game.r.time-guest.orderTime<ozone::Guest::ready?8:16);
   }
   if(route!=lastRoute||view!=lastView||zone!=lastZone||speed!=lastSpeed){
    lastRoute=route;lastView=view;lastZone=zone;lastSpeed=speed;
    EM_ASM({
     const s=document.body.dataset;
     s.service=UTF8ToString($0);
     s.ferry='off deck rail exterior seat boarding'.split(' ')[$1+1];
     s.speed=String($2);
     s.ozone='off lift lounge terrace'.split(' ')[$3&3];
     s.seated=($1===3||($3&4))?'yes':'no';
     s.order=($3&8)?'preparing':($3&16)?'ready':'off';
    },route<0?"":surface::routes.at(route).id.c_str(),view,speed,zone);
   }
  }
  static int scaleState=-1;
  int scale=int(game.r.ratio*100+.5f)+(game.scaling.automatic?1000:0);
  if(scale!=scaleState){
   scaleState=scale;
   EM_ASM({
    document.body.dataset.scale=String($0%1000);
    document.body.dataset.adaptive=$0>=1000?'on':'off';
   },scale);
  }
  auto&map=game.ui.atlas;
  static int lastPreview=-1;
  int preview=game.ui.panel!=ATLAS||!map.itinerary.open()?0:map.itinerary.motor?3:map.itinerary.train?2:1;
  if(preview!=lastPreview){
   lastPreview=preview;
   EM_ASM({document.body.dataset.directions='none walk mtr drive'.split(' ')[$0];},preview);
  }
  int id=game.ui.panel==MAP?game.ui.selected:game.ui.panel==ATLAS&&map.selected.rail()?map.selected.index:game.player.mode;
  static string point,destination;
  static int car=-2,bookmarks=-1;
  int driving=game.drive.active?game.drive.view+1:game.drive.parked?4:game.profile.discovered?0:-1;
  int saved=int(game.profile.saved.size());
  if(car!=driving||bookmarks!=saved){
   car=driving;bookmarks=saved;
   EM_ASM({
    document.body.dataset.vehicle='locked ready chase cockpit nose parked'.split(' ')[$0+1];
    document.body.dataset.saved=String($1);
   },driving,saved);
  }
  if(point!=map.selected.title||destination!=map.nav.goal.title){
   point=map.selected.title;destination=map.nav.goal.title;
   EM_ASM({document.body.dataset.selection=UTF8ToString($0);document.body.dataset.waypoint=UTF8ToString($1);},
    point.c_str(),destination.c_str());
  }
  static int lastId=-2;
  if(id!=lastId){
   lastId=id;
   EM_ASM({document.body.dataset.station=UTF8ToString($0);},id<0?"":db.stations.at(id).code.c_str());
  }
  if(game.frame==1){
   EM_ASM({Module['showGame']();});
   // Exclude the first draw's shader and upload stalls from the next
   // simulation step and the adaptive resolution controller too.
   game.startup=game.last=game.lastFPS=glfwGetTime();
   game.fpsFrames=0;
   ++step;
  }
  int needed=audioNeeded(game.sound.enabled&&game.ui.panel==PLAY);
  if(needed){
   static vector<float> pcm;
   pcm.resize(needed*2);
   game.sound.generate(pcm.data(),needed);
   queueAudio(pcm.data(),needed);
  }
 }catch(const std::exception&e){
  webGame=nullptr;
  emscripten_cancel_main_loop();
  EM_ASM({Module['failure'](UTF8ToString($0));},e.what());
 }
}
#endif
