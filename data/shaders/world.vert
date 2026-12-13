layout(location=0) in vec3 position;
layout(location=1) in vec2 uv0;
layout(location=2) in vec4 normal;
layout(location=3) in vec4 color;
layout(location=4) in float emission;
layout(location=5) in vec3 origin;
layout(location=6) in vec3 axisR;
layout(location=7) in vec3 axisU;
layout(location=8) in vec3 axisN;
layout(location=9) in vec4 boxColor;
layout(location=10) in float boxEmit;
uniform mat4 vp,object;
uniform bool transformed;
uniform vec3 eye;
uniform bool instanced;
out vec3 P,N,C;
out vec2 uv;
out float E;
flat out int M;
void main(){
 vec3 local=position-eye;P=position;N=normal.xyz;vec4 tint=color;uv=uv0;E=emission;
 if(instanced){
  mat3 basis=mat3(axisR,axisU,axisN);
  local=(origin-eye)+basis*position;P=origin+basis*position;
  N=normalize(basis*N);tint=boxColor;E=boxEmit;
  uv*=vec2(length(axisR),length(axisU));
 }
 if(transformed){
  local=(object[3].xyz-eye)+mat3(object)*P;
  P=eye+local;
  N=mat3(object)*N;
 }
 C=tint.rgb;M=int(tint.a*255.+.5);
 gl_Position=vp*vec4(local,1.);
}
