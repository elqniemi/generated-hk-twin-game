layout(location=0) in vec3 position;
layout(location=1) in vec2 uv0;
layout(location=3) in vec4 color;
layout(location=5) in vec3 origin;
layout(location=6) in vec3 axisR;
layout(location=7) in vec3 axisU;
layout(location=8) in vec3 axisN;
layout(location=9) in vec4 boxColor;
uniform mat4 lightVP;
uniform vec3 anchor;
uniform bool instanced;
flat out int surface;
out vec2 st;
void main(){
 vec3 local=position-anchor;
 vec4 tint=color;
 if(instanced){
  local=(origin-anchor)+mat3(axisR,axisU,axisN)*position;
  tint=boxColor;
 }
 surface=int(tint.a*255.+.5);
 st=uv0;
 gl_Position=lightVP*vec4(local,1.);
}
