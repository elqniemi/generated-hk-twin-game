#pragma once
// The current Shader lives in Renderer::world. The other slots own either
// a pending link or a complete program, including its uniform locations.
// This avoids linking again when the player changes quality mid-compile.
struct WebMaterials {
 enum Kind { Core, Lite, Full, Count };
 enum Phase { Cold, Linking, Ready, Failed };
 struct Slot { Shader shader; Phase phase=Cold; };
 Slot slots[Count];
 int current=-1;
 GLenum completion=0;
 bool defer=false,coreOnly=false;
 int frames=0,lastState=-1;
 double pollAfter=0;
 static const char* file(int i){
  return i==Core?"core.frag":i==Lite?"lite.frag":"world.frag";
 }
 void request(int i){
  auto&slot=slots[i];
  if(slot.phase!=Cold)return;
  if(defer&&i!=Core)EM_ASM({Module['materialAttempt']();});
  slot.shader.submit("world.vert",file(i));
  slot.phase=Linking;
 }
 void start(bool fast){
  completion=EM_ASM_INT({
   const ext=Module.ctx.getExtension('KHR_parallel_shader_compile');
   return ext?ext.COMPLETION_STATUS_KHR:0;
  });
  int mode=EM_ASM_INT({return Module['materialMode'](!!$0);},completion);
  defer=mode==1;
  coreOnly=mode==2;
  // Submit the small program before the large one. On Windows even a
  // subsequent texture upload can queue behind a Direct3D compiler job.
  if(completion||coreOnly)request(Core);
  if(!defer&&!coreOnly)request(fast?Lite:Full);
 }
 bool ready(int i){
  auto&slot=slots[i];
  if(slot.phase!=Linking)return slot.phase==Ready;
  if(completion&&i!=Core){
   GLint done=0;
   glGetProgramiv(slot.shader.id,completion,&done);
   if(!done)return false;
  }
  try{
   slot.shader.check(file(i));
   slot.phase=Ready;
   return true;
  }catch(const std::runtime_error&error){
   slot.phase=Failed;
   if(i==Core||!completion)throw;
   std::cerr<<"Keeping core materials. "<<error.what()<<"\n";
   return false;
  }
 }
 bool update(Shader&world,bool fast,bool loading=false){
  int wanted=fast?Lite:Full;
  if(current==wanted||(coreOnly&&current==Core))return false;
  // Let the browser present and accept input before scheduling a potentially
  // slow job. Poll by wall clock, never by synchronous LINK_STATUS on timeout.
  bool wait=defer&&frames<2;
  if(!loading&&frames<2)++frames;
  auto&slot=slots[wanted];
  if(!coreOnly&&!wait&&slot.phase==Cold)request(wanted);
  if(current==Core&&slot.phase==Failed&&lastState==0)return false;
  if(current==Core&&slot.phase==Linking&&lastState==1&&glfwGetTime()<pollAfter)return false;
  int next=ready(wanted)?wanted:Core;
  if(next==Core){
   if(!ready(Core))throw std::runtime_error("Shader link failed in core material");
   pollAfter=glfwGetTime()+.2;
  }
  int state=next==Core?(coreOnly||slot.phase==Failed?0:1):next+1;
  if(state!=lastState){
   EM_ASM({Module['materialState']($0);},state);
   lastState=state;
  }
  if(current==next)return false;
  if(current>=0)std::swap(slots[current].shader,world);
  std::swap(world,slots[next].shader);
  current=next;
  return true;
 }
};
