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
uniform float time,cloud;
uniform int quality;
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
  // Instanced stair blocks point +Z downhill. Give the tread and the
  // exposed risers the same metric UV contract as explicit step quads.
  if(int(tint.a*255.+.5)==92){
   if(normal.y>.5)uv=vec2((position.x+.5)*length(axisR),(.5-position.z)*length(axisN));
   else{
    tint.a=93./255.;
    uv=vec2(abs(normal.x)>.5?(position.z+.5)*length(axisN):(position.x+.5)*length(axisR),
            (position.y-.5)*length(axisU));
   }
  }
 }
 if(transformed){
  local=(object[3].xyz-eye)+mat3(object)*P;
  P=eye+local;
  N=mat3(object)*N;
 }
 C=tint.rgb;M=int(tint.a*255.+.5);
 // Shared water and foam displacement. Long crests move through the
 // fine grid near the lens. Fade to a flat surface before the coarse
 // rings and keep the high-frequency capillaries in the pixel shader.
 if(quality>0&&(M==24||(M==27&&E<-.01))){
  float band=1.-smoothstep(43.,106.,length(local.xz));
  if(band>.0){
   vec2 phase=vec2(dot(P.xz,vec2(.117,.254)),dot(P.xz,vec2(.337,-.126)))-time*vec2(1.656,1.879);
   float lift=dot(sin(phase),vec2(.087,.049))*band*(.71+.438*cloud);
   local.y+=lift;P.y+=lift;
  }
 }
 gl_Position=vp*vec4(local,1.);
}
