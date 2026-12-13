#pragma once
#ifdef __EMSCRIPTEN__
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
 try{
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
  game.render();
  if(game.frame==1)EM_ASM({Module['showGame']();});
  int needed=audioNeeded(game.sound.enabled&&game.ui.panel==PLAY);
  if(needed){
   static vector<float> pcm;
   pcm.resize(needed*2);
   game.sound.generate(pcm.data(),needed);
   queueAudio(pcm.data(),needed);
  }
 }catch(const std::exception&e){
  emscripten_cancel_main_loop();
  EM_ASM({Module['failure'](UTF8ToString($0));},e.what());
 }
}
#endif
