// Standalone native scene checks. Run at the repository root with an
// existing output directory. No save state or main game input is involved.
#include "driving.hpp"

namespace {
void shoot(const string&prefix,int width,int height,int quality,int samples){
 db.init();City city;Walker player;Driving drive;Renderer r;
 r.init();city.crowd.load();city.rail.load();r.time=city.rail.clock=2;
 PacketList::enabled=quality==0;
 city.quality=r.quality=quality;r.weather=1;r.resize(width,height);
 player.place(macchina::place({macchina::door,0,1.31f}),-2.086f);
 if(!drive.start(city,player,r.time))throw std::runtime_error("No clear street");
 city.update(player.p,true);
 auto capture=[&](string name){
  if(drive.active)drive.camera(r.cam);else{player.setCamera(r.cam);r.cam.nearPlane=.075f;}
  r.temporal.reset();r.temporal.total=samples;
  for(int j=1;j<=samples;j++){
   r.temporal.still=j;
   r.begin();city.draw(r);
   auto vp=r.cam.vp;
   drive.draw(r,city);
   if(drive.active&&drive.view==1){
    GLint fbo,viewport[4],poster;
    glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING,&fbo);
    glGetIntegerv(GL_VIEWPORT,viewport);glActiveTexture(GL_TEXTURE5);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&poster);
    if(!drive.model.mirrors.target||fbo!=int(r.fbo)||viewport[0]||viewport[1]||
       viewport[2]!=r.w||viewport[3]!=r.h||poster!=int(r.tex[5])||vp!=r.cam.vp)
     throw std::runtime_error("Rear camera state check failed");
   }
   r.finish();
  }
  glFinish();r.capture(prefix+"-"+name+".png");
  if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL error during "+name);
  std::cout<<name<<"  "<<r.triangles<<" triangles, "<<r.draws<<" draws\n";
 };
 capture("chase");
 drive.cycleView();capture("cockpit");
 drive.cycleView();capture("nose");
 drive.cycleView();drive.look(2.41f,.177f);capture("front");
 drive.look(-1.73f,-.08f);r.weather=0;capture("blue");
 if(!drive.exit(city,player))throw std::runtime_error("No clear exit");
 r.weather=1;capture("parked");
 if(!drive.start(city,player,r.time))throw std::runtime_error("Re-entry failed");
 auto advance=[&](Controls in,int steps){
  for(int i=0;i<steps;i++){
   r.time+=1.f/120;city.rail.tick(1.f/120);
   drive.tick(city,player,in,1.f/120,r.time,presets[r.weather].rain);
  }
  city.update(player.p,true);
 };
 Controls inputs;inputs.fwd=1;advance(inputs,264);
 drive.cycleView();r.weather=0;inputs.strafe=1;advance(inputs,21);capture("moving");
 drive.cycleView();drive.cycleView();
 r.weather=1;inputs={};inputs.vertical=1;inputs.strafe=-.4f;advance(inputs,31);
 drive.look(-.29f,-.075f);capture("braking");
 drive.clear();player.place(macchina::place({macchina::door,0,1.31f}),-2.086f);
 if(!drive.start(city,player,r.time))throw std::runtime_error("No clear reversing start");
 inputs={};inputs.fwd=-1;advance(inputs,215);capture("reversing");
 drive.clear();city.reset();r.weather=4;r.time=city.rail.clock=2;
 player.place(db.floorPoint({-20288.584f,0,2245.961f}),-1.80474f);
 if(!drive.start(city,player,r.time))throw std::runtime_error("No clear highway start");
 inputs.fwd=1;advance(inputs,1800);
 if(drive.gear!=6||drive.impact>.02f)throw std::runtime_error("Highway run interrupted");
 capture("highway");
 skyline.reset();skyline.landmarks.clear();
}
}
int main(int argc,char**argv){
 string prefix=argc>1?argv[1]:"shots/drive87";
 int width=argc>2?clamp(atoi(argv[2]),480,3840):1280,height=width*9/16;
 int quality=argc>3?clamp(atoi(argv[3]),0,3):2;
 int samples=quality&&argc>4?clamp(atoi(argv[4]),1,8):1;
 if(!glfwInit())return 2;
 glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
 glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
 GLFWwindow*win=glfwCreateWindow(width,height,"Driving",nullptr,nullptr);
 if(!win){glfwTerminate();return 3;}
 glfwMakeContextCurrent(win);glewExperimental=GL_TRUE;
 int result=0;
 try{
  if(glewInit()!=GLEW_OK)throw std::runtime_error("GLEW initialization failed");
  glGetError();
  shoot(prefix,width,height,quality,samples);
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";result=1;}
 glfwDestroyWindow(win);glfwTerminate();return result;
}
